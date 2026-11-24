#ifndef MINE_H
#define MINE_H

#ifdef _WIN32
  #include <windef.h>
#else
  typedef int BOOL;
  #define FALSE 0
  #define TRUE  1
#endif

typedef struct _CELL {
  int AdjacentBombs;
  BOOL IsBomb;
  BOOL IsUncovered;
  BOOL IsMarked;
} CELL, *PCELL;
typedef const CELL *PCCELL;

typedef struct _FIELD {
  int Width;
  int Height;
  PCELL Cells;
} FIELD, *PFIELD;
typedef const FIELD *PCFIELD;

PCELL FieldGetXY (PFIELD field, int x, int y);
BOOL FieldCreate (PFIELD field, int width, int height);
void FieldDestroy (PFIELD field);
void FieldCountAdjacentBombs (PFIELD field);
BOOL FieldPlaceBombs (PFIELD field, int count);
BOOL FieldUncover (PFIELD field, int x, int y);
BOOL FieldToggleMark (PFIELD field, int x, int y);
BOOL FieldIsWon (PCFIELD field);
BOOL FieldReset (PFIELD field);
void FieldUncoverAll (PFIELD field);
int FieldRemainingBombs (PCFIELD field, int bombs);

#endif
