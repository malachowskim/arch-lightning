#include "hid_context.hpp"

#include <hidapi/hidapi.h>
#include <stdexcept>

#include "transport/hid_error.hpp"

namespace arch_lightning {
    HidContext::HidContext() {
        if (hid_init() != 0) {
            throw std::runtime_error("hid_init() failed: " + format_hid_error(nullptr));
        }
    }

    HidContext::~HidContext() { hid_exit(); }
} // namespace arch_lightning