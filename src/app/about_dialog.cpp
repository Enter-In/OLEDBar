#include "app/about_dialog.h"

#include <commctrl.h>
#include <shellapi.h>

#include <array>
#include <format>
#include <string>
#include <utility>

#include "app/dialog_util.h"
#include "app/resource.h"
#include "core/i18n.h"
#include "platform/log.h"
#include "version.h"

namespace dimmer {
namespace {

constexpr wchar_t kWebsiteUrl[] = L"https://midimaxi-dev.github.io/OLEDbar/";
constexpr wchar_t kRepositoryUrl[] = L"https://github.com/midimaxi-dev/OLEDbar";
constexpr wchar_t kReleasesUrl[] = L"https://github.com/midimaxi-dev/OLEDbar/releases/latest";
constexpr std::array kLinkUrls{kWebsiteUrl, kRepositoryUrl, kReleasesUrl};

void OpenUrl(HWND owner, Language language, const wchar_t* url) {
    const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(owner, L"open", url, nullptr, nullptr, SW_SHOWNORMAL));
    if (result <= 32) {
        log::Info(L"Could not open {} (ShellExecute result {})", url, result);
        const std::wstring text = Format(language, StringId::BrowserOpenFailed, url);
        MessageBoxW(owner, text.c_str(), L"OLEDbar", MB_OK | MB_ICONWARNING);
    }
}

std::wstring LinksText(Language language) {
    return std::format(L"<a id=\"website\">{}</a>    <a id=\"github\">{}</a>    <a id=\"releases\">{}</a>",
                       Text(language, StringId::AboutLinkWebsite), Text(language, StringId::AboutLinkGitHub),
                       Text(language, StringId::AboutLinkReleases));
}

std::wstring StatusText(Language language, bool checking, const std::optional<UpdateCheckResult>& result) {
    if (checking) {
        return Text(language, StringId::UpdateChecking);
    }
    if (!result) {
        return Text(language, StringId::UpdateManual);
    }
    switch (result->outcome) {
    case UpdateOutcome::Available:
    case UpdateOutcome::UpToDate:
    case UpdateOutcome::NewerThanRelease: {
        if (!result->latest) {
            return Text(language, StringId::UpdateUnreadableVersion);
        }
        const Version& version = *result->latest;
        const auto text = std::format(L"{}.{}.{}", version.major, version.minor, version.patch);
        if (result->outcome == UpdateOutcome::Available) {
            return Format(language, StringId::UpdateAvailable, text);
        }
        if (result->outcome == UpdateOutcome::NewerThanRelease) {
            return Format(language, StringId::UpdateNewerThanRelease, text);
        }
        return Text(language, StringId::UpdateLatest);
    }
    case UpdateOutcome::ConnectionError:
        return Text(language, StringId::UpdateConnectionError);
    case UpdateOutcome::HttpError:
        if (result->httpStatus == 429) {
            return Text(language, StringId::UpdateRateLimited);
        }
        if (result->httpStatus == 403) {
            return Text(language, StringId::UpdateForbidden);
        }
        return Format(language, StringId::UpdateHttpError, result->httpStatus);
    case UpdateOutcome::InvalidRelease:
        return Text(language, StringId::UpdateInvalidRelease);
    case UpdateOutcome::ResponseTooLarge:
        return Text(language, StringId::UpdateResponseTooLarge);
    case UpdateOutcome::InternalError:
        return Text(language, StringId::UpdateInternalError);
    }
    return Text(language, StringId::UpdateInternalError);
}

}  // namespace

bool AboutDialog::Show(HINSTANCE instance, HWND owner, bool checking, const std::optional<UpdateCheckResult>& result,
                       Language language, std::function<void()> checkForUpdates) {
    checking_ = checking;
    result_ = result;
    language_ = language;
    checkForUpdates_ = std::move(checkForUpdates);
    if (hwnd_) {
        ApplyText();
        UpdateControls();
        ShowWindow(hwnd_, SW_RESTORE);
        SetForegroundWindow(hwnd_);
        return true;
    }
    CreateDialogParamW(instance, MAKEINTRESOURCEW(IDD_ABOUT), owner, &AboutDialog::DialogProc,
                       reinterpret_cast<LPARAM>(this));
    if (!hwnd_) {
        return false;
    }
    ShowWindow(hwnd_, SW_SHOW);
    SetForegroundWindow(hwnd_);
    return true;
}

