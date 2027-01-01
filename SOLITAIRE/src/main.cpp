#include "../include.h"
#include "game.h"
#include <stdio.h>

using namespace solitaire;

static Game game;
static int column = 0;
static bool top_row = true;
static int card_index = 0;
static bool holding = false;
static Location picked;
static int confirm = 0;
static const char* message = "";
static bool auto_running = false;
static AutoFinish auto_state = {};
static bool victory_shown = false;

static const int CARD_W = 39;
static const int CARD_H = 34;
static const int TOP_Y = 24;
static const int TABLE_Y = 78;
static const int TABLE_BOTTOM = 210;
static const u16 FELT = COLOR(0, 90, 58);
static const u16 WHITE_CARD = COLOR(245, 245, 228);
static const u16 INK = COLOR(18, 24, 28);
static const u16 RED_INK = COLOR(190, 25, 30);
static const u16 OUTLINE = COLOR(0, 55, 37);
static const u16 CURSOR = COLOR(255, 255, 255);
static const u16 PICKED = COLOR(255, 220, 0);

static int x_for(int col) { return 7 + col * 44; }

static int step_for(const Pile& pile)
{
	if (pile.count <= 1) return 12;
	int step = (TABLE_BOTTOM - TABLE_Y - CARD_H) / (pile.count - 1);
	return step < 12 ? step : 12;
}

static const char* rank_name(uint8_t card)
{
	static const char* ranks[] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };
	return ranks[rank(card) - 1];
}

static void card_name(uint8_t card, char* text)
{
	static const char suits[] = { 'S', 'H', 'D', 'C' };
	snprintf(text, 5, "%s%c", rank_name(card), suits[suit(card)]);
}

static void draw_suit(int x, int y, int card_suit, int scale, u16 color)
{
	static const uint8_t symbols[4][7] = {
		{ 0x08, 0x1c, 0x3e, 0x7f, 0x7f, 0x08, 0x1c },
		{ 0x36, 0x7f, 0x7f, 0x7f, 0x3e, 0x1c, 0x08 },
		{ 0x08, 0x1c, 0x3e, 0x7f, 0x3e, 0x1c, 0x08 },
		{ 0x08, 0x1c, 0x1c, 0x7f, 0x7f, 0x08, 0x1c }
	};
	for (int row = 0; row < 7; ++row) {
		for (int col = 0; col < 7;) {
			if ((symbols[card_suit][row] & (0x40 >> col)) == 0) {
				++col;
				continue;
			}
			int start = col++;
			while (col < 7 && (symbols[card_suit][row] & (0x40 >> col)) != 0) ++col;
			DrawRect(x + start * scale, y + row * scale, (col - start) * scale, scale, color);
		}
	}
}

static void draw_card(int x, int y, uint8_t card, bool hidden)
{
	DrawRect(x, y, CARD_W, CARD_H, hidden ? COLOR(35, 65, 130) : WHITE_CARD);
	DrawFrame(x, y, CARD_W, CARD_H, hidden ? COLOR(160, 185, 225) : OUTLINE);
	if (hidden) {
		DrawFrame(x + 4, y + 4, CARD_W - 8, CARD_H - 8, COLOR(110, 150, 210));
	} else {
		int card_suit = suit(card);
		u16 color = (card_suit == 1 || card_suit == 2) ? RED_INK : INK;
		DrawText(rank_name(card), x + 3, y + 2, color);
		draw_suit(x + 24, y + 2, card_suit, 1, color);
		draw_suit(x + 13, y + 15, card_suit, 2, color);
	}
}

static void draw_slot(int x, int y)
{
	DrawFrame(x, y, CARD_W, CARD_H, COLOR(115, 165, 130));
}

static Location current_location()
{
	Location loc;
	loc.pile = 0;
	loc.card = 0;
	if (!top_row) {
		loc.type = TABLEAU;
		loc.pile = column;
		loc.card = card_index;
	} else if (column == 0) {
		loc.type = STOCK;
	} else if (column == 1) {
		loc.type = WASTE;
		loc.card = game.waste.count - 1;
	} else {
		loc.type = FOUNDATION;
		loc.pile = column - 3;
		loc.card = game.foundation[loc.pile].count - 1;
	}
	return loc;
}

