// rift_view: a live window with the picture of every Rift CV1 sensor side by side.
//
//   rift_view                  all sensors that are plugged in
//   rift_view SERIAL [SERIAL]  only these (see rift_probe for the serial numbers)
//   rift_view --record N       also record the first N seconds (at most 20), as the C key does
//   rift_view --quit N         close by itself after N seconds (for tests)
//   rift_view --send PORT      after every picture, send where the marker is to the drone
//                              tracker on this computer (lpd_tracker --rift PORT), over UDP:
//                              "rift SERIAL STATUS CONFIRMED X Y", STATUS search, seen or dark.
//                              The tracker answers on PORT + 1 with the corners of the flight
//                              space, drawn see-through over the pictures
//
// Keys: Space cycles the boost (x1, x4, x16), so the dark infrared picture becomes visible;
// R switches between the picture and the rhythm map (how strongly each spot flickers at 4 per
// second, as the marker does); C starts and stops a recording of the raw pictures (for
// rift_replay, at most 20 s, saved in the folder it was started from); Esc closes. With --send, K
// marks a corner of the flight space and L removes the last one, as in the tracker's window.
// The marker is found by its blink rhythm and then followed picture by picture (see
// marker_tracker.hpp): a green circle where it is seen and confirmed (it blinked at the right
// moments), a yellow one while that is still being checked, and a yellow dotted one where it
// should be during its dark moments. A red circle marks the brightest spot when it is at least 200.
// Drawn with plain Windows GDI, so the experiment needs nothing but libusb.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winsock2.h>  // timeval, which libusb uses for its waits

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "lpd/box_walls.hpp"
#include "marker_tracker.hpp"
#include "rift_recording.hpp"
#include "rift_stream.hpp"
#include "rift_usb.hpp"

namespace {

constexpr int kShownWidth = rift::kWidth / 2;  // each picture at half size
constexpr int kShownHeight = rift::kHeight / 2;
constexpr int kBlackLevel = 17;  // the sensor's darkest value, from the first pictures
constexpr std::array<int, 3> kBoosts{1, 4, 16};

// What one sensor shows: its picture as it will be drawn, and what is written on it.
struct Panel {
    std::vector<unsigned char> shown = std::vector<unsigned char>(rift::kFrameSize);
    int brightest = 0;
    int brightest_x = 0;
    int brightest_y = 0;
    double fps = 0.0;
    int frames_at_last_count = 0;
    rift::MarkerTracker tracker;
    std::vector<POINT> corners;      // of the flight space, in this half of the window
    int frames_given = 0;            // how many of the stream's pictures the tracker has had
    std::FILE* recording = nullptr;  // open while recording
};

constexpr double kMaxRecordingS = 20.0;  // about 45 MB a second per sensor

// --send: one short UDP message per picture to the tracker on this same computer (127.0.0.1), and
// its answers, one port higher.
class TrackerLink {
  public:
    explicit TrackerLink(int port) {
        WSADATA wsa_data{};
        started_ = WSAStartup(MAKEWORD(2, 2), &wsa_data) == 0;
        if (started_) socket_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        target_.sin_family = AF_INET;
        target_.sin_port = htons(static_cast<u_short>(port));
        target_.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        sockaddr_in own = target_;
        own.sin_port = htons(static_cast<u_short>(port + 1));
        u_long never_wait = 1;
        ioctlsocket(socket_, FIONBIO, &never_wait);
        hears_ = ready() && bind(socket_, reinterpret_cast<const sockaddr*>(&own),
                                 static_cast<int>(sizeof(own))) == 0;
    }
    ~TrackerLink() {
        if (socket_ != INVALID_SOCKET) closesocket(socket_);
        if (started_) WSACleanup();
    }
    TrackerLink(const TrackerLink&) = delete;
    TrackerLink& operator=(const TrackerLink&) = delete;

    bool ready() const { return socket_ != INVALID_SOCKET; }
    bool hears() const { return hears_; }  // false if another program uses the port

    void send(const std::string& serial, const rift::MarkerState& marker) {
        const char* status = marker.status == rift::MarkerStatus::searching ? "search"
                             : marker.status == rift::MarkerStatus::seen    ? "seen"
                                                                            : "dark";
        char line[128];
        const int length =
            std::snprintf(line, sizeof(line), "rift %s %s %d %.1f %.1f", serial.c_str(), status,
                          marker.confirmed ? 1 : 0, marker.x, marker.y);
        send(line, length);
    }
    void send_key(char key) {
        const char line[] = {'k', 'e', 'y', ' ', key};
        send(line, static_cast<int>(sizeof(line)));
    }

