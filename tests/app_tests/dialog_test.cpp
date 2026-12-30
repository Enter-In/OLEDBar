#include <gtest/gtest.h>

#include <windows.h>
#include <commctrl.h>

#include <array>
#include <string>

#include "app/about_dialog.h"
#include "app/resource.h"
#include "app/settings_dialog.h"
#include "core/hotkey.h"
#include "core/i18n.h"
#include "version.h"

using dimmer::AboutDialog;
using dimmer::Language;
using dimmer::LanguagePreference;
using dimmer::Settings;
using dimmer::SettingsDialog;
using dimmer::UpdateCheckResult;
using dimmer::UpdateOutcome;
using dimmer::Version;

namespace {

std::wstring Text(HWND dialog, int id) {
    std::array<wchar_t, 512> buffer{};
    const int length = GetDlgItemTextW(dialog, id, buffer.data(), static_cast<int>(buffer.size()));
    return std::wstring(buffer.data(), length > 0 ? static_cast<size_t>(length) : 0);
}

std::wstring Caption(HWND dialog) {
    std::array<wchar_t, 256> buffer{};
    const int length = GetWindowTextW(dialog, buffer.data(), static_cast<int>(buffer.size()));
    return std::wstring(buffer.data(), length > 0 ? static_cast<size_t>(length) : 0);
}

bool HasVisibleStyle(HWND hwnd) {
    return (GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_VISIBLE) != 0;
}

bool HasLink(HWND hwnd, int index, const wchar_t* expectedId) {
    LITEM item{};
    item.mask = LIF_ITEMINDEX | LIF_ITEMID;
    item.iLink = index;
    return SendMessageW(hwnd, LM_GETITEM, 0, reinterpret_cast<LPARAM>(&item)) != FALSE &&
           std::wstring(item.szID) == expectedId;
}

class DialogTest : public testing::Test {
protected:
    void SetUp() override {
        INITCOMMONCONTROLSEX init{sizeof(init),
                                  ICC_BAR_CLASSES | ICC_UPDOWN_CLASS | ICC_HOTKEY_CLASS | ICC_LINK_CLASS};
        ASSERT_TRUE(InitCommonControlsEx(&init));
    }
};

TEST_F(DialogTest, AboutShowsCompiledVersionAndFixedLinks) {
    AboutDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), nullptr, false, {}, Language::English, [] {}));
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_ABOUT_VERSION), L"OLEDbar " OLEDBAR_VERSION_WSTRING);
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_UPDATE_STATUS), L"Check manually for the latest stable release.");
    EXPECT_TRUE(IsWindowEnabled(GetDlgItem(dialog.Hwnd(), IDC_CHECK_UPDATES)));
    EXPECT_FALSE(HasVisibleStyle(GetDlgItem(dialog.Hwnd(), IDC_OPEN_RELEASE)));
    const HWND links = GetDlgItem(dialog.Hwnd(), IDC_ABOUT_LINKS);
    ASSERT_NE(links, nullptr);
    EXPECT_TRUE(HasLink(links, 0, L"website"));
    EXPECT_TRUE(HasLink(links, 1, L"github"));
    EXPECT_TRUE(HasLink(links, 2, L"releases"));
    dialog.Close();
    EXPECT_EQ(dialog.Hwnd(), nullptr);
}

TEST_F(DialogTest, AboutDisablesCheckingAndDisplaysAvailableRelease) {
    int clicks = 0;
    AboutDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), nullptr, false, {}, Language::English, [&] { ++clicks; }));
    SendMessageW(dialog.Hwnd(), WM_COMMAND, MAKEWPARAM(IDC_CHECK_UPDATES, BN_CLICKED), 0);
    EXPECT_EQ(clicks, 1);
    dialog.SetChecking();
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_UPDATE_STATUS), L"Checking for updates...");
    EXPECT_FALSE(IsWindowEnabled(GetDlgItem(dialog.Hwnd(), IDC_CHECK_UPDATES)));
    SendMessageW(dialog.Hwnd(), WM_COMMAND, MAKEWPARAM(IDC_CHECK_UPDATES, BN_CLICKED), 0);
    EXPECT_EQ(clicks, 1);

    dialog.SetResult(UpdateCheckResult{.outcome = UpdateOutcome::Available, .latest = Version{1, 2, 3}});
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_UPDATE_STATUS), L"OLEDbar 1.2.3 is available.");
    EXPECT_TRUE(IsWindowEnabled(GetDlgItem(dialog.Hwnd(), IDC_CHECK_UPDATES)));
    EXPECT_TRUE(HasVisibleStyle(GetDlgItem(dialog.Hwnd(), IDC_OPEN_RELEASE)));
    dialog.SetResult(UpdateCheckResult{.outcome = UpdateOutcome::UpToDate, .latest = Version{1, 2, 3}});
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_UPDATE_STATUS), L"You have the latest version.");
    EXPECT_FALSE(HasVisibleStyle(GetDlgItem(dialog.Hwnd(), IDC_OPEN_RELEASE)));
}

