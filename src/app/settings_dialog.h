#pragma once

#include <windows.h>

#include <functional>

#include <wil/resource.h>

#include "core/i18n.h"
#include "core/settings.h"

namespace dimmer {

// Modeless settings dialog (OK / Cancel / Apply). The host must route messages through IsDialogMessage(Hwnd()).
class SettingsDialog {
public:
    struct Callbacks {
        // Returns false if applying failed; the dialog then stays open.
        std::function<bool(const Settings& settings, bool runAtStartup)> apply;
        // Temporary dim level to show while the slider moves (0..1).
        std::function<void(double dimLevel)> preview;
        std::function<void()> openFile;
        std::function<void()> showAbout;
        std::function<void()> closed;
        // The user picked a different display language. The host re-texts the rest of the app.
        std::function<void(LanguagePreference preference)> languagePreview;
    };

    SettingsDialog() = default;
    SettingsDialog(const SettingsDialog&) = delete;
    SettingsDialog& operator=(const SettingsDialog&) = delete;

    // Opens the dialog, or brings it to the front if already open. Returns false if it could not be created.
    bool Show(HINSTANCE instance, const Settings& settings, bool runAtStartup, Language systemLanguage,
              Callbacks callbacks);
    void Close();
    HWND Hwnd() const noexcept { return hwnd_; }
    // Re-texts every control after the display language changed.
    void SetLanguage(Language language);
    // Re-texts every control and moves the language radio buttons.
    void SetLanguagePreference(LanguagePreference preference);

private:
    static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    INT_PTR HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    void InitializeControls();
    void ApplyText();
    void Load(const Settings& settings, bool runAtStartup);
    bool Read(Settings& settings, bool& runAtStartup);
    bool Apply();
    void Step(int spinId, int delta);
    int DimLevel() const;
    void UpdateDimLabel();
    LanguagePreference SelectedLanguage() const;
    void SelectLanguage(LanguagePreference preference);
    // Shows the chosen language right away, before it is saved.
    void PreviewLanguage(LanguagePreference preference);
    void RevertLanguage();

    HWND hwnd_ = nullptr;
    Callbacks callbacks_;
    Settings pending_;
    bool pendingRunAtStartup_ = false;
    Language systemLanguage_ = Language::English;
    Language language_ = Language::English;
    // The preference that was in effect when the dialog opened or was last applied.
    LanguagePreference savedPreference_ = LanguagePreference::System;
    wil::unique_hicon smallIcon_;
    wil::unique_hicon largeIcon_;
};

}  // namespace dimmer