    // Every waiting message. A few failed tries are normal: while the tracker isn't running,
    // Windows reports each message that nobody received here.
    std::vector<std::string> receive() {
        std::vector<std::string> messages;
        for (int tries = 0; hears_ && tries < 50; ++tries) {
            char line[512];
            const int length = recv(socket_, line, static_cast<int>(sizeof(line)), 0);
            if (length > 0) messages.emplace_back(line, static_cast<std::size_t>(length));
            if (length < 0 && WSAGetLastError() == WSAEWOULDBLOCK) break;
        }
        return messages;
    }

  private:
    // Fire-and-forget: the next picture replaces a lost message.
    void send(const char* line, int length) {
        sendto(socket_, line, length, 0, reinterpret_cast<const sockaddr*>(&target_),
               static_cast<int>(sizeof(target_)));
    }

    bool started_ = false;
    bool hears_ = false;
    SOCKET socket_ = INVALID_SOCKET;
    sockaddr_in target_{};
};

struct Viewer {
    std::vector<std::unique_ptr<rift::SensorStream>> streams;
    std::vector<Panel> panels;
    int boost_index = 1;  // start at x4
    bool show_rhythm = false;
    bool recording_wanted = false;  // switched by the C key
    double recording_started_s = 0.0;
    double recording_limit_s = kMaxRecordingS;
    bool running = true;
    BITMAPINFO* bitmap_info = nullptr;
    TrackerLink* tracker = nullptr;  // with --send
    std::string tracker_text;        // what to do next for the flight space
    double tracker_heard_s = 0.0;
};

// "space NAME X Y X Y ..." puts the corners on the sensor whose serial number contains NAME;
// "text ..." is written below the pictures' own texts.
void take_message(Viewer& viewer, const std::string& message) {
    if (message.rfind("text ", 0) == 0) viewer.tracker_text = message.substr(5);
    std::istringstream words(message);
    std::string kind;
    std::string name;
    if (!(words >> kind >> name) || kind != "space") return;
    for (std::size_t i = 0; i < viewer.panels.size(); ++i) {
        if (viewer.streams[i]->serial().find(name) == std::string::npos) continue;
        std::vector<POINT>& corners = viewer.panels[i].corners;
        corners.clear();
        double x = 0.0;
        double y = 0.0;
        while (corners.size() < lpd::kBoxCorners && words >> x >> y)
            corners.push_back({static_cast<LONG>(x / 2), static_cast<LONG>(y / 2)});
    }
}

// The flight space over one picture: numbered corners, straight lines between them, and once all
// are marked see-through walls.
void draw_space(HDC dc, int left, const std::vector<POINT>& corners) {
    if (corners.empty()) return;
    const COLORREF colour = RGB(40, 160, 230);
    if (corners.size() == lpd::kBoxCorners) {
        // Solid walls on a copy of the picture, then that copy over the picture at 30%.
        HDC layer = CreateCompatibleDC(dc);
        HBITMAP bitmap = CreateCompatibleBitmap(dc, kShownWidth, kShownHeight);
        HGDIOBJ old_bitmap = SelectObject(layer, bitmap);
        BitBlt(layer, 0, 0, kShownWidth, kShownHeight, dc, left, 0, SRCCOPY);
        HBRUSH brush = CreateSolidBrush(colour);
        HGDIOBJ old_brush = SelectObject(layer, brush);
        HGDIOBJ old_pen = SelectObject(layer, GetStockObject(NULL_PEN));
        for (const auto& wall : lpd::kBoxWalls) {
            std::array<POINT, 4> points{};
            for (std::size_t i = 0; i < wall.size(); ++i) points[i] = corners[wall[i]];
            Polygon(layer, points.data(), static_cast<int>(points.size()));
        }
        const BLENDFUNCTION see_through{AC_SRC_OVER, 0, 77, 0};
        AlphaBlend(dc, left, 0, kShownWidth, kShownHeight, layer, 0, 0, kShownWidth, kShownHeight,
                   see_through);
        SelectObject(layer, old_pen);
        SelectObject(layer, old_brush);
        SelectObject(layer, old_bitmap);
        DeleteObject(brush);
        DeleteObject(bitmap);
        DeleteDC(layer);
    }
    HPEN pen = CreatePen(PS_SOLID, 2, colour);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    for (const auto& wall : lpd::kBoxWalls) {
        for (std::size_t i = 0; i < wall.size(); ++i) {
            const std::size_t from = wall[i];
            const std::size_t to = wall[(i + 1) % wall.size()];
            if (from >= corners.size() || to >= corners.size()) continue;
            MoveToEx(dc, left + corners[from].x, corners[from].y, nullptr);
            LineTo(dc, left + corners[to].x, corners[to].y);
        }
    }
    SelectObject(dc, old_pen);
    DeleteObject(pen);
    SetTextColor(dc, RGB(120, 210, 255));
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const std::string number = std::to_string(i + 1);
        TextOutA(dc, left + corners[i].x + 6, corners[i].y - 18, number.c_str(),
                 static_cast<int>(number.size()));
    }
}