static const Pile* pile_for(Location loc)
{
	switch (loc.type) {
	case WASTE: return &game.waste;
	case FOUNDATION: return &game.foundation[loc.pile];
	case TABLEAU: return &game.tableau[loc.pile];
	default: return &game.stock;
	}
}

static void mark_location(Location loc, u16 color)
{
	int col, y;
	if (loc.type == TABLEAU) {
		col = loc.pile;
		const Pile& pile = game.tableau[col];
		y = TABLE_Y + (pile.count ? loc.card * step_for(pile) : 0);
	} else {
		col = loc.type == STOCK ? 0 : (loc.type == WASTE ? 1 : loc.pile + 3);
		y = TOP_Y;
	}
	DrawFrame(x_for(col) - 2, y - 2, CARD_W + 4, CARD_H + 4, color);
}

static void draw_board()
{
	DrawRect(0, 0, WIDTH, HEIGHT, FELT);
	DrawText("STOCK WASTE     FOUNDATIONS", 8, 8, CURSOR);
	for (int col = 0; col < 7; ++col) {
		int x = x_for(col);
		if (col != 2) draw_slot(x, TOP_Y);
		draw_slot(x, TABLE_Y);
	}
	if (game.stock.count) draw_card(x_for(0), TOP_Y, 0, true);
	if (game.waste.count) draw_card(x_for(1), TOP_Y, game.waste.cards[game.waste.count - 1], false);
	for (int i = 0; i < FOUNDATION_COUNT; ++i) {
		const Pile& pile = game.foundation[i];
		if (pile.count) draw_card(x_for(i + 3), TOP_Y, pile.cards[pile.count - 1], false);
	}
	for (int col = 0; col < TABLEAU_COUNT; ++col) {
		const Pile& pile = game.tableau[col];
		int step = step_for(pile);
		for (int i = 0; i < pile.count; ++i)
			draw_card(x_for(col), TABLE_Y + i * step, pile.cards[i], i < pile.hidden);
	}
	if (holding) mark_location(picked, PICKED);
	Location loc = current_location();
	mark_location(loc, CURSOR);

	char status[40];
	const Pile* pile = pile_for(loc);
	if (confirm) {
		DrawText(confirm == 1 ? "NEW GAME? A YES / B NO" : "QUIT? A YES / B NO", 8, 215, CURSOR);
	} else if (won(game)) {
		DrawText("YOU WIN! X: NEW GAME", 8, 215, PICKED);
	} else if (auto_running) {
		DrawText("AUTO COMPLETING - B: STOP", 8, 215, CURSOR);
	} else if (message[0]) {
		DrawText(message, 8, 215, CURSOR);
	} else if (loc.type == STOCK) {
		snprintf(status, sizeof(status), "STOCK %d  WASTE %d", game.stock.count, game.waste.count);
		DrawText(status, 8, 215, CURSOR);
	} else if (loc.card >= 0 && loc.card < pile->count) {
		char name[5];
		card_name(pile->cards[loc.card], name);
		snprintf(status, sizeof(status), "%s%s", holding ? "MOVING - " : "", name);
		DrawText(status, 8, 215, CURSOR);
	} else {
		DrawText(holding ? "CHOOSE DESTINATION" : "EMPTY", 8, 215, CURSOR);
	}
	DrawText("A:SELECT  B:CANCEL  X:NEW  Y:QUIT", 8, 229, CURSOR);
}

static void render()
{
	draw_board();
	DispUpdate();
}

static void celebrate()
{
	static const u16 colors[] = { COLOR(255, 220, 0), COLOR(255, 100, 100),
		COLOR(100, 200, 255), COLOR(255, 255, 255) };
	for (int frame = 0; frame < 24; ++frame) {
		draw_board();
		for (int i = 0; i < 16; ++i) {
			int x = 8 + (i * 73 + frame * (2 + i % 3)) % 300;
			int y = 10 + (i * 41 + frame * (3 + i % 4)) % 190;
			DrawRect(x, y, 5, 2, colors[i % 4]);
			DrawRect(x + 2, y - 2, 1, 6, colors[i % 4]);
		}
		DrawRect(83, 102, 154, 28, FELT);
		DrawFrame(83, 102, 154, 28, PICKED);
		DrawText("YOU WIN!", 128, 112, PICKED);
		DispUpdate();
		WaitMs(65);
		if (KeyGet() != NOKEY) break;
	}
	render();
}

