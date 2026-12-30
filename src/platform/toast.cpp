#include "platform/toast.h"

#include <windows.h>

#include <shobjidl_core.h>

#include <roapi.h>
#include <windows.data.xml.dom.h>
#include <windows.ui.notifications.h>

#include <cwchar>
#include <cwctype>
#include <string>
#include <string_view>

#include <wil/resource.h>

#include "platform/log.h"
#include "platform/win_util.h"

namespace dimmer::toast {
namespace {

// Where the notification center looks up the app's display name and icon.
constexpr wchar_t kIdentityKey[] = L"Software\\Classes\\AppUserModelId\\OLEDbar.Desktop";
// The protocol handler a clicked notification activates.
constexpr wchar_t kProtocolKey[] = L"Software\\Classes\\oledbar";
constexpr wchar_t kProtocolCommandKey[] = L"Software\\Classes\\oledbar\\shell\\open\\command";
constexpr wchar_t kProtocolScheme[] = L"oledbar://";
// The app icon is embedded as raw bytes so it can be written out as a real
// .ico file for the notification center.
constexpr wchar_t kIconResourceName[] = L"OLEDBAR_ICON";
constexpr wchar_t kIconFileName[] = L"oledbar.ico";

using ABI::Windows::Data::Xml::Dom::IXmlDocument;
using ABI::Windows::Data::Xml::Dom::IXmlDocumentIO;
using ABI::Windows::UI::Notifications::IToastNotification;
using ABI::Windows::UI::Notifications::IToastNotificationFactory;
using ABI::Windows::UI::Notifications::IToastNotificationManagerStatics;
using ABI::Windows::UI::Notifications::IToastNotifier;

// Owns a raw WinRT interface pointer and releases it on scope exit.
template <typename T>
class ComPtr {
public:
    ComPtr() = default;
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;
    ~ComPtr() { Reset(); }

    T** Put() {
        Reset();
        return &ptr_;
    }
    T* Get() const { return ptr_; }
    T* operator->() const { return ptr_; }
    explicit operator bool() const { return ptr_ != nullptr; }
    void Reset() {
        if (ptr_) {
            ptr_->Release();
            ptr_ = nullptr;
        }
    }

private:
    T* ptr_ = nullptr;
};

// Wraps a UTF-16 string as an HSTRING for the duration of a call.
class ScopedHstring {
public:
    explicit ScopedHstring(const wchar_t* text) {
        WindowsCreateString(text, static_cast<UINT32>(wcslen(text)), &value_);
    }
    ~ScopedHstring() { WindowsDeleteString(value_); }
    ScopedHstring(const ScopedHstring&) = delete;
    ScopedHstring& operator=(const ScopedHstring&) = delete;

    HSTRING Get() const { return value_; }

private:
    HSTRING value_ = nullptr;
};

// Initializes the WinRT runtime for the calling thread and tears it down again.
class WinRtScope {
public:
    WinRtScope() : result_(RoInitialize(RO_INIT_MULTITHREADED)) {}
    WinRtScope(const WinRtScope&) = delete;
    WinRtScope& operator=(const WinRtScope&) = delete;
    ~WinRtScope() {
        if (SUCCEEDED(result_)) {
            RoUninitialize();
        }
    }

    bool Ok() const { return SUCCEEDED(result_); }
    HRESULT Result() const { return result_; }

private:
    HRESULT result_ = E_FAIL;
};

std::wstring ExecutablePath() {
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0) {
            return {};
        }
        if (length < path.size()) {
            path.resize(length);
            break;
        }
        path.resize(path.size() * 2);
    }
    return path;
}

