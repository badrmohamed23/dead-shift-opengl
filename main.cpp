#define NOMINMAX
#include "Audio.h"
#include "Game.h"
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstring>
#include <memory>
#include <algorithm>

namespace {
constexpr int width = 1000, height = 558;
constexpr RECT menuButton(int top) { return {381, top, 619, top + 49}; }
constexpr RECT action = menuButton(310);
constexpr RECT soundButton = menuButton(371);
constexpr RECT helpButton = menuButton(432);
Audio audio;
bool playing = false;
ward::Game game;
DWORD lastUpdate = 0;
constexpr int sceneHeight = 471;
enum class Hover { None, Start, Sound, Help, Back };
Hover hovering = Hover::None;
enum class Panel { Menu, Sound, Help };
Panel panel = Panel::Menu;
constexpr RECT backgroundSlider = {320, 231, 651, 261};
constexpr RECT gameSlider = {320, 334, 651, 364};
int* draggedLevel = nullptr;
std::unique_ptr<Gdiplus::Bitmap> corridor;

IStream* loadCorridor(HINSTANCE instance) {
    HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    if (!resource) return nullptr;
    const DWORD bytes = SizeofResource(instance, resource);
    const void* pixels = LockResource(LoadResource(instance, resource));
    if (!pixels || !bytes) return nullptr;
    HGLOBAL copy = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!copy) return nullptr;
    void* destination = GlobalLock(copy);
    if (!destination) {
        GlobalFree(copy);
        return nullptr;
    }
    std::memcpy(destination, pixels, bytes);
    GlobalUnlock(copy);
    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(copy, TRUE, &stream))) {
        GlobalFree(copy);
        return nullptr;
    }
    corridor.reset(Gdiplus::Bitmap::FromStream(stream));
    return stream;
}
DWORD lastStep = 0;

void fill(HDC dc, RECT box, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &box, brush);
    DeleteObject(brush);
}

void line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int size = 1) {
    HPEN pen = CreatePen(PS_SOLID, size, color);
    auto old = SelectObject(dc, pen);
    MoveToEx(dc, x1, y1, nullptr);
    LineTo(dc, x2, y2);
    SelectObject(dc, old);
    DeleteObject(pen);
}

void label(HDC dc, const wchar_t* text, RECT box, int size, COLORREF color,
           const wchar_t* face = L"Consolas", UINT align = DT_CENTER) {
    HFONT font = CreateFontW(-size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, 0, face);
    auto old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text, -1, &box, align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);
    DeleteObject(font);
}

void button(HDC dc, RECT box, const wchar_t* text, Hover target, COLORREF accent, COLORREF bone) {
    const bool active = hovering == target;
    fill(dc, box, active ? bone : accent);
    fill(dc, {box.left + 1, box.top + 1, box.right - 1, box.bottom - 1},
         active ? RGB(59, 32, 29) : RGB(20, 16, 16));
    label(dc, text, box, 21, bone);
}

void slider(HDC dc, RECT box, const wchar_t* name, int value, COLORREF accent, COLORREF bone) {
    label(dc, name, {box.left, box.top - 34, box.right, box.top}, 19, bone, L"Consolas", DT_LEFT);
    const int y = (box.top + box.bottom) / 2;
    const int x = box.left + (box.right - 1 - box.left) * value / 100;
    fill(dc, {box.left, y - 2, box.right, y + 2}, RGB(78, 60, 57));
    fill(dc, {box.left, y - 2, x + 1, y + 2}, accent);
    fill(dc, {x - 4, y - 10, x + 5, y + 10}, bone);
    wchar_t number[8];
    wsprintfW(number, L"%d", value);
    label(dc, number, {box.right + 14, box.top, box.right + 56, box.bottom}, 17, bone);
}

