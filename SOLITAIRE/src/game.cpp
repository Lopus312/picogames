#include "game.h"
#include <string.h>

namespace solitaire {

int rank(uint8_t card) { return card % 13 + 1; }
int suit(uint8_t card) { return card / 13; }

static bool red(uint8_t card) { return suit(card) == 1 || suit(card) == 2; }

void deal(Game& game, const uint8_t deck[CARD_COUNT])
{
	memset(&game, 0, sizeof(game));
	for (int i = 0; i < CARD_COUNT; ++i) game.stock.cards[game.stock.count++] = deck[i];
	for (int col = 0; col < TABLEAU_COUNT; ++col) {
		Pile& pile = game.tableau[col];
		for (int row = 0; row <= col; ++row)
			pile.cards[pile.count++] = game.stock.cards[--game.stock.count];
		pile.hidden = col;
	}
}

bool draw(Game& game)
{
	if (game.stock.count > 0) {
		game.waste.cards[game.waste.count++] = game.stock.cards[--game.stock.count];
		return true;
	}
	if (game.waste.count == 0) return false;
	while (game.waste.count > 0)
		game.stock.cards[game.stock.count++] = game.waste.cards[--game.waste.count];
	return true;
}

static Pile* get_pile(Game& game, Location location)
{
	switch (location.type) {
	case WASTE: return location.pile == 0 ? &game.waste : 0;
	case FOUNDATION:
		return location.pile >= 0 && location.pile < FOUNDATION_COUNT ? &game.foundation[location.pile] : 0;
	case TABLEAU:
		return location.pile >= 0 && location.pile < TABLEAU_COUNT ? &game.tableau[location.pile] : 0;
	default: return 0;
	}
}

bool move(Game& game, Location from, Location to)
{
	Pile* source = get_pile(game, from);
	Pile* target = get_pile(game, to);
	if (!source || !target || source == target || to.type == WASTE ||
		from.card < source->hidden || from.card < 0 || from.card >= source->count ||
		(from.type != TABLEAU && from.card != source->count - 1)) return false;

	int count = source->count - from.card;
	if (target->count + count > CARD_COUNT) return false;
	uint8_t card = source->cards[from.card];
	if (to.type == FOUNDATION) {
		if (count != 1) return false;
		if (target->count == 0) {
			if (rank(card) != 1) return false;
		} else {
			uint8_t top = target->cards[target->count - 1];
			if (suit(card) != suit(top) || rank(card) != rank(top) + 1) return false;
		}
	} else if (to.type == TABLEAU) {
		if (target->count == 0) {
			if (rank(card) != 13) return false;
		} else {
			uint8_t top = target->cards[target->count - 1];
			if (red(card) == red(top) || rank(card) + 1 != rank(top)) return false;
		}
	} else return false;

	for (int i = 0; i < count; ++i) target->cards[target->count++] = source->cards[from.card + i];
	source->count = from.card;
	if (source->hidden > 0 && source->hidden == source->count) --source->hidden;
	return true;
}

bool won(const Game& game)
{
	for (int i = 0; i < FOUNDATION_COUNT; ++i)
		if (game.foundation[i].count != 13) return false;
	return true;
}

bool all_revealed(const Game& game)
{
	for (int i = 0; i < TABLEAU_COUNT; ++i)
		if (game.tableau[i].hidden != 0) return false;
	return true;
}

AutoResult auto_step(Game& game, AutoFinish& state)
{
	if (won(game)) return AUTO_FINISHED;
	if (!all_revealed(game)) return AUTO_BLOCKED;

	for (int source = 0; source <= TABLEAU_COUNT; ++source) {
		Pile& pile = source == TABLEAU_COUNT ? game.waste : game.tableau[source];
		if (pile.count == 0) continue;
		Location from = { source == TABLEAU_COUNT ? WASTE : TABLEAU,
			source == TABLEAU_COUNT ? 0 : source, pile.count - 1 };
		for (int target = 0; target < FOUNDATION_COUNT; ++target) {
			Location to = { FOUNDATION, target, 0 };
			if (move(game, from, to)) {
				state.draws_without_move = 0;
				return AUTO_MOVED;
			}
		}
	}

	if (state.draws_without_move == 0) {
		// The waste top was inspected above; recycling exposes its remaining cards.
		state.draw_limit = game.stock.count + (game.waste.count > 1 ? game.waste.count : 0);
	}
	if (state.draws_without_move >= state.draw_limit || !draw(game)) return AUTO_BLOCKED;
	++state.draws_without_move;
	return AUTO_DREW;
}

}
