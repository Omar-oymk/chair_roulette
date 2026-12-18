//chair and actor data

#ifndef COMMON_H
#define COMMON_H


enum State { MENU, MUSIC, SCRAMBLE, ROUND_RESULT, GAME_OVER };
/*states of the game:
 menu --> start screen

 music --> when music plays, the floor flashes and everyone walks around the ring.

 scramble--> the music stops at a random moment.
 Everyone has about 3 seconds to reach a free chair and press Space. Bots walk to the nearest free chair.

round_result--> whoever doesnt have a chair is out, and one chair is removed.

GAME_OVER: last one standing wins, or the 90-second clock ran out

*/

struct Chair { float x, z; bool taken; int owner; bool rigged; };

/* One chair
 x, z --> its position on the floor.
taken = someone sits on it.
owner = which actor sits on it.
rigged = this round’s secret trap chair.
*/

struct Actor { float x, z, facing; float r, g, b; bool alive; int chair; };
/*
One character (player or bot)
x, z -> position, facing = direction in degrees
r,g, b = body colour, alive = still in the
game, chair = which chair it sits on.

*/

#endif
