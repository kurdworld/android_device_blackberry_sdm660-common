/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.lineage.touch-service.blackberry"

#include "KeyDisabler.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android-base/strings.h>

using ::android::base::ReadFileToString;
using ::android::base::SetProperty;
using ::android::base::Trim;
using ::android::base::WriteStringToFile;

namespace aidl {
namespace vendor {
namespace lineage {
namespace touch {

static const std::string kButtonsEnableFile =
        "/sys/devices/virtual/tp_device/tp_button/button_enable";
static const std::string kButtonsBacklightFile =
        "/sys/class/leds/button-backlight/brightness";

ndk::ScopedAStatus KeyDisabler::getEnabled(bool* _aidl_return) {
    std::string value;
    if (!ReadFileToString(kButtonsEnableFile, &value)) {
        LOG(ERROR) << "Failed to read " << kButtonsEnableFile;
        return ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
    }

    // button_enable=0 means the capacitive navigation keys are disabled.
    *_aidl_return = Trim(value) == "0";
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus KeyDisabler::setEnabled(bool enabled) {
    if (!WriteStringToFile(enabled ? "0" : "1", kButtonsEnableFile)) {
        LOG(ERROR) << "Failed to write " << kButtonsEnableFile;
        return ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
    }

    if (enabled) {
        // The lights HAL also keeps the button backlight off while the keys are
        // disabled; clear it immediately so it does not stay lit until the next
        // power-state update.
        if (!WriteStringToFile("0", kButtonsBacklightFile)) {
            LOG(ERROR) << "Failed to write " << kButtonsBacklightFile;
        }
    }

    // Persist the state so init restores it early during the next boot, before
    // the framework's boot receiver runs.
    if (!SetProperty("persist.vendor.touch.navkeys_disabled", enabled ? "1" : "0")) {
        LOG(ERROR) << "Failed to set persist.vendor.touch.navkeys_disabled";
    }

    return ndk::ScopedAStatus::ok();
}

}  // namespace touch
}  // namespace lineage
}  // namespace vendor
}  // namespace aidl
