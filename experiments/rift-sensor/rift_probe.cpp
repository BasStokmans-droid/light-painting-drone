// rift_probe: lists the USB layout of every Oculus device that is plugged in: its interfaces,
// their alternate settings and endpoints. Only reads the descriptors the device publishes; it
// never opens the device, so it works whichever driver is installed and changes nothing.

#include <libusb.h>

#include <cstdint>
#include <cstdio>

#include "rift_usb.hpp"

namespace {

constexpr std::uint16_t kOculusVendor = 0x2833;

const char* transfer_type(std::uint8_t attributes) {
    switch (attributes & LIBUSB_TRANSFER_TYPE_MASK) {
        case LIBUSB_ENDPOINT_TRANSFER_TYPE_CONTROL:
            return "control";
        case LIBUSB_ENDPOINT_TRANSFER_TYPE_ISOCHRONOUS:
            return "isochronous";
        case LIBUSB_ENDPOINT_TRANSFER_TYPE_BULK:
            return "bulk";
        case LIBUSB_ENDPOINT_TRANSFER_TYPE_INTERRUPT:
            return "interrupt";
    }
    return "?";
}

const char* speed_name(int speed) {
    switch (speed) {
        case LIBUSB_SPEED_LOW:
            return "low (USB 1)";
        case LIBUSB_SPEED_FULL:
            return "full (USB 1)";
        case LIBUSB_SPEED_HIGH:
            return "high (USB 2)";
        case LIBUSB_SPEED_SUPER:
            return "super (USB 3)";
        case LIBUSB_SPEED_SUPER_PLUS:
            return "super plus (USB 3)";
    }
    return "unknown";
}

void print_layout(libusb_device* device, const libusb_device_descriptor& info) {
    const std::string serial = rift::serial_of(device);
    std::printf("Device %04x:%04x, serial %s, on bus %u, port %u, speed %s\n", info.idVendor,
                info.idProduct, serial.empty() ? "(can't open)" : serial.c_str(),
                libusb_get_bus_number(device), libusb_get_port_number(device),
                speed_name(libusb_get_device_speed(device)));
    libusb_config_descriptor* config = nullptr;
    if (libusb_get_active_config_descriptor(device, &config) != 0) {
        std::printf("  (could not read the configuration)\n");
        return;
    }
    for (int i = 0; i < config->bNumInterfaces; ++i) {
        const libusb_interface& interface = config->interface[i];
        for (int a = 0; a < interface.num_altsetting; ++a) {
            const libusb_interface_descriptor& setting = interface.altsetting[a];
            std::printf(
                "  interface %u, alternate setting %u: class 0x%02x, subclass 0x%02x, %u "
                "endpoints\n",
                setting.bInterfaceNumber, setting.bAlternateSetting, setting.bInterfaceClass,
                setting.bInterfaceSubClass, setting.bNumEndpoints);
            for (int e = 0; e < setting.bNumEndpoints; ++e) {
                const libusb_endpoint_descriptor& endpoint = setting.endpoint[e];
                std::printf("    endpoint 0x%02x (%s), %s, max packet %u bytes\n",
                            endpoint.bEndpointAddress,
                            (endpoint.bEndpointAddress & LIBUSB_ENDPOINT_IN) ? "in" : "out",
                            transfer_type(endpoint.bmAttributes), endpoint.wMaxPacketSize);
            }
        }
    }
    libusb_free_config_descriptor(config);
}

}  // namespace

int main() {
    libusb_context* usb = nullptr;
    if (libusb_init_context(&usb, nullptr, 0) != 0) {
        std::fprintf(stderr, "Could not start libusb.\n");
        return 1;
    }
    const libusb_version* version = libusb_get_version();
    std::printf("libusb %u.%u.%u\n", version->major, version->minor, version->micro);

    libusb_device** devices = nullptr;
    const ssize_t count = libusb_get_device_list(usb, &devices);
    int found = 0;
    for (ssize_t i = 0; i < count; ++i) {
        libusb_device_descriptor info{};
        if (libusb_get_device_descriptor(devices[i], &info) != 0) continue;
        if (info.idVendor != kOculusVendor) continue;
        print_layout(devices[i], info);
        ++found;
    }
    if (found == 0) std::printf("No Oculus devices found.\n");
    libusb_free_device_list(devices, 1);
    libusb_exit(usb);
    return 0;
}
