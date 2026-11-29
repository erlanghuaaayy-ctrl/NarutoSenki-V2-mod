APP_STL := c++_shared

# Build native libraries for both ARM ABIs. arm64-v8a is required for modern
# 64-bit-only devices (e.g. Helio G99 / Galaxy A07), armeabi-v7a is kept for
# older 32-bit phones.
APP_ABI := armeabi-v7a arm64-v8a

# Match minSdkVersion 21 in build.gradle so generated code stays compatible.
APP_PLATFORM := android-21

APP_CPPFLAGS :=  -std=c++2a -frtti -fsigned-char -fexceptions
APP_LDFLAGS := -latomic

APP_SHORT_COMMANDS := true

ifeq ($(NDK_DEBUG),1)
  APP_CPPFLAGS += -DNDEBUG -DCOCOS2D_DEBUG=1
else
  APP_CPPFLAGS += -DCOCOS2D_DEBUG=0
endif
