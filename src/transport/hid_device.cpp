#include "hid_device.hpp"

#include <cstdint>
#include <hidapi/hidapi.h>
#include <span>
#include <stdexcept>
#include <utility>

#include "transport/hid_error.hpp"

namespace arch_lightning {
    HidDevice::HidDevice(const char* path) : handle_(hid_open_path(path)) {
        if (!handle_) {
            throw std::runtime_error("hid_open_path() failed: " + format_hid_error(nullptr));
        }
    }

    HidDevice::~HidDevice() {
        if (handle_) {
            hid_close(handle_);
        }
    }

    HidDevice::HidDevice(HidDevice&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}

    HidDevice& HidDevice::operator=(HidDevice&& other) noexcept {
        if (this != &other) {
            if (handle_) {
                hid_close(handle_);
            }
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }

    void HidDevice::send_feature_report(std::span<const std::uint8_t> data) {
        if (hid_send_feature_report(handle_, data.data(), data.size()) < 0) {
            throw std::runtime_error("hid_send_feature_report() failed: " + format_hid_error(handle_));
        }
    }

    void HidDevice::get_feature_report(std::span<std::uint8_t> buffer) {
        if (hid_get_feature_report(handle_, buffer.data(), buffer.size()) < 0) {
            throw std::runtime_error("hid_get_feature_report() failed: " + format_hid_error(handle_));
        }
    }

    void HidDevice::write(std::span<const std::uint8_t> data) {
        if (hid_write(handle_, data.data(), data.size()) < 0) {
            throw std::runtime_error("hid_write() failed: " + format_hid_error(handle_));
        }
    }
} // namespace arch_lightning
