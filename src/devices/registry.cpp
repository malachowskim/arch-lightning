#include "registry.hpp"

#include <hidapi/hidapi.h>
#include <memory>
#include <vector>

#include "core/rgb_device.hpp"
#include "devices/steelseries_apex_9_tkl.hpp"
#include "transport/hid_device.hpp"

namespace arch_lightning {
    std::vector<std::unique_ptr<RgbDevice>> discover_devices() {
        std::vector<std::unique_ptr<RgbDevice>> devices;

        using HidEnumPtr = std::unique_ptr<hid_device_info, decltype(&hid_free_enumeration)>;
        HidEnumPtr list(hid_enumerate(0, 0), &hid_free_enumeration);

        for (const hid_device_info* cur = list.get(); cur != nullptr; cur = cur->next) {
            if (cur->vendor_id == SteelSeriesApex9TKL::kVendorId &&
                cur->product_id == SteelSeriesApex9TKL::kProductId &&
                cur->interface_number == SteelSeriesApex9TKL::kInterfaceNumber) {
                devices.push_back(std::make_unique<SteelSeriesApex9TKL>(HidDevice{cur->path}));
            }
        }

        return devices;
    }
} // namespace arch_lightning
