// NFSMW Android Builder: the window. Drawn with Direct2D on a fixed 1600x1000 canvas laid out after
// the port's own in-game menu (android/.../GameMenu.java): a striped panel with darker bands and
// white corner marks, khaki rows, a pulsing orange label and orange brackets on the selected row,
// gold segmented bars, the Pirata One title and Saira Expanded body (both OFL, embedded).
// No game artwork is used or shipped.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <d2d1.h>
#include <dwrite_3.h>
#include <shlobj.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <xinput.h>
#include <hidsdi.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "engine.h"
#include "text.h"

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "xinput.lib")
#pragma comment(lib, "hid.lib")

#ifndef BUILDER_SOURCE_REPO
#define BUILDER_SOURCE_REPO L"https://github.com/gangg111/nfsmw-android.git"
#endif
#ifndef BUILDER_SOURCE_REF
#define BUILDER_SOURCE_REF L"main"
#endif

using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;

namespace {

// ---- The menu's palette (GameMenu.java) --------------------------------------------------------
const uint32_t KHAKI = 0xFFC8C496, ORANGE = 0xFFD08A2C, ORANGE_DARK = 0xFF1C1408, WHITE = 0xFFFDFDFD,
               CORNER = 0xFFF4F2EA, BRACKET = 0xFFCF8A30, STRIPE_BODY = 0xFF0A0A0A, STRIPE_BAND = 0xFF1F1F1F,
               BAND = 0xFF040404, SEPARATOR = 0xFF262626, TRACK = 0xFF1E1E1E, TRACK_EDGE = 0xFF2E2E2E,
               GOLD = 0xFFC69A2E, GOLD_DARK = 0xFF7A5A14, GOLD_LIGHT = 0xFFE8C058, SCROLL = 0xFF96965A,
               SCROLL_TRACK = 0xFF5C5C5C, TITLE = 0xFFF0EEE6, WARNING = 0xFFE84838, BLACK = 0xFF000000;
D2D1_COLOR_F color(uint32_t c) {
    return D2D1::ColorF(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, (c >> 24) / 255.f);
}
uint32_t mix(uint32_t a, uint32_t b, float f) {
    auto channel = [&](int shift) { float x = float((a >> shift) & 255), y = float((b >> shift) & 255); return uint32_t(std::lround(x + (y - x) * f)) << shift; };
    return 0xFF000000u | channel(16) | channel(8) | channel(0);
}

// ---- Canvas and layout (the menu's 1600-wide frame, taller for the nine build steps) ------------
const float kW = 1600, kH = 1000;
const float PANEL_L = 110, PANEL_R = 1490, PANEL_T = 196, PANEL_B = 900, BAND_T = 92, BAND_B = 50, SEP = 9;
const float ROW_TOP = PANEL_T + BAND_T + SEP + 18, ROW_H = 56;
const float LABEL_RIGHT = 852, VALUE_L = 900, VALUE_R = 1420, TEXT = 36;
const float DIALOG_L = 210, DIALOG_R = 1390, ANSWER_H = 58;

struct Rect {
    float l, t, r, b;
    bool hit(float x, float y) const { return x >= l && x < r && y >= t && y < b; }
    float cx() const { return (l + r) / 2; }
    float cy() const { return (t + b) / 2; }
    Rect inset(float by) const { return {l + by, t + by, r - by, b - by}; }
};

// ---- Settings: remembered folders (per-user convenience) ------------------------------------
std::wstring settingsPath() {
    PWSTR base = nullptr; std::wstring path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_CREATE, nullptr, &base))) path = std::wstring(base) + L"\\NFSMW Android Builder";
    CoTaskMemFree(base);
    CreateDirectoryW(path.c_str(), nullptr);
    return path + L"\\settings.ini";
}
std::wstring readSetting(const wchar_t* key) {
    wchar_t value[1024] = L""; GetPrivateProfileStringW(L"builder", key, L"", value, 1024, settingsPath().c_str()); return value;
}
void writeSetting(const wchar_t* key, const std::wstring& value) { WritePrivateProfileStringW(L"builder", key, value.c_str(), settingsPath().c_str()); }

std::wstring defaultWorkDir() {
    // The fixed drive with the most free space, so C: (often full) is not the default by habit.
    wchar_t best = L'C'; ULONGLONG most = 0; DWORD drives = GetLogicalDrives();
    for (int i = 2; i < 26; ++i) {
        if (!(drives & (1u << i))) continue;
        wchar_t root[] = {wchar_t(L'A' + i), L':', L'\\', 0};
        if (GetDriveTypeW(root) != DRIVE_FIXED) continue;
        ULARGE_INTEGER free{}; if (GetDiskFreeSpaceExW(root, &free, nullptr, nullptr) && free.QuadPart > most) { most = free.QuadPart; best = root[0]; }
    }
    return std::wstring(1, best) + L":\\NFSMWBuild";
}

std::wstring keyFolder() {
    PWSTR docs = nullptr; std::wstring path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs))) path = keyFolderIn(docs);
    CoTaskMemFree(docs); return path;
}
bool keySaved() { std::error_code e; return fs::exists(keyFolder() + L"\\nfsmw-release.jks", e); }

std::wstring pickFile(HWND owner, const COMDLG_FILTERSPEC& filter, const std::wstring& start) {
    ComPtr<IFileOpenDialog> dialog; std::wstring result;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return result;
    dialog->SetFileTypes(1, &filter);
    ComPtr<IShellItem> folder;
    if (!start.empty() && SUCCEEDED(SHCreateItemFromParsingName(start.c_str(), nullptr, IID_PPV_ARGS(&folder)))) dialog->SetFolder(folder.Get());
    if (SUCCEEDED(dialog->Show(owner))) {
        ComPtr<IShellItem> item; PWSTR path = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) { result = path; CoTaskMemFree(path); }
    }
    return result;
}
std::wstring pickPng(HWND owner) { return pickFile(owner, {L"PNG", L"*.png"}, std::wstring()); }
// Lossless.dll from the player's Lossless Scaling, starting in Steam's usual folder for it when present.
std::wstring pickLosslessDll(HWND owner, const std::wstring& current) {
    return pickFile(owner, {L"Lossless.dll", L"Lossless.dll"},
                    current.empty() ? L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Lossless Scaling" : fs::path(current).parent_path().wstring());
}

std::wstring pickFolder(HWND owner, const std::wstring& start) {
    ComPtr<IFileOpenDialog> dialog; std::wstring result;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return result;
    DWORD options = 0; dialog->GetOptions(&options); dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    ComPtr<IShellItem> folder;
    if (!start.empty() && SUCCEEDED(SHCreateItemFromParsingName(start.c_str(), nullptr, IID_PPV_ARGS(&folder)))) dialog->SetFolder(folder.Get());
    if (SUCCEEDED(dialog->Show(owner))) {
        ComPtr<IShellItem> item; PWSTR path = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item)) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) { result = path; CoTaskMemFree(path); }
    }
    return result;
}

void showInExplorer(const std::wstring& path) {
    std::wstring arguments = L"/select,\"" + path + L"\"";
    ShellExecuteW(nullptr, L"open", L"explorer.exe", arguments.c_str(), nullptr, SW_SHOWNORMAL);
}
void openPath(const std::wstring& path) { ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }

// ---- The app ----------------------------------------------------------------------------------
struct Dialog {
    bool open = false;
    std::wstring text;
    std::vector<std::wstring> buttons;
    int selected = 0;
    std::function<void(int)> chosen;
    std::wstring notes;      // a release's change list: a taller dialog with a scrolling text box
    float scroll = 0, scrollMax = 0;
};

// Release notes are Markdown; shown as plain lines: headings without # (marked with a leading \x01
// for the dialog to set in orange), list items with a bullet, no bold or code marks, and one empty
// line where the notes have one or more.
std::wstring tidyNotes(const std::wstring& markdown) {
    std::wstring out, line; bool lastBlank = false;
    auto flush = [&] {
        size_t start = line.find_first_not_of(L" \t");
        std::wstring l = start == std::wstring::npos ? std::wstring() : line.substr(start);
        bool heading = !l.empty() && l[0] == L'#';
        while (!l.empty() && l[0] == L'#') l.erase(0, 1);
        if (l.size() > 1 && (l[0] == L'-' || l[0] == L'*' || l[0] == L'+') && l[1] == L' ') l = L"\x2022 " + l.substr(2);
        for (const wchar_t* mark : {L"**", L"__", L"`"})
            for (size_t at; (at = l.find(mark)) != std::wstring::npos;) l.erase(at, wcslen(mark));
        start = l.find_first_not_of(L" ");
        l = start == std::wstring::npos ? std::wstring() : l.substr(start);
        if (heading && !l.empty()) l = L"\x01" + l;
        bool blank = l.empty();
        if (!(blank && (out.empty() || lastBlank))) out += l + L"\n";  // one empty line at most, none at the top
        lastBlank = blank;
        line.clear();
    };
    for (wchar_t c : markdown) { if (c == L'\n') flush(); else if (c != L'\r') line += c; }
    flush();
    while (!out.empty() && out.back() == L'\n') out.pop_back();
    return out;
}

class App {
public:
    HWND hwnd = nullptr;
    Engine engine;
    std::wstring sourceRepo = BUILDER_SOURCE_REPO, sourceRef = BUILDER_SOURCE_REF, u2Repo;
    bool cleanPicture = false;  // --render readme: the main screen without this computer's folders and key

