#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

#include "core/color.hpp"

namespace arch_lightning {
    enum class LightingMode {
        Solid,
        Reset,
    };

    struct DeviceConfig {
        LightingMode mode = LightingMode::Reset;
        Color color{};
    };

    struct AppConfig {
        std::unordered_map<std::string, DeviceConfig> devices;
    };

    std::filesystem::path default_config_path();

    AppConfig load_config(const std::filesystem::path& path);

    void save_config(const std::filesystem::path& path, const AppConfig& config);
} // namespace arch_lightning
