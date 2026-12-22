#ifndef PUZZLES_H
#define PUZZLES_H

typedef enum { PZ_NONE, PZ_ARCHIVE, PZ_ORDER, PZ_CASCADE, PZ_CODE, PZ_DOORS } Puzzle;

void PuzzleStart(Puzzle p);
bool PuzzleFrame(float dt);     // рисует головоломку; true — решена

#endif
