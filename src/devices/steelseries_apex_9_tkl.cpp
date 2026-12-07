#include "devices/steelseries_apex_9_tkl.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>

#include "core/color.hpp"
#include "transport/hid_device.hpp"

namespace arch_lightning {
    namespace {
        constexpr std::array<std::uint8_t, SteelSeriesApex9TKL::kKeyCount> kKeyIds = {
            // 0x04..0x27 (A-Z, 1-0)
            0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15,
            0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
            // 0x29..0x30 (Esc, Backspace, Tab, Space, -, =, [, ])
            0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30,
            // 0x33..0x45 (;, ', `, ,, ., /, CapsLock, F1-F12)
            0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44,
            0x45,
            // 0x49..0x52 (Ins, Home, PgUp, Del, End, PgDn, Arrows)
            0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52,
            // Modifiers, SteelSeries Fn, Enter, \, Right Alt
            0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE7, 0xF0, 0x28, 0x31, 0xE6};
    } // namespace

    SteelSeriesApex9TKL::SteelSeriesApex9TKL(HidDevice device) : device_(std::move(device)) {}

    std::string_view SteelSeriesApex9TKL::id() const { return "apex_9_tkl"; }

    std::string_view SteelSeriesApex9TKL::name() const { return "SteelSeries Apex 9 TKL"; }

    void SteelSeriesApex9TKL::set_color(Color color) {
        leds_.fill(color);
        flush();
    }

    void SteelSeriesApex9TKL::reset() {
        std::array<std::uint8_t, 1 + 64> buf{};
        buf[0] = 0x00;
        buf[1] = 0x41;

        device_.write(buf);
    }

    void SteelSeriesApex9TKL::flush() {
        std::array<std::uint8_t, 1 + 512> buf{};
        buf[0] = 0x00;
        buf[1] = 0x40;
        buf[2] = static_cast<std::uint8_t>(kKeyIds.size());

        for (std::size_t i = 0; i < kKeyIds.size(); i++) {
            const std::size_t offset = 3 + i * 4;
            buf[offset + 0] = kKeyIds[i];
            buf[offset + 1] = leds_[i].r;
            buf[offset + 2] = leds_[i].g;
            buf[offset + 3] = leds_[i].b;
        }

        device_.send_feature_report(buf);
    }
} // namespace arch_lightning
