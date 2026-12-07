#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "core/rgb_device.hpp"
#include "transport/hid_device.hpp"

namespace arch_lightning {
    class RazerDeathAdderV2 final : public RgbDevice {
    public:
        static constexpr std::uint16_t kVendorId = 0x1532;
        static constexpr std::uint16_t kProductId = 0x0084;
        static constexpr int kInterfaceNumber = 0;

        explicit RazerDeathAdderV2(HidDevice device);

        std::string_view id() const override;

        std::string_view name() const override;

        void set_color(Color color) override;

        void reset() override;

    private:
        void send_report(std::uint8_t cmd_class, std::uint8_t cmd_id, std::span<const std::uint8_t> data);

        HidDevice device_;
    };
} // namespace arch_lightning
