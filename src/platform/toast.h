#pragma once

#include <string_view>

namespace dimmer::toast {

// The identity the notification center groups this app's notifications under.
constexpr wchar_t kAppUserModelId[] = L"OLEDbar.Desktop";

// The URI a clicked notification activates; it re-opens the settings panel.
constexpr wchar_t kSettingsUri[] = L"oledbar://settings";

// Registers the notification identity (display name and icon) and the
// oledbar:// protocol handler for the current user, so a notification can be
// clicked and send this app back to the settings panel. Safe to call
// repeatedly. Returns false if the registration could not be written.
bool EnsureRegistered();

// Sends a notification to the Windows notification center. `launchUri` is the
// URI a click activates and `actionLabel` adds a button that does the same.
// Returns false if the notification could not be sent.
bool Show(std::wstring_view title, std::wstring_view body, std::wstring_view launchUri,
          std::wstring_view actionLabel = {});

// True when the command line carries an oledbar:// activation.
bool IsProtocolActivation(const wchar_t* commandLine);

}  // namespace dimmer::toast
