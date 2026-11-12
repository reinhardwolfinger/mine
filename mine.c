#include <stdio.h>
#include <stdlib.h>

typedef int BOOL;
#define FALSE 0
#define TRUE  1

typedef struct _CELL {
  int NeighborBombs;
  BOOL IsBomb;
  BOOL IsUncovered;
  BOOL IsMarked;
} CELL, *PCELL;

static void CellInit (PCELL cell) {
  cell->NeighborBombs = 0;
  cell->IsBomb = FALSE;
  cell->IsUncovered = FALSE;
  cell->IsMarked = FALSE;
}

static void CellPrint (const CELL *cell) {
  printf ("NeighborBombs: %d\n", cell->NeighborBombs);
  printf ("IsBomb: %d\n", cell->IsBomb);
  printf ("IsUncovered: %d\n", cell->IsUncovered);
  printf ("IsMarked: %d\n", cell->IsMarked);
}

typedef struct _FIELD {
  int Width;
  int Height;
  PCELL Cells;
} FIELD, *PFIELD;

static PCELL FieldGetXY (PFIELD field, int x, int y) {
  if (x < 0 || y < 0 || x >= field->Width || y >= field->Height)
    return NULL;
  return &field->Cells[y * field->Width + x];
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

int main (void) {
  CELL cell;
  FIELD field;

  CellInit (&cell);
  CellPrint (&cell);
  cell.IsBomb = TRUE;
  CellPrint (&cell);

  if (!FieldCreate (&field, 3, 2))
    return 1;

  if (FieldGetXY (&field, 0, 0) != &field.Cells[0] ||
      FieldGetXY (&field, 2, 1) != &field.Cells[5] ||
      FieldGetXY (&field, 3, 1) != NULL ||
      FieldGetXY (&field, -1, 0) != NULL ||
      FieldGetXY (&field, 0, 2) != NULL) {
    free (field.Cells);
    return 1;
  }
  free (field.Cells);
  return 0;
}
