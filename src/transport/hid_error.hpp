#pragma once

#include <hidapi/hidapi.h>
#include <string>

namespace arch_lightning {
    inline std::string format_hid_error(hid_device* dev) {
        const wchar_t* err = hid_error(dev);
        if (err == nullptr) {
            return "unknown HID error";
        }

        std::string out;
        for (const wchar_t* p = err; *p != L'\0'; p++) {
            out.push_back(*p < 128 ? static_cast<char>(*p) : '?');
        }
        return out;
    }
} // namespace arch_lightning
