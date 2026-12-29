// Map data and all drawing code
#ifndef BUS_GRAPHICS_H
#define BUS_GRAPHICS_H

// Graphics using the built-in Windows GDI (no extra library needed)
#include <windows.h>
#include <cstdlib>

enum { BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHTGRAY, DARKGRAY,
       LIGHTBLUE, LIGHTGREEN, LIGHTCYAN, LIGHTRED, LIGHTMAGENTA, YELLOW, WHITE };
enum { SANS_SERIF_FONT, HORIZ_DIR = 0, SOLID_LINE = 0, SOLID_FILL = 1,
       NORM_WIDTH = 1, THICK_WIDTH = 3 };

HWND g_win; HDC g_dc; int g_w, g_h, g_mx, g_my;
bool g_click = false;
int g_color = WHITE, g_fill = WHITE, g_bk = BLACK, g_width = 1, g_font = 1;

COLORREF rgb(int c) {
    static const COLORREF p[16] = {
        RGB(0,0,0), RGB(0,0,170), RGB(0,140,0), RGB(0,170,170), RGB(200,0,0),
        RGB(170,0,170), RGB(170,85,0), RGB(190,190,190), RGB(100,100,100),
        RGB(90,150,255), RGB(85,255,85), RGB(150,255,255), RGB(255,100,100),
        RGB(255,100,255), RGB(255,255,85), RGB(255,255,255) };
    return p[c];
}

LRESULT CALLBACK winProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_LBUTTONDOWN) {
        g_click = true;
        g_mx = (short)LOWORD(lp); g_my = (short)HIWORD(lp);
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        BitBlt(dc, 0, 0, g_w, g_h, g_dc, 0, 0, SRCCOPY);
        EndPaint(h, &ps);
        return 0;
    }
    if (msg == WM_DESTROY) exit(0);
    return DefWindowProcA(h, msg, wp, lp);
}

void pump() {
    MSG m;
    while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
}

void initwindow(int w, int h, const char* title, int left, int top, bool) {
    g_w = w; g_h = h;
    WNDCLASSA wc = {};
    wc.lpfnWndProc = winProc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "BusWindow";
    RegisterClassA(&wc);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = { 0, 0, w, h };
    AdjustWindowRect(&r, style, FALSE);
    g_win = CreateWindowA("BusWindow", title, style, left, top,
                          r.right - r.left, r.bottom - r.top,
                          NULL, NULL, wc.hInstance, NULL);
    HDC dc = GetDC(g_win);
    g_dc = CreateCompatibleDC(dc);
    SelectObject(g_dc, CreateCompatibleBitmap(dc, w, h));
    ReleaseDC(g_win, dc);
    ShowWindow(g_win, SW_SHOW);
    pump();
}

void setcolor(int c) { g_color = c; }
void setbkcolor(int c) { g_bk = c; }
void setfillstyle(int, int c) { g_fill = c; }
void setlinestyle(int, int, int width) { g_width = width; }
void settextstyle(int, int, int size) { g_font = size; }

void line(int x1, int y1, int x2, int y2) {
    HPEN pen = CreatePen(PS_SOLID, g_width, rgb(g_color));
    HGDIOBJ old = SelectObject(g_dc, pen);
    MoveToEx(g_dc, x1, y1, NULL);
    LineTo(g_dc, x2, y2);
    SelectObject(g_dc, old);
    DeleteObject(pen);
}

void bar(int l, int t, int r, int b) {
    RECT rc = { l, t, r, b };
    HBRUSH br = CreateSolidBrush(rgb(g_fill));
    FillRect(g_dc, &rc, br);
    DeleteObject(br);
}

void rectangle(int l, int t, int r, int b) {
    line(l, t, r, t); line(r, t, r, b); line(r, b, l, b); line(l, b, l, t);
}