static void new_game()
{
	uint8_t deck[CARD_COUNT];
	for (int i = 0; i < CARD_COUNT; ++i) deck[i] = static_cast<uint8_t>(i);
	for (int i = CARD_COUNT - 1; i > 0; --i) {
		int j = RandU8Max(static_cast<u8>(i));
		uint8_t tmp = deck[i]; deck[i] = deck[j]; deck[j] = tmp;
	}
	deal(game, deck);
	column = 0;
	top_row = true;
	card_index = 0;
	holding = false;
	auto_running = false;
	auto_state.draws_without_move = 0;
	victory_shown = false;
	message = "";
}

static void select_bottom()
{
	int count = game.tableau[column].count;
	card_index = count ? count - 1 : 0;
}

static void navigate(int key)
{
	if (key == KEY_LEFT || key == KEY_RIGHT) {
		int next = column + (key == KEY_LEFT ? -1 : 1);
		if (top_row && next == 2) next += key == KEY_LEFT ? -1 : 1;
		if (next >= 0 && next < 7) column = next;
		if (!top_row) select_bottom();
	} else if (key == KEY_DOWN) {
		if (top_row) {
			top_row = false;
			select_bottom();
		} else if (card_index + 1 < game.tableau[column].count) {
			++card_index;
		}
	} else if (key == KEY_UP) {
		if (!top_row) {
			if (card_index > game.tableau[column].hidden) --card_index;
			else {
				top_row = true;
				if (column == 2) column = 1;
			}
		}
	}
}

static bool action()
{
	Location loc = current_location();
	if (holding) {
		if (move(game, picked, loc)) {
			holding = false;
			if (!top_row) select_bottom();
			message = "MOVED";
			return true;
		}
		message = "INVALID MOVE - B CANCEL";
	} else if (loc.type == STOCK) {
		if (draw(game)) return true;
		message = "STOCK AND WASTE EMPTY";
	} else {
		const Pile* pile = pile_for(loc);
		if (loc.card >= 0 && loc.card < pile->count) {
			picked = loc;
			holding = true;
			message = "CHOOSE DESTINATION";
		} else message = "NO CARD TO SELECT";
	}
	return false;
}

static void tick(int key)
{
	if (auto_running) {
		if (key == KEY_B || key == KEY_X || key == KEY_Y) {
			auto_running = false;
			message = "AUTO COMPLETE STOPPED";
			if (key == KEY_X || key == KEY_Y) confirm = key == KEY_X ? 1 : 2;
		} else {
			AutoResult result = auto_step(game, auto_state);
			if (!top_row) select_bottom();
			if (result == AUTO_BLOCKED) {
				auto_running = false;
				message = "NO AUTO MOVE - PLAY ON";
			} else if (result == AUTO_FINISHED || won(game)) {
				auto_running = false;
			}
		}
	} else if (key == NOKEY) {
		WaitMs(10);
		return;
	} else if (confirm) {
		if (key == KEY_A) {
			int choice = confirm;
			confirm = 0;
			if (choice == 1) new_game();
			else ResetToBootLoader();
		} else if (key == KEY_B) confirm = 0;
	} else if (key == KEY_X || key == KEY_Y) {
		confirm = key == KEY_X ? 1 : 2;
	} else if (key == KEY_B) {
		holding = false;
		message = "";
	} else if (key == KEY_A) {
		message = "";
		if (action() && all_revealed(game) && !won(game)) {
			auto_state.draws_without_move = 0;
			auto_running = true;
		}
	} else if (key == KEY_UP || key == KEY_DOWN || key == KEY_LEFT || key == KEY_RIGHT) {
		message = "";
		navigate(key);
	}
	render();
	if (won(game) && !victory_shown) {
		victory_shown = true;
		celebrate();
	} else if (!won(game)) {
		victory_shown = false;
	}
	if (auto_running) WaitMs(80);
}

int main()
{
	SelFont8x8();
	new_game();
	render();
	while (true) tick(KeyGet());
}
