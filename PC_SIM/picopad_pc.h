#ifndef PICOPAD_PC_H
#define PICOPAD_PC_H

#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;

#define WIDTH 320
#define HEIGHT 240
#define COLOR(r,g,b) ((u16)((((r) & 0xf8) << 8) | (((g) & 0xfc) << 3) | (((b) & 0xf8) >> 3)))

#define NOKEY 0
#define KEY_UP 1
#define KEY_LEFT 2
#define KEY_RIGHT 3
#define KEY_DOWN 4
#define KEY_X 5
#define KEY_Y 6
#define KEY_A 7
#define KEY_B 8

void SelFont8x8();
void DrawRect(int x, int y, int w, int h, u16 color);
void DrawFrame(int x, int y, int w, int h, u16 color);
void DrawText(const char* text, int x, int y, u16 color);
void DispUpdate();
u8 KeyGet();
void WaitMs(int ms);
u8 RandU8Max(u8 max);
void ResetToBootLoader();

#endif
