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

int main()
{
	test_deal_and_stock();
	test_tableau();
	test_foundations();
	puts("Solitaire rules tests passed.");
}
