#pragma once

#include <charconv>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace arch_lightning {
    struct Color {
        std::uint8_t r{}, g{}, b{};

        static std::optional<Color> from_hex(std::string_view hex) {
            if (hex.starts_with('#')) {
                hex.remove_prefix(1);
            }

            if (hex.length() != 6) {
                return std::nullopt;
            }

            std::uint32_t value{};
            auto [ptr, ec] = std::from_chars(hex.data(), hex.data() + hex.size(), value, 16);

            if (ec == std::errc() && ptr == hex.data() + hex.size()) {
                Color color;
                color.r = (value >> 16) & 0xFF;
                color.g = (value >> 8) & 0xFF;
                color.b = value & 0xFF;

                return color;
            }

            return std::nullopt;
        }

        std::string to_hex() const { return std::format("#{:02X}{:02X}{:02X}", r, g, b); }
    };
} // namespace arch_lightning
