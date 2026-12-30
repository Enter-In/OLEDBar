#pragma once

#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace dimmer {

// The languages the user interface can be displayed in.
enum class Language {
    English,
    SimplifiedChinese,
};

// What the user picked. System follows the language the operating system uses.
enum class LanguagePreference {
    System,
    English,
    SimplifiedChinese,
};

// Identifiers for every translatable string. Keep in sync with the table in i18n.cpp.
enum class StringId {
    // Settings dialog.
    SettingsCaption,
    GroupDimming,
    LabelDimLevel,
    LabelIdle,
    LabelRedim,
    LabelFadeToDim,
    LabelFadeToWake,
    GroupBehavior,
    GroupHotkey,
    GroupLanguage,
    LabelToggleIcons,
    LabelHotkeyHint,
    HotkeyNone,
    CheckDimAllDisplays,
    CheckWakeFocus,
    CheckWakeShell,
    CheckHideFullscreen,
    CheckExcludeCapture,
    CheckRunAtStartup,
    CheckStartupNotification,
    CheckDebugLog,
    LanguageSystem,
    LanguageEnglish,
    LanguageChinese,
    ButtonClear,
    ButtonRestoreDefaults,
    ButtonOpenFile,
    ButtonOk,
    ButtonCancel,
    ButtonApply,
    DimValue,  // {0}
    LinkAbout,

    // About dialog.
    AboutCaption,
    AboutDescription,
    AboutLicense,
    AboutLinkWebsite,
    AboutLinkGitHub,
    AboutLinkReleases,
    GroupUpdates,
    ButtonCheckUpdates,
    ButtonDownload,
    ButtonClose,
    UpdateChecking,
    UpdateManual,
    UpdateUnreadableVersion,
    UpdateAvailable,        // {0}
    UpdateNewerThanRelease,  // {0}
    UpdateLatest,
    UpdateConnectionError,
    UpdateRateLimited,
    UpdateForbidden,
    UpdateHttpError,  // {0}
    UpdateInvalidRelease,
    UpdateResponseTooLarge,
    UpdateInternalError,
    BrowserOpenFailed,  // {0}

    // Validation and error dialogs.
    ErrorInvalidValue,
    ErrorNumberRange,       // {0} {1}
    ErrorWholeNumberRange,  // {0} {1}
    ErrorHotkeyNeedsModifier,
    ErrorCommonControls,
    ErrorAboutOpenFailed,
    ErrorHotkeyInUse,      // {0}
    ErrorSaveSettings,     // {0}
    ErrorRunAtStartup,

    // Tray menu.
    TrayResume,
    TrayPause,
    TrayPause15,
    TrayPause60,
    TrayPauseUntilResumed,
    TrayDimNow,
    TrayToggleIcons,
    TraySettings,
    TrayOpenLog,
    TrayAbout,
    TrayExit,
    TrayLanguage,

    // Tray tooltip.
    TipOff,
    TipPausedUntil,  // {0} {1}
    TipPaused,
    TipDims,  // {0} {1}

    // Balloon notifications.
    NotifyRunningTitle,
    NotifyRunningBody,  // {0}
    NotifyRunningToastBody,  // {0}
    NotifyOpenSettings,
    NotifySettingsTitle,
    NotifySettingsInvalidDefaults,
    NotifySettingsInvalidKeep,
    NotifySettingsWarning,
    NotifyMoreMessages,  // {0}
    NotifyShortcutTitle,
    NotifyShortcutBody,  // {0}

    // Sentinel; not a real string.
    Count,
};

// Returns the translation for `id`. The result is null-terminated and never null.
const wchar_t* Text(Language language, StringId id);

// Resolves a preference into the language that should actually be shown.
Language ResolveLanguage(LanguagePreference preference, Language systemLanguage);

// The key used in settings.json, and its inverse.
const char* LanguagePreferenceKey(LanguagePreference preference);
std::optional<LanguagePreference> ParseLanguagePreference(std::string_view value);

// Renders a number with at least two digits, for example 7 becomes "07".
std::wstring TwoDigit(int value);

namespace detail {

// Replaces every "{n}" placeholder with the n-th rendered argument. A
// placeholder that is not a valid index is left untouched.
std::wstring Substitute(std::wstring_view tmpl, std::span<const std::wstring> values);

template <typename T>
std::wstring RenderValue(const T& value) {
    return std::format(L"{}", value);
}

}  // namespace detail

// Substitutes the arguments into the translated template. Placeholders are written
// as {0}, {1}, ... so that every language can order them freely.
template <typename... Args>
std::wstring Format(Language language, StringId id, Args&&... args) {
    const std::array<std::wstring, sizeof...(Args)> values{
        detail::RenderValue(std::forward<Args>(args))...};
    return detail::Substitute(Text(language, id), values);
}

}  // namespace dimmer
