#pragma once

#include <windows.h>

#include <functional>
#include <optional>

#include <wil/resource.h>

#include "core/i18n.h"
#include "platform/update_checker.h"

namespace dimmer {

class AboutDialog {
public:
    AboutDialog() = default;
    ~AboutDialog() { Close(); }
    AboutDialog(const AboutDialog&) = delete;
    AboutDialog& operator=(const AboutDialog&) = delete;

    bool Show(HINSTANCE instance, HWND owner, bool checking, const std::optional<UpdateCheckResult>& result,
              Language language, std::function<void()> checkForUpdates);
    void Close();
    HWND Hwnd() const noexcept { return hwnd_; }
    void SetChecking();
    void SetResult(const UpdateCheckResult& result);
    // Re-texts every control after the display language changed.
    void SetLanguage(Language language);

private:
    static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    INT_PTR HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);
    void ApplyText();
    void UpdateControls();

    HWND hwnd_ = nullptr;
    bool checking_ = false;
    std::optional<UpdateCheckResult> result_;
    Language language_ = Language::English;
    std::function<void()> checkForUpdates_;
    wil::unique_hicon smallIcon_;
    wil::unique_hicon largeIcon_;
};

}  // namespace dimmer
