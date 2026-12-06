#pragma once

namespace arch_lightning {
    class HidContext {
    public:
        HidContext();

        ~HidContext();

        HidContext(const HidContext&) = delete;

        HidContext& operator=(const HidContext&) = delete;

        HidContext(HidContext&&) = delete;

        HidContext& operator=(HidContext&&) = delete;
    };
} // namespace arch_lightning