void frame(HDC dc) {
    const COLORREF accent = game.horror && playing ? RGB(220, 93, 78) : RGB(182, 127, 113);
    const COLORREF bone = RGB(247, 222, 211);
    if (playing) {
        fill(dc, {0, sceneHeight, width, height}, RGB(21, 15, 16));
        const wchar_t* place = game.room ? L"MORGUE WARD" : L"TRIAGE LOBBY";
        label(dc, place, {22, 473, 210, 500}, 16, bone, L"Consolas", DT_LEFT);
        label(dc, game.horror ? L"HORROR MODE" : L"PRESS H FOR HORROR",
              {22, 501, 210, 531}, 14, accent, L"Consolas", DT_LEFT);
        const wchar_t* cameras[] = {L"[1] TOP", L"[2] FRONT", L"[3] SIDE", L"[4] PERSPECTIVE"};
        for (int i = 0; i < 4; ++i) {
            RECT box = {222 + i * 133, 504, 348 + i * 133, 535};
            const bool selected = (i == 3 && game.view == 0) || i + 1 == game.view;
            fill(dc, box, selected ? accent : RGB(73, 53, 52));
            fill(dc, {box.left + 1, box.top + 1, box.right - 1, box.bottom - 1}, RGB(24, 18, 18));
            label(dc, cameras[i], box, 13, bone);
        }
        int total = 0;
        for (int bit = 0; bit < 4; ++bit) total += (game.inspected >> bit) & 1;
        wchar_t objective[80];
        wsprintfW(objective, L"Inspect hospital equipment  %d / 4", total);
        const wchar_t* message = total == 4 ? L"SHIFT COMPLETE  /  ESC TO RETURN" : objective;
        if (game.focus >= 0) message = L"Examining equipment...";
        else if (total < 4 && game.target() >= 0) message = L"[E] Inspect equipment";
        label(dc, message, {212, 473, 753, 499}, 16, bone);
        label(dc, L"[TAB] SWITCH ROOM", {767, 476, 977, 501}, 15, bone, L"Consolas", DT_RIGHT);
        label(dc, L"[ESC] TITLE", {767, 505, 977, 533}, 14, accent, L"Consolas", DT_RIGHT);
        return;
    }
    fill(dc, {0, 0, width, height}, RGB(12, 9, 9));
    if (corridor && corridor->GetLastStatus() == Gdiplus::Ok) {
        Gdiplus::Graphics graphics(dc);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.DrawImage(corridor.get(), 0, 0, width, height);
    }
    for (int x : {17, width - 17}) {
        for (int y : {17, height - 17}) {
            line(dc, x, y, x + (x == 17 ? 25 : -25), y, accent);
            line(dc, x, y, x, y + (y == 17 ? 25 : -25), accent);
        }
    }

    if (panel == Panel::Sound) {
        fill(dc, {262, 95, 738, 495}, accent);
        fill(dc, {263, 96, 737, 494}, RGB(23, 16, 16));
        label(dc, L"Sound", {280, 111, 720, 173}, 40, bone, L"Georgia");
        slider(dc, backgroundSlider, L"Background Sound", audio.backgroundLevel, accent, bone);
        slider(dc, gameSlider, L"Game Sound", audio.gameLevel, accent, bone);
        if (audio.hasRecordedAmbience()) {
            label(dc, L"Horror bells 11x.wav / klankbeeld / Freesound / CC BY 4.0",
                  {266, 365, 734, 388}, 14, bone);
        }
        label(dc, audio.muted ? L"Master sound muted [M]" : L"Master sound on [M]",
              {285, 381, 715, 417}, 15, accent);
        button(dc, helpButton, L"BACK  [ESC]", Hover::Back, accent, bone);
        return;
    }

    if (panel == Panel::Help) {
        fill(dc, {262, 95, 738, 495}, accent);
        fill(dc, {263, 96, 737, 494}, RGB(23, 16, 16));
        label(dc, L"How to Play", {280, 111, 720, 173}, 40, bone, L"Georgia");
        label(dc, L"HOSPITAL CONTROLS", {280, 175, 720, 204}, 15, accent);
        const wchar_t* keys[] = {L"WASD", L"Arrows", L"E", L"Tab", L"1 / 2 / 3 / 4", L"H / M", L"Esc"};
        const wchar_t* effects[] = {
            L"Walk", L"Look around", L"Inspect nearby equipment", L"Switch hospital rooms",
            L"Top / Front / Side / Perspective", L"Horror mode / Sound mute", L"Return to title"
        };
        for (int i = 0; i < 7; ++i) {
            const int y = 211 + i * 28;
            label(dc, keys[i], {291, y, 416, y + 24}, 15, accent, L"Consolas", DT_LEFT);
            label(dc, effects[i], {420, y, 731, y + 24}, 15, bone, L"Consolas", DT_LEFT);
        }
        button(dc, helpButton, L"BACK  [ESC]", Hover::Back, accent, bone);
        return;
    }

    label(dc, L"THE HOSPITAL IS CLOSED", {220, 167, 780, 200}, 17, bone);
    label(dc, L"Dead Shift", {162, 203, 842, 310}, 74, RGB(24, 11, 10), L"Georgia");
    label(dc, L"Dead Shift", {160, 200, 840, 307}, 74, bone, L"Georgia");
    button(dc, action, L"START GAME", Hover::Start, accent, bone);
    button(dc, soundButton, L"Sound", Hover::Sound, accent, bone);
    button(dc, helpButton, L"HOW TO PLAY", Hover::Help, accent, bone);
    label(dc, L"Press Enter", {350, 504, 650, 543}, 22, bone, L"Georgia");
}

