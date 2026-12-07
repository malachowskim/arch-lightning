#include "razer_deathadder_v2.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <utility>

#include "core/color.hpp"
#include "transport/hid_device.hpp"

namespace arch_lightning {
    RazerDeathAdderV2::RazerDeathAdderV2(HidDevice device) : device_(std::move(device)) {}

    std::string_view RazerDeathAdderV2::id() const { return "deathadder_v2"; }

    std::string_view RazerDeathAdderV2::name() const { return "Razer DeathAdder V2"; }

    void RazerDeathAdderV2::set_color(Color color) {
        const auto args = std::to_array<std::uint8_t>({
            0x01,    // 0x08: VARSTORE
            0x00,    // 0x09: LED ID (0x00 - Global)
            0x01,    // 0x0A: Effect ID (0x01 - Static)
            0x00,    // 0x0B: ---
            0x00,    // 0x0C: ---
            0x01,    // 0x0D: 1 Color
            color.r, // 0x0E: R value
            color.g, // 0x0F: G value
            color.b, // 0x10: B value
        });

        send_report(0x0F, 0x02, args);
    }

    void RazerDeathAdderV2::reset() {
        const auto args = std::to_array<std::uint8_t>({
            0x01, // 0x08: VARSTORE
            0x00, // 0x09: LED ID (0x00 - Global)
            0x03, // 0x0A: Effect ID (0x03 - Spectrum Cycle)
            0x00, // 0x0B: ---
            0x00, // 0x0C: ---
            0x00, // 0x0D: ---
        });

        send_report(0x0F, 0x02, args);
    }

    void RazerDeathAdderV2::send_report(std::uint8_t cmd_class, std::uint8_t cmd_id,
                                        std::span<const std::uint8_t> data) {
        std::array<std::uint8_t, 1 + 90> buf{};
        buf[0] = 0x00;

        auto report = std::span(buf).subspan(1);
        report[0x00] = 0x00;
        report[0x01] = 0x3F;
        report[0x05] = static_cast<std::uint8_t>(data.size());
        report[0x06] = cmd_class;
        report[0x07] = cmd_id;

        if (data.size() > 80) {
            throw std::invalid_argument("send_report(): Razer report data exceeds 80 bytes");
        }
        std::ranges::copy(data, report.begin() + 0x08);

        std::uint8_t crc{};
        for (std::size_t i = 0x02; i <= 0x57; i++)
            crc ^= report[i];
        report[0x58] = crc;

        device_.send_feature_report(buf);

        std::array<std::uint8_t, 1 + 90> reply{};
        reply[0] = 0x00;
        for (std::size_t attempt = 0; attempt < 10; attempt++) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));

            device_.get_feature_report(reply);
            const auto reply_report = std::span(reply).subspan(1);

            switch (reply_report[0x00]) {
            case 0x02:
                return;
            case 0x00:
            case 0x01:
                continue;
            default:
                throw std::runtime_error(
                    std::format("send_report(): device returned error status 0x{:02X}", reply_report[0x00]));
            }
        }

        throw std::runtime_error("send_report(): device is not responding after 10 attempts");
    }
} // namespace arch_lightning