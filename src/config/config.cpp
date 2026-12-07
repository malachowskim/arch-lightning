#include "config.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "core/color.hpp"

namespace arch_lightning {
    std::filesystem::path default_config_path() {
        char* xdg = std::getenv("XDG_CONFIG_HOME");
        if (xdg != nullptr && *xdg != '\0') {
            return std::filesystem::path(xdg) / "arch-lightning" / "config.json";
        }

        char* home = std::getenv("HOME");
        if (home != nullptr && *home != '\0') {
            return std::filesystem::path(home) / ".config" / "arch-lightning" / "config.json";
        }

        throw std::runtime_error("default_config_path() failed: No XDG_CONFIG_HOME or HOME env variable set!");
    }

    AppConfig load_config(const std::filesystem::path& path) {
        std::ifstream file(path);
        if (!file) {
            throw std::runtime_error("load_config() failed: Failed to open config file " + path.string());
        }

        AppConfig config{};
        const nlohmann::json root = nlohmann::json::parse(file);
        if (root.contains("devices") && root["devices"].is_object()) {
            for (const auto& [device_id, entry] : root["devices"].items()) {
                if (!entry.is_object()) {
                    throw std::runtime_error("load_config() failed: Malformed config for device " + device_id);
                }

                DeviceConfig device_config{};
                const auto mode = entry.at("mode").get<std::string>();

                if (mode == "solid") {
                    std::optional<Color> hex_color = Color::from_hex(entry.at("color").get<std::string>());
                    if (hex_color.has_value()) {
                        device_config.color = hex_color.value();
                        device_config.mode = LightingMode::Solid;
                    } else {
                        throw std::runtime_error("load_config() failed: Invalid color specified for device " +
                                                 device_id);
                    }
                } else if (mode == "reset") {
                    device_config.mode = LightingMode::Reset;
                } else {
                    throw std::runtime_error("load_config() failed: Invalid mode \"" + mode +
                                             "\" specified for device " + device_id);
                }

                config.devices[device_id] = device_config;
            }
        } else {
            throw std::runtime_error("load_config() failed: No root element \"devices\" found in config");
        }

        return config;
    }

    void save_config(const std::filesystem::path& path, const AppConfig& config) {
        nlohmann::json devices_json = nlohmann::json::object();

        for (const auto& [device_id, device_config] : config.devices) {
            nlohmann::json entry = nlohmann::json::object();

            switch (device_config.mode) {
            case LightingMode::Reset:
                entry["mode"] = "reset";
                break;
            case LightingMode::Solid:
                entry["mode"] = "solid";
                entry["color"] = device_config.color.to_hex();
                break;
            }

            devices_json[device_id] = std::move(entry);
        }

        nlohmann::json root = {
            {"devices", std::move(devices_json)},
        };

        if (!path.parent_path().empty()) {
            std::filesystem::create_directories(path.parent_path());
        }

        std::ofstream file(path);
        if (!file) {
            throw std::runtime_error("save_config() failed: Failed to open config file " + path.string());
        }

        file << root.dump(2) << '\n';
    }
} // namespace arch_lightning