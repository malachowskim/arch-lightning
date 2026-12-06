#pragma once

#include <memory>
#include <vector>

#include "core/rgb_device.hpp"

namespace arch_lightning {
    std::vector<std::unique_ptr<RgbDevice>> discover_devices();
}
