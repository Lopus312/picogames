#define main solitaire_device_main
#include "../src/main.cpp"
#undef main
#include <assert.h>
#include <stdio.h>

int main()
{
	SelFont8x8();
	for (int s = 0; s < FOUNDATION_COUNT; ++s) {
		Pile& pile = game.foundation[s];
		pile.count = s == 3 ? 11 : 13;
		for (int r = 0; r < pile.count; ++r)
			pile.cards[r] = static_cast<uint8_t>(s * 13 + r);
	}
	game.tableau[0].cards[0] = 51;
	game.tableau[0].cards[1] = 50;
	game.tableau[0].count = 2;
	game.tableau[0].hidden = 1;
	picked = Location{ TABLEAU, 0, 1 };
	holding = true;
	top_row = true;
	column = 6;

	tick(KEY_A);
	assert(auto_running && all_revealed(game));
	tick(NOKEY);
	assert(won(game) && victory_shown && !auto_running);
	puts("PC auto-completion and celebration smoke test passed.");
}
