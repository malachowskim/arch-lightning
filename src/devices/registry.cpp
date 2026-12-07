#include "registry.hpp"

#include <array>
#include <cstdint>
#include <hidapi/hidapi.h>
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "core/rgb_device.hpp"
#include "devices/razer_deathadder_v2.hpp"
#include "devices/steelseries_apex_9_tkl.hpp"
#include "transport/hid_device.hpp"

namespace arch_lightning {
    namespace {
        struct HidDriverEntry {
            std::uint16_t vendor_id;
            std::uint16_t product_id;
            int interface_number;
            std::unique_ptr<RgbDevice> (*create)(HidDevice);
        };

        template <typename DeviceT> std::unique_ptr<RgbDevice> create_driver(HidDevice dev) {
            return std::make_unique<DeviceT>(std::move(dev));
        }

        template <typename DeviceT> constexpr HidDriverEntry make_entry() {
            return {DeviceT::kVendorId, DeviceT::kProductId, DeviceT::kInterfaceNumber, &create_driver<DeviceT>};
        }

        constexpr auto kHidDrivers = std::to_array<HidDriverEntry>({
            make_entry<SteelSeriesApex9TKL>(),
            make_entry<RazerDeathAdderV2>(),
        });
    } // namespace

    std::vector<std::unique_ptr<RgbDevice>> discover_devices() {
        std::vector<std::unique_ptr<RgbDevice>> devices;

        using HidEnumPtr = std::unique_ptr<hid_device_info, decltype(&hid_free_enumeration)>;
        HidEnumPtr list(hid_enumerate(0, 0), &hid_free_enumeration);

        std::unordered_set<std::string> seen_paths;

        for (const hid_device_info* cur = list.get(); cur != nullptr; cur = cur->next) {
            for (const auto& entry : kHidDrivers) {
                if (cur->vendor_id == entry.vendor_id && cur->product_id == entry.product_id &&
                    cur->interface_number == entry.interface_number) {
                    if (seen_paths.insert(cur->path).second) {
                        devices.push_back(entry.create(HidDevice{cur->path}));
                    }
                    break;
                }
            }
        }

        return devices;
    }
} // namespace arch_lightning
