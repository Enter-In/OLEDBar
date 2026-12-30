#include <gtest/gtest.h>

#include "platform/toast.h"

namespace {

TEST(ToastTest, DetectsProtocolActivation) {
    EXPECT_TRUE(dimmer::toast::IsProtocolActivation(L"oledbar://settings"));
    EXPECT_TRUE(dimmer::toast::IsProtocolActivation(L"\"oledbar://settings\""));
    EXPECT_TRUE(dimmer::toast::IsProtocolActivation(L"OLEDBAR://settings"));
}

TEST(ToastTest, IgnoresPlainCommandLines) {
    EXPECT_FALSE(dimmer::toast::IsProtocolActivation(nullptr));
    EXPECT_FALSE(dimmer::toast::IsProtocolActivation(L""));
    EXPECT_FALSE(dimmer::toast::IsProtocolActivation(L"--verbose"));
    EXPECT_FALSE(dimmer::toast::IsProtocolActivation(L"settings"));
}

}  // namespace
