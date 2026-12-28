#include "platform/locale.h"

#include <windows.h>

namespace dimmer {

Language DetectSystemLanguage() {
    // GetUserDefaultUILanguage follows the user's language list; fall back to the system default.
    LANGID langId = GetUserDefaultUILanguage();
    if (langId == 0) {
        langId = GetSystemDefaultUILanguage();
    }
    // Chinese covers Simplified (zh-CN) and Traditional (zh-TW); both read the Simplified UI.
    if (PRIMARYLANGID(langId) == LANG_CHINESE) {
        return Language::SimplifiedChinese;
    }
    return Language::English;
}

}  // namespace dimmer
