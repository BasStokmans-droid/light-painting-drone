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

// Walks through the cameras in DirectShow's order, the order OpenCV numbers them, calling
// visit(number, camera) for each. Sets up COM in the same mode OpenCV's camera code uses; if
// someone already set it up in another mode it still works, but then it isn't ours to shut down.
template <typename Visit>
void for_each_camera(Visit visit) {
    const HRESULT started = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ICreateDevEnum* devices = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_ICreateDevEnum, reinterpret_cast<void**>(&devices)))) {
        IEnumMoniker* cameras = nullptr;
        // S_FALSE means "no cameras": then there is nothing to walk through.
        if (devices->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &cameras, 0) == S_OK) {
            IMoniker* camera = nullptr;
            for (int number = 0; cameras->Next(1, &camera, nullptr) == S_OK; ++number) {
                visit(number, camera);
                camera->Release();
            }
            cameras->Release();
        }
        devices->Release();
    }
    if (SUCCEEDED(started)) CoUninitialize();
}

// Puts one group of a camera's settings back to the factory values the driver reports: on auto
// when the setting can do auto, otherwise on its standard value. Returns how many it reset.
template <typename Control>
int reset_group(Control* control, long first, long last, long auto_flag, long manual_flag) {
    int reset = 0;
    for (long setting = first; setting <= last; ++setting) {
        long lowest = 0, highest = 0, step = 0, standard = 0, abilities = 0;
        if (FAILED(control->GetRange(setting, &lowest, &highest, &step, &standard, &abilities)))
            continue;  // this camera doesn't have this setting
        const long flags = (abilities & auto_flag) ? auto_flag : manual_flag;
        if (SUCCEEDED(control->Set(setting, standard, flags))) ++reset;
    }
    return reset;
}
#endif

}  // namespace

std::vector<std::string> list_cameras() {
    std::vector<std::string> names;
#ifdef _WIN32
    for_each_camera([&](int, IMoniker* camera) { names.push_back(friendly_name(camera)); });
#endif
    return names;
}

std::optional<int> reset_camera_to_defaults(int index) {
    std::optional<int> reset;
#ifdef _WIN32
    for_each_camera([&](int number, IMoniker* camera) {
        if (number != index) return;
        IBaseFilter* filter = nullptr;
        if (FAILED(camera->BindToObject(nullptr, nullptr, IID_IBaseFilter,
                                        reinterpret_cast<void**>(&filter)))) {
            return;
        }
        int count = 0;
        // Exposure, focus, zoom and the like.
        IAMCameraControl* camera_control = nullptr;
        if (SUCCEEDED(filter->QueryInterface(IID_IAMCameraControl,
                                             reinterpret_cast<void**>(&camera_control)))) {
            count += reset_group(camera_control, CameraControl_Pan, CameraControl_Focus,
                                 CameraControl_Flags_Auto, CameraControl_Flags_Manual);
            camera_control->Release();
        }
        // Brightness, contrast, white balance, gain and the like.
        IAMVideoProcAmp* picture = nullptr;
        if (SUCCEEDED(
                filter->QueryInterface(IID_IAMVideoProcAmp, reinterpret_cast<void**>(&picture)))) {
            count += reset_group(picture, VideoProcAmp_Brightness, VideoProcAmp_Gain,
                                 VideoProcAmp_Flags_Auto, VideoProcAmp_Flags_Manual);
            picture->Release();
        }
        filter->Release();
        reset = count;
    });
#else
    (void)index;
#endif
    return reset;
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
