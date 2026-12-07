#pragma once
// Finding Rift CV1 sensors on USB and telling them apart by serial number. Used by rift_probe and
// rift_capture.

#include <libusb.h>

#include <cstdint>
#include <string>
#include <vector>

namespace rift {

constexpr std::uint16_t kVendor = 0x2833;   // Oculus
constexpr std::uint16_t kProduct = 0x0211;  // Rift CV1 sensor

// The serial number the sensor reports, or "" if it can't be opened (for example while Oculus's
// own driver is still on it).
inline std::string serial_of(libusb_device* device) {
    libusb_device_descriptor info{};
    if (libusb_get_device_descriptor(device, &info) != 0 || info.iSerialNumber == 0) return "";
    libusb_device_handle* handle = nullptr;
    if (libusb_open(device, &handle) != 0) return "";
    unsigned char text[64] = {};
    const int length =
        libusb_get_string_descriptor_ascii(handle, info.iSerialNumber, text, sizeof text);
    libusb_close(handle);
    return length > 0 ? std::string(reinterpret_cast<char*>(text), static_cast<std::size_t>(length))
                      : "";
}

// The serial numbers of all Rift sensors plugged in that can be opened.
inline std::vector<std::string> list_serials(libusb_context* usb) {
    std::vector<std::string> serials;
    libusb_device** devices = nullptr;
    const ssize_t count = libusb_get_device_list(usb, &devices);
    for (ssize_t i = 0; i < count; ++i) {
        libusb_device_descriptor info{};
        if (libusb_get_device_descriptor(devices[i], &info) != 0) continue;
        if (info.idVendor != kVendor || info.idProduct != kProduct) continue;
        const std::string serial = serial_of(devices[i]);
        if (!serial.empty()) serials.push_back(serial);
    }
    libusb_free_device_list(devices, 1);
    return serials;
}

// Opens the Rift sensor with this serial number, or the first one found if `serial` is empty.
inline libusb_device_handle* open_sensor(libusb_context* usb, const std::string& serial) {
    libusb_device** devices = nullptr;
    const ssize_t count = libusb_get_device_list(usb, &devices);
    libusb_device_handle* opened = nullptr;
    for (ssize_t i = 0; i < count && opened == nullptr; ++i) {
        libusb_device_descriptor info{};
        if (libusb_get_device_descriptor(devices[i], &info) != 0) continue;
        if (info.idVendor != kVendor || info.idProduct != kProduct) continue;
        if (!serial.empty() && serial_of(devices[i]) != serial) continue;
        if (libusb_open(devices[i], &opened) != 0) opened = nullptr;
    }
    libusb_free_device_list(devices, 1);
    return opened;
}

}  // namespace rift