TEST_F(DialogTest, AboutReportsFailuresWithoutMislabelingEvery403AsRateLimit) {
    AboutDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), nullptr, false, {}, Language::English, [] {}));
    dialog.SetResult(UpdateCheckResult{.outcome = UpdateOutcome::ConnectionError});
    EXPECT_NE(Text(dialog.Hwnd(), IDC_UPDATE_STATUS).find(L"connection"), std::wstring::npos);
    dialog.SetResult(UpdateCheckResult{.outcome = UpdateOutcome::HttpError, .httpStatus = 403});
    EXPECT_NE(Text(dialog.Hwnd(), IDC_UPDATE_STATUS).find(L"may be rate-limited"), std::wstring::npos);
    dialog.SetResult(UpdateCheckResult{.outcome = UpdateOutcome::HttpError, .httpStatus = 429});
    EXPECT_NE(Text(dialog.Hwnd(), IDC_UPDATE_STATUS).find(L"rate limit"), std::wstring::npos);
    dialog.SetResult(UpdateCheckResult{.outcome = UpdateOutcome::InvalidRelease});
    EXPECT_NE(Text(dialog.Hwnd(), IDC_UPDATE_STATUS).find(L"unrecognized"), std::wstring::npos);
    dialog.SetResult(UpdateCheckResult{.outcome = UpdateOutcome::ResponseTooLarge});
    EXPECT_NE(Text(dialog.Hwnd(), IDC_UPDATE_STATUS).find(L"too large"), std::wstring::npos);
    EXPECT_FALSE(HasVisibleStyle(GetDlgItem(dialog.Hwnd(), IDC_OPEN_RELEASE)));
}

TEST_F(DialogTest, ReopeningAboutUsesOneWindowAndRestoresPendingState) {
    AboutDialog dialog;
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    ASSERT_TRUE(dialog.Show(instance, nullptr, false, {}, Language::English, [] {}));
    const HWND first = dialog.Hwnd();
    ASSERT_TRUE(dialog.Show(instance, nullptr, true, {}, Language::English, [] {}));
    EXPECT_EQ(dialog.Hwnd(), first);
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_UPDATE_STATUS), L"Checking for updates...");
    dialog.Close();
    ASSERT_TRUE(dialog.Show(instance, nullptr, false,
                            UpdateCheckResult{.outcome = UpdateOutcome::NewerThanRelease,
                                              .latest = Version{1, 0, 0}},
                            Language::English, [] {}));
    EXPECT_NE(Text(dialog.Hwnd(), IDC_UPDATE_STATUS).find(L"newer"), std::wstring::npos);
}

TEST_F(DialogTest, AboutSwitchesLanguageWhileItIsOpen) {
    AboutDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), nullptr, false, {}, Language::English, [] {}));
    EXPECT_EQ(Caption(dialog.Hwnd()), std::wstring(L"About OLEDbar"));

    dialog.SetLanguage(Language::SimplifiedChinese);
    EXPECT_EQ(Caption(dialog.Hwnd()), std::wstring(L"关于 OLEDbar"));
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_GROUP_UPDATES), std::wstring(L"更新"));
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_CHECK_UPDATES), std::wstring(L"检查&更新"));
    EXPECT_EQ(Text(dialog.Hwnd(), IDC_UPDATE_STATUS), std::wstring(L"可手动检查最新的稳定版本。"));

    // The links keep working after the text was replaced.
    const HWND links = GetDlgItem(dialog.Hwnd(), IDC_ABOUT_LINKS);
    ASSERT_NE(links, nullptr);
    EXPECT_TRUE(HasLink(links, 0, L"website"));
    EXPECT_TRUE(HasLink(links, 1, L"github"));
    EXPECT_TRUE(HasLink(links, 2, L"releases"));
}

