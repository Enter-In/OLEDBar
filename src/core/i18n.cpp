#include "core/i18n.h"

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace dimmer {
namespace {

struct Entry {
    StringId id;
    const wchar_t* english;
    const wchar_t* chinese;
};

// The order must match the StringId enum; VerifyOrder() checks that at compile time.
constexpr std::array kStrings{
    Entry{StringId::SettingsCaption, L"OLEDbar Settings", L"OLEDbar 设置"},
    Entry{StringId::GroupDimming, L"Dimming", L"变暗"},
    Entry{StringId::LabelDimLevel, L"Dim &level:", L"变暗&程度："},
    Entry{StringId::LabelIdle, L"Dim &after idle (seconds):", L"空闲&后变暗（秒）："},
    Entry{StringId::LabelRedim, L"Dim a&gain after using the taskbar (seconds):", L"使用任务栏后&再次变暗（秒）："},
    Entry{StringId::LabelFadeToDim, L"Fade to &dim (milliseconds):", L"淡入至&变暗（毫秒）："},
    Entry{StringId::LabelFadeToWake, L"Fade back to &bright (milliseconds):", L"淡出恢复&明亮（毫秒）："},
    Entry{StringId::GroupBehavior, L"Behavior", L"行为"},
    Entry{StringId::GroupHotkey, L"Keyboard shortcut", L"键盘快捷键"},
    Entry{StringId::GroupLanguage, L"Language", L"语言"},
    Entry{StringId::LabelToggleIcons, L"Toggle desktop ic&ons:", L"切换桌面&图标："},
    Entry{StringId::LabelHotkeyHint,
          L"Off unless set. Click the box and press keys, for example Ctrl+Alt+D.",
          L"默认关闭。点击输入框后按组合键，例如 Ctrl+Alt+D。"},
    Entry{StringId::HotkeyNone, L"None", L"无"},
    Entry{StringId::CheckDimAllDisplays, L"Dim taskbars on &all displays", L"在&所有显示器上变暗任务栏"},
    Entry{StringId::CheckWakeFocus, L"Wake when the taskbar gets keyboard &focus (Win+T)",
          L"任务栏获得键盘&焦点时唤醒（Win+T）"},
    Entry{StringId::CheckWakeShell, L"Stay bright while &Start, Search or Quick Settings is open",
          L"当&开始菜单、搜索或快速设置打开时保持明亮"},
    Entry{StringId::CheckHideFullscreen, L"Never dim over full&screen apps and videos", L"在&全屏应用和视频上不变暗"},
    Entry{StringId::CheckExcludeCapture, L"Show the normal taskbar in screens&hots and screen sharing",
          L"在屏幕&截图和屏幕共享中显示正常任务栏"},
    Entry{StringId::CheckRunAtStartup, L"Start OLEDbar when I sign &in", L"登录时&启动 OLEDbar"},
    Entry{StringId::CheckStartupNotification, L"Show a &notification when OLEDbar starts", L"启动时显示&通知"},
    Entry{StringId::CheckDebugLog, L"Detailed (debug) &logging", L"详细（调试）&日志"},
    Entry{StringId::LanguageSystem, L"System default", L"跟随系统"},
    Entry{StringId::LanguageEnglish, L"English", L"English"},
    Entry{StringId::LanguageChinese, L"Simplified Chinese", L"简体中文"},
    Entry{StringId::ButtonClear, L"&Clear", L"&清除"},
    Entry{StringId::ButtonRestoreDefaults, L"&Restore defaults", L"&恢复默认值"},
    Entry{StringId::ButtonOpenFile, L"Settings fil&e...", L"设置文&件..."},
    Entry{StringId::ButtonOk, L"OK", L"确定"},
    Entry{StringId::ButtonCancel, L"Cancel", L"取消"},
    Entry{StringId::ButtonApply, L"A&pply", L"&应用"},
    Entry{StringId::DimValue, L"{0}% darker", L"变暗 {0}%"},
    Entry{StringId::LinkAbout, L"About", L"关于"},

    Entry{StringId::AboutCaption, L"About OLEDbar", L"关于 OLEDbar"},
    Entry{StringId::AboutDescription, L"Dims the Windows 11 taskbar to help reduce OLED burn-in.",
          L"变暗 Windows 11 任务栏，帮助减少 OLED 烧屏。"},
    Entry{StringId::AboutLicense, L"MIT License - OLEDbar contributors", L"MIT 许可证 - OLEDbar 贡献者"},
    Entry{StringId::AboutLinkWebsite, L"Website", L"网站"},
    Entry{StringId::AboutLinkGitHub, L"GitHub", L"GitHub"},
    Entry{StringId::AboutLinkReleases, L"Releases", L"发布版本"},
    Entry{StringId::GroupUpdates, L"Updates", L"更新"},
    Entry{StringId::ButtonCheckUpdates, L"Check for &updates", L"检查&更新"},
    Entry{StringId::ButtonDownload, L"&Download...", L"&下载..."},
    Entry{StringId::ButtonClose, L"Close", L"关闭"},
    Entry{StringId::UpdateChecking, L"Checking for updates...", L"正在检查更新..."},
    Entry{StringId::UpdateManual, L"Check manually for the latest stable release.", L"可手动检查最新的稳定版本。"},
    Entry{StringId::UpdateUnreadableVersion, L"Could not read the release version. See the log.",
          L"无法读取版本号，请查看日志。"},
    Entry{StringId::UpdateAvailable, L"OLEDbar {0} is available.", L"OLEDbar {0} 已发布。"},
    Entry{StringId::UpdateNewerThanRelease, L"This version is newer than the latest release ({0}).",
          L"当前版本比最新发布版本更新（{0}）。"},
    Entry{StringId::UpdateLatest, L"You have the latest version.", L"当前已是最新版本。"},
    Entry{StringId::UpdateConnectionError, L"Could not connect to GitHub. Check your connection, proxy or firewall.",
          L"无法连接到 GitHub，请检查网络、代理或防火墙。"},
    Entry{StringId::UpdateRateLimited, L"GitHub's rate limit was reached. Please try again later.",
          L"已达到 GitHub 请求频率上限，请稍后再试。"},
    Entry{StringId::UpdateForbidden, L"GitHub denied the request (HTTP 403). It may be rate-limited.",
          L"GitHub 拒绝了该请求（HTTP 403），可能已被限流。"},
    Entry{StringId::UpdateHttpError, L"GitHub returned HTTP {0}. Please try again later.",
          L"GitHub 返回 HTTP {0}，请稍后再试。"},
    Entry{StringId::UpdateInvalidRelease, L"GitHub returned an unrecognized release version. See Releases.",
          L"GitHub 返回了无法识别的版本号，请查看发布版本。"},
    Entry{StringId::UpdateResponseTooLarge, L"GitHub's response was too large. See Releases.",
          L"GitHub 的响应过大，请查看发布版本。"},
    Entry{StringId::UpdateInternalError, L"The update check could not be completed. See the log.",
          L"更新检查未能完成，请查看日志。"},
    Entry{StringId::BrowserOpenFailed, L"Windows could not open your browser. You can visit {0} manually.",
          L"Windows 无法打开浏览器，你可以手动访问 {0}。"},

    Entry{StringId::ErrorInvalidValue, L"Invalid value", L"数值无效"},
    Entry{StringId::ErrorNumberRange, L"Enter a number from {0} to {1}.", L"请输入 {0} 到 {1} 之间的数字。"},
    Entry{StringId::ErrorWholeNumberRange, L"Enter a whole number from {0} to {1}.", L"请输入 {0} 到 {1} 之间的整数。"},
    Entry{StringId::ErrorHotkeyNeedsModifier, L"The desktop icons shortcut needs Ctrl or Alt.",
          L"桌面图标快捷键必须包含 Ctrl 或 Alt。"},
    Entry{StringId::ErrorCommonControls, L"Could not open About because Windows common controls are unavailable.",
          L"由于 Windows 公共控件不可用，无法打开关于窗口。"},
    Entry{StringId::ErrorAboutOpenFailed, L"Could not open the About dialog. See the log for details.",
          L"无法打开关于窗口，详情请查看日志。"},
    Entry{StringId::ErrorHotkeyInUse, L"{0} is already used by another app. Choose a different shortcut.",
          L"{0} 已被其他程序占用，请选择其他快捷键。"},
    Entry{StringId::ErrorSaveSettings, L"Could not save {0}", L"无法保存 {0}"},
    Entry{StringId::ErrorRunAtStartup, L"Could not change the \"Start OLEDbar when I sign in\" setting.",
          L"无法更改“登录时启动 OLEDbar”设置。"},

    Entry{StringId::TrayResume, L"Resume", L"恢复"},
    Entry{StringId::TrayPause, L"Pause", L"暂停"},
    Entry{StringId::TrayPause15, L"For 15 minutes", L"暂停 15 分钟"},
    Entry{StringId::TrayPause60, L"For 1 hour", L"暂停 1 小时"},
    Entry{StringId::TrayPauseUntilResumed, L"Until I resume", L"直到手动恢复"},
    Entry{StringId::TrayDimNow, L"Dim now", L"立即变暗"},
    Entry{StringId::TrayToggleIcons, L"Toggle &desktop icons", L"切换&桌面图标"},
    Entry{StringId::TraySettings, L"&Settings...", L"&设置..."},
    Entry{StringId::TrayOpenLog, L"Open log", L"打开日志"},
    Entry{StringId::TrayAbout, L"&About OLEDbar...", L"&关于 OLEDbar..."},
    Entry{StringId::TrayExit, L"Exit", L"退出"},
    Entry{StringId::TrayLanguage, L"Language", L"语言"},

    Entry{StringId::TipOff, L"OLEDbar - off (right-click and choose Resume)", L"OLEDbar - 已关闭（右键点击并选择恢复）"},
    Entry{StringId::TipPausedUntil, L"OLEDbar - paused until {0}:{1}", L"OLEDbar - 已暂停至 {0}:{1}"},
    Entry{StringId::TipPaused, L"OLEDbar - paused", L"OLEDbar - 已暂停"},
    Entry{StringId::TipDims, L"OLEDbar - dims to {0}% after {1}s", L"OLEDbar - {1} 秒后变暗至 {0}%"},

    Entry{StringId::NotifyRunningTitle, L"OLEDbar is running", L"OLEDbar 正在运行"},
    Entry{StringId::NotifyRunningBody,
          L"The taskbar dims after {0} s without mouse activity, even while hovered. Click the OLEDbar icon in the "
          L"system tray (it may be behind ^) for settings.",
          L"鼠标静止 {0} 秒后任务栏会变暗，即使鼠标悬停在任务栏上也一样。点击系统托盘中的 OLEDbar 图标"
          L"（可能藏在 ^ 后面）打开设置。"},
    Entry{StringId::NotifyRunningToastBody,
          L"The taskbar dims after {0} s without mouse activity. Click this notification to open the settings.",
          L"鼠标静止 {0} 秒后任务栏会变暗。点击此通知即可打开设置。"},
    Entry{StringId::NotifyOpenSettings, L"Open settings", L"打开设置"},
    Entry{StringId::NotifySettingsTitle, L"OLEDbar settings", L"OLEDbar 设置"},
    Entry{StringId::NotifySettingsInvalidDefaults, L"settings.json has an error; using defaults.",
          L"settings.json 存在错误，正在使用默认值。"},
    Entry{StringId::NotifySettingsInvalidKeep, L"settings.json has an error; keeping previous settings.",
          L"settings.json 存在错误，正在保留原有设置。"},
    Entry{StringId::NotifySettingsWarning, L"Some settings could not be read; defaults were used.",
          L"部分设置无法读取，已使用默认值。"},
    Entry{StringId::NotifyMoreMessages, L" (+{0} more, see log)", L"（另有 {0} 条，详见日志）"},
    Entry{StringId::NotifyShortcutTitle, L"OLEDbar shortcut unavailable", L"OLEDbar 快捷键不可用"},
    Entry{StringId::NotifyShortcutBody,
          L"{0} is already used by another app. Choose a different shortcut in Settings.",
          L"{0} 已被其他程序占用，请在设置中选择其他快捷键。"},
};

constexpr bool VerifyOrder() {
    for (size_t i = 0; i < kStrings.size(); ++i) {
        if (static_cast<size_t>(kStrings[i].id) != i) {
            return false;
        }
    }
    return kStrings.size() == static_cast<size_t>(StringId::Count);
}

static_assert(VerifyOrder(), "kStrings must list every StringId exactly once, in order.");

}  // namespace

const wchar_t* Text(Language language, StringId id) {
    const auto index = static_cast<size_t>(id);
    if (index >= kStrings.size()) {
        return L"";
    }
    const Entry& entry = kStrings[index];
    return language == Language::SimplifiedChinese ? entry.chinese : entry.english;
}

Language ResolveLanguage(LanguagePreference preference, Language systemLanguage) {
    switch (preference) {
    case LanguagePreference::System:
        return systemLanguage;
    case LanguagePreference::English:
        return Language::English;
    case LanguagePreference::SimplifiedChinese:
        return Language::SimplifiedChinese;
    }
    return Language::English;
}

const char* LanguagePreferenceKey(LanguagePreference preference) {
    switch (preference) {
    case LanguagePreference::System:
        return "system";
    case LanguagePreference::English:
        return "en";
    case LanguagePreference::SimplifiedChinese:
        return "zh-Hans";
    }
    return "system";
}

std::optional<LanguagePreference> ParseLanguagePreference(std::string_view value) {
    if (value == "system") {
        return LanguagePreference::System;
    }
    if (value == "en") {
        return LanguagePreference::English;
    }
    if (value == "zh-Hans") {
        return LanguagePreference::SimplifiedChinese;
    }
    return std::nullopt;
}

std::wstring TwoDigit(int value) {
    constexpr std::size_t kWidth = 2;
    std::wstring text = std::format(L"{}", value);
    if (text.size() < kWidth) {
        text.insert(0, kWidth - text.size(), L'0');
    }
    return text;
}

namespace detail {

std::wstring Substitute(std::wstring_view tmpl, std::span<const std::wstring> values) {
    std::wstring out;
    out.reserve(tmpl.size() + 16);
    std::size_t pos = 0;
    while (pos < tmpl.size()) {
        const std::size_t open = tmpl.find(L'{', pos);
        if (open == std::wstring_view::npos) {
            out.append(tmpl.substr(pos));
            break;
        }
        out.append(tmpl.substr(pos, open - pos));
        const std::size_t close = tmpl.find(L'}', open + 1);
        if (close == std::wstring_view::npos) {
            out.append(tmpl.substr(open));
            break;
        }
        const std::wstring_view token = tmpl.substr(open + 1, close - open - 1);
        std::size_t index = 0;
        bool valid = !token.empty();
        for (const wchar_t ch : token) {
            if (ch < L'0' || ch > L'9') {
                valid = false;
                break;
            }
            index = index * 10 + static_cast<std::size_t>(ch - L'0');
        }
        if (valid && index < values.size()) {
            out.append(values[index]);
        } else {
            out.append(tmpl.substr(open, close - open + 1));
        }
        pos = close + 1;
    }
    return out;
}

}  // namespace detail

}  // namespace dimmer
