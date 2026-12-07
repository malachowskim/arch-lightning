#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "config/config.hpp"
#include "core/color.hpp"
#include "core/rgb_device.hpp"
#include "devices/registry.hpp"
#include "transport/hid_context.hpp"

namespace {
    struct CliOptions {
        std::optional<std::string_view> device_id;
        std::optional<std::filesystem::path> config_path;
        bool save = false;
    };

    CliOptions parse_options(const std::vector<std::string_view>& args, std::size_t start_index, bool allow_config,
                             bool allow_save) {
        CliOptions opts{};
        for (std::size_t i = start_index; i < args.size(); i++) {
            if (allow_save && args[i] == "--save") {
                opts.save = true;
            } else if (args[i] == "--device" || (allow_config && args[i] == "--config")) {
                if (i + 1 >= args.size()) {
                    throw std::invalid_argument("parse_options(): Missing value for flag: " + std::string(args[i]));
                }
                if (args[i] == "--device") {
                    opts.device_id = args[++i];
                } else {
                    opts.config_path = std::filesystem::path(args[++i]);
                }
            } else {
                throw std::invalid_argument("parse_options(): Unknown flag: " + std::string(args[i]));
            }
        }

        return opts;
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

    arch_lightning::AppConfig load_or_empty_config(const std::filesystem::path& path) {
        return std::filesystem::exists(path) ? arch_lightning::load_config(path) : arch_lightning::AppConfig{};
    }
} // namespace

int main(int argc, char* argv[]) {
    using namespace arch_lightning;

    try {
        std::vector<std::string_view> args(argv + 1, argv + argc);
        if (args.empty()) {
            std::cerr << "Usage:\n"
                      << "  arch-lightning list\n"
                      << "  arch-lightning set <RRGGBB> [--device <id>] [--save]\n"
                      << "  arch-lightning reset [--device <id>] [--save]\n"
                      << "  arch-lightning apply [--config <path-to-config>] [--device <id>]\n";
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
                std::cerr << "Missing color. Usage: arch-lightning set <RRGGBB> [--device <id>] [--save]\n";
                return EXIT_FAILURE;
            }

            const auto color = Color::from_hex(args[1]);
            if (!color) {
                std::cerr << "Invalid hex color: " << args[1] << '\n';
                return EXIT_FAILURE;
            }

            const auto opts = parse_options(args, 2, false, true);
            std::optional<AppConfig> config;
            if (opts.save) {
                config = load_or_empty_config(default_config_path());
            }

            const int status = apply_to_devices(devices, opts.device_id, [&](RgbDevice& dev) {
                dev.set_color(*color);
                if (opts.save) {
                    config->devices[std::string(dev.id())] = DeviceConfig{LightingMode::Solid, *color};
                }
            });

            if (status == EXIT_SUCCESS && config.has_value()) {
                save_config(default_config_path(), *config);
            }

            return status;
        }

        if (cmd == "reset") {
            const auto opts = parse_options(args, 1, false, true);
            std::optional<AppConfig> config;
            if (opts.save) {
                config = load_or_empty_config(default_config_path());
            }

            const int status = apply_to_devices(devices, opts.device_id, [&](RgbDevice& dev) {
                dev.reset();
                if (opts.save) {
                    config->devices[std::string(dev.id())] = DeviceConfig{LightingMode::Reset};
                }
            });

            if (status == EXIT_SUCCESS && config.has_value()) {
                save_config(default_config_path(), *config);
            }

            return status;
        }

        if (cmd == "apply") {
            auto opts = parse_options(args, 1, true, false);

            AppConfig config = load_config(opts.config_path.value_or(default_config_path()));
            return apply_to_devices(devices, opts.device_id, [&](RgbDevice& dev) {
                auto it = config.devices.find(std::string(dev.id()));
                if (it != config.devices.end()) {
                    const DeviceConfig& dev_config = it->second;
                    switch (dev_config.mode) {
                    case LightingMode::Solid:
                        dev.set_color(dev_config.color);
                        break;
                    case LightingMode::Reset:
                        dev.reset();
                        break;
                    }
                } else {
                    std::cerr << "Could not find device " << dev.id() << '\n';
                }
            });
        }

        std::cerr << "Unknown command: " << cmd << '\n';
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