TEST_F(DialogTest, SettingsAboutLinkHandlesMouseAndKeyboardNotifications) {
    int clicks = 0;
    SettingsDialog dialog;
    const bool shown = dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                                   SettingsDialog::Callbacks{.showAbout = [&] { ++clicks; }});
    ASSERT_TRUE(shown);
    const HWND settings = dialog.Hwnd();
    EXPECT_NE(Text(settings, IDC_SETTINGS_ABOUT).find(L"OLEDbar " OLEDBAR_VERSION_WSTRING), std::wstring::npos);
    const HWND link = GetDlgItem(settings, IDC_SETTINGS_ABOUT);
    ASSERT_NE(link, nullptr);
    EXPECT_TRUE(HasLink(link, 0, L"about"));

    NMLINK notification{};
    notification.hdr.hwndFrom = link;
    notification.hdr.idFrom = IDC_SETTINGS_ABOUT;
    notification.hdr.code = NM_CLICK;
    SendMessageW(settings, WM_NOTIFY, IDC_SETTINGS_ABOUT, reinterpret_cast<LPARAM>(&notification));
    notification.hdr.code = NM_RETURN;
    SendMessageW(settings, WM_NOTIFY, IDC_SETTINGS_ABOUT, reinterpret_cast<LPARAM>(&notification));
    EXPECT_EQ(clicks, 2);
    dialog.Close();
}

TEST_F(DialogTest, SettingsShowsTheLanguageChoice) {
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                            SettingsDialog::Callbacks{}));
    const HWND settings = dialog.Hwnd();
    EXPECT_EQ(Text(settings, IDC_GROUP_LANGUAGE), std::wstring(L"Language"));
    EXPECT_EQ(Text(settings, IDC_LANGUAGE_SYSTEM), std::wstring(L"System default"));
    EXPECT_EQ(Text(settings, IDC_LANGUAGE_ENGLISH), std::wstring(L"English"));
    EXPECT_EQ(Text(settings, IDC_LANGUAGE_CHINESE), std::wstring(L"Simplified Chinese"));
    // "System default" is selected when the stored preference is "system".
    EXPECT_EQ(IsDlgButtonChecked(settings, IDC_LANGUAGE_SYSTEM), BST_CHECKED);
    dialog.Close();
}

TEST_F(DialogTest, PickingALanguageRetextsThePanelImmediately) {
    LanguagePreference previewed = LanguagePreference::System;
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                            SettingsDialog::Callbacks{
                                .languagePreview = [&](LanguagePreference preference) { previewed = preference; },
                            }));
    const HWND settings = dialog.Hwnd();
    EXPECT_EQ(Caption(settings), std::wstring(L"OLEDbar Settings"));

    SendMessageW(GetDlgItem(settings, IDC_LANGUAGE_CHINESE), BM_CLICK, 0, 0);
    EXPECT_EQ(previewed, LanguagePreference::SimplifiedChinese);
    EXPECT_EQ(Caption(settings), std::wstring(L"OLEDbar 设置"));
    EXPECT_EQ(Text(settings, IDC_GROUP_LANGUAGE), std::wstring(L"语言"));
    EXPECT_EQ(Text(settings, IDC_LABEL_IDLE), std::wstring(L"空闲&后变暗（秒）："));
    EXPECT_EQ(Text(settings, IDC_DEFAULTS), std::wstring(L"&恢复默认值"));
    dialog.Close();
}