bool WriteString(HKEY root, const wchar_t* subKey, const wchar_t* valueName, const std::wstring& value) {
    HKEY key = nullptr;
    if (RegCreateKeyExW(root, subKey, 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, nullptr, &key, nullptr) !=
        ERROR_SUCCESS) {
        return false;
    }
    const LSTATUS status = RegSetValueExW(key, valueName, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                                          static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    return status == ERROR_SUCCESS;
}

bool WriteDword(HKEY root, const wchar_t* subKey, const wchar_t* valueName, DWORD value) {
    HKEY key = nullptr;
    if (RegCreateKeyExW(root, subKey, 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, nullptr, &key, nullptr) !=
        ERROR_SUCCESS) {
        return false;
    }
    const LSTATUS status =
        RegSetValueExW(key, valueName, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
    RegCloseKey(key);
    return status == ERROR_SUCCESS;
}

// Copies the app icon out of the executable; the notification center needs a
// real .ico file on disk before it shows it.
std::wstring WriteNotificationIcon() {
    const HRSRC resource = FindResourceW(nullptr, kIconResourceName, RT_RCDATA);
    if (!resource) {
        return {};
    }
    const HGLOBAL loaded = LoadResource(nullptr, resource);
    if (!loaded) {
        return {};
    }
    const auto* bytes = static_cast<const unsigned char*>(LockResource(loaded));
    const DWORD size = SizeofResource(nullptr, resource);
    if (!bytes || size == 0) {
        return {};
    }
    const std::wstring directory = AppDataDirectory();
    if (directory.empty()) {
        return {};
    }
    CreateDirectoryW(directory.c_str(), nullptr);
    const std::wstring path = directory + L"\\" + kIconFileName;
    wil::unique_hfile file(CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                                       FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!file) {
        return {};
    }
    DWORD written = 0;
    if (!WriteFile(file.get(), bytes, size, &written, nullptr) || written != size) {
        return {};
    }
    return path;
}

// Registers the app identity so notifications carry OLEDbar's name and icon.
bool RegisterIdentity() {
    // The notification center only accepts a real icon file here; pointing it at
    // the EXE makes Windows drop the whole registration and show the raw AUMID.
    const std::wstring icon = WriteNotificationIcon();
    if (icon.empty()) {
        // Registering without a usable icon would poison the identity, so keep
        // whatever is registered already.
        log::Info(L"Notification icon could not be written; keeping the previous registration");
        return false;
    }
    // The registry entry has to be in place before the process claims the
    // identity: the shell resolves and caches the app name and icon as soon as
    // the process AUMID is set.
    bool ok = WriteString(HKEY_CURRENT_USER, kIdentityKey, L"DisplayName", L"OLEDbar");
    ok = WriteString(HKEY_CURRENT_USER, kIdentityKey, L"IconUri", icon) && ok;
    ok = WriteDword(HKEY_CURRENT_USER, kIdentityKey, L"IconBackgroundColor", 0x00000000) && ok;
    if (FAILED(SetCurrentProcessExplicitAppUserModelID(kAppUserModelId))) {
        log::Info(L"SetCurrentProcessExplicitAppUserModelID failed: {}", GetLastError());
    }
    return ok;}

// Registers oledbar:// so a clicked notification can start this app again.
bool RegisterProtocolHandler() {
    const std::wstring path = ExecutablePath();
    if (path.empty()) {
        return false;
    }
    const std::wstring command = L"\"" + path + L"\" \"%1\"";
    bool ok = WriteString(HKEY_CURRENT_USER, kProtocolKey, nullptr, L"URL:OLEDbar Protocol");
    ok = WriteString(HKEY_CURRENT_USER, kProtocolKey, L"URL Protocol", L"") && ok;
    ok = WriteString(HKEY_CURRENT_USER, kProtocolCommandKey, nullptr, command) && ok;
    return ok;
}

std::wstring EscapeXml(std::wstring_view text) {
    std::wstring out;
    out.reserve(text.size());
    for (const wchar_t ch : text) {
        switch (ch) {
        case L'&':
            out += L"&amp;";
            break;
        case L'<':
            out += L"&lt;";
            break;
        case L'>':
            out += L"&gt;";
            break;
        case L'"':
            out += L"&quot;";
            break;
        case L'\'':
            out += L"&apos;";
            break;
        default:
            out += ch;
            break;
        }
    }
    return out;
}

std::wstring BuildXml(std::wstring_view title, std::wstring_view body, std::wstring_view launchUri,
                      std::wstring_view actionLabel) {
    std::wstring xml;
    xml.reserve(320);
    xml += L"<toast launch=\"";
    xml += EscapeXml(launchUri);
    xml += L"\" activationType=\"protocol\">";
    xml += L"<visual><binding template=\"ToastGeneric\">";
    xml += L"<text>";
    xml += EscapeXml(title);
    xml += L"</text><text>";
    xml += EscapeXml(body);
    xml += L"</text></binding></visual>";
    if (!actionLabel.empty()) {
        xml += L"<actions><action content=\"";
        xml += EscapeXml(actionLabel);
        xml += L"\" arguments=\"";
        xml += EscapeXml(launchUri);
        xml += L"\" activationType=\"protocol\"/></actions>";
    }
    xml += L"</toast>";
    return xml;
}

bool ContainsIgnoreCase(std::wstring_view haystack, std::wstring_view needle) {
    if (needle.empty() || needle.size() > haystack.size()) {
        return false;
    }
    for (size_t start = 0; start + needle.size() <= haystack.size(); ++start) {
        bool match = true;
        for (size_t i = 0; i < needle.size(); ++i) {
            const auto left = std::towlower(static_cast<std::wint_t>(haystack[start + i]));
            const auto right = std::towlower(static_cast<std::wint_t>(needle[i]));
            if (left != right) {
                match = false;
                break;
            }
        }
        if (match) {
            return true;
        }
    }
    return false;
}

}  // namespace

bool EnsureRegistered() {
    const bool identity = RegisterIdentity();
    const bool protocol = RegisterProtocolHandler();
    if (!identity || !protocol) {
        log::Info(L"Notification registration incomplete: identity={} protocol={}", identity, protocol);
    }
    return identity && protocol;
}

bool Show(std::wstring_view title, std::wstring_view body, std::wstring_view launchUri,
          std::wstring_view actionLabel) {
    const std::wstring xml = BuildXml(title, body, launchUri, actionLabel);

    WinRtScope runtime;
    if (!runtime.Ok()) {
        log::Info(L"RoInitialize failed: 0x{:08X}", static_cast<unsigned>(runtime.Result()));
        return false;
    }

    ComPtr<IToastNotificationManagerStatics> manager;
    {
        const ScopedHstring className(L"Windows.UI.Notifications.ToastNotificationManager");
        const HRESULT result = RoGetActivationFactory(className.Get(), IID_PPV_ARGS(manager.Put()));
        if (FAILED(result)) {
            log::Info(L"ToastNotificationManager unavailable: 0x{:08X}", static_cast<unsigned>(result));
            return false;
        }
    }

    ComPtr<IToastNotifier> notifier;
    {
        const ScopedHstring aumid(kAppUserModelId);
        const HRESULT result = manager->CreateToastNotifierWithId(aumid.Get(), notifier.Put());
        if (FAILED(result)) {
            log::Info(L"Toast notifier unavailable: 0x{:08X}", static_cast<unsigned>(result));
            return false;
        }
    }

    ComPtr<IXmlDocument> document;
    {
        ComPtr<IInspectable> instance;
        const ScopedHstring className(L"Windows.Data.Xml.Dom.XmlDocument");
        HRESULT result = RoActivateInstance(className.Get(), instance.Put());
        if (SUCCEEDED(result) && instance) {
            result = instance->QueryInterface(IID_PPV_ARGS(document.Put()));
        }
        if (FAILED(result) || !document) {
            log::Info(L"XmlDocument unavailable: 0x{:08X}", static_cast<unsigned>(result));
            return false;
        }
    }

    ComPtr<IXmlDocumentIO> documentIO;
    {
        const HRESULT result = document->QueryInterface(IID_PPV_ARGS(documentIO.Put()));
        if (FAILED(result) || !documentIO) {
            log::Info(L"XmlDocumentIO unavailable: 0x{:08X}", static_cast<unsigned>(result));
            return false;
        }
    }
    {
        const ScopedHstring content(xml.c_str());
        const HRESULT result = documentIO->LoadXml(content.Get());
        if (FAILED(result)) {
            log::Info(L"Toast XML rejected: 0x{:08X}", static_cast<unsigned>(result));
            return false;
        }
    }

    ComPtr<IToastNotificationFactory> toastFactory;
    {
        const ScopedHstring className(L"Windows.UI.Notifications.ToastNotification");
        const HRESULT result = RoGetActivationFactory(className.Get(), IID_PPV_ARGS(toastFactory.Put()));
        if (FAILED(result)) {
            log::Info(L"ToastNotification unavailable: 0x{:08X}", static_cast<unsigned>(result));
            return false;
        }
    }

    ComPtr<IToastNotification> notification;
    {
        const HRESULT result = toastFactory->CreateToastNotification(document.Get(), notification.Put());
        if (FAILED(result) || !notification) {
            log::Info(L"Toast notification could not be created: 0x{:08X}", static_cast<unsigned>(result));
            return false;
        }
    }

    const HRESULT result = notifier->Show(notification.Get());
    if (FAILED(result)) {
        log::Info(L"Toast could not be shown: 0x{:08X}", static_cast<unsigned>(result));
        return false;
    }
    log::Info(L"Notification sent to the notification center");
    return true;
}

bool IsProtocolActivation(const wchar_t* commandLine) {
    if (!commandLine) {
        return false;
    }
    return ContainsIgnoreCase(commandLine, kProtocolScheme);
}

}  // namespace dimmer::toast