    void init() {
        gameDir = readSetting(L"game"); workDir = readSetting(L"work"); icon = readSetting(L"icon");
        losslessDll = readSetting(L"lossless"); gameLanguage = readSetting(L"language");
        bundle = readSetting(L"bundle") == L"1"; diagnostics = readSetting(L"diagnostics") == L"1";
        if (workDir.empty()) workDir = defaultWorkDir();
        recheck();
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf());
        DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory5), (IUnknown**)write.GetAddressOf());
        loadFonts();
    }
    void checkForUpdate() {
        updateCheck = std::thread([this] {
            ReleaseAsset latest = Engine::latestBuilderRelease(sourceRepo);
            if (latest.version.empty() || !newer(latest.version, BUILDER_VERSION)) return;
            { std::lock_guard<std::mutex> lock(updateMutex); newerRelease = latest; }
            if (hwnd) InvalidateRect(hwnd, nullptr, FALSE);
        });
    }
    ~App() {
        if (updateCheck.joinable()) updateCheck.join();
        if (updater.joinable()) updater.join();
        if (cleaner.joinable()) cleaner.join();
    }

    void tick() {
        if (screen == Progress) {
            auto snapshot = engine.snapshot();
            if (snapshot.current != lastStep) { lastStep = snapshot.current; stepStart = GetTickCount64(); }
            updateTaskbar(snapshot);
            if (snapshot.finished && !reported) {
                reported = true; buildEnd = GetTickCount64();
                FLASHWINFO flash{sizeof flash, hwnd, FLASHW_ALL | FLASHW_TIMERNOFG, 0, 0};
                FlashWindowEx(&flash);
                report(snapshot);
            }
        }
        if (!cleaning && cleaner.joinable()) {
            cleaner.join();
            wchar_t gb[32]; swprintf_s(gb, L"%.1f", freed / double(1ull << 30));
            recheck();
            openDialog(withValue(T(S::CleanupDone), gb), {T(S::ButtonOk)}, 0, nullptr);
        }
        if (updater.joinable()) {
            if (updating) dialog.text = withValue(T(S::Updating), std::to_wstring(int(updateProgress * 100)));
            else { updater.join(); finishUpdate(); }
        }
        pollGamepad();
        // The selected label pulses like the game's, so the window repaints about 30 times a second
        // while it is visible.
        if (!IsIconic(hwnd)) InvalidateRect(hwnd, nullptr, FALSE);
    }

    // Pads that are not XInput (DualSense, DualShock 4, Switch Pro, GameSir and 8BitDo in DirectInput
    // mode) arrive as HID reports through Raw Input. Each report is turned into the same XInput button
    // word: the hat switch and the left stick become the d-pad, the confirm, back and start buttons
    // become A, B and Start. Xbox pads also show up here; their device name holds "IG_", and they are
    // skipped because XInput already reads them.
    struct HidPad { std::vector<BYTE> preparsed; bool xinput = false; DWORD vendor = 0; WORD buttons = 0; };
    std::vector<std::pair<HANDLE, HidPad>> hidPads;
    void registerRawPads() {
        RAWINPUTDEVICE devices[2] = {{0x01, 0x04, RIDEV_DEVNOTIFY, hwnd}, {0x01, 0x05, RIDEV_DEVNOTIFY, hwnd}};  // joystick, gamepad
        RegisterRawInputDevices(devices, 2, sizeof(RAWINPUTDEVICE));
    }
    HidPad* hidPad(HANDLE device) {
        for (auto& p : hidPads) if (p.first == device) return &p.second;
        HidPad pad;
        UINT size = 0;
        GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, nullptr, &size);
        std::wstring name(size, L'\0');
        if (size && GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, name.data(), &size) != UINT(-1)) {
            for (auto& c : name) c = towupper(c);
            pad.xinput = name.find(L"IG_") != std::wstring::npos;
        }
        RID_DEVICE_INFO info{sizeof info}; size = sizeof info;
        if (GetRawInputDeviceInfoW(device, RIDI_DEVICEINFO, &info, &size) != UINT(-1) && info.dwType == RIM_TYPEHID)
            pad.vendor = info.hid.dwVendorId;
        size = 0;
        GetRawInputDeviceInfoW(device, RIDI_PREPARSEDDATA, nullptr, &size);
        pad.preparsed.resize(size);
        if (!size || GetRawInputDeviceInfoW(device, RIDI_PREPARSEDDATA, pad.preparsed.data(), &size) == UINT(-1)) pad.preparsed.clear();
        hidPads.emplace_back(device, std::move(pad));
        return &hidPads.back().second;
    }
    void rawInput(HRAWINPUT handle) {
        UINT size = 0;
        GetRawInputData(handle, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
        std::vector<BYTE> buffer(size);
        if (!size || GetRawInputData(handle, RID_INPUT, buffer.data(), &size, sizeof(RAWINPUTHEADER)) != size) return;
        auto* raw = reinterpret_cast<RAWINPUT*>(buffer.data());
        if (raw->header.dwType != RIM_TYPEHID || !raw->header.hDevice) return;
        HidPad* pad = hidPad(raw->header.hDevice);
        if (pad->xinput || pad->preparsed.empty()) return;
        auto data = reinterpret_cast<PHIDP_PREPARSED_DATA>(pad->preparsed.data());
        HIDP_CAPS caps{};
        if (HidP_GetCaps(data, &caps) != HIDP_STATUS_SUCCESS) return;
        // Button numbers by maker: Sony puts Cross on 2, Circle on 3 and Options on 10; Nintendo puts
        // A on 2 and B on 1; DirectInput pads number A as 1 and B as 2. Start is 10 on all of them.
        USAGE confirm = 1, back = 2, start = 10;
        if (pad->vendor == 0x054C) { confirm = 2; back = 3; }
        else if (pad->vendor == 0x057E) { confirm = 2; back = 1; }
        std::vector<HIDP_VALUE_CAPS> values(caps.NumberInputValueCaps);
        USHORT valueCount = caps.NumberInputValueCaps;
        if (valueCount) HidP_GetValueCaps(HidP_Input, values.data(), &valueCount, data);
        for (DWORD r = 0; r < raw->data.hid.dwCount; ++r) {
            auto report = reinterpret_cast<PCHAR>(raw->data.hid.bRawData + r * raw->data.hid.dwSizeHid);
            ULONG reportSize = raw->data.hid.dwSizeHid;
            WORD now = 0;
            std::vector<USAGE> usages(HidP_MaxUsageListLength(HidP_Input, HID_USAGE_PAGE_BUTTON, data));
            ULONG count = ULONG(usages.size());
            if (count && HidP_GetUsages(HidP_Input, HID_USAGE_PAGE_BUTTON, 0, usages.data(), &count, data, report, reportSize) == HIDP_STATUS_SUCCESS)
                for (ULONG i = 0; i < count; ++i) {
                    if (usages[i] == confirm) now |= XINPUT_GAMEPAD_A;
                    else if (usages[i] == back) now |= XINPUT_GAMEPAD_B;
                    else if (usages[i] == start) now |= XINPUT_GAMEPAD_START;
                }
            for (USHORT v = 0; v < valueCount; ++v) {
                const auto& vc = values[v];
                if (vc.UsagePage != HID_USAGE_PAGE_GENERIC) continue;
                USAGE usage = vc.IsRange ? vc.Range.UsageMin : vc.NotRange.Usage;
                if (usage != HID_USAGE_GENERIC_X && usage != HID_USAGE_GENERIC_Y && usage != HID_USAGE_GENERIC_HATSWITCH) continue;
                ULONG value = 0;
                if (HidP_GetUsageValue(HidP_Input, vc.UsagePage, 0, usage, &value, data, report, reportSize) != HIDP_STATUS_SUCCESS) continue;
                LONG lo = vc.LogicalMin, hi = vc.LogicalMax;
                if (hi <= lo) { lo = 0; hi = vc.BitSize < 32 ? LONG((1UL << vc.BitSize) - 1) : LONG_MAX; }  // unsigned field read as signed
                if (usage == HID_USAGE_GENERIC_HATSWITCH) {
                    LONG dir = LONG(value) - lo;  // 0 up, then clockwise in eighths; outside 0..7 is centred
                    if (dir < 0 || dir > 7 || LONG(value) > hi) continue;
                    static const WORD hat[8] = {XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_RIGHT,
                        XINPUT_GAMEPAD_DPAD_RIGHT, XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_RIGHT, XINPUT_GAMEPAD_DPAD_DOWN,
                        XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_LEFT};
                    now |= hat[dir];
                } else {
                    double t = (double(value) - lo) / double(hi - lo) * 2.0 - 1.0;  // -1 left/up .. 1 right/down
                    if (usage == HID_USAGE_GENERIC_X) { if (t < -0.5) now |= XINPUT_GAMEPAD_DPAD_LEFT; if (t > 0.5) now |= XINPUT_GAMEPAD_DPAD_RIGHT; }
                    else { if (t < -0.5) now |= XINPUT_GAMEPAD_DPAD_UP; if (t > 0.5) now |= XINPUT_GAMEPAD_DPAD_DOWN; }
                }
            }
            pad->buttons = now;
        }
    }
    void forgetRawPad(HANDLE device) {
        hidPads.erase(std::remove_if(hidPads.begin(), hidPads.end(), [device](const auto& p) { return p.first == device; }), hidPads.end());
    }

    // Any pad works the menus like the keyboard: d-pad or left stick moves, A (Cross) confirms,
    // B (Circle) goes back, Start (Options) builds. Only presses count (edges), so a held button
    // does not repeat.
    WORD padHeld = 0;
    void pollGamepad() {
        XINPUT_STATE state{};
        WORD now = 0;
        for (const auto& p : hidPads) now |= p.second.buttons;
        for (DWORD pad = 0; pad < XUSER_MAX_COUNT; ++pad) {
            if (XInputGetState(pad, &state) != ERROR_SUCCESS) continue;
            now |= state.Gamepad.wButtons;
            const SHORT dead = 16000;  // the stick counts as the d-pad past about half way
            if (state.Gamepad.sThumbLY > dead) now |= XINPUT_GAMEPAD_DPAD_UP;
            if (state.Gamepad.sThumbLY < -dead) now |= XINPUT_GAMEPAD_DPAD_DOWN;
            if (state.Gamepad.sThumbLX < -dead) now |= XINPUT_GAMEPAD_DPAD_LEFT;
            if (state.Gamepad.sThumbLX > dead) now |= XINPUT_GAMEPAD_DPAD_RIGHT;
            break;
        }
        WORD pressed = WORD(now & ~padHeld);
        padHeld = now;
        if (!pressed || GetForegroundWindow() != hwnd) return;
        static const struct { WORD button; WPARAM key; } map[] = {
            {XINPUT_GAMEPAD_DPAD_UP, VK_UP}, {XINPUT_GAMEPAD_DPAD_DOWN, VK_DOWN}, {XINPUT_GAMEPAD_DPAD_LEFT, VK_LEFT},
            {XINPUT_GAMEPAD_DPAD_RIGHT, VK_RIGHT}, {XINPUT_GAMEPAD_A, VK_RETURN}, {XINPUT_GAMEPAD_B, VK_ESCAPE}};
        for (const auto& m : map) if (pressed & m.button) doKey(m.key);
        if ((pressed & XINPUT_GAMEPAD_START) && screen == Main && !dialog.open) startBuild();
    }
    void askExit() {
        if (dialog.open) return;
        bool running = screen == Progress && engine.snapshot().running;
        openDialog(T(running ? S::AskStop : S::AskExit), {T(running ? S::ButtonStop : S::ButtonExit), T(S::ButtonCancel)}, 1, [this, running](int b) {
            if (b != 0) return;
            if (running) engine.cancel(); else DestroyWindow(hwnd);
        });
    }

private:
    enum Screen { Main, Progress } screen = Main;
    enum GameCheck { GameOk, GameNoExe, GameWrong } gameCheck = GameNoExe;
    double diskFree = 0, diskNeeded = 0;  // GB on the work folder's drive; needed -1: game data too large
    // The checks the build's first step makes, shown on the main screen as soon as a folder changes.
    void recheck() {
        std::error_code e;
        gameCheck = gameDir.empty() || !fs::exists(gameDir + L"\\speed.exe", e) ? GameNoExe
                  : Engine::gameExeSupported(gameDir) ? GameOk : GameWrong;
        diskFree = Engine::diskFreeGb(workDir);
        diskNeeded = Engine::diskNeededGb(workDir, gameDir, bundle);
        languages = gameLanguages(gameDir);
    }

    // Time on the progress screen: elapsed, and what is left from each step's measured length
    // (seconds on a full first build; a step that ends early pulls the estimate down by itself).
    ULONGLONG buildStart = 0, buildEnd = 0, stepStart = 0; int lastStep = -1;
    static constexpr double kStepSeconds[] = {2, 90, 30, 240, 90, 700, 3, 900, 10};
    double expected(size_t i) const { return i < std::size(kStepSeconds) ? kStepSeconds[i] : 30; }
    double remainingSeconds(const EngineSnapshot& s) const {
        double left = 0;
        for (size_t i = 0; i < s.steps.size(); ++i) {
            const auto& step = s.steps[i];
            if (step.state == StepState::Waiting) left += expected(i);
            else if (step.state == StepState::Running) {
                double inStep = double(GetTickCount64() - stepStart) / 1000;
                left += step.progress > 0 ? expected(i) * (1 - step.progress) : std::max(0.0, expected(i) - inStep);
            }
        }
        return left;
    }
    // Share of the whole build done, weighted the same way (for the taskbar).
    double overallFraction(const EngineSnapshot& s) const {
        double total = 0, done = 0;
        for (size_t i = 0; i < s.steps.size(); ++i) {
            total += expected(i);
            const auto& step = s.steps[i];
            if (step.state == StepState::Done || step.state == StepState::Skipped) done += expected(i);
            else if (step.state == StepState::Running && step.progress > 0) done += expected(i) * step.progress;
        }
        return total > 0 ? done / total : 0;
    }
    std::wstring timeText(const EngineSnapshot& s) const {
        if (!buildStart) return {};
        ULONGLONG seconds = ((s.finished && buildEnd ? buildEnd : GetTickCount64()) - buildStart) / 1000;
        wchar_t clock[32]; swprintf_s(clock, L"%llu:%02llu", seconds / 60, seconds % 60);
        std::wstring result = clock;
        if (s.running) {
            int minutes = std::max(1, int((remainingSeconds(s) + 59) / 60));
            result += L"   " + withValue(T(S::TimeLeft), std::to_wstring(minutes));
        }
        return result;
    }

    // The Windows taskbar button: the build's progress, red on failure, and a flash when it ends
    // while the builder is in the background.
    ComPtr<ITaskbarList3> taskbar;
    void updateTaskbar(const EngineSnapshot& s) {
        if (!taskbar && FAILED(CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&taskbar)))) return;
        if (s.running) {
            taskbar->SetProgressState(hwnd, TBPF_NORMAL);
            taskbar->SetProgressValue(hwnd, ULONGLONG(overallFraction(s) * 1000), 1000);
        } else if (s.failed) {
            taskbar->SetProgressState(hwnd, TBPF_ERROR);
            taskbar->SetProgressValue(hwnd, 1000, 1000);
        } else taskbar->SetProgressState(hwnd, TBPF_NOPROGRESS);
    }
    std::wstring gameDir, workDir, icon;  // icon: the player's PNG, empty for the port's own
    std::wstring losslessDll;             // the player's Lossless.dll for the frame generator, empty for none
    std::wstring gameLanguage;            // the game's language baked into the APK, empty: the phone's
    std::vector<GameLanguage> languages;  // the game folder's languages (read in recheck)
    bool bundle = false, diagnostics = false, reported = false;
    bool bundleBuilt = false;  // the running or last build carries the game data (no copying to the phone)
    int row = 0;     // selected row (main screen)
    int button = -1; // hovered button below the panel (0, 1), 2 the Steam logo
    Dialog dialog;
    const ULONGLONG started = GetTickCount64();

    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1DCRenderTarget> dcTarget;
    ComPtr<ID2D1RenderTarget> target;  // the window, or a bitmap for --render
    ComPtr<ID2D1SolidColorBrush> brush;
    ComPtr<IDWriteFactory5> write;
    ComPtr<IDWriteFontCollection1> fonts;
    std::wstring bodyFamily = L"Saira", titleFamily = L"Pirata One";
    float scale = 1, offsetX = 0, offsetY = 0;

    // ---- Fonts and text -------------------------------------------------------------------------
    // Saira Expanded Bold (101) and Pirata One (102) from the resources, by the family names the
    // files themselves carry.
    void loadFonts() {
        ComPtr<IDWriteInMemoryFontFileLoader> loader;
        write->CreateInMemoryFontFileLoader(&loader);
        write->RegisterFontFileLoader(loader.Get());
        ComPtr<IDWriteFontSetBuilder1> builder;
        write->CreateFontSetBuilder(&builder);
        for (int id : {101, 102}) {
            HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
            if (!resource) continue;
            HGLOBAL data = LoadResource(nullptr, resource);
            ComPtr<IDWriteFontFile> file;
            if (SUCCEEDED(loader->CreateInMemoryFontFileReference(write.Get(), LockResource(data), SizeofResource(nullptr, resource), nullptr, &file)))
                builder->AddFontFile(file.Get());
        }
        ComPtr<IDWriteFontSet> set;
        builder->CreateFontSet(&set);
        write->CreateFontCollectionFromFontSet(set.Get(), &fonts);
        if (!fonts) return;
        for (UINT32 i = 0; i < fonts->GetFontFamilyCount(); ++i) {
            ComPtr<IDWriteFontFamily> family; ComPtr<IDWriteLocalizedStrings> names;
            if (FAILED(fonts->GetFontFamily(i, &family)) || FAILED(family->GetFamilyNames(&names))) continue;
            wchar_t name[128] = L"";
            if (FAILED(names->GetString(0, name, 128))) continue;
            if (wcsncmp(name, L"Pirata", 6) == 0) titleFamily = name;
            else if (wcsncmp(name, L"Saira", 5) == 0) bodyFamily = name;
        }
    }

    ComPtr<IDWriteTextFormat> format(float size, bool title, DWRITE_TEXT_ALIGNMENT align, bool wrap = false) {
        ComPtr<IDWriteTextFormat> f;
        write->CreateTextFormat((title ? titleFamily : bodyFamily).c_str(), fonts.Get(),
                                title ? DWRITE_FONT_WEIGHT_NORMAL : DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                title ? DWRITE_FONT_STRETCH_NORMAL : DWRITE_FONT_STRETCH_EXPANDED, size, uiLocale(), &f);
        f->SetTextAlignment(align);
        f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        f->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
        if (!wrap) {
            DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
            ComPtr<IDWriteInlineObject> ellipsis; write->CreateEllipsisTrimmingSign(f.Get(), &ellipsis);
            f->SetTrimming(&trimming, ellipsis.Get());
        }
        return f;
    }
    // A laid-out line or paragraph in the body font with the menu's letter spacing (0.06 em).
    ComPtr<IDWriteTextLayout> layout(const std::wstring& s, float width, float height, float size, DWRITE_TEXT_ALIGNMENT align,
                                     bool wrap = false, bool title = false) {
        ComPtr<IDWriteTextLayout> l;
        if (FAILED(write->CreateTextLayout(s.c_str(), (UINT32)s.size(), format(size, title, align, wrap).Get(), width, height, &l))) return nullptr;
        ComPtr<IDWriteTextLayout1> spaced;
        if (!title && SUCCEEDED(l.As(&spaced))) spaced->SetCharacterSpacing(0, size * 0.06f, 0, {0, (UINT32)s.size()});
        return l;
    }
    float textWidth(const std::wstring& s, float size, bool title = false) {
        auto l = layout(s, 100000, 200, size, DWRITE_TEXT_ALIGNMENT_LEADING, false, title);
        DWRITE_TEXT_METRICS m{}; if (l) l->GetMetrics(&m);
        return m.widthIncludingTrailingWhitespace;
    }
    void text(const std::wstring& s, const Rect& r, float size, uint32_t c, DWRITE_TEXT_ALIGNMENT align, bool wrap = false) {
        auto l = layout(s, r.r - r.l, r.b - r.t, size, align, wrap);
        if (!l) return;
        brush->SetColor(color(c));
        target->PushAxisAlignedClip(D2D1::RectF(r.l, r.t, r.r, r.b), D2D1_ANTIALIAS_MODE_ALIASED);
        target->DrawTextLayout(D2D1::Point2F(r.l, r.t), l.Get(), brush.Get());
        target->PopAxisAlignedClip();
    }

    // A value wider than its column floats: it rests at its start, slides to show its end, rests,
    // and slides back. One that fits is centred and still.
    void floatingText(const std::wstring& s, const Rect& r, float size, uint32_t c) {
        auto l = layout(s, 100000, r.b - r.t, size, DWRITE_TEXT_ALIGNMENT_LEADING);
        if (!l) return;
        DWRITE_TRIMMING none{DWRITE_TRIMMING_GRANULARITY_NONE, 0, 0}; l->SetTrimming(&none, nullptr);
        DWRITE_TEXT_METRICS metrics{}; l->GetMetrics(&metrics);
        float width = r.r - r.l, overflow = metrics.widthIncludingTrailingWhitespace - width;
        if (overflow <= 0) { text(s, r, size, c, DWRITE_TEXT_ALIGNMENT_CENTER); return; }
        const double rest = 1.5, speed = 90;  // seconds at each end, canvas pixels per second
        double slide = overflow / speed, cycle = 2 * (rest + slide), t = fmod(GetTickCount64() / 1000.0, cycle);
        double offset = t < rest ? 0 : t < rest + slide ? (t - rest) * speed
                      : t < 2 * rest + slide ? overflow : overflow - (t - 2 * rest - slide) * speed;
        brush->SetColor(color(c));
        target->PushAxisAlignedClip(D2D1::RectF(r.l, r.t, r.r, r.b), D2D1_ANTIALIAS_MODE_ALIASED);
        target->DrawTextLayout(D2D1::Point2F(r.l - float(offset), r.t), l.Get(), brush.Get());
        target->PopAxisAlignedClip();
    }

    // ---- The menu's shapes ----------------------------------------------------------------------
    void fill(const Rect& r, uint32_t c) { brush->SetColor(color(c)); target->FillRectangle(D2D1::RectF(r.l, r.t, r.r, r.b), brush.Get()); }
    void line(float x0, float y0, float x1, float y1, uint32_t c, float width) {
        brush->SetColor(color(c));
        target->DrawLine(D2D1::Point2F(x0, y0), D2D1::Point2F(x1, y1), brush.Get(), width);
    }
    void corner(float x, float y, float dx, float dy, uint32_t c, float width) {
        // Square ends, as the menu's (the stroke runs from the corner point along each side).
        float h = width / 2;
        fill({std::min(x, x + dx), y - h, std::max(x, x + dx), y + h}, c);
        fill({x - h, std::min(y, y + dy), x + h, std::max(y, y + dy)}, c);
    }
    // Diagonal stripes leaning right, `width` wide every `period`, over r (clipped by the caller).
    void stripes(const Rect& r, uint32_t c, float width, float period) {
        ComPtr<ID2D1PathGeometry> path; ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(factory->CreatePathGeometry(&path)) || FAILED(path->Open(&sink))) return;
        float h = r.b - r.t;
        for (float x = r.l - h; x < r.r; x += period) {
            sink->BeginFigure(D2D1::Point2F(x, r.b), D2D1_FIGURE_BEGIN_FILLED);
            D2D1_POINT_2F points[] = {D2D1::Point2F(x + width, r.b), D2D1::Point2F(x + width + h, r.t), D2D1::Point2F(x + h, r.t)};
            sink->AddLines(points, 3);
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        }
        sink->Close();
        brush->SetColor(color(c));
        target->FillGeometry(path.Get(), brush.Get());
    }
    // The striped panel: bands at the top and bottom, a grey line under and over them, white corner marks.
    void panel(const Rect& p, float bandTop, float bandBottom) {
        fill(p, BLACK);
        target->PushAxisAlignedClip(D2D1::RectF(p.l, p.t, p.r, p.b), D2D1_ANTIALIAS_MODE_ALIASED);
        stripes(p, STRIPE_BODY, 15, 30);
        Rect top{p.l, p.t, p.r, p.t + bandTop}, bottom{p.l, p.b - bandBottom, p.r, p.b};
        for (const Rect& band : {top, bottom}) {
            fill(band, BAND);
            target->PushAxisAlignedClip(D2D1::RectF(band.l, band.t, band.r, band.b), D2D1_ANTIALIAS_MODE_ALIASED);
            stripes(band, STRIPE_BAND, 19, 38);
            target->PopAxisAlignedClip();
        }
        fill({p.l, top.b, p.r, top.b + SEP}, SEPARATOR);
        fill({p.l, bottom.t - SEP, p.r, bottom.t}, SEPARATOR);
        target->PopAxisAlignedClip();
        float o = 18, a = 30;
        corner(p.l - o, p.t - o, a, a, CORNER, 5); corner(p.r + o, p.t - o, -a, a, CORNER, 5);
        corner(p.l - o, p.b + o, a, -a, CORNER, 5); corner(p.r + o, p.b + o, -a, -a, CORNER, 5);
    }
    // The orange corner marks at the edges of the selected row.
    void brackets(const Rect& r) {
        float t = r.t - 4, b = r.b + 4, l = r.l + 6, rr = r.r - 6, a = 20;
        corner(l, t, a, a, BRACKET, 4); corner(rr, t, -a, a, BRACKET, 4);
        corner(l, b, a, -a, BRACKET, 4); corner(rr, b, -a, -a, BRACKET, 4);
    }
    // 0..1: the selected label's pulse, as the game's (about 1.4 s from bright to dark and back).
    float pulse() const {
        double t = double((GetTickCount64() - started) % 1400) / 1400.0;
        return float(0.5 + 0.5 * std::cos(t * 2 * 3.14159265358979));
    }
    uint32_t selectedColor() const { return mix(ORANGE_DARK, ORANGE, pulse()); }
    // The game's slider: a dark track with ten gold segments filled up to the value. A negative
    // fraction (step running, length unknown) sends three lit segments back and forth.
    void segments(const Rect& area, double fraction) {
        float cy = area.cy(), h = 14, l = area.l + 10, r = area.r - 10;
        fill({l - 4, cy - h / 2 - 3, r + 4, cy + h / 2 + 3}, TRACK_EDGE);
        fill({l - 2, cy - h / 2 - 1, r + 2, cy + h / 2 + 1}, TRACK);
        float seg = (r - l) / 10, gap = 4;
        int from = 0, to = 0; float partial = 0;
        if (fraction < 0) {
            float phase = float(GetTickCount64() % 2400) / 2400.f, x = phase < 0.5f ? phase * 2 : 2 - phase * 2;
            from = int(std::lround(x * 7)); to = from + 3;
        } else {
            float f = float(std::clamp(fraction, 0.0, 1.0)) * 10;
            to = int(f); partial = f - to;
        }
        ComPtr<ID2D1GradientStopCollection> stops; ComPtr<ID2D1LinearGradientBrush> gold;
        D2D1_GRADIENT_STOP gs[] = {{0, color(GOLD_LIGHT)}, {0.5f, color(GOLD)}, {1, color(GOLD_DARK)}};
        target->CreateGradientStopCollection(gs, 3, &stops);
        target->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, cy - h / 2), D2D1::Point2F(0, cy + h / 2)),
                                          stops.Get(), &gold);
        auto piece = [&](int i, float share) {
            float x0 = l + i * seg + gap / 2, x1 = l + (i + 1) * seg - gap / 2;
            x1 = x0 + (x1 - x0) * share;
            target->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x0, cy - h / 2 + 2, x1, cy + h / 2 - 2), 4, 4), gold.Get());
        };
        for (int i = from; i < to && i < 10; ++i) piece(i, 1);
        if (fraction >= 0 && partial > 0.05f && to < 10) piece(to, partial);
    }
    // The key cap in front of a button: a white rounded outline with the key's name.
    void keyCap(const Rect& r, const std::wstring& key) {
        brush->SetColor(color(BLACK));
        target->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(r.l, r.t, r.r, r.b), 8, 8), brush.Get());
        brush->SetColor(color(WHITE));
        Rect in = r.inset(2);
        target->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(in.l, in.t, in.r, in.b), 8, 8), brush.Get(), 3.5f);
        text(key, r, key.size() > 1 ? 18.f : 24.f, WHITE, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    // The gold chevron of the scroll bar, up (-1) or down (1).
    void vChevron(float cx, float cy, int direction) {
        ComPtr<ID2D1PathGeometry> path; ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(factory->CreatePathGeometry(&path)) || FAILED(path->Open(&sink))) return;
        float w = 16, h = 12, t = 8, d = float(direction);
        sink->BeginFigure(D2D1::Point2F(cx - w, cy - h * d), D2D1_FIGURE_BEGIN_FILLED);
        D2D1_POINT_2F points[] = {D2D1::Point2F(cx, cy + (h - t) * d), D2D1::Point2F(cx + w, cy - h * d), D2D1::Point2F(cx + w, cy - h * d + t * d),
                                  D2D1::Point2F(cx, cy + h * d), D2D1::Point2F(cx - w, cy - h * d + t * d)};
        sink->AddLines(points, 5);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();
        brush->SetColor(color(GOLD));
        target->FillGeometry(path.Get(), brush.Get());
    }

    // ---- Layout ---------------------------------------------------------------------------------
    static Rect rowRect(int i) { return {PANEL_L, ROW_TOP + i * ROW_H, PANEL_R, ROW_TOP + (i + 1) * ROW_H}; }
    static Rect valueArea(const Rect& r) { return {VALUE_L + 20, r.t, VALUE_R - 20, r.b}; }
    static constexpr Rect kTitle = {100, 40, 1100, 176};
    // The Steam logo at the title's right end: Lossless Scaling's store page. The game's frame
    // generator runs on the player's own copy of Lossless Scaling (its Lossless.dll).
    static constexpr Rect kSteam = {PANEL_R - 56, 104, PANEL_R, 160};
    static constexpr const wchar_t* kLosslessStorePage = L"https://store.steampowered.com/app/993090/Lossless_Scaling/";
    static constexpr Rect steamLabel() { return {kSteam.l - 640, kSteam.t, kSteam.l - 18, kSteam.b}; }
    bool steamHit(float x, float y) { return screen == Main && (kSteam.hit(x, y) || (!hasUpdate() && steamLabel().hit(x, y))); }

    // The buttons below the panel, as wide as their labels, each with its key cap (1, 2).
    std::vector<std::wstring> buttonLabels() {
        if (screen == Main) return {T(S::ButtonBuild), T(S::ButtonExit)};
        auto s = engine.snapshot();
        if (demo) s = *demo;
        if (s.running) return {T(S::ButtonStop), T(S::ButtonShowLog)};
        if (!s.failed && !s.cancelled) return {T(S::ButtonShowApk), T(S::ButtonExit)};
        return {T(S::ButtonShowLog), T(S::ButtonBack)};
    }
    std::vector<Rect> buttonRects() {
        std::vector<Rect> out; float x = PANEL_L;
        for (const auto& label : buttonLabels()) {
            float w = 86 + textWidth(label, 30) + 56;
            out.push_back({x, 924, x + w, 978});
            x += w + 18;
        }
        return out;
    }

    // ---- Screens --------------------------------------------------------------------------------
    // The title in the menu's lower-case Pirata One, 1.2 times as wide, the version after it.
    void title() {
        const std::wstring name = L"builder";
        auto l = layout(name, 4000, 200, 124, DWRITE_TEXT_ALIGNMENT_LEADING, false, true);
        if (!l) return;
        l->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        DWRITE_LINE_METRICS lineMetrics{}; UINT32 lines = 0; l->GetLineMetrics(&lineMetrics, 1, &lines);
        DWRITE_TEXT_METRICS metrics{}; l->GetMetrics(&metrics);
        const float baseline = 150, x = PANEL_L - 10;
        D2D1_MATRIX_3X2_F base; target->GetTransform(&base);
        target->SetTransform(D2D1::Matrix3x2F::Scale(1.2f, 1, D2D1::Point2F(x, baseline)) * base);
        brush->SetColor(color(TITLE));
        target->DrawTextLayout(D2D1::Point2F(x, baseline - lineMetrics.baseline), l.Get(), brush.Get());
        target->SetTransform(base);
        float after = x + metrics.widthIncludingTrailingWhitespace * 1.2f + 26;
        text(L"v" BUILDER_VERSION, {after, baseline - 46, after + 220, baseline + 2}, 28, KHAKI, DWRITE_TEXT_ALIGNMENT_LEADING);
        std::wstring fresh = newerVersion();
        if (!fresh.empty()) text(withValue(T(S::NewVersion), fresh), {after + 170, baseline - 46, steamLabel().r, baseline + 2}, 28,
                                 selectedColor(), DWRITE_TEXT_ALIGNMENT_LEADING);
        if (screen == Main) {
            bool hot = button == 2 && !dialog.open;
            steamLogo(kSteam, hot);
            // What the logo is for, beside it; left out while the newer-version notice needs the room.
            if (!hasUpdate()) text(T(S::SteamLink), steamLabel(), 24, hot ? ORANGE : KHAKI, DWRITE_TEXT_ALIGNMENT_TRAILING);
        }
    }
    // Steam's logo drawn as vectors: a round badge with the piston arm, a large bearing up right and
    // a small one down left. Orange when hovered, like the menu's lit labels.
    void steamLogo(const Rect& r, bool hot) {
        float cx = r.cx(), cy = r.cy(), R = std::min(r.r - r.l, r.b - r.t) / 2;
        const uint32_t badge = hot ? ORANGE : KHAKI, ink = BLACK;
        auto disc = [&](D2D1_POINT_2F c, float radius, uint32_t col) { brush->SetColor(color(col)); target->FillEllipse(D2D1::Ellipse(c, radius, radius), brush.Get()); };
        disc(D2D1::Point2F(cx, cy), R, badge);
        D2D1_POINT_2F big = D2D1::Point2F(cx + 0.27f * R, cy - 0.2f * R), bearing = D2D1::Point2F(cx - 0.33f * R, cy + 0.3f * R);
        line(cx - 0.95f * R, cy + 0.1f * R, bearing.x, bearing.y, ink, 0.16f * R);
        line(bearing.x, bearing.y, big.x, big.y, ink, 0.2f * R);
        disc(big, 0.4f * R, ink); disc(bearing, 0.2f * R, ink);
        disc(big, 0.27f * R, badge); disc(bearing, 0.1f * R, badge);
        disc(big, 0.17f * R, ink);
    }
    void buttons() {
        auto labels = buttonLabels(); auto rects = buttonRects();
        for (size_t i = 0; i < rects.size(); ++i) {
            const Rect& b = rects[i];
            bool lit = button == int(i) && !dialog.open;
            fill(b, BAND);
            Rect tab{b.l + 72, b.t + 4, b.r, b.b - 4};
            fill(tab, BLACK);
            target->PushAxisAlignedClip(D2D1::RectF(tab.l, tab.t, tab.r, tab.b), D2D1_ANTIALIAS_MODE_ALIASED);
            stripes(tab, STRIPE_BAND, 15, 30);
            target->PopAxisAlignedClip();
            keyCap({b.l + 8, b.t + 6, b.l + 64, b.b - 6}, std::to_wstring(i + 1));
            text(labels[i], {b.l + 88, b.t, b.r - 4, b.b}, 30, lit ? ORANGE : WHITE, DWRITE_TEXT_ALIGNMENT_LEADING);
        }
    }

    struct MainRow { std::wstring label, value; bool warn = false; };
    std::vector<MainRow> mainRows() {
        std::wstring game = gameDir.empty() ? T(S::Choose) : gameCheck == GameNoExe ? T(S::GameNoExe)
                          : gameCheck == GameWrong ? T(S::GameWrongVersion) : gameDir;
        // Free space on the work folder's drive, in red when the build would not fit.
        std::wstring work = workDir + L"  (" + std::to_wstring((long long)diskFree) + L" GB)";
        // The README picture (--render <png> readme): nothing of this computer, a first start's state.
        if (cleanPicture) return {{T(S::RowGame), T(S::Choose)}, {T(S::RowWork), T(S::Choose)}, {T(S::RowData), T(S::No)},
                                  {T(S::RowKey), T(S::KeyNew)}, {T(S::RowIcon), T(S::IconDefault)}, {T(S::RowDiagnostics), T(S::No)},
                                  {T(S::RowLossless), T(S::Choose)}, {T(S::RowLanguage), T(S::LanguagePhone)}};
        // The rows in the order of enum Row.
        return {{T(S::RowGame), game, !gameDir.empty() && gameCheck != GameOk},
                {T(S::RowWork), work, diskNeeded < 0 || diskFree < diskNeeded},
                {T(S::RowData), T(bundle ? S::Yes : S::No)},
                {T(S::RowKey), T(keySaved() ? S::KeySaved : S::KeyNew)},
                {T(S::RowIcon), icon.empty() ? T(S::IconDefault) : fs::path(icon).filename().wstring()},
                {T(S::RowDiagnostics), T(diagnostics ? S::Yes : S::No)},
                {T(S::RowLossless), losslessDll.empty() ? T(S::Choose) : losslessDll, !losslessDll.empty() && !fs::exists(losslessDll)},
                {T(S::RowLanguage), languageLabel(), !gameLanguage.empty() && languageIndex() < 0}};
    }
    int languageIndex() const {
        for (int i = 0; i < (int)languages.size(); ++i) if (languages[i].name == gameLanguage) return i;
        return -1;
    }
    std::wstring languageLabel() const {
        if (gameLanguage.empty()) return T(S::LanguagePhone);
        int i = languageIndex();
        return i >= 0 ? languages[i].label : gameLanguage;
    }
    // The game's language row steps through the phone's language and the game folder's languages.
    void stepLanguage(int direction) {
        int n = (int)languages.size() + 1, at = languageIndex() + 1;  // 0: the phone's language
        at = (at + n + direction) % n;
        gameLanguage = at == 0 ? std::wstring() : languages[at - 1].name;
        writeSetting(L"language", gameLanguage);
        InvalidateRect(hwnd, nullptr, FALSE);
    }

    // One row: the label ending on the menu's label column (pulsing orange when selected), the value
    // centred in the value column, brackets around the selected row.
    void menuRow(const Rect& r, const std::wstring& label, bool selected) {
        auto l = layout(label, LABEL_RIGHT - PANEL_L - 40, r.b - r.t, TEXT, DWRITE_TEXT_ALIGNMENT_TRAILING);
        if (l) { brush->SetColor(color(selected ? selectedColor() : KHAKI)); target->DrawTextLayout(D2D1::Point2F(PANEL_L + 40, r.t), l.Get(), brush.Get()); }
        if (selected) brackets(r);
    }

    // The screen's name in the panel's upper band, as the menu's section headers.
    void bandTitle(const std::wstring& s) { text(s, {PANEL_L + 50, PANEL_T, PANEL_R - 50, PANEL_T + BAND_T}, 34, KHAKI, DWRITE_TEXT_ALIGNMENT_LEADING); }

    void drawMain() {
        title();
        panel({PANEL_L, PANEL_T, PANEL_R, PANEL_B}, BAND_T, BAND_B);
        bandTitle(L"NFSMW Android");
        auto rows = mainRows();
        for (int i = 0; i < (int)rows.size(); ++i) {
            Rect r = rowRect(i);
            bool selected = i == row && button < 0;
            menuRow(r, rows[i].label, selected);
            floatingText(rows[i].value, valueArea(r), 30, rows[i].warn ? WARNING : WHITE);
        }
        buttons();
    }

    std::optional<EngineSnapshot> demo;  // --render progress-demo
    void drawProgress() {
        auto snapshot = demo ? *demo : engine.snapshot();
        title();
        panel({PANEL_L, PANEL_T, PANEL_R, PANEL_B}, BAND_T, BAND_B);
        bandTitle(T(S::TitleProgress));
        for (int i = 0; i < (int)snapshot.steps.size(); ++i) {
            const auto& s = snapshot.steps[i];
            Rect r = rowRect(i);
            bool current = i == snapshot.current;
            menuRow(r, s.title, current);
            // The running step shows the game's gold slider; the others say their state in words.
            if (s.state == StepState::Running) segments(valueArea(r), s.progress);
            else {
                uint32_t c = s.state == StepState::Failed ? WARNING : s.state == StepState::Waiting ? KHAKI : WHITE;
                text(T(s.state == StepState::Done ? S::StateDone : s.state == StepState::Failed ? S::StateFailed
                       : s.state == StepState::Skipped ? S::StateSkipped : S::StateWaiting), valueArea(r), 30, c, DWRITE_TEXT_ALIGNMENT_CENTER);
            }
        }
        // The running tool's last line and the time, in the panel's lower band.
        Rect band{PANEL_L + 30, PANEL_B - BAND_B, PANEL_R - 30, PANEL_B};
        std::wstring time = timeText(snapshot);
        float timeWidth = time.empty() ? 0 : textWidth(time, 22) + 30;
        text(snapshot.status, {band.l, band.t, band.r - timeWidth, band.b}, 22, KHAKI, DWRITE_TEXT_ALIGNMENT_LEADING);
        if (!time.empty()) text(time, {band.r - timeWidth, band.t, band.r, band.b}, 22, WHITE, DWRITE_TEXT_ALIGNMENT_TRAILING);
        buttons();
    }

    // ---- Dialog ---------------------------------------------------------------------------------
    // A question in the middle: the striped panel with thinner bands, the text, then the answers as
    // rows (the selected one in brackets). With release notes, a tall panel with a scrolling box.
    Rect dialogPanel;
    float dialogTextTop = 0, dialogTextHeight = 0, answersTop = 0;
    void layoutDialog() {
        std::wstring message = dialog.text; std::replace(message.begin(), message.end(), L'^', L'\n');
        auto l = layout(message, DIALOG_R - DIALOG_L - 120, 2000, 30, DWRITE_TEXT_ALIGNMENT_CENTER, true);
        DWRITE_TEXT_METRICS m{}; if (l) l->GetMetrics(&m);
        dialogTextHeight = m.height;
        float bandTop = BAND_T * .6f, bandBottom = BAND_B * .7f;
        float notes = dialog.notes.empty() ? 0.f : 520.f;
        float bar = dialog.buttons.empty() ? 90.f : 0.f;
        float inner = 36 + dialogTextHeight + (notes ? 24 + notes : 0) + bar + 30 + dialog.buttons.size() * ANSWER_H + 24;
        float h = bandTop + SEP + inner + SEP + bandBottom, top = std::max(16.f, (kH - h) / 2);
        dialogPanel = {DIALOG_L, top, DIALOG_R, top + h};
        dialogTextTop = top + bandTop + SEP + 36;
        answersTop = dialogTextTop + dialogTextHeight + (notes ? 24 + notes : 0) + bar + 30;
    }
    Rect dialogButton(int i) { layoutDialog(); return {DIALOG_L, answersTop + i * ANSWER_H, DIALOG_R, answersTop + (i + 1) * ANSWER_H}; }
    Rect notesBox() { layoutDialog(); return {DIALOG_L + 60, dialogTextTop + dialogTextHeight + 24, DIALOG_R - 60, dialogTextTop + dialogTextHeight + 24 + 520}; }
    void scrollNotes(float by) {
        if (dialog.notes.empty()) return;
        dialog.scroll = std::clamp(dialog.scroll + by, 0.f, dialog.scrollMax);
        InvalidateRect(hwnd, nullptr, FALSE);
    }

    void drawDialog() {
        fill({0, 0, kW, kH}, 0x9E000000);
        layoutDialog();
        panel(dialogPanel, BAND_T * .6f, BAND_B * .7f);
        std::wstring message = dialog.text; std::replace(message.begin(), message.end(), L'^', L'\n');
        text(message, {DIALOG_L + 60, dialogTextTop, DIALOG_R - 60, dialogTextTop + dialogTextHeight + 2}, 30, WHITE, DWRITE_TEXT_ALIGNMENT_CENTER, true);
        if (!dialog.notes.empty()) {
            Rect box = notesBox();
            fill(box, 0xFF141414);
            Rect inner{box.l + 30, box.t + 20, box.r - 50, box.b - 20};
            std::wstring notes; std::vector<DWRITE_TEXT_RANGE> headings;
            for (size_t i = 0; i < dialog.notes.size(); ++i) {
                if (dialog.notes[i] != L'\x01') { notes += dialog.notes[i]; continue; }
                size_t end = dialog.notes.find(L'\n', i);
                headings.push_back({UINT32(notes.size()), UINT32((end == std::wstring::npos ? dialog.notes.size() : end) - i - 1)});
            }
            auto l = layout(notes, inner.r - inner.l, 100000, 24, DWRITE_TEXT_ALIGNMENT_LEADING, true);
            if (l) {
                l->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                ComPtr<ID2D1SolidColorBrush> heading; target->CreateSolidColorBrush(color(ORANGE), &heading);
                for (const auto& range : headings) l->SetDrawingEffect(heading.Get(), range);
                DWRITE_TEXT_METRICS metrics{}; l->GetMetrics(&metrics);
                dialog.scrollMax = std::max(0.f, metrics.height - (inner.b - inner.t));
                dialog.scroll = std::min(dialog.scroll, dialog.scrollMax);
                brush->SetColor(color(WHITE));
                target->PushAxisAlignedClip(D2D1::RectF(inner.l, inner.t, inner.r, inner.b), D2D1_ANTIALIAS_MODE_ALIASED);
                target->DrawTextLayout(D2D1::Point2F(inner.l, inner.t - dialog.scroll), l.Get(), brush.Get());
                target->PopAxisAlignedClip();
                if (dialog.scrollMax > 0) {  // the menu's scroll bar: track, thumb and chevrons
                    float top = box.t + 40, bottom = box.b - 40, track = bottom - top;
                    float thumb = std::max(50.f, track * (inner.b - inner.t) / metrics.height);
                    float y = top + (track - thumb) * (dialog.scroll / dialog.scrollMax);
                    fill({box.r - 30, top, box.r - 18, bottom}, SCROLL_TRACK);
                    fill({box.r - 30, y, box.r - 18, y + thumb}, SCROLL);
                    vChevron(box.r - 24, box.t + 18, -1); vChevron(box.r - 24, box.b - 18, 1);
                }
            }
        }
        // The update download shows the same gold slider as the build steps.
        if (dialog.buttons.empty() && (updater.joinable() || demoUpdateBar))
            segments({DIALOG_L + 160, dialogTextTop + dialogTextHeight + 20, DIALOG_R - 160, dialogTextTop + dialogTextHeight + 90}, updateProgress);
        for (int i = 0; i < (int)dialog.buttons.size(); ++i) {
            Rect b = dialogButton(i);
            bool selected = i == dialog.selected;
            text(dialog.buttons[i], {b.l + 60, b.t, b.r - 60, b.b}, TEXT, selected ? selectedColor() : KHAKI, DWRITE_TEXT_ALIGNMENT_CENTER);
            if (selected) brackets(b);
        }
    }
    bool demoUpdateBar = false;  // --render dialog-updating

    std::wstring nextNotes;  // set just before openDialog: the next dialog shows this change list
    void openDialog(const std::wstring& message, std::vector<std::wstring> answers, int selected, std::function<void(int)> chosen) {
        dialog = {true, message, std::move(answers), selected, std::move(chosen)};
        dialog.notes = std::move(nextNotes); nextNotes.clear();
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    void choose(int index) {
        auto chosen = dialog.chosen; dialog.open = false;
        if (chosen) chosen(index);
        InvalidateRect(hwnd, nullptr, FALSE);
    }

    // ---- Actions --------------------------------------------------------------------------------
    enum Row { RowGame, RowWork, RowData, RowKey, RowIcon, RowDiagnostics, RowLossless, RowLanguage };
    // The Yes/No rows (game data in the APK, the diagnostic build) and the game's language: Enter and the
    // arrows change them in place.
    bool togglesInPlace(int i) const { return i == RowData || i == RowDiagnostics || i == RowLanguage; }
    void toggle(int i, int direction) {
        if (i == RowLanguage) stepLanguage(direction);
        else if (i == RowData) { bundle = !bundle; writeSetting(L"bundle", bundle ? L"1" : L"0"); recheck(); }
        else if (i == RowDiagnostics) { diagnostics = !diagnostics; writeSetting(L"diagnostics", diagnostics ? L"1" : L"0"); }
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    void activateRow(int i) {
        if (togglesInPlace(i)) { toggle(i, 1); return; }
        if (i == RowGame) { auto path = pickFolder(hwnd, gameDir); if (!path.empty()) { gameDir = path; writeSetting(L"game", gameDir); recheck(); } }
        else if (i == RowWork) { auto path = pickFolder(hwnd, workDir); if (!path.empty()) { workDir = path; writeSetting(L"work", workDir); recheck(); } }
        else if (i == RowKey) {
            auto open = [] { std::error_code e; fs::create_directories(keyFolder(), e); openPath(keyFolder()); };
            if (!keySaved()) open();  // nothing to back up before the first build
            else openDialog(T(S::AskKey), {T(S::ButtonBackup), T(S::ButtonOpenFolder)}, 0, [this, open](int b) {
                if (b == 0) backupKey(); else open();
            });
        }
        else if (i == RowIcon) {
            openDialog(T(S::AskIcon), {T(S::ButtonFromFile), T(S::ButtonDefaultIcon)}, icon.empty() ? 0 : 1, [this](int b) {
                if (b == 0) { auto path = pickPng(hwnd); if (!path.empty()) icon = path; }
                else icon.clear();
                writeSetting(L"icon", icon);
            });
        }
        else if (i == RowLossless) {
            // Like the folder rows: straight to the file picker; once chosen, change it or remove it.
            auto pick = [this] { auto path = pickLosslessDll(hwnd, losslessDll); if (!path.empty()) { losslessDll = path; writeSetting(L"lossless", losslessDll); } };
            if (losslessDll.empty()) pick();
            else openDialog(T(S::AskLossless), {T(S::ButtonFromFile), T(S::ButtonDelete)}, 0, [this, pick](int b) {
                if (b == 0) pick(); else { losslessDll.clear(); writeSetting(L"lossless", losslessDll); }
            });
        }
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    // A copy of the key folder's files into "NFSMW Android signing key" in a folder the player picks.
    void backupKey() {
        auto chosen = pickFolder(hwnd, std::wstring());
        if (chosen.empty()) return;
        fs::path to = fs::path(chosen) / L"NFSMW Android signing key";
        std::error_code e; fs::create_directories(to, e);
        bool ok = !e;
        for (auto& entry : fs::directory_iterator(keyFolder(), e))
            if (entry.is_regular_file(e)) ok = fs::copy_file(entry.path(), to / entry.path().filename(), fs::copy_options::overwrite_existing, e) && ok;
        ok = ok && fs::exists(to / L"nfsmw-release.jks", e) && fs::exists(to / L"nfsmw-release.password", e);
        openDialog(ok ? T(S::BackupDone) + to.wstring() : T(S::ErrorBackup), {T(S::ButtonOk)}, 0, nullptr);
    }

    bool sdkReady() const {
        std::error_code e; return fs::exists(workDir + L"\\tools\\android-sdk\\.builder-packages", e);
    }

    void startBuild() {
        std::error_code e;
        if (gameDir.empty() || !fs::exists(gameDir + L"\\speed.exe", e)) { openDialog(T(S::NeedGame), {T(S::ButtonOk)}, 0, nullptr); return; }
        auto go = [this](bool accepted) {
            BuildOptions options{gameDir, workDir, accepted, sourceRepo, sourceRef, icon, losslessDll, u2Repo,
                                 bundle, diagnostics, languageIndex() >= 0 ? gameLanguage : std::wstring()};
            screen = Progress; reported = false; button = -1; bundleBuilt = bundle;
            buildStart = stepStart = GetTickCount64(); buildEnd = 0; lastStep = -1;
            engine.start(options);
        };
        auto license = [this, go] {
            if (sdkReady()) { go(true); return; }
            openDialog(T(S::AskLicense), {T(S::ButtonAccept), T(S::ButtonCancel)}, 0, [go](int b) { if (b == 0) go(true); });
        };
        // An APK with the player's Lossless.dll is theirs alone: it says so before the build.
        if (losslessDll.empty()) license();
        else openDialog(T(S::AskLosslessWarning), {T(S::ButtonOk), T(S::ButtonCancel)}, 0, [license](int b) { if (b == 0) license(); });
    }

    void report(const EngineSnapshot& s) {
        if (s.cancelled) openDialog(T(S::Stopped), {T(S::ButtonOk)}, 0, nullptr);
        // Retry starts the same build again: the steps already done are skipped.
        else if (s.failed) openDialog(T(S::Failed) + L"^" + s.error, {T(S::ButtonRetry), T(S::ButtonShowLog), T(S::ButtonOk)}, 0,
                                      [this, s](int b) {
                                          if (b == 0) startBuild();
                                          else if (b == 1) openPath(s.logPath);
                                      });
        else openDialog(T(S::Done) + (bundleBuilt ? std::wstring() : L"^" + T(S::DoneCopyData)) +
                            (s.diagnostics ? L"^" + T(S::DoneLog) : std::wstring()), {T(S::ButtonShowApk), T(S::ButtonCleanup), T(S::ButtonOk)}, 0, [this, s](int b) {
                            if (b == 0) showInExplorer(s.apkPath);
                            else if (b == 1) askCleanup();
                        });
    }

    // Deleting the work files (gigabytes of small files) runs on its own thread; tick() shows the result.
    std::thread cleaner; std::atomic<bool> cleaning{false}; std::atomic<uint64_t> freed{0};
    void askCleanup() {
        openDialog(withValue(T(S::AskCleanup), workDir), {T(S::ButtonDelete), T(S::ButtonCancel)}, 1, [this](int b) {
            if (b != 0 || cleaning) return;
            if (cleaner.joinable()) cleaner.join();
            cleaning = true;
            openDialog(T(S::Cleaning), {}, 0, nullptr);
            cleaner = std::thread([this, dir = workDir] { freed = Engine::removeWorkFiles(dir); cleaning = false; });
        });
    }
    static std::wstring withValue(std::wstring text, const std::wstring& value) {
        size_t at = text.find(L"{}"); if (at != std::wstring::npos) text.replace(at, 2, value); return text;
    }

    // A newer builder (a builder-vX.Y.Z release), looked up once at start on its own thread.
    std::thread updateCheck; std::mutex updateMutex; ReleaseAsset newerRelease;
    std::wstring newerVersion() { std::lock_guard<std::mutex> lock(updateMutex); return newerRelease.version; }

    // Installing it: the verified download goes next to this exe as .new, the running exe is renamed
    // to .old (Windows allows that, not overwriting it), .new takes its name, and the new builder starts.
    // The next start removes the .old.
    std::thread updater; std::atomic<bool> updating{false}, updateOk{false}; std::atomic<double> updateProgress{0};
    void askUpdate() {
        if (updating || (screen == Progress && engine.snapshot().running)) return;
        ReleaseAsset release; { std::lock_guard<std::mutex> lock(updateMutex); release = newerRelease; }
        if (release.url.empty() || release.sha256.size() != 64) { openPath(releasesPage()); return; }  // nothing to verify it with
        nextNotes = tidyNotes(release.notes);
        openDialog(withValue(T(S::AskUpdate), release.version), {T(S::ButtonUpdate), T(S::ButtonCancel)}, 0, [this, release](int b) {
            if (b != 0 || updating) return;
            if (updater.joinable()) updater.join();
            updating = true; updateOk = false; updateProgress = 0;
            openDialog(withValue(T(S::Updating), L"0"), {}, 0, nullptr);
            updater = std::thread([this, release] {
                updateOk = Engine::downloadVerified(release.url, selfPath() + L".new", release.sha256, release.size,
                                                    [this](double p) { updateProgress = p; });
                updating = false;
            });
        });
    }
    static std::wstring selfPath() {
        std::wstring path(32768, L'\0');
        path.resize(GetModuleFileNameW(nullptr, path.data(), (DWORD)path.size()));
        return path;
    }
    void finishUpdate() {
        std::wstring self = selfPath(), fresh = self + L".new", old = self + L".old";
        DeleteFileW(old.c_str());
        bool ok = updateOk && MoveFileExW(self.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING);
        if (ok && !MoveFileExW(fresh.c_str(), self.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            MoveFileExW(old.c_str(), self.c_str(), MOVEFILE_REPLACE_EXISTING);  // put the running one back
            ok = false;
        }
        if (ok && (INT_PTR)ShellExecuteW(nullptr, L"open", self.c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32) {
            DestroyWindow(hwnd);
            return;
        }
        DeleteFileW(fresh.c_str());
        openDialog(T(S::ErrorUpdate), {T(S::ButtonOpenPage), T(S::ButtonOk)}, 1, [this](int b) { if (b == 0) openPath(releasesPage()); });
    }
    static bool newer(const std::wstring& a, const std::wstring& b) {  // a > b, both "X.Y.Z"
        int x[3] = {}, y[3] = {};
        swscanf_s(a.c_str(), L"%d.%d.%d", &x[0], &x[1], &x[2]); swscanf_s(b.c_str(), L"%d.%d.%d", &y[0], &y[1], &y[2]);
        return std::lexicographical_compare(y, y + 3, x, x + 3);
    }
    std::wstring releasesPage() const {
        std::wstring repo = sourceRepo;
        if (repo.size() > 4 && repo.compare(repo.size() - 4, 4, L".git") == 0) repo.resize(repo.size() - 4);
        return repo + L"/releases";
    }

    void pressButton(int i) {
        if (screen == Main) { if (i == 0) startBuild(); else askExit(); return; }
        auto s = engine.snapshot();
        if (s.running) { if (i == 0) askExit(); else openPath(s.logPath); }
        else if (!s.failed && !s.cancelled) { if (i == 0) showInExplorer(s.apkPath); else DestroyWindow(hwnd); }
        else { if (i == 0) openPath(s.logPath); else { screen = Main; InvalidateRect(hwnd, nullptr, FALSE); } }
    }

public:
    void toCanvas(int px, int py, float& x, float& y) const { x = (px - offsetX) / scale; y = (py - offsetY) / scale; }
    // The window draws through a DC render target bound to the WM_PAINT device context: on this
    // path every frame lands on screen (an HWND render target reported success and showed nothing).
    void doPaint(HDC dc) {
        if (!dcTarget) {
            auto properties = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96);
            if (FAILED(factory->CreateDCRenderTarget(&properties, &dcTarget))) return;
            dcTarget.As(&target);
            target->CreateSolidColorBrush(color(WHITE), &brush);
            target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        }
        RECT rc; GetClientRect(hwnd, &rc);
        if (FAILED(dcTarget->BindDC(dc, &rc))) return;
        draw();
    }
    void draw() {
        auto size = target->GetSize();
        scale = std::min(size.width / kW, size.height / kH);
        offsetX = (size.width - kW * scale) / 2; offsetY = (size.height - kH * scale) / 2;
        target->BeginDraw();
        target->Clear(color(BLACK));
        target->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale) * D2D1::Matrix3x2F::Translation(offsetX, offsetY));
        if (screen == Main) drawMain(); else drawProgress();
        if (dialog.open) drawDialog();
        if (target->EndDraw() == D2DERR_RECREATE_TARGET) { brush.Reset(); target.Reset(); dcTarget.Reset(); }
    }
    // --render <png> [main|readme|progress|progress-demo|dialog|...]: the same drawing into a 1600x1000
    // bitmap (checks without a screen).
    HRESULT renderToFile(const std::wstring& path, const std::wstring& what) {
        if (what == L"readme") cleanPicture = true;
        if (what == L"progress" || what == L"progress-demo") screen = Progress;
        if (what == L"progress-demo") {  // a build part-way through: done, skipped, running at 60%, running without a length, failed
            demo = engine.snapshot();
            StepState states[] = {StepState::Done, StepState::Done, StepState::Skipped, StepState::Done, StepState::Running,
                                  StepState::Running, StepState::Failed};
            for (size_t i = 0; i < demo->steps.size() && i < std::size(states); ++i) demo->steps[i].state = states[i];
            if (demo->steps.size() > 5) { demo->steps[4].progress = 0.6; demo->steps[5].progress = -1; demo->current = 4; }
            demo->running = true; demo->status = T(S::StatusD3dx);
            buildStart = stepStart = GetTickCount64() - 754000;
        }
        if (what == L"selected-button") button = 0;
        if (what == L"dialog") openDialog(T(S::AskExit), {T(S::ButtonExit), T(S::ButtonCancel)}, 1, nullptr);
        // The end-of-build dialogs and a newer builder in the title, for checking their layout.
        if (what == L"dialog-failed") openDialog(T(S::Failed) + L"^" + T(S::ErrorNoD3dx), {T(S::ButtonRetry), T(S::ButtonShowLog), T(S::ButtonOk)}, 0, nullptr);
        if (what == L"dialog-done") openDialog(T(S::Done) + L"^" + T(S::DoneCopyData), {T(S::ButtonShowApk), T(S::ButtonCleanup), T(S::ButtonOk)}, 1, nullptr);
        if (what == L"dialog-cleanup") openDialog(withValue(T(S::AskCleanup), workDir), {T(S::ButtonDelete), T(S::ButtonCancel)}, 1, nullptr);
        if (what == L"dialog-license") openDialog(T(S::AskLicense), {T(S::ButtonAccept), T(S::ButtonCancel)}, 0, nullptr);
        if (what == L"update") { std::lock_guard<std::mutex> lock(updateMutex); newerRelease.version = L"1.1.0"; }
        if (what == L"dialog-update") nextNotes = tidyNotes(
            L"## Co nowego\n\n- **Ponów** po błędzie budowania\n- Usuwanie plików roboczych po udanym budowaniu\n"
            L"- Sprawdzanie i instalacja nowej wersji buildera\n- Sterowanie padem: krzyżak, A, B i Start\n"
            L"- Pełne ścieżki folderów przesuwają się, gdy się nie mieszczą\n\n## Poprawki\n\n"
            L"- Pasek przekładu gry rośnie płynnie zamiast stać kilka minut\n- Nierozpoczęte etapy pokazują `Czekam`\n"
            L"- Klucz podpisu ma stałą nazwę folderu we wszystkich językach\n- Wersja gry i wolne miejsce sprawdzane od razu\n"
            L"- Czas budowania i szacunek końca\n- Postęp na pasku zadań Windows\n- Kopia klucza podpisu na pendrive");
        if (what == L"dialog-update") openDialog(withValue(T(S::AskUpdate), L"1.1.0"), {T(S::ButtonUpdate), T(S::ButtonCancel)}, 0, nullptr);
        if (what == L"dialog-updating") { openDialog(withValue(T(S::Updating), L"42"), {}, 0, nullptr); demoUpdateBar = true; updateProgress = 0.42; }
        ComPtr<IWICImagingFactory> wic; ComPtr<IWICBitmap> bitmap;
        HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
        if (SUCCEEDED(hr)) hr = wic->CreateBitmap(UINT(kW), UINT(kH), GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bitmap);
        if (SUCCEEDED(hr)) hr = factory->CreateWicBitmapRenderTarget(bitmap.Get(), D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96), &target);
        if (FAILED(hr)) return hr;
        target->CreateSolidColorBrush(color(WHITE), &brush);
        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        draw();
        ComPtr<IWICStream> stream; ComPtr<IWICBitmapEncoder> encoder; ComPtr<IWICBitmapFrameEncode> frame;
        hr = wic->CreateStream(&stream);
        if (SUCCEEDED(hr)) hr = stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE);
        if (SUCCEEDED(hr)) hr = wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder);
        if (SUCCEEDED(hr)) hr = encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache);
        if (SUCCEEDED(hr)) hr = encoder->CreateNewFrame(&frame, nullptr);
        if (SUCCEEDED(hr)) hr = frame->Initialize(nullptr);
        if (SUCCEEDED(hr)) hr = frame->WriteSource(bitmap.Get(), nullptr);
        if (SUCCEEDED(hr)) hr = frame->Commit();
        if (SUCCEEDED(hr)) hr = encoder->Commit();
        return hr;
    }
    // No title bar: what is not a control (rows, buttons, dialog answers) drags the window.
    bool interactive(int px, int py) {
        float x, y; toCanvas(px, py, x, y);
        if (dialog.open) {
            for (int i = 0; i < (int)dialog.buttons.size(); ++i) if (dialogButton(i).hit(x, y)) return true;
            return !dialog.notes.empty() && notesBox().hit(x, y);
        }
        for (const auto& b : buttonRects()) if (b.hit(x, y)) return true;
        if (steamHit(x, y)) return true;
        if (hasUpdate() && kTitle.hit(x, y)) return true;
        if (screen == Main)
            for (int i = 0; i < (int)mainRows().size(); ++i) if (rowRect(i).hit(x, y)) return true;
        return false;
    }
    void wheel(int delta) { scrollNotes(-delta / float(WHEEL_DELTA) * 90.f); }
    bool hasUpdate() { return !newerVersion().empty(); }
    void leave() { if (button != -1) { button = -1; InvalidateRect(hwnd, nullptr, FALSE); } }
    void doMouse(int px, int py, bool click) {
        float x, y; toCanvas(px, py, x, y);
        if (dialog.open) {
            for (int i = 0; i < (int)dialog.buttons.size(); ++i)
                if (dialogButton(i).hit(x, y)) { dialog.selected = i; if (click) choose(i); }
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
        int hover = -1;
        auto rects = buttonRects();
        for (int i = 0; i < (int)rects.size(); ++i) if (rects[i].hit(x, y)) hover = i;
        if (steamHit(x, y)) hover = 2;
        if (hover != button) { button = hover; InvalidateRect(hwnd, nullptr, FALSE); }
        if (click && hover == 2) { openPath(kLosslessStorePage); return; }
        if (click && hover >= 0) { pressButton(hover); return; }
        if (click && hasUpdate() && kTitle.hit(x, y)) { askUpdate(); return; }
        if (screen != Main) return;
        auto rows = mainRows();
        for (int i = 0; i < (int)rows.size(); ++i) {
            if (!rowRect(i).hit(x, y)) continue;
            if (i != row) { row = i; InvalidateRect(hwnd, nullptr, FALSE); }
            if (click) activateRow(i);
            return;
        }
    }
    void doKey(WPARAM vk) {
        if (dialog.open) {
            int n = (int)dialog.buttons.size();
            if (n == 0) return;
            if (!dialog.notes.empty() && (vk == VK_PRIOR || vk == VK_NEXT)) { scrollNotes(vk == VK_PRIOR ? -400.f : 400.f); return; }
            if (vk == VK_UP || vk == VK_LEFT) dialog.selected = (dialog.selected + n - 1) % n;
            else if (vk == VK_DOWN || vk == VK_RIGHT || vk == VK_TAB) dialog.selected = (dialog.selected + 1) % n;
            else if (vk == VK_RETURN || vk == VK_SPACE) { choose(dialog.selected); return; }
            else if (vk == VK_ESCAPE) { choose(n - 1); return; }
            InvalidateRect(hwnd, nullptr, FALSE);
            return;
        }
        // The buttons' key caps: 1 and 2 press them, as in the game's menu.
        if (vk == L'1' || vk == L'2' || vk == VK_NUMPAD1 || vk == VK_NUMPAD2) { pressButton(vk == L'1' || vk == VK_NUMPAD1 ? 0 : 1); return; }
        if (vk == VK_ESCAPE) {
            if (screen == Progress && !engine.snapshot().running) { screen = Main; InvalidateRect(hwnd, nullptr, FALSE); }
            else askExit();
            return;
        }
        if (screen != Main) return;
        int n = (int)mainRows().size();
        if (vk == VK_UP) row = (row + n - 1) % n;
        else if (vk == VK_DOWN) row = (row + 1) % n;
        else if ((vk == VK_LEFT || vk == VK_RIGHT) && togglesInPlace(row)) toggle(row, vk == VK_LEFT ? -1 : 1);
        else if (vk == VK_RETURN) activateRow(row);
        else if (vk == L'B' || vk == VK_F5) startBuild();
        button = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
    }
};