TEST_F(DialogTest, CancellingRestoresTheLanguageThatWasInEffect) {
    LanguagePreference previewed = LanguagePreference::System;
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                            SettingsDialog::Callbacks{
                                .languagePreview = [&](LanguagePreference preference) { previewed = preference; },
                            }));
    const HWND settings = dialog.Hwnd();
    SendMessageW(GetDlgItem(settings, IDC_LANGUAGE_CHINESE), BM_CLICK, 0, 0);
    EXPECT_EQ(previewed, LanguagePreference::SimplifiedChinese);

    SendMessageW(settings, WM_COMMAND, MAKEWPARAM(IDCANCEL, BN_CLICKED), 0);
    EXPECT_EQ(previewed, LanguagePreference::System);
    EXPECT_EQ(dialog.Hwnd(), nullptr);
}

TEST_F(DialogTest, ApplyingStoresTheChosenLanguage) {
    Settings applied;
    bool appliedCalled = false;
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                            SettingsDialog::Callbacks{
                                .apply = [&](const Settings& settings, bool) {
                                    applied = settings;
                                    appliedCalled = true;
                                    return true;
                                },
                            }));
    const HWND settings = dialog.Hwnd();
    SendMessageW(GetDlgItem(settings, IDC_LANGUAGE_ENGLISH), BM_CLICK, 0, 0);
    SendMessageW(settings, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
    EXPECT_TRUE(appliedCalled);
    EXPECT_EQ(applied.language, LanguagePreference::English);
    dialog.Close();
}

TEST_F(DialogTest, SetLanguagePreferenceMovesTheRadioButtons) {
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                            SettingsDialog::Callbacks{}));
    const HWND settings = dialog.Hwnd();
    dialog.SetLanguagePreference(LanguagePreference::SimplifiedChinese);
    EXPECT_EQ(IsDlgButtonChecked(settings, IDC_LANGUAGE_CHINESE), BST_CHECKED);
    EXPECT_EQ(Caption(settings), std::wstring(L"OLEDbar 设置"));
    dialog.Close();
}

TEST_F(DialogTest, DimValueLabelFollowsTheLanguage) {
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                            SettingsDialog::Callbacks{}));
    const HWND settings = dialog.Hwnd();
    EXPECT_EQ(Text(settings, IDC_DIM_VALUE), std::wstring(L"70% darker"));
    dialog.SetLanguage(Language::SimplifiedChinese);
    EXPECT_EQ(Text(settings, IDC_DIM_VALUE), std::wstring(L"变暗 70%"));
    dialog.Close();
}

TEST_F(DialogTest, TheShortcutBoxPlaceholderFollowsTheLanguage) {
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), Settings{}, false, Language::English,
                            SettingsDialog::Callbacks{}));
    const HWND settings = dialog.Hwnd();
    // The hotkey control draws its own placeholder in the system language, so the
    // panel replaces it with the word for the language the user picked.
    EXPECT_EQ(Text(settings, IDC_DESKTOP_ICONS_HOTKEY), std::wstring(L"None"));

    SendMessageW(GetDlgItem(settings, IDC_LANGUAGE_CHINESE), BM_CLICK, 0, 0);
    EXPECT_EQ(Text(settings, IDC_DESKTOP_ICONS_HOTKEY), std::wstring(L"无"));

    dialog.SetLanguage(Language::English);
    EXPECT_EQ(Text(settings, IDC_DESKTOP_ICONS_HOTKEY), std::wstring(L"None"));
    dialog.Close();
}

TEST_F(DialogTest, TheShortcutBoxKeepsItsOwnTextWhenAShortcutIsSet) {
    Settings settings;
    settings.toggleDesktopIconsHotkey = dimmer::Hotkey{.modifiers = dimmer::Hotkey::kCtrl | dimmer::Hotkey::kAlt,
                                                       .key = 'D'};
    SettingsDialog dialog;
    ASSERT_TRUE(dialog.Show(GetModuleHandleW(nullptr), settings, false, Language::English,
                            SettingsDialog::Callbacks{}));
    const HWND settingsWindow = dialog.Hwnd();
    // A real shortcut replaces the placeholder; the control draws it itself.
    EXPECT_NE(Text(settingsWindow, IDC_DESKTOP_ICONS_HOTKEY), std::wstring(L"None"));
    EXPECT_EQ(SendDlgItemMessageW(settingsWindow, IDC_DESKTOP_ICONS_HOTKEY, HKM_GETHOTKEY, 0, 0) & 0xFF,
              static_cast<WORD>('D'));
    dialog.Close();
}

}  // namespace
