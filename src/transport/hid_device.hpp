#pragma once

#include <cstdint>
#include <hidapi/hidapi.h>
#include <span>

namespace arch_lightning {
    class HidDevice {
    public:
        explicit HidDevice(const char* path);

        ~HidDevice();

        HidDevice(const HidDevice&) = delete;

        HidDevice& operator=(const HidDevice&) = delete;

        HidDevice(HidDevice&&) noexcept;

        HidDevice& operator=(HidDevice&&) noexcept;

        void send_feature_report(std::span<const std::uint8_t> data);

        void get_feature_report(std::span<std::uint8_t> buffer);

        void write(std::span<const std::uint8_t> data);

    private:
        hid_device* handle_ = nullptr;
    };
} // namespace arch_lightning
