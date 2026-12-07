#include "lpd/camera_list.hpp"

#include <algorithm>
#include <cctype>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
// windows.h first: the DirectShow header needs its types.
#include <dshow.h>
#endif

namespace lpd {

namespace {

std::string lower(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

#ifdef _WIN32
// The name Windows shows for one camera, as UTF-8 text.
std::string friendly_name(IMoniker* camera) {
    std::string name;
    IPropertyBag* properties = nullptr;
    if (FAILED(camera->BindToStorage(nullptr, nullptr, IID_IPropertyBag,
                                     reinterpret_cast<void**>(&properties)))) {
        return name;
    }
    VARIANT value;
    VariantInit(&value);
    if (SUCCEEDED(properties->Read(L"FriendlyName", &value, nullptr)) && value.vt == VT_BSTR) {
        const int size =
            WideCharToMultiByte(CP_UTF8, 0, value.bstrVal, -1, nullptr, 0, nullptr, nullptr);
        if (size > 1) {
            name.resize(static_cast<std::size_t>(size - 1));  // without the closing zero
            WideCharToMultiByte(CP_UTF8, 0, value.bstrVal, -1, name.data(), size, nullptr, nullptr);
        }
    }
    VariantClear(&value);
    properties->Release();
    return name;
}
#endif

}  // namespace

std::vector<std::string> list_cameras() {
    std::vector<std::string> names;
#ifdef _WIN32
    // The same COM mode OpenCV's camera code uses. If someone already set up COM in another mode,
    // it still works for us, but then it isn't ours to shut down.
    const HRESULT started = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ICreateDevEnum* devices = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_ICreateDevEnum, reinterpret_cast<void**>(&devices)))) {
        IEnumMoniker* cameras = nullptr;
        // S_FALSE means "no cameras": then there is nothing to walk through.
        if (devices->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &cameras, 0) == S_OK) {
            IMoniker* camera = nullptr;
            while (cameras->Next(1, &camera, nullptr) == S_OK) {
                names.push_back(friendly_name(camera));
                camera->Release();
            }
            cameras->Release();
        }
        devices->Release();
    }
    if (SUCCEEDED(started)) CoUninitialize();
#endif
    return names;
}

std::optional<int> find_camera(const std::vector<std::string>& names, std::string_view part) {
    const std::string wanted = lower(part);
    std::optional<int> found;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (lower(names[i]).find(wanted) == std::string::npos) continue;
        if (found) return std::nullopt;  // a second match: ambiguous
        found = static_cast<int>(i);
    }
    return found;
}

}  // namespace lpd
