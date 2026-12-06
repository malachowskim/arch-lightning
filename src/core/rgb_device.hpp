#pragma once

#include <string_view>

#include "core/color.hpp"

namespace arch_lightning {
    class RgbDevice {
    public:
        virtual ~RgbDevice() = default;

        virtual std::string_view id() const = 0;

        virtual std::string_view name() const = 0;

        virtual void set_color(Color color) = 0;

        virtual void reset() = 0;
    };
} // namespace arch_lightning
