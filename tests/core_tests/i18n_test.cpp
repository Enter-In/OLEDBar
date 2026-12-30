#include <gtest/gtest.h>

#include <string>

#include "core/i18n.h"
#include "core/settings.h"

using dimmer::Format;
using dimmer::Language;
using dimmer::LanguagePreference;
using dimmer::LanguagePreferenceKey;
using dimmer::ParseLanguagePreference;
using dimmer::ResolveLanguage;
using dimmer::StringId;
using dimmer::Text;
using dimmer::TwoDigit;

namespace {

// Every id must have a non-empty translation in both languages.
TEST(I18nTest, EveryStringHasBothTranslations) {
    for (int i = 0; i < static_cast<int>(StringId::Count); ++i) {
        const auto id = static_cast<StringId>(i);
        EXPECT_NE(Text(Language::English, id), nullptr) << "id " << i;
        EXPECT_FALSE(Text(Language::English, id)[0] == L'\0') << "id " << i;
        EXPECT_FALSE(Text(Language::SimplifiedChinese, id)[0] == L'\0') << "id " << i;
    }
}

TEST(I18nTest, TranslationsDifferForUserFacingText) {
    // A handful of strings are intentionally identical in both languages (for example "GitHub"),
    // but the main labels must actually be translated.
    EXPECT_NE(std::wstring(Text(Language::English, StringId::SettingsCaption)),
              std::wstring(Text(Language::SimplifiedChinese, StringId::SettingsCaption)));
    EXPECT_NE(std::wstring(Text(Language::English, StringId::TraySettings)),
              std::wstring(Text(Language::SimplifiedChinese, StringId::TraySettings)));
    EXPECT_NE(std::wstring(Text(Language::English, StringId::GroupLanguage)),
              std::wstring(Text(Language::SimplifiedChinese, StringId::GroupLanguage)));
    EXPECT_NE(std::wstring(Text(Language::English, StringId::HotkeyNone)),
              std::wstring(Text(Language::SimplifiedChinese, StringId::HotkeyNone)));
}

TEST(I18nTest, ResolveLanguageFollowsThePreference) {
    EXPECT_EQ(ResolveLanguage(LanguagePreference::English, Language::SimplifiedChinese), Language::English);
    EXPECT_EQ(ResolveLanguage(LanguagePreference::SimplifiedChinese, Language::English), Language::SimplifiedChinese);
    EXPECT_EQ(ResolveLanguage(LanguagePreference::System, Language::SimplifiedChinese), Language::SimplifiedChinese);
    EXPECT_EQ(ResolveLanguage(LanguagePreference::System, Language::English), Language::English);
}

TEST(I18nTest, PreferenceKeysRoundTrip) {
    for (const LanguagePreference preference :
         {LanguagePreference::System, LanguagePreference::English, LanguagePreference::SimplifiedChinese}) {
        const auto parsed = ParseLanguagePreference(LanguagePreferenceKey(preference));
        ASSERT_TRUE(parsed.has_value());
        EXPECT_EQ(*parsed, preference);
    }
    EXPECT_TRUE(ParseLanguagePreference("system").has_value());
    EXPECT_TRUE(ParseLanguagePreference("en").has_value());
    EXPECT_TRUE(ParseLanguagePreference("zh-Hans").has_value());
    EXPECT_FALSE(ParseLanguagePreference("zh").has_value());
    EXPECT_FALSE(ParseLanguagePreference("fr").has_value());
    EXPECT_FALSE(ParseLanguagePreference("").has_value());
}

TEST(I18nTest, FormatSubstitutesPositionalPlaceholders) {
    EXPECT_EQ(Format(Language::English, StringId::DimValue, 30), std::wstring(L"30% darker"));
    EXPECT_EQ(Format(Language::SimplifiedChinese, StringId::DimValue, 30), std::wstring(L"变暗 30%"));
}

TEST(I18nTest, FormatLetsEachLanguageOrderTheArguments) {
    const std::wstring english = Format(Language::English, StringId::TipDims, 30, 10);
    const std::wstring chinese = Format(Language::SimplifiedChinese, StringId::TipDims, 30, 10);
    EXPECT_NE(english, chinese);
    // Both languages mention the same numbers, just in a different order.
    EXPECT_NE(english.find(L"30"), std::wstring::npos);
    EXPECT_NE(english.find(L"10"), std::wstring::npos);
    EXPECT_NE(chinese.find(L"30"), std::wstring::npos);
    EXPECT_NE(chinese.find(L"10"), std::wstring::npos);
}

TEST(I18nTest, FormatHandlesSeveralArguments) {
    EXPECT_EQ(Format(Language::English, StringId::ErrorNumberRange, 1, 3600),
              std::wstring(L"Enter a number from 1 to 3600."));
    EXPECT_EQ(Format(Language::English, StringId::ErrorWholeNumberRange, 0, 5000),
              std::wstring(L"Enter a whole number from 0 to 5000."));
}

TEST(I18nTest, TwoDigitPadsShortNumbers) {
    EXPECT_EQ(TwoDigit(7), std::wstring(L"07"));
    EXPECT_EQ(TwoDigit(0), std::wstring(L"00"));
    EXPECT_EQ(TwoDigit(23), std::wstring(L"23"));
    EXPECT_EQ(TwoDigit(123), std::wstring(L"123"));
}

TEST(I18nTest, SettingsRoundTripTheLanguagePreference) {
    dimmer::Settings settings;
    settings.language = LanguagePreference::SimplifiedChinese;
    const std::string json = dimmer::SerializeSettings(settings);
    EXPECT_NE(json.find("\"language\""), std::string::npos);
    EXPECT_NE(json.find("zh-Hans"), std::string::npos);

    const auto parsed = dimmer::ParseSettings(json);
    ASSERT_TRUE(parsed.valid);
    EXPECT_EQ(parsed.settings.language, LanguagePreference::SimplifiedChinese);
}

TEST(I18nTest, SettingsRejectAnUnknownLanguage) {
    const auto parsed = dimmer::ParseSettings("{\"language\": \"klingon\"}");
    ASSERT_TRUE(parsed.valid);
    EXPECT_EQ(parsed.settings.language, LanguagePreference::System);
    EXPECT_FALSE(parsed.warnings.empty());
}

}  // namespace