void AboutDialog::Close() {
    if (hwnd_) {
        DestroyWindow(hwnd_);
    }
}

void AboutDialog::SetChecking() {
    checking_ = true;
    result_.reset();
    if (hwnd_) {
        UpdateControls();
    }
}

void AboutDialog::SetResult(const UpdateCheckResult& result) {
    checking_ = false;
    result_ = result;
    if (hwnd_) {
        UpdateControls();
    }
}

void AboutDialog::SetLanguage(Language language) {
    language_ = language;
    ApplyText();
    UpdateControls();
}

INT_PTR CALLBACK AboutDialog::DialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_INITDIALOG) {
        reinterpret_cast<AboutDialog*>(lParam)->hwnd_ = hwnd;
        SetWindowLongPtrW(hwnd, DWLP_USER, lParam);
    }
    auto* self = reinterpret_cast<AboutDialog*>(GetWindowLongPtrW(hwnd, DWLP_USER));
    return self ? self->HandleMessage(message, wParam, lParam) : FALSE;
}

INT_PTR AboutDialog::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_INITDIALOG:
        SetAppDialogIcons(hwnd_, smallIcon_, largeIcon_);
        SetDlgItemTextW(hwnd_, IDC_ABOUT_VERSION, L"OLEDbar " OLEDBAR_VERSION_WSTRING);
        ApplyText();
        UpdateControls();
        return TRUE;

    case WM_NOTIFY: {
        const auto* header = reinterpret_cast<const NMHDR*>(lParam);
        if (header && header->idFrom == IDC_ABOUT_LINKS && (header->code == NM_CLICK || header->code == NM_RETURN)) {
            const auto* link = reinterpret_cast<const NMLINK*>(lParam);
            if (link->item.iLink >= 0 && static_cast<size_t>(link->item.iLink) < kLinkUrls.size()) {
                OpenUrl(hwnd_, language_, kLinkUrls[static_cast<size_t>(link->item.iLink)]);
            }
            return TRUE;
        }
        return FALSE;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_CHECK_UPDATES:
            if (HIWORD(wParam) == BN_CLICKED && !checking_ && checkForUpdates_) {
                checkForUpdates_();
            }
            return TRUE;
        case IDC_OPEN_RELEASE:
            if (HIWORD(wParam) == BN_CLICKED && result_ && result_->outcome == UpdateOutcome::Available &&
                result_->latest) {
                OpenUrl(hwnd_, language_, kReleasesUrl);
            }
            return TRUE;
        case IDCANCEL:
            Close();
            return TRUE;
        default:
            return FALSE;
        }

    case WM_CLOSE:
        Close();
        return TRUE;

    case WM_DESTROY:
        hwnd_ = nullptr;
        smallIcon_.reset();
        largeIcon_.reset();
        return TRUE;

    default:
        return FALSE;
    }
}

void AboutDialog::ApplyText() {
    if (!hwnd_) {
        return;
    }
    const auto set = [this](int id, StringId stringId) {
        SetDlgItemTextW(hwnd_, id, Text(language_, stringId));
    };

    SetWindowTextW(hwnd_, Text(language_, StringId::AboutCaption));
    set(IDC_ABOUT_DESCRIPTION, StringId::AboutDescription);
    set(IDC_ABOUT_LICENSE, StringId::AboutLicense);
    set(IDC_GROUP_UPDATES, StringId::GroupUpdates);
    set(IDC_CHECK_UPDATES, StringId::ButtonCheckUpdates);
    set(IDC_OPEN_RELEASE, StringId::ButtonDownload);
    set(IDCANCEL, StringId::ButtonClose);

    const std::wstring links = LinksText(language_);
    SetDlgItemTextW(hwnd_, IDC_ABOUT_LINKS, links.c_str());
}

void AboutDialog::UpdateControls() {
    const std::wstring status = StatusText(language_, checking_, result_);
    SetDlgItemTextW(hwnd_, IDC_UPDATE_STATUS, status.c_str());
    EnableWindow(GetDlgItem(hwnd_, IDC_CHECK_UPDATES), !checking_);
    const bool available = !checking_ && result_ && result_->outcome == UpdateOutcome::Available && result_->latest;
    ShowWindow(GetDlgItem(hwnd_, IDC_OPEN_RELEASE), available ? SW_SHOW : SW_HIDE);
}

}  // namespace dimmer
