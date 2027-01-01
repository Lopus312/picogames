#include "picopad_pc.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef DrawText
#include <cstdlib>
#include <deque>
#include <random>

namespace {
HWND window_handle = NULL;
HDC canvas = NULL;
HBITMAP bitmap = NULL;
HFONT font = NULL;
std::deque<u8> keys;
std::mt19937 random_engine(std::random_device{}());

void fail(const char* message)
{
	MessageBoxA(NULL, message, "PicoPad PC", MB_OK | MB_ICONERROR);
	std::exit(1);
}

COLORREF color_ref(u16 color)
{
	int r = (color >> 11) & 31;
	int g = (color >> 5) & 63;
	int b = color & 31;
	return RGB((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2));
}

u8 translate_key(WPARAM key)
{
	switch (key) {
	case VK_UP: return KEY_UP;
	case VK_DOWN: return KEY_DOWN;
	case VK_LEFT: return KEY_LEFT;
	case VK_RIGHT: return KEY_RIGHT;
	case VK_CONTROL: case VK_RETURN: case 'Z': return KEY_A;
	case VK_MENU: case VK_SPACE: case 'X': return KEY_B;
	case VK_SHIFT: case 'C': return KEY_X;
	case VK_ESCAPE: case 'V': return KEY_Y;
	default: return NOKEY;
	}
}

LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg) {
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN: {
		u8 key = translate_key(wparam);
		if (key != NOKEY) {
			keys.push_back(key);
			return 0;
		}
		break;
	}
	case WM_SYSKEYUP:
		if (wparam == VK_MENU) return 0;
		break;
	case WM_PAINT: {
		PAINTSTRUCT paint;
		HDC dc = BeginPaint(hwnd, &paint);
		RECT client;
		GetClientRect(hwnd, &client);
		FillRect(dc, &client, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
		if (canvas) {
			int width = client.right - client.left;
			int height = client.bottom - client.top;
			if (width * HEIGHT > height * WIDTH) width = height * WIDTH / HEIGHT;
			else height = width * HEIGHT / WIDTH;
			SetStretchBltMode(dc, COLORONCOLOR);
			StretchBlt(dc, (client.right - width) / 2, (client.bottom - height) / 2,
				width, height, canvas, 0, 0, WIDTH, HEIGHT, SRCCOPY);
		}
		EndPaint(hwnd, &paint);
		return 0;
	}
	case WM_ERASEBKGND: return 1;
	case WM_SIZE: InvalidateRect(hwnd, NULL, FALSE); return 0;
	case WM_DESTROY: PostQuitMessage(0); return 0;
	}
	return DefWindowProc(hwnd, msg, wparam, lparam);
}

void initialize()
{
	if (window_handle) return;
	HINSTANCE instance = GetModuleHandle(NULL);
	WNDCLASSA wc = {};
	wc.lpfnWndProc = window_proc;
	wc.hInstance = instance;
	wc.lpszClassName = "PicoPadPCWindow";
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	if (!RegisterClassA(&wc)) fail("Could not register the game window.");
	RECT rect = { 0, 0, WIDTH * 2, HEIGHT * 2 };
	if (!AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE)) fail("Could not size the game window.");
	window_handle = CreateWindowA(wc.lpszClassName, "PicoPad PC", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
		NULL, NULL, instance, NULL);
	if (!window_handle) fail("Could not create the game window.");
	HDC screen = GetDC(window_handle);
	if (!screen) fail("Could not access the display.");
	canvas = CreateCompatibleDC(screen);
	bitmap = CreateCompatibleBitmap(screen, WIDTH, HEIGHT);
	ReleaseDC(window_handle, screen);
	if (!canvas || !bitmap || !SelectObject(canvas, bitmap)) fail("Could not create the display buffer.");
	font = CreateFontA(-8, 8, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, OEM_CHARSET,
		OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
		FIXED_PITCH | FF_MODERN, "Terminal");
	if (!font || !SelectObject(canvas, font)) fail("Could not create the display font.");
	SetBkMode(canvas, TRANSPARENT);
	ShowWindow(window_handle, SW_SHOW);
	UpdateWindow(window_handle);
}
}

void SelFont8x8() { initialize(); }

void DrawRect(int x, int y, int w, int h, u16 color)
{
	initialize();
	if (w <= 0 || h <= 0) return;
	HBRUSH brush = CreateSolidBrush(color_ref(color));
	if (!brush) fail("Could not create a drawing brush.");
	RECT rect = { x, y, x + w, y + h };
	FillRect(canvas, &rect, brush);
	DeleteObject(brush);
}

void DrawFrame(int x, int y, int w, int h, u16 color)
{
	if (w <= 0 || h <= 0) return;
	DrawRect(x, y, w, 1, color);
	DrawRect(x, y + h - 1, w, 1, color);
	DrawRect(x, y, 1, h, color);
	DrawRect(x + w - 1, y, 1, h, color);
}

void DrawText(const char* text, int x, int y, u16 color)
{
	initialize();
	SetTextColor(canvas, color_ref(color));
	TextOutA(canvas, x, y, text, static_cast<int>(lstrlenA(text)));
}

void DispUpdate()
{
	initialize();
	InvalidateRect(window_handle, NULL, FALSE);
	UpdateWindow(window_handle);
}

u8 KeyGet()
{
	initialize();
	MSG msg;
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
		if (msg.message == WM_QUIT) std::exit(0);
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	if (keys.empty()) return NOKEY;
	u8 key = keys.front();
	keys.pop_front();
	return key;
}

void WaitMs(int ms) { if (ms > 0) Sleep(static_cast<DWORD>(ms)); }

u8 RandU8Max(u8 max)
{
	return static_cast<u8>(std::uniform_int_distribution<int>(0, max)(random_engine));
}

void ResetToBootLoader() { std::exit(0); }
