#include "../src/game.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

using namespace solitaire;

static uint8_t card(int suit, int rank) { return suit * 13 + rank - 1; }
static Location at(PileType type, int pile, int index) { Location loc = { type, pile, index }; return loc; }
static void push(Pile& pile, uint8_t c) { pile.cards[pile.count++] = c; }

static void check_deck(const Game& game)
{
	int seen[CARD_COUNT] = {};
	const Pile* piles[13] = { &game.stock, &game.waste, &game.foundation[0], &game.foundation[1],
		&game.foundation[2], &game.foundation[3], &game.tableau[0], &game.tableau[1],
		&game.tableau[2], &game.tableau[3], &game.tableau[4], &game.tableau[5], &game.tableau[6] };
	for (int p = 0; p < 13; ++p) {
		assert(piles[p]->hidden >= 0 && piles[p]->hidden <= piles[p]->count);
		for (int i = 0; i < piles[p]->count; ++i) {
			assert(piles[p]->cards[i] < CARD_COUNT);
			++seen[piles[p]->cards[i]];
		}
	}
	for (int i = 0; i < CARD_COUNT; ++i) assert(seen[i] == 1);
}

static void test_deal_and_stock()
{
	uint8_t deck[CARD_COUNT];
	for (int i = 0; i < CARD_COUNT; ++i) deck[i] = i;
	Game game;
	deal(game, deck);
	assert(game.stock.count == 24 && game.waste.count == 0);
	int expected = CARD_COUNT - 1;
	for (int i = 0; i < TABLEAU_COUNT; ++i) {
		assert(game.tableau[i].count == i + 1);
		assert(game.tableau[i].hidden == i);
		for (int j = 0; j <= i; ++j) assert(game.tableau[i].cards[j] == expected--);
	}
	check_deck(game);
	uint8_t first = game.stock.cards[game.stock.count - 1];
	for (int i = 0; i < 24; ++i) assert(draw(game));
	assert(game.stock.count == 0 && game.waste.count == 24);
	assert(draw(game));
	assert(game.stock.count == 24 && game.waste.count == 0);
	assert(draw(game) && game.waste.cards[0] == first);
	check_deck(game);
	memset(&game, 0, sizeof(game));
	assert(!draw(game));

	push(game.stock, card(0, 3));
	push(game.stock, card(0, 1));
	push(game.stock, card(1, 1));
	assert(draw(game));
	assert(move(game, at(WASTE, 0, 0), at(FOUNDATION, 0, 0)));
	assert(draw(game) && draw(game));
	assert(draw(game) && game.stock.count == 2);
	assert(draw(game) && game.waste.cards[0] == card(0, 1));
	assert(draw(game) && game.waste.cards[1] == card(0, 3));
	assert(draw(game) && draw(game) && game.waste.cards[0] == card(0, 1));
}

static void test_tableau()
{
	Game game = {};
	Pile& source = game.tableau[0];
	Pile& dest = game.tableau[1];
	push(source, card(0, 3));
	push(source, card(1, 7));
	push(source, card(0, 6));
	source.hidden = 1;
	push(dest, card(3, 8));
	assert(!move(game, at(TABLEAU, 0, 0), at(TABLEAU, 1, 0)));
	assert(!move(game, at(TABLEAU, 0, 1), at(FOUNDATION, 0, 0)));
	assert(move(game, at(TABLEAU, 0, 1), at(TABLEAU, 1, 0)));
	assert(source.count == 1 && source.hidden == 0);
	assert(dest.count == 3 && dest.cards[1] == card(1, 7) && dest.cards[2] == card(0, 6));
	assert(!move(game, at(TABLEAU, 1, 2), at(TABLEAU, 2, 0)));
	push(game.waste, card(3, 13));
	assert(move(game, at(WASTE, 0, 0), at(TABLEAU, 2, 0)));
	push(game.waste, card(0, 12));
	assert(!move(game, at(WASTE, 0, 0), at(TABLEAU, 2, 0)));
	assert(!move(game, at(TABLEAU, 1, 1), at(TABLEAU, 1, 0)));
	assert(!move(game, at(TABLEAU, 7, 0), at(TABLEAU, 0, 0)));
	assert(!move(game, at(WASTE, 0, 0), at(WASTE, 0, 0)));
}

static void test_foundations()
{
	Game game = {};
	push(game.waste, card(1, 2));
	assert(!move(game, at(WASTE, 0, 0), at(FOUNDATION, 0, 0)));
	push(game.waste, card(1, 1));
	assert(move(game, at(WASTE, 0, 1), at(FOUNDATION, 0, 0)));
	assert(move(game, at(WASTE, 0, 0), at(FOUNDATION, 0, 0)));
	push(game.waste, card(2, 3));
	assert(!move(game, at(WASTE, 0, 0), at(FOUNDATION, 0, 0)));
	push(game.tableau[0], card(3, 3));
	assert(move(game, at(FOUNDATION, 0, 1), at(TABLEAU, 0, 0)));
	assert(game.foundation[0].count == 1 && game.tableau[0].count == 2);
	assert(!won(game));
	for (int i = 0; i < FOUNDATION_COUNT; ++i) game.foundation[i].count = 13;
	assert(won(game));
}