// The picture with the boost applied (or the rhythm map), and where its brightest spot is.
void prepare(const std::vector<unsigned char>& frame, int boost, bool show_rhythm, Panel& panel) {
    const std::vector<float>& rhythm = panel.tracker.finder().strength_map();
    using Finder = rift::BeaconFinder;
    panel.brightest = 0;
    for (int i = 0; i < rift::kFrameSize; ++i) {
        const int v = frame[static_cast<std::size_t>(i)];
        if (v > panel.brightest) {
            panel.brightest = v;
            panel.brightest_x = i % rift::kWidth;
            panel.brightest_y = i / rift::kWidth;
        }
        if (show_rhythm) {
            // Every block as bright as its swing at 4 per second: at boost x4, a swing of 10 is
            // white.
            const int block = (i / rift::kWidth / Finder::kBlock) * Finder::kColumns +
                              (i % rift::kWidth) / Finder::kBlock;
            const float swing = rhythm[static_cast<std::size_t>(block)];
            panel.shown[static_cast<std::size_t>(i)] =
                static_cast<unsigned char>(std::min(255.0f, swing * 25.5f * boost / 4.0f));
        } else {
            panel.shown[static_cast<std::size_t>(i)] =
                static_cast<unsigned char>(std::min(255, std::max(0, v - kBlackLevel) * boost));
        }
    }
}

