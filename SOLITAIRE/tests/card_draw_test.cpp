#define PICOPAD_PC
#define main solitaire_device_main
#include "../src/main.cpp"
#undef main
#include <assert.h>
#include <string.h>

static u16 pixels[HEIGHT][WIDTH];
static char last_text[64];
static int text_count;
static int update_count;
static int wait_count;
static u8 next_key;

void SelFont8x8() {}
void DispUpdate() { ++update_count; }
u8 KeyGet() { u8 key = next_key; next_key = NOKEY; return key; }
void WaitMs(int ms) { assert(ms == 10 || ms == 65 || ms == 80); if (ms == 65) ++wait_count; }
u8 RandU8Max(u8) { return 0; }
void ResetToBootLoader() {}

void DrawRect(int x, int y, int w, int h, u16 color)
{
	assert(x >= 0 && y >= 0 && w >= 0 && h >= 0 && x + w <= WIDTH && y + h <= HEIGHT);
	for (int row = y; row < y + h; ++row)
		for (int col = x; col < x + w; ++col) pixels[row][col] = color;
}

void DrawFrame(int x, int y, int w, int h, u16 color)
{
	DrawRect(x, y, w, 1, color);
	DrawRect(x, y + h - 1, w, 1, color);
	DrawRect(x, y, 1, h, color);
	DrawRect(x + w - 1, y, 1, h, color);
}

void DrawText(const char* text, int, int, u16)
{
	size_t length = strlen(text);
	assert(length < sizeof(last_text));
	memcpy(last_text, text, length + 1);
	++text_count;
}

int main()
{
	static const char* expected[4][7] = {
		{ "...#...", "..###..", ".#####.", "#######", "#######", "...#...", "..###.." },
		{ ".##.##.", "#######", "#######", "#######", ".#####.", "..###..", "...#..." },
		{ "...#...", "..###..", ".#####.", "#######", ".#####.", "..###..", "...#..." },
		{ "...#...", "..###..", "..###..", "#######", "#######", "...#...", "..###.." }
	};
	for (int s = 0; s < 4; ++s) {
		memset(pixels, 0, sizeof(pixels));
		text_count = 0;
		draw_card(10, 10, static_cast<uint8_t>(s * 13 + 9), false);
		assert(text_count == 1 && strcmp(last_text, "10") == 0);
		u16 color = (s == 1 || s == 2) ? RED_INK : INK;
		for (int row = 0; row < 7; ++row) {
			for (int col = 0; col < 7; ++col) {
				u16 expected_color = expected[s][row][col] == '#' ? color : WHITE_CARD;
				assert(pixels[12 + row][34 + col] == expected_color);
				for (int dy = 0; dy < 2; ++dy)
					for (int dx = 0; dx < 2; ++dx)
						assert(pixels[25 + row * 2 + dy][23 + col * 2 + dx] == expected_color);
			}
		}
	}
	text_count = 0;
	draw_card(10, 10, 0, true);
	assert(text_count == 0 && pixels[12][34] == COLOR(35, 65, 130));

	memset(&game, 0, sizeof(game));
	for (int i = 0; i < FOUNDATION_COUNT; ++i) {
		game.foundation[i].count = 13;
		game.foundation[i].cards[12] = static_cast<uint8_t>(i * 13 + 12);
	}
	update_count = wait_count = 0;
	celebrate();
	assert(wait_count == 24 && update_count == 25);
	update_count = wait_count = 0;
	next_key = KEY_B;
	celebrate();
	assert(wait_count == 1 && update_count == 2);

	memset(&game, 0, sizeof(game));
	game.tableau[0].cards[0] = 0;
	game.tableau[0].cards[1] = 13;
	game.tableau[0].count = 2;
	game.tableau[0].hidden = 1;
	picked = Location{ TABLEAU, 0, 1 };
	holding = true;
	top_row = true;
	column = 3;
	confirm = 0;
	auto_running = false;
	victory_shown = false;
	tick(KEY_A);
	assert(game.tableau[0].hidden == 0 && auto_running);
	tick(KEY_B);
	assert(!auto_running && game.tableau[0].count == 1);
	game.stock.cards[game.stock.count++] = 26;
	column = 0;
	tick(KEY_A);
	assert(auto_running);
	tick(NOKEY);
	assert(game.tableau[0].count == 0 && game.foundation[1].count == 1);

	for (int automatic = 0; automatic < 2; ++automatic) {
		memset(&game, 0, sizeof(game));
		for (int s = 0; s < FOUNDATION_COUNT; ++s) {
			game.foundation[s].count = s == 3 ? 12 : 13;
			for (int r = 0; r < game.foundation[s].count; ++r)
				game.foundation[s].cards[r] = static_cast<uint8_t>(s * 13 + r);
		}
		game.tableau[0].cards[0] = 51;
		game.tableau[0].count = 1;
		picked = Location{ TABLEAU, 0, 0 };
		holding = !automatic;
		top_row = true;
		column = 6;
		auto_running = automatic != 0;
		victory_shown = false;
		confirm = 0;
		wait_count = 0;
		tick(automatic ? NOKEY : KEY_A);
		assert(won(game) && !auto_running && victory_shown && wait_count == 24);
		tick(KEY_B);
		assert(wait_count == 24);
	}
	puts("Card rendering, autoplay and celebration tests passed.");
}