static void test_auto_finish()
{
	Game game = {};
	AutoFinish state = {};
	game.tableau[0].hidden = 1;
	push(game.tableau[0], card(0, 1));
	assert(!all_revealed(game));
	assert(auto_step(game, state) == AUTO_BLOCKED);
	assert(game.tableau[0].count == 1 && game.foundation[0].count == 0);
	game.tableau[0].hidden = 0;
	assert(auto_step(game, state) == AUTO_MOVED);
	assert(game.tableau[0].count == 0 && game.foundation[0].count == 1);

	memset(&game, 0, sizeof(game));
	state.draws_without_move = 0;
	for (int r = 1; r <= 13; ++r)
		for (int s = 0; s < 4; ++s) push(game.stock, card(s, r));
	push(game.waste, game.stock.cards[--game.stock.count]);
	push(game.tableau[0], game.stock.cards[--game.stock.count]);
	check_deck(game);
	int steps = 0;
	int draws = 0;
	int moves = 0;
	while (!won(game) && steps++ < 1500) {
		AutoResult result = auto_step(game, state);
		assert(result == AUTO_MOVED || result == AUTO_DREW);
		if (result == AUTO_MOVED) ++moves;
		else ++draws;
		check_deck(game);
	}
	assert(won(game) && moves == CARD_COUNT && draws >= CARD_COUNT - 2);
	assert(auto_step(game, state) == AUTO_FINISHED);

	memset(&game, 0, sizeof(game));
	state.draws_without_move = 0;
	push(game.waste, card(0, 1));
	push(game.waste, card(0, 3));
	push(game.stock, card(0, 2));
	assert(auto_step(game, state) == AUTO_DREW && game.stock.count == 0);
	assert(auto_step(game, state) == AUTO_DREW && game.stock.count == 3 && game.waste.count == 0);
	assert(auto_step(game, state) == AUTO_DREW);
	assert(auto_step(game, state) == AUTO_MOVED && game.foundation[0].count == 1);
	assert(auto_step(game, state) == AUTO_DREW);
	assert(auto_step(game, state) == AUTO_DREW);
	assert(auto_step(game, state) == AUTO_MOVED && game.foundation[0].count == 2);
	assert(auto_step(game, state) == AUTO_MOVED && game.foundation[0].count == 3);

	memset(&game, 0, sizeof(game));
	state.draws_without_move = 0;
	push(game.stock, card(0, 2));
	push(game.waste, card(0, 3));
	steps = 0;
	while (auto_step(game, state) != AUTO_BLOCKED) assert(++steps <= 2);
	assert(steps == 1 && game.stock.count == 0 && game.waste.count == 2);
	assert(state.draws_without_move == 1);

	memset(&game, 0, sizeof(game));
	state.draws_without_move = 0;
	push(game.waste, card(0, 2));
	push(game.waste, card(0, 3));
	assert(auto_step(game, state) == AUTO_DREW);
	assert(auto_step(game, state) == AUTO_DREW);
	assert(auto_step(game, state) == AUTO_BLOCKED);
	assert(state.draws_without_move == 2);

	memset(&game, 0, sizeof(game));
	state.draws_without_move = 0;
	push(game.waste, card(0, 2));
	assert(auto_step(game, state) == AUTO_BLOCKED);
	assert(game.stock.count == 0 && game.waste.count == 1);
}

static void test_auto_stock_scan()
{
	for (int stock = 0; stock <= 8; ++stock) {
		for (int waste = 0; waste <= 8; ++waste) {
			int total = stock + waste;
			for (int ace = -1; ace < total; ++ace) {
				Game game = {};
				AutoFinish state = {};
				for (int i = 0; i < total; ++i) {
					uint8_t value = i == ace ? card(0, 1) : static_cast<uint8_t>(1 + i + (i >= 12 ? 1 : 0));
					if (i < waste) push(game.waste, value);
					else push(game.stock, value);
				}
				int draws = 0;
				AutoResult result;
				while ((result = auto_step(game, state)) == AUTO_DREW) {
					assert(++draws <= total);
				}
				if (ace >= 0) {
					assert(result == AUTO_MOVED && game.foundation[0].count == 1);
					assert(game.foundation[0].cards[0] == card(0, 1));
				} else {
					assert(result == AUTO_BLOCKED);
					assert(draws == stock + (waste > 1 ? waste : 0));
				}
			}
		}
	}
}

int main()
{
	test_deal_and_stock();
	test_tableau();
	test_foundations();
	test_auto_finish();
	test_auto_stock_scan();
	puts("Solitaire rules tests passed.");
}