void paint(HWND window, Viewer& viewer) {
    PAINTSTRUCT ps;
    HDC screen = BeginPaint(window, &ps);
    // Drawn on a hidden picture first, so the layers don't flicker.
    const int width = kShownWidth * static_cast<int>(viewer.panels.size());
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP hidden = CreateCompatibleBitmap(screen, width, kShownHeight);
    HGDIOBJ old_hidden = SelectObject(dc, hidden);
    SetStretchBltMode(dc, HALFTONE);
    SetBkMode(dc, TRANSPARENT);
    for (std::size_t i = 0; i < viewer.panels.size(); ++i) {
        const Panel& panel = viewer.panels[i];
        const int left = static_cast<int>(i) * kShownWidth;
        StretchDIBits(dc, left, 0, kShownWidth, kShownHeight, 0, 0, rift::kWidth, rift::kHeight,
                      panel.shown.data(), viewer.bitmap_info, DIB_RGB_COLORS, SRCCOPY);
        draw_space(dc, left, panel.corners);
        if (panel.brightest >= 200) {  // bright enough to be an infrared LED
            HPEN pen = CreatePen(PS_SOLID, 2, RGB(255, 40, 40));
            HGDIOBJ old_pen = SelectObject(dc, pen);
            HGDIOBJ old_brush = SelectObject(dc, GetStockObject(NULL_BRUSH));
            const int x = left + panel.brightest_x / 2;
            const int y = panel.brightest_y / 2;
            Ellipse(dc, x - 16, y - 16, x + 16, y + 16);
            SelectObject(dc, old_brush);
            SelectObject(dc, old_pen);
            DeleteObject(pen);
        }
        const rift::MarkerState& marker = panel.tracker.state();
        if (marker.status != rift::MarkerStatus::searching) {
            // Green: seen and confirmed. Yellow: seen, still being checked. Yellow, dotted: a
            // dark moment, where it should be.
            const bool seen = marker.status == rift::MarkerStatus::seen;
            HPEN pen = !seen              ? CreatePen(PS_DOT, 1, RGB(255, 200, 0))
                       : marker.confirmed ? CreatePen(PS_SOLID, 3, RGB(40, 255, 80))
                                          : CreatePen(PS_SOLID, 2, RGB(255, 200, 0));
            HGDIOBJ old_pen = SelectObject(dc, pen);
            HGDIOBJ old_brush = SelectObject(dc, GetStockObject(NULL_BRUSH));
            const int x = left + static_cast<int>(marker.x / 2);
            const int y = static_cast<int>(marker.y / 2);
            Ellipse(dc, x - 22, y - 22, x + 22, y + 22);
            SelectObject(dc, old_brush);
            SelectObject(dc, old_pen);
            DeleteObject(pen);
        }
        char text[160];
        std::snprintf(text, sizeof text,
                      "%s   %.0f fps   %d USB errors   brightest %d at (%d, %d)   boost x%d",
                      viewer.streams[i]->serial().c_str(), panel.fps,
                      viewer.streams[i]->transfer_errors(), panel.brightest, panel.brightest_x,
                      panel.brightest_y, kBoosts[static_cast<std::size_t>(viewer.boost_index)]);
        SetTextColor(dc, RGB(0, 220, 255));
        TextOutA(dc, left + 8, 8, text, static_cast<int>(std::strlen(text)));
        const char* map_note = viewer.show_rhythm ? "   [rhythm map of the last search]" : "";
        if (marker.status != rift::MarkerStatus::searching) {
            std::snprintf(text, sizeof text,
                          "marker %s at (%.0f, %.0f)   contrast %.0f   followed for %.1f s%s",
                          marker.confirmed ? "confirmed" : "confirming", marker.x, marker.y,
                          marker.contrast, marker.locked_s, map_note);
            SetTextColor(dc, marker.confirmed ? RGB(40, 255, 80) : RGB(255, 200, 0));
        } else {
            std::snprintf(text, sizeof text, "marker: searching (hold it still for 1.5 s)%s",
                          map_note);
            SetTextColor(dc, RGB(255, 200, 0));
        }
        TextOutA(dc, left + 8, 28, text, static_cast<int>(std::strlen(text)));
        std::snprintf(text, sizeof text, "lost %d times, of which %d lamps rejected%s",
                      marker.losses, marker.rejected, panel.recording ? "   * RECORDING" : "");
        SetTextColor(dc, panel.recording ? RGB(255, 60, 60) : RGB(0, 220, 255));
        TextOutA(dc, left + 8, 48, text, static_cast<int>(std::strlen(text)));
    }
    SetTextColor(dc, RGB(120, 210, 255));
    TextOutA(dc, 8, kShownHeight - 24, viewer.tracker_text.c_str(),
             static_cast<int>(viewer.tracker_text.size()));
    BitBlt(screen, 0, 0, width, kShownHeight, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old_hidden);
    DeleteObject(hidden);
    DeleteDC(dc);
    EndPaint(window, &ps);
}