App* app = nullptr;

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps); app->doPaint(dc); EndPaint(hwnd, &ps); return 0; }
        case WM_SIZE: InvalidateRect(hwnd, nullptr, FALSE); return 0;
        case WM_MOUSEMOVE: app->doMouse(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), false); return 0;
        case WM_LBUTTONUP: app->doMouse(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), true); return 0;
        case WM_KEYDOWN: app->doKey(wParam); return 0;
        case WM_MOUSEWHEEL: app->wheel(GET_WHEEL_DELTA_WPARAM(wParam)); return 0;
        case WM_TIMER: app->tick(); return 0;
        case WM_INPUT: app->rawInput(HRAWINPUT(lParam)); break;  // DefWindowProc still frees the input
        case WM_INPUT_DEVICE_CHANGE: if (wParam == GIDC_REMOVAL) app->forgetRawPad(HANDLE(lParam)); return 0;
        case WM_CLOSE: app->askExit(); return 0;
        case WM_NCHITTEST: {
            POINT p{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)}; ScreenToClient(hwnd, &p);
            return app->interactive(p.x, p.y) ? HTCLIENT : HTCAPTION;
        }
        case WM_NCMOUSEMOVE: app->leave(); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

std::wstring argument(int argc, wchar_t** argv, const wchar_t* name) {
    for (int i = 1; i + 1 < argc; ++i) if (!wcscmp(argv[i], name)) return argv[i + 1];
    return {};
}
bool flag(int argc, wchar_t** argv, const wchar_t* name) {
    for (int i = 1; i < argc; ++i) if (!wcscmp(argv[i], name)) return true;
    return false;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    {
        std::wstring self(32768, L'\0');
        self.resize(GetModuleFileNameW(nullptr, self.data(), (DWORD)self.size()));
        DeleteFileW((self + L".old").c_str());
    }
    int argc = 0; wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::wstring repo = argument(argc, argv, L"--source"), ref = argument(argc, argv, L"--ref"), u2 = argument(argc, argv, L"--u2-source");

    // Unattended: --headless --game <dir> --work <dir> --accept-sdk-license [--icon <png>] [--lossless <dll>]
    // [--source <git> --ref <commit>] [--u2-source <git>].
    if (flag(argc, argv, L"--headless")) {
        Engine engine;
        BuildOptions options{argument(argc, argv, L"--game"), argument(argc, argv, L"--work"), flag(argc, argv, L"--accept-sdk-license"),
                             repo.empty() ? BUILDER_SOURCE_REPO : repo, ref.empty() ? BUILDER_SOURCE_REF : ref,
                             argument(argc, argv, L"--icon"), argument(argc, argv, L"--lossless"), u2,
                             flag(argc, argv, L"--bundle-data"), flag(argc, argv, L"--diagnostics"), argument(argc, argv, L"--language")};
        engine.start(options);
        EngineSnapshot s;
        do { Sleep(500); s = engine.snapshot(); } while (!s.finished);
        return s.failed || s.cancelled ? 1 : 0;
    }

    App instanceApp; app = &instanceApp;
    if (!repo.empty()) app->sourceRepo = repo;
    if (!ref.empty()) app->sourceRef = ref;
    app->u2Repo = u2;
    app->init();
    std::wstring render = argument(argc, argv, L"--render");
    if (!render.empty()) {
        std::wstring what = argc > 3 ? argv[argc - 1] : L"main";
        return FAILED(app->renderToFile(render, what)) ? 2 : 0;
    }

    app->checkForUpdate();
    WNDCLASSEXW wc{sizeof wc};
    wc.lpfnWndProc = windowProc; wc.hInstance = instance; wc.lpszClassName = L"NFSMWAndroidBuilder";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    RegisterClassExW(&wc);
    RECT area; SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    int aw = area.right - area.left, ah = area.bottom - area.top;
    int h = int(ah * 0.8), w = h * 16 / 10;
    if (w > aw * 9 / 10) { w = aw * 9 / 10; h = w * 10 / 16; }
    app->hwnd = CreateWindowExW(0, wc.lpszClassName, L"NFSMW Android Builder", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                                area.left + (aw - w) / 2, area.top + (ah - h) / 2, w, h, nullptr, nullptr, instance, nullptr);
    ShowWindow(app->hwnd, show);
    app->registerRawPads();
    SetTimer(app->hwnd, 1, 33, nullptr);  // about 30 repaints a second: the pulse, the bars, floating paths
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    app->engine.cancel();
    LocalFree(argv);
    return 0;
}
