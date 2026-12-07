#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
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
    using namespace arch_lightning;
    using DeviceList = std::vector<std::unique_ptr<RgbDevice>>;

    enum class Command { List, Set, Reset, Apply };

    struct CliOptions {
        std::optional<std::string_view> device_id;
        std::optional<std::filesystem::path> config_path;
        bool save = false;
    };

    struct OptionPolicy {
        bool allow_device;
        bool allow_config;
        bool allow_save;
    };

    void print_usage() {
        std::cerr << "Usage:\n"
                  << "  arch-lightning list [--config <path>]\n"
                  << "  arch-lightning set <RRGGBB> [--device <id>] [--save]\n"
                  << "  arch-lightning reset [--device <id>] [--save]\n"
                  << "  arch-lightning apply [--config <path-to-config>] [--device <id>]\n";
    }

    std::optional<Command> parse_command(std::string_view cmd) {
        if (cmd == "list") {
            return Command::List;
        }

        if (cmd == "set") {
            return Command::Set;
        }

        if (cmd == "reset") {
            return Command::Reset;
        }

        if (cmd == "apply") {
            return Command::Apply;
        }

        return std::nullopt;
    }

    CliOptions parse_options(const std::vector<std::string_view>& args, std::size_t start_index, OptionPolicy policy) {
        CliOptions opts{};
        std::size_t i = start_index;
        while (i < args.size()) {
            // 0 Argument Flags
            if (policy.allow_save && args[i] == "--save") {
                opts.save = true;
                i++;
                continue;
            }

            // 1 Argument Flags
            if (policy.allow_config && args[i] == "--config") {
                if (i + 1 >= args.size()) {
                    throw std::invalid_argument("parse_options(): Missing value for flag: " + std::string(args[i]));
                }
                opts.config_path = std::filesystem::path(args[++i]);
                i++;
                continue;
            }

            if (policy.allow_device && args[i] == "--device") {
                if (i + 1 >= args.size()) {
                    throw std::invalid_argument("parse_options(): Missing value for flag: " + std::string(args[i]));
                }
                opts.device_id = args[++i];
                i++;
                continue;
            }

            throw std::invalid_argument("parse_options(): Unknown flag: " + std::string(args[i]));
        }

        return opts;
    }

    AppConfig load_or_empty_config(const std::filesystem::path& path) {
        return std::filesystem::exists(path) ? load_config(path) : AppConfig{};
    }

    void apply_device_config(RgbDevice& dev, const DeviceConfig& cfg) {
        switch (cfg.mode) {
        case LightingMode::Reset:
            dev.reset();
            break;
        case LightingMode::Solid:
            dev.set_color(cfg.color);
            break;
        }
    }

    std::string format_device_status(const AppConfig& config, std::string_view device_id) {
        const auto it = config.devices.find(std::string(device_id));
        if (it == config.devices.end()) {
            return "unconfigured";
        }

        switch (it->second.mode) {
        case LightingMode::Solid:
            return std::format("solid ({})", it->second.color.to_hex());
        case LightingMode::Reset:
            return "reset";
        }

        return "unknown";
    }

    template <typename Fn>
    int apply_to_devices(const DeviceList& devices, std::optional<std::string_view> target_id, Fn&& action) {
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

    int apply_and_maybe_save(const DeviceList& devices, const CliOptions& opts, const DeviceConfig& cfg) {
        std::optional<AppConfig> app_config{};
        if (opts.save) {
            app_config = load_or_empty_config(default_config_path());
        }

        const int status = apply_to_devices(devices, opts.device_id, [&](RgbDevice& dev) {
            apply_device_config(dev, cfg);
            if (app_config) {
                app_config->devices[std::string(dev.id())] = cfg;
            }
        });

        if (status == EXIT_SUCCESS && app_config) {
            save_config(default_config_path(), *app_config);
        }

        return status;
    }

    int run_list(const DeviceList& devices, const std::vector<std::string_view>& args) {
        const auto opts = parse_options(args, 1, {.allow_device = false, .allow_config = true, .allow_save = false});
        const auto config_path = opts.config_path.value_or(default_config_path());
        const auto config = load_or_empty_config(config_path);

        for (const auto& dev : devices) {
            std::cout << std::format("{:16}  {:<28}  {}\n", dev->id(), dev->name(),
                                     format_device_status(config, dev->id()));
        }

        return EXIT_SUCCESS;
    }

    int run_set(const DeviceList& devices, const std::vector<std::string_view>& args) {
        if (args.size() < 2) {
            std::cerr << "Missing color. Usage: arch-lightning set <RRGGBB> [--device <id>] [--save]\n";
            return EXIT_FAILURE;
        }

        const auto color = Color::from_hex(args[1]);
        if (!color) {
            std::cerr << "Invalid hex color: " << args[1] << '\n';
            return EXIT_FAILURE;
        }

        const auto opts = parse_options(args, 2, {.allow_device = true, .allow_config = false, .allow_save = true});
        return apply_and_maybe_save(devices, opts, DeviceConfig{LightingMode::Solid, *color});
    }

    int run_reset(const DeviceList& devices, const std::vector<std::string_view>& args) {
        const auto opts = parse_options(args, 1, {.allow_device = true, .allow_config = false, .allow_save = true});
        return apply_and_maybe_save(devices, opts, DeviceConfig{LightingMode::Reset});
    }

    int run_apply(const DeviceList& devices, const std::vector<std::string_view>& args) {
        const auto opts = parse_options(args, 1, {.allow_device = true, .allow_config = true, .allow_save = false});
        const auto config = load_config(opts.config_path.value_or(default_config_path()));

        return apply_to_devices(devices, opts.device_id, [&config](RgbDevice& dev) {
            const auto it = config.devices.find(std::string(dev.id()));
            if (it != config.devices.end()) {
                apply_device_config(dev, it->second);
            } else {
                std::cerr << "No config entry for device: " << dev.id() << '\n';
            }
        });
    }
} // namespace

int main(int argc, char* argv[]) {
    using namespace arch_lightning;

    try {
        std::vector<std::string_view> args(argv + 1, argv + argc);
        if (args.empty()) {
            print_usage();
            return EXIT_FAILURE;
        }

        const auto cmd = parse_command(args[0]);
        if (!cmd) {
            std::cerr << "Unknown command: " << args[0] << std::endl;
            print_usage();
            return EXIT_FAILURE;
        }

        HidContext ctx;
        const auto devices = discover_devices();

        switch (*cmd) {
        case Command::List:
            return run_list(devices, args);
        case Command::Set:
            return run_set(devices, args);
        case Command::Reset:
            return run_reset(devices, args);
        case Command::Apply:
            return run_apply(devices, args);
        }

        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