LRESULT CALLBACK on_message(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    auto* viewer = reinterpret_cast<Viewer*>(GetWindowLongPtrA(window, GWLP_USERDATA));
    switch (message) {
        case WM_PAINT:
            if (viewer) paint(window, *viewer);
            return 0;
        case WM_KEYDOWN:
            if (viewer && wparam == VK_ESCAPE) viewer->running = false;
            if (viewer && wparam == VK_SPACE)
                viewer->boost_index = (viewer->boost_index + 1) % static_cast<int>(kBoosts.size());
            if (viewer && wparam == 'R') viewer->show_rhythm = !viewer->show_rhythm;
            if (viewer && viewer->tracker && (wparam == 'K' || wparam == 'L'))
                viewer->tracker->send_key(static_cast<char>(wparam));
            if (viewer && wparam == 'C') viewer->recording_wanted = !viewer->recording_wanted;
            return 0;
        case WM_CLOSE:
            if (viewer) viewer->running = false;
            return 0;
        case WM_ERASEBKGND:
            return 1;  // the pictures cover everything: no flicker from clearing first
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

}  // namespace

int main(int argc, char** argv) {
    libusb_context* usb = nullptr;
    if (libusb_init_context(&usb, nullptr, 0) != 0) {
        std::fprintf(stderr, "Could not start libusb.\n");
        return 1;
    }
    std::vector<std::string> serials;
    double record_s = 0.0;  // --record N: record N seconds straight away, without the C key
    double quit_s = 0.0;    // --quit N: close by itself after N seconds (for tests)
    int transfers = 16;     // --transfers N: USB transfers in flight per sensor
    int send_port = 0;      // --send PORT: report the marker to lpd_tracker
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--record" && i + 1 < argc)
            record_s = std::min(kMaxRecordingS, std::stod(argv[++i]));
        else if (std::string(argv[i]) == "--quit" && i + 1 < argc)
            quit_s = std::stod(argv[++i]);
        else if (std::string(argv[i]) == "--transfers" && i + 1 < argc)
            transfers = std::stoi(argv[++i]);
        else if (std::string(argv[i]) == "--send" && i + 1 < argc)
            send_port = std::stoi(argv[++i]);
        else
            serials.emplace_back(argv[i]);
    }
    if (serials.empty()) serials = rift::list_serials(usb);
    if (serials.empty()) {
        std::fprintf(stderr, "No Rift sensors found (is libusbK installed on them?).\n");
        libusb_exit(usb);
        return 1;
    }

    int result = 0;
    std::unique_ptr<TrackerLink> sender;
    if (send_port > 0) {
        sender = std::make_unique<TrackerLink>(send_port);
        if (!sender->ready()) {
            std::fprintf(stderr, "Could not open a UDP socket for --send.\n");
            libusb_exit(usb);
            return 1;
        }
        std::printf("Sending the marker to port %d on this computer.\n", send_port);
    }
    {
        Viewer viewer;
        viewer.tracker = sender.get();
        if (sender && !sender->hears())
            std::fprintf(stderr, "Port %d is in use: the flight space will not be drawn.\n",
                         send_port + 1);
        if (record_s > 0.0) {
            viewer.recording_wanted = true;
            viewer.recording_limit_s = record_s;
        }
        for (const std::string& serial : serials) {
            auto stream = std::make_unique<rift::SensorStream>();
            // 16 transfers in flight: room for the tracker's work between collecting packets.
            if (!stream->start(usb, serial, transfers)) {
                std::fprintf(stderr, "Rift sensor %s: %s.\n", serial.c_str(),
                             stream->error().c_str());
                continue;
            }
            std::printf("Streaming from %s.\n", stream->serial().c_str());
            viewer.streams.push_back(std::move(stream));
            viewer.panels.emplace_back();
        }

        if (!viewer.streams.empty()) {
            // An 8-bit picture with a palette of 256 greys, drawn top row first.
            std::vector<unsigned char> info_memory(sizeof(BITMAPINFOHEADER) +
                                                   256 * sizeof(RGBQUAD));
            viewer.bitmap_info = reinterpret_cast<BITMAPINFO*>(info_memory.data());
            BITMAPINFOHEADER& header = viewer.bitmap_info->bmiHeader;
            header.biSize = sizeof(BITMAPINFOHEADER);
            header.biWidth = rift::kWidth;
            header.biHeight = -rift::kHeight;
            header.biPlanes = 1;
            header.biBitCount = 8;
            header.biCompression = BI_RGB;
            for (int g = 0; g < 256; ++g) {
                viewer.bitmap_info->bmiColors[g] = {static_cast<BYTE>(g), static_cast<BYTE>(g),
                                                    static_cast<BYTE>(g), 0};
            }

            WNDCLASSA window_class{};
            window_class.lpfnWndProc = on_message;
            window_class.hInstance = GetModuleHandleA(nullptr);
            window_class.lpszClassName = "rift_view";
            window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
            RegisterClassA(&window_class);
            RECT size{0, 0, kShownWidth * static_cast<int>(viewer.streams.size()), kShownHeight};
            AdjustWindowRect(&size, WS_OVERLAPPEDWINDOW, FALSE);
            HWND window =
                CreateWindowA("rift_view",
                              "Live sensor pictures (Space: boost, R: rhythm map, C: record, "
                              "K: mark corner, L: remove corner, Esc: close)",
                              WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                              size.right - size.left, size.bottom - size.top, nullptr, nullptr,
                              window_class.hInstance, nullptr);
            SetWindowLongPtrA(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&viewer));

            const auto started = std::chrono::steady_clock::now();
            auto last_draw = started;
            auto last_count = started;
            while (viewer.running) {
                MSG message;
                while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&message);
                    DispatchMessageA(&message);
                }
                timeval wait{0, 2000};  // let libusb collect packets for up to 2 ms
                libusb_handle_events_timeout(usb, &wait);

                const auto now = std::chrono::steady_clock::now();
                const double now_s = std::chrono::duration<double>(now - started).count();
                if (quit_s > 0.0 && now_s > quit_s) viewer.running = false;
                if (sender) {
                    for (const std::string& line : sender->receive()) {
                        take_message(viewer, line);
                        viewer.tracker_heard_s = now_s;
                    }
                    if (now_s - viewer.tracker_heard_s > 2.0) {  // the tracker was closed
                        viewer.tracker_text.clear();
                        for (Panel& panel : viewer.panels) panel.corners.clear();
                    }
                }
                // Recording: start or stop when C was pressed, and stop by itself after 20 s.
                if (viewer.recording_wanted &&
                    now_s - viewer.recording_started_s > viewer.recording_limit_s &&
                    viewer.panels.front().recording != nullptr)
                    viewer.recording_wanted = false;
                for (std::size_t i = 0; i < viewer.panels.size(); ++i) {
                    Panel& panel = viewer.panels[i];
                    if (viewer.recording_wanted && panel.recording == nullptr) {
                        const std::string path = rift::recording_name(viewer.streams[i]->serial());
                        if (fopen_s(&panel.recording, path.c_str(), "wb") == 0) {
                            std::printf("Recording to %s\n", path.c_str());
                            viewer.recording_started_s = now_s;
                        } else {
                            panel.recording = nullptr;
                            viewer.recording_wanted = false;
                        }
                    } else if (!viewer.recording_wanted && panel.recording != nullptr) {
                        std::fclose(panel.recording);
                        panel.recording = nullptr;
                        std::printf("Recording stopped.\n");
                    }
                }

                // Every new picture goes to the tracker (and the recording), with the time it
                // arrived.
                for (std::size_t i = 0; i < viewer.panels.size(); ++i) {
                    Panel& panel = viewer.panels[i];
                    const int frames = viewer.streams[i]->complete_frames();
                    if (frames == panel.frames_given) continue;
                    const std::vector<unsigned char>& frame = viewer.streams[i]->latest_frame();
                    panel.tracker.add_frame(frame, now_s);
                    if (sender) sender->send(viewer.streams[i]->serial(), panel.tracker.state());
                    if (panel.recording != nullptr)
                        rift::write_recorded(panel.recording, now_s, frame);
                    panel.frames_given = frames;
                }
                const double since_count = std::chrono::duration<double>(now - last_count).count();
                if (since_count >= 1.0) {
                    for (std::size_t i = 0; i < viewer.panels.size(); ++i) {
                        Panel& panel = viewer.panels[i];
                        const int frames = viewer.streams[i]->complete_frames();
                        panel.fps = (frames - panel.frames_at_last_count) / since_count;
                        panel.frames_at_last_count = frames;
                        const rift::SensorStream& s = *viewer.streams[i];
                        std::printf(
                            "%5.1f s  %s: %.0f fps, %d frames, %d short, %d USB errors, "
                            "%d transfers running, marker lost %d times (%d as a lamp)\n",
                            now_s, s.serial().c_str(), panel.fps, frames, s.short_frames(),
                            s.transfer_errors(), s.transfers_running(),
                            panel.tracker.state().losses, panel.tracker.state().rejected);
                    }
                    std::fflush(stdout);
                    last_count = now;
                }
                if (now - last_draw >= std::chrono::milliseconds(33)) {  // about 30 a second
                    const int boost = kBoosts[static_cast<std::size_t>(viewer.boost_index)];
                    for (std::size_t i = 0; i < viewer.panels.size(); ++i)
                        prepare(viewer.streams[i]->latest_frame(), boost, viewer.show_rhythm,
                                viewer.panels[i]);
                    InvalidateRect(window, nullptr, FALSE);
                    last_draw = now;
                }
            }
            for (Panel& panel : viewer.panels)
                if (panel.recording != nullptr) std::fclose(panel.recording);
            DestroyWindow(window);
        } else {
            result = 1;
        }
    }  // the streams stop and let go of the sensors here, before libusb shuts down
    libusb_exit(usb);
    return result;
}
