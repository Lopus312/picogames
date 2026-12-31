#ifndef SOLITAIRE_GAME_H
#define SOLITAIRE_GAME_H

#include <stdint.h>

namespace solitaire {

const int CARD_COUNT = 52;
const int TABLEAU_COUNT = 7;
const int FOUNDATION_COUNT = 4;

enum PileType { STOCK, WASTE, FOUNDATION, TABLEAU };

struct Pile {
	uint8_t cards[CARD_COUNT];
	int count;
	int hidden;
};

struct Location {
	PileType type;
	int pile;
	int card;
};

struct Game {
	Pile stock;
	Pile waste;
	Pile foundation[FOUNDATION_COUNT];
	Pile tableau[TABLEAU_COUNT];
};

int rank(uint8_t card);
int suit(uint8_t card);
void deal(Game& game, const uint8_t deck[CARD_COUNT]);
bool draw(Game& game);
bool move(Game& game, Location from, Location to);
bool won(const Game& game);

}

#endif