POINT canvasPoint(HWND window, LPARAM position) {
    RECT client;
    GetClientRect(window, &client);
    return {GET_X_LPARAM(position) * width / std::max(1L, client.right),
            GET_Y_LPARAM(position) * height / std::max(1L, client.bottom)};
}

void adjustVolume(HWND window, POINT point) {
    const RECT& box = draggedLevel == &audio.backgroundLevel ? backgroundSlider : gameSlider;
    const int span = box.right - box.left - 1;
    const int offset = std::max(0, std::min(span, int(point.x - box.left)));
    *draggedLevel = (offset * 100 + span / 2) / span;
    InvalidateRect(window, nullptr, FALSE);
}

void start(HWND window) {
    if (!game.surface) {
        RECT client;
        GetClientRect(window, &client);
        HWND surface = CreateWindowExW(0, L"DeadShiftScene", nullptr, WS_CHILD,
            0, 0, client.right, client.bottom * sceneHeight / height,
            window, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (!surface || !game.initialize(surface)) {
            game.close();
            if (surface) DestroyWindow(surface);
            game.surface = nullptr;
            MessageBoxW(window, L"Dead Shift needs a working OpenGL 3.3 core graphics driver.",
                        L"Dead Shift", MB_OK | MB_ICONERROR);
            return;
        }
    }
    game.reset();
    playing = true;
    lastUpdate = GetTickCount();
    ShowWindow(game.surface, SW_SHOWNA);
    game.render();
    audio.play(Audio::Enter);
}

void selectView(int index) {
    if (index == 4) {
        if (game.view == 0) game.overShoulder = !game.overShoulder;
        game.view = 0;
    } else {
        game.view = index;
    }
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM key, LPARAM data) {
    switch (message) {
    case WM_CREATE:
        audio.open();
        SetTimer(window, 1, 15, nullptr);
        return 0;
    case WM_TIMER:
        if (playing) {
            const DWORD now = GetTickCount();
            const auto before = game.player;
            game.tick(GetForegroundWindow() == window ? std::min(.05f, (now - lastUpdate) / 1000.f) : 0);
            lastUpdate = now;
            const auto movement = game.player - before;
            if (ward::dot(movement, movement) > .000001f && now - lastStep >= 440) {
                lastStep = now;
                audio.play(Audio::Step);
            }
            game.render();
            RECT client;
            GetClientRect(window, &client);
            client.top = client.bottom * sceneHeight / height;
            InvalidateRect(window, &client, FALSE);
        }
        audio.update();
        return 0;
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT tracking = {sizeof(tracking), TME_LEAVE, window, 0};
        TrackMouseEvent(&tracking);
        const POINT point = canvasPoint(window, data);
        if (draggedLevel) {
            adjustVolume(window, point);
            return 0;
        }
        Hover hovered = Hover::None;
        if (panel != Panel::Menu) {
            if (PtInRect(&helpButton, point)) hovered = Hover::Back;
        } else if (!playing) {
            if (PtInRect(&action, point)) hovered = Hover::Start;
            if (PtInRect(&soundButton, point)) hovered = Hover::Sound;
            if (PtInRect(&helpButton, point)) hovered = Hover::Help;
        }
        if (hovered != hovering) {
            hovering = hovered;
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        hovering = Hover::None;
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN: {
        if (panel != Panel::Sound) return 0;
        const POINT point = canvasPoint(window, data);
        if (PtInRect(&backgroundSlider, point)) draggedLevel = &audio.backgroundLevel;
        if (PtInRect(&gameSlider, point)) draggedLevel = &audio.gameLevel;
        if (draggedLevel) {
            SetCapture(window);
            adjustVolume(window, point);
        }
        return 0;
    }
    case WM_CAPTURECHANGED:
        draggedLevel = nullptr;
        return 0;
    case WM_LBUTTONUP: {
        const POINT point = canvasPoint(window, data);
        if (draggedLevel) {
            adjustVolume(window, point);
            ReleaseCapture();
            return 0;
        }
        if (playing) {
            for (int i = 0; i < 4; ++i) {
                RECT box = {222 + i * 133, 504, 348 + i * 133, 535};
                if (PtInRect(&box, point)) selectView(i + 1);
            }
        } else if (panel != Panel::Menu) {
            if (PtInRect(&helpButton, point)) {
                panel = Panel::Menu;
                hovering = Hover::Help;
            }
        } else if (!playing) {
            if (PtInRect(&soundButton, point)) {
                panel = Panel::Sound;
                hovering = Hover::None;
            }
            if (PtInRect(&helpButton, point)) {
                panel = Panel::Help;
                hovering = Hover::Back;
            }
            if (PtInRect(&action, point)) start(window);
        }
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    }
    case WM_KILLFOCUS:
        game.keys.fill(false);
        return 0;
    case WM_KEYUP:
        if (key < game.keys.size()) game.keys[key] = false;
        return 0;
    case WM_KEYDOWN:
        if (playing && key < game.keys.size()) game.keys[key] = true;
        if (data & (1L << 30)) return 0;
        if (key == 'M') audio.muted = !audio.muted;
        if (panel != Panel::Menu) {
            if (key == VK_ESCAPE || (panel == Panel::Help && key == VK_F1)) {
                if (draggedLevel) ReleaseCapture();
                panel = Panel::Menu;
                hovering = Hover::None;
            }
        } else if (!playing && key == VK_F1) {
            panel = Panel::Help;
            hovering = Hover::None;
        } else if (!playing && key == VK_RETURN) {
            start(window);
        } else if (playing) {
            if (key == VK_ESCAPE) {
                playing = false;
                ShowWindow(game.surface, SW_HIDE);
            }
            if (key == 'E' && game.inspect()) audio.play(Audio::Inspect);
            if (key == 'H') {
                game.horror = !game.horror;
                if (game.horror) audio.play(Audio::Horror);
            }
            if (key == VK_TAB) {
                game.room = 1 - game.room;
                game.spawn();
                audio.play(Audio::SwitchRoom);
            }
            if (key >= '1' && key <= '4') selectView(int(key - '0'));
        }
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC target = BeginPaint(window, &paint);
        RECT client;
        GetClientRect(window, &client);
        HDC buffer = CreateCompatibleDC(target);
        HBITMAP bitmap = CreateCompatibleBitmap(target, width, height);
        auto old = SelectObject(buffer, bitmap);
        frame(buffer);
        SetStretchBltMode(target, HALFTONE);
        StretchBlt(target, 0, 0, client.right, client.bottom, buffer, 0, 0, width, height, SRCCOPY);
        SelectObject(buffer, old);
        DeleteObject(bitmap);
        DeleteDC(buffer);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(window, 1);
        game.close();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, key, data);
}
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    WNDCLASSW type = {};
    type.lpfnWndProc = windowProc;
    type.hInstance = instance;
    type.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    type.lpszClassName = L"DeadShiftPreview";
    if (!RegisterClassW(&type)) return 1;
    type.style = CS_OWNDC;
    type.lpfnWndProc = DefWindowProcW;
    type.lpszClassName = L"DeadShiftScene";
    if (!RegisterClassW(&type)) return 1;
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT bounds = {0, 0, width, height};
    AdjustWindowRect(&bounds, style, FALSE);
    HWND window = CreateWindowExW(0, L"DeadShiftPreview", L"Dead Shift", style,
                                  CW_USEDEFAULT, CW_USEDEFAULT,
                                  bounds.right - bounds.left, bounds.bottom - bounds.top,
                                  nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    ULONG_PTR graphicsToken = 0;
    Gdiplus::GdiplusStartupInput graphicsOptions;
    IStream* imageStream = nullptr;
    if (Gdiplus::GdiplusStartup(&graphicsToken, &graphicsOptions, nullptr) == Gdiplus::Ok) {
        imageStream = loadCorridor(instance);
    }
    ShowWindow(window, show);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    corridor.reset();
    if (imageStream) imageStream->Release();
    if (graphicsToken) Gdiplus::GdiplusShutdown(graphicsToken);
    return 0;
}