void fillellipse(int x, int y, int rx, int ry) {
    HPEN pen = CreatePen(PS_SOLID, 1, rgb(g_color));
    HBRUSH br = CreateSolidBrush(rgb(g_fill));
    HGDIOBJ op = SelectObject(g_dc, pen), ob = SelectObject(g_dc, br);
    Ellipse(g_dc, x - rx, y - ry, x + rx, y + ry);
    SelectObject(g_dc, op); SelectObject(g_dc, ob);
    DeleteObject(pen); DeleteObject(br);
}

void outtextxy(int x, int y, const char* s) {
    HFONT f = CreateFontA(g_font > 1 ? 32 : 18, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                          DEFAULT_CHARSET, 0, 0, 0, 0, "Arial");
    HGDIOBJ old = SelectObject(g_dc, f);
    SetTextColor(g_dc, rgb(g_color));
    SetBkColor(g_dc, rgb(g_bk));
    TextOutA(g_dc, x, y, s, lstrlenA(s));
    SelectObject(g_dc, old);
    DeleteObject(f);
}

void cleardevice() {
    RECT rc = { 0, 0, g_w, g_h };
    FillRect(g_dc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
}

void swapbuffers() { InvalidateRect(g_win, NULL, FALSE); UpdateWindow(g_win); }
void delay(int ms) { pump(); Sleep(ms); }
bool ismouseclick(int) { pump(); return g_click; }
void getmouseclick(int, int& x, int& y) { x = g_mx; y = g_my; g_click = false; }
void closegraph() { DeleteDC(g_dc); }
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
using namespace std;

const int N = 10, INF = 1000000000;

struct Stop { const char* name; int x, y; };
struct Road { int a, b, km, fare, mins; };
enum Mode { CHEAPEST = 0, SHORTEST = 1, FASTEST = 2, NONE = -1 };

const Stop stops[N] = {
    {"Central", 90, 300},  {"Airport", 200, 110}, {"Market", 230, 290},
    {"College", 180, 490}, {"Museum", 370, 180},  {"Hospital", 390, 380},
    {"Tech Park", 510, 90},{"Stadium", 520, 500}, {"Lake View", 560, 280},
    {"Terminal", 660, 390}
};

// from, to, distance (km), fare (Rs), time (min)
const Road roads[] = {
    {0,1,9,30,14}, {0,2,6,12,18}, {0,3,8,15,20}, {1,4,7,25,10},
    {1,6,14,60,15},{2,4,6,10,17}, {2,5,7,14,19}, {3,5,9,16,24},
    {3,7,13,22,30},{4,6,6,20,9},  {4,8,8,18,16}, {5,8,7,12,18},
    {5,7,6,11,15}, {6,8,8,35,10}, {7,9,7,13,16}, {8,9,5,15,8}
};
const int M = sizeof(roads) / sizeof(roads[0]);

int findRoad(int a, int b) {
    for (int i = 0; i < M; i++)
        if ((roads[i].a == a && roads[i].b == b) || (roads[i].a == b && roads[i].b == a))
            return i;
    return -1;
}

void text(int x, int y, const char* s, int color, int size = 1) {
    setcolor(color);
    setbkcolor(BLACK);
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, size);
    outtextxy(x, y, const_cast<char*>(s));
}

void button(int y, const char* label, bool active) {
    setfillstyle(SOLID_FILL, active ? GREEN : BLUE);
    bar(750, y, 970, y + 40);
    setcolor(WHITE);
    rectangle(750, y, 970, y + 40);
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 1);
    setbkcolor(active ? GREEN : BLUE);
    outtextxy(765, y + 10, const_cast<char*>(label));
}

void drawBus(int x, int y) {
    setfillstyle(SOLID_FILL, YELLOW);
    bar(x - 18, y - 12, x + 18, y + 8);
    setfillstyle(SOLID_FILL, LIGHTBLUE);
    for (int i = 0; i < 3; i++) bar(x - 14 + i * 11, y - 8, x - 6 + i * 11, y - 1);
    setcolor(WHITE);
    setfillstyle(SOLID_FILL, DARKGRAY);
    fillellipse(x - 10, y + 9, 4, 4);
    fillellipse(x + 10, y + 9, 4, 4);
}

