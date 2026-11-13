#include <stdio.h>
#include <stdlib.h>

typedef int BOOL;
#define FALSE 0
#define TRUE  1

typedef struct _CELL {
  int AdjacentBombs;
  BOOL IsBomb;
  BOOL IsUncovered;
  BOOL IsMarked;
} CELL, *PCELL;

static void CellInit (PCELL cell) {
  cell->AdjacentBombs = 0;
  cell->IsBomb = FALSE;
  cell->IsUncovered = FALSE;
  cell->IsMarked = FALSE;
}

static void CellPrint (const CELL *cell) {
  printf ("IsBomb: %d\n", cell->IsBomb);
  printf ("IsUncovered: %d\n", cell->IsUncovered);
  printf ("IsMarked: %d\n", cell->IsMarked);
  printf ("AdjacentBombs: %d\n", cell->AdjacentBombs);
}

typedef struct _FIELD {
  int Width;
  int Height;
  PCELL Cells;
} FIELD, *PFIELD;

static PCELL FieldGetXY (PFIELD field, int x, int y) {
  if (x < 0 || y < 0 || x >= field->Width || y >= field->Height) return NULL;
  else return &field->Cells[y * field->Width + x];
}

static BOOL FieldCreate (PFIELD field, int width, int height) {
  PCELL cells;
  int i, cnt;
  if (width < 1 || width > 30 || height < 1 || height > 16) return FALSE;
  cnt = width * height;
  cells = malloc (cnt * sizeof (CELL));
  if (cells == NULL) return FALSE;
  field->Cells = cells;
  field->Width = width;
  field->Height = height;
  for (i = 0; i < cnt; i++) CellInit (&cells[i]);
  return TRUE;
}

static void FieldDestroy (PFIELD field) {
  if (field->Cells) free (field->Cells);
  field->Cells = NULL;
  field->Width = field->Height = 0;
}

static void FieldCountAdjacentBombs (PFIELD field) {
  int x = 0, y = 0, dx = 0, dy = 0;
  PCELL cur, adjacent;
  for (x = 0; x < field->Width; x++)
    for (y = 0; y < field->Height; y++) {
      cur = FieldGetXY (field, x, y);
      cur->AdjacentBombs = 0;
      if (cur->IsBomb) continue;
      for (dx = -1; dx <= 1; dx++)
        for (dy = -1; dy <=1; dy++) {
          if (dx == 0 && dy == 0) continue;
          adjacent = FieldGetXY (field, x + dx, y + dy);
          if (adjacent != NULL && adjacent->IsBomb) cur->AdjacentBombs++;
        }
    }
}

int main (void) {
  CELL cell;
  FIELD field;

  CellInit (&cell);
  CellPrint (&cell);
  cell.IsBomb = TRUE;
  CellPrint (&cell);

  if (!FieldCreate (&field, 3, 2))
    return 1;

  FieldGetXY (&field, 0,0)->IsBomb = TRUE;
  FieldCountAdjacentBombs (&field);

  if (FieldGetXY (&field, 0, 0) != &field.Cells[0] ||
      FieldGetXY (&field, 2, 1) != &field.Cells[5] ||
      FieldGetXY (&field, 3, 1) != NULL ||
      FieldGetXY (&field, -1, 0) != NULL ||
      FieldGetXY (&field, 0, 2) != NULL) {
    FieldDestroy (&field);
    return 1;
  }

  if (FieldGetXY (&field, 1, 0)->AdjacentBombs != 1 ||
      FieldGetXY (&field, 0, 1)->AdjacentBombs != 1 ||
      FieldGetXY (&field, 1, 1)->AdjacentBombs != 1 ||
      FieldGetXY (&field, 2, 0)->AdjacentBombs != 0 ||
      FieldGetXY (&field, 2, 1)->AdjacentBombs != 0) {
    FieldDestroy (&field);
    return 1;
  }

  FieldDestroy (&field);
  return 0;
}
