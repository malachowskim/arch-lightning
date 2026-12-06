#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "core/color.hpp"
#include "core/rgb_device.hpp"
#include "devices/registry.hpp"
#include "transport/hid_context.hpp"

namespace {
    std::optional<std::string_view> parse_device_filter(const std::vector<std::string_view>& args,
                                                        std::size_t start_index) {
        if (args.size() == start_index) {
            return std::nullopt;
        }

        if (args.size() == start_index + 2 && args[start_index] == "--device") {
            return args[start_index + 1];
        }

        throw std::invalid_argument("Invalid arguments. Expected: [--device <id>]");
    }

    template <typename Fn>
    int apply_to_devices(const std::vector<std::unique_ptr<arch_lightning::RgbDevice>>& devices,
                         std::optional<std::string_view> target_id, Fn&& action) {
        std::size_t matched = 0;
        for (const auto& dev : devices) {
            if (!target_id || dev->id() == *target_id) {
                action(*dev);
                ++matched;
            }
        }
        if (matched == 0) {
            std::cerr << "No matching RGB devices found.\n";
            return EXIT_FAILURE;
        }

        return EXIT_SUCCESS;
    }
} // namespace

int main(int argc, char* argv[]) {
    using namespace arch_lightning;

    try {
        std::vector<std::string_view> args(argv + 1, argv + argc);
        if (args.empty()) {
            std::cerr << "Usage:\n"
                      << "  arch-lightning list\n"
                      << "  arch-lightning set <RRGGBB> [--device <id>]\n"
                      << "  arch-lightning reset [--device <id>]\n";
            return EXIT_FAILURE;
        }

        HidContext ctx;
        auto devices = discover_devices();

        const std::string_view cmd = args[0];
        if (cmd == "list") {
            for (const auto& dev : devices) {
                std::cout << dev->id() << "\t" << dev->name() << '\n';
            }
            return EXIT_SUCCESS;
        }

        if (cmd == "set") {
            if (args.size() < 2) {
                std::cerr << "Missing color. Usage: arch-lightning set <RRGGBB> [--device <id>]\n";
                return EXIT_FAILURE;
            }

            const auto color = Color::from_hex(args[1]);
            if (!color) {
                std::cerr << "Invalid hex color: " << args[1] << '\n';
                return EXIT_FAILURE;
            }

            const auto target_id = parse_device_filter(args, 2);

            return apply_to_devices(devices, target_id, [&](RgbDevice& dev) { dev.set_color(*color); });
        }

        if (cmd == "reset") {
            const auto target_id = parse_device_filter(args, 1);

            return apply_to_devices(devices, target_id, [](RgbDevice& dev) { dev.reset(); });
        }

        std::cerr << "Unknown command: " << cmd << '\n';
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