void drawScreen(int src, int dst, int mode, const vector<int>& path) {
    cleardevice();
    char s[100];
    text(20, 15, "BUS SERVICE SYSTEM", YELLOW, 3);

    // All roads
    setlinestyle(SOLID_LINE, 0, NORM_WIDTH);
    for (int i = 0; i < M; i++) {
        Stop a = stops[roads[i].a], b = stops[roads[i].b];
        setcolor(DARKGRAY);
        line(a.x, a.y, b.x, b.y);
    }
    // Chosen route
    setlinestyle(SOLID_LINE, 0, THICK_WIDTH);
    setcolor(LIGHTGREEN);
    for (size_t i = 1; i < path.size(); i++)
        line(stops[path[i-1]].x, stops[path[i-1]].y, stops[path[i]].x, stops[path[i]].y);
    setlinestyle(SOLID_LINE, 0, NORM_WIDTH);

    // Road labels for the current preference
    for (int i = 0; i < M; i++) {
        Stop a = stops[roads[i].a], b = stops[roads[i].b];
        if (mode == CHEAPEST)     sprintf(s, "Rs%d", roads[i].fare);
        else if (mode == FASTEST) sprintf(s, "%dm", roads[i].mins);
        else                      sprintf(s, "%dkm", roads[i].km);
        text((a.x + b.x) / 2 - 10, (a.y + b.y) / 2 - 8, s, LIGHTGRAY);
    }

    // Stops
    for (int i = 0; i < N; i++) {
        int c = i == src ? GREEN : i == dst ? RED : CYAN;
        setcolor(WHITE);
        setfillstyle(SOLID_FILL, c);
        fillellipse(stops[i].x, stops[i].y, 12, 12);
        text(stops[i].x - 30, stops[i].y + 16, stops[i].name, WHITE);
    }

    // Side panel
    setcolor(WHITE);
    line(720, 0, 720, 650);
    sprintf(s, "From: %s", src < 0 ? "(click a stop)" : stops[src].name);
    text(740, 30, s, LIGHTGREEN);
    sprintf(s, "To:   %s", dst < 0 ? "(click a stop)" : stops[dst].name);
    text(740, 60, s, LIGHTRED);
    button(110, "Minimum Cost", mode == CHEAPEST);
    button(160, "Minimum Distance", mode == SHORTEST);
    button(210, "Minimum Time", mode == FASTEST);
    button(260, "Reset", false);
    button(310, "Exit", false);

    // Trip summary and route
    if (!path.empty()) {
        int km = 0, fare = 0, mins = 0;
        for (size_t i = 1; i < path.size(); i++) {
            const Road& r = roads[findRoad(path[i-1], path[i])];
            km += r.km; fare += r.fare; mins += r.mins;
        }
        sprintf(s, "Fare: Rs %d", fare);       text(750, 375, s, YELLOW);
        sprintf(s, "Distance: %d km", km);     text(750, 400, s, YELLOW);
        sprintf(s, "Time: %d min", mins);      text(750, 425, s, YELLOW);
        text(750, 465, "Route:", WHITE);
        for (size_t i = 0; i < path.size(); i++) {
            sprintf(s, "%d. %s", (int)i + 1, stops[path[i]].name);
            text(765, 490 + (int)i * 20, s, LIGHTCYAN);
        }
    }
}

// Moves the bus along the route. A click skips the animation.
void animate(int src, int dst, int mode, const vector<int>& path) {
    for (size_t i = 1; i < path.size(); i++) {
        Stop a = stops[path[i-1]], b = stops[path[i]];
        int steps = (int)(hypot((double)(b.x - a.x), (double)(b.y - a.y)) / 4) + 1;
        for (int t = 0; t <= steps; t++) {
            if (ismouseclick(WM_LBUTTONDOWN)) return;
            drawScreen(src, dst, mode, path);
            drawBus(a.x + (b.x - a.x) * t / steps, a.y + (b.y - a.y) * t / steps);
            swapbuffers();
            delay(30);
        }
        delay(250); // halt at each stop
    }
}

#endif
