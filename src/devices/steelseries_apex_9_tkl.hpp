#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/rgb_device.hpp"
#include "transport/hid_device.hpp"

namespace arch_lightning {
    class SteelSeriesApex9TKL final : public RgbDevice {
    public:
        static constexpr std::uint16_t kVendorId = 0x1038;
        static constexpr std::uint16_t kProductId = 0x1634;
        static constexpr int kInterfaceNumber = 1;
        static constexpr std::size_t kKeyCount = 84;

        explicit SteelSeriesApex9TKL(HidDevice device);

        std::string_view id() const override;

        std::string_view name() const override;

        void set_color(Color color) override;

        void reset() override;

    private:
        void flush();

        HidDevice device_;
        std::array<Color, kKeyCount> leds_{};
    };
} // namespace arch_lightning
