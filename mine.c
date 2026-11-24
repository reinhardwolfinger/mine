#include "mine.h"
#include <stdlib.h>

static void CellInit (PCELL cell) {
  cell->AdjacentBombs = 0;
  cell->IsBomb = FALSE;
  cell->IsUncovered = FALSE;
  cell->IsMarked = FALSE;
}

PCELL FieldGetXY (PFIELD field, int x, int y) {
  if (x < 0 || y < 0 || x >= field->Width || y >= field->Height) return NULL;
  else return &field->Cells[y * field->Width + x];
}

BOOL FieldCreate (PFIELD field, int width, int height) {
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

void FieldDestroy (PFIELD field) {
  if (field->Cells) free (field->Cells);
  field->Cells = NULL;
  field->Width = field->Height = 0;
}

void FieldCountAdjacentBombs (PFIELD field) {
  int x = 0, y = 0, dx = 0, dy = 0;
  PCELL cur, adjacent;
  for (x = 0; x < field->Width; x++)
    for (y = 0; y < field->Height; y++) {
      cur = FieldGetXY (field, x, y);
      cur->AdjacentBombs = 0;
      if (cur->IsBomb) continue;
      for (dx = -1; dx <= 1; dx++)
        for (dy = -1; dy <= 1; dy++) {
          if (dx == 0 && dy == 0) continue;
          adjacent = FieldGetXY (field, x + dx, y + dy);
          if (adjacent != NULL && adjacent->IsBomb) cur->AdjacentBombs++;
        }
    }
}

BOOL FieldPlaceBombs (PFIELD field, int count) {
  int max = 0, pos = 0, i;
  max = field->Width * field->Height;
  if (count < 0 || count > max) return FALSE;
  for (i = 0; i < count; i++) {
    do {
      pos = rand () % max;
    } while (field->Cells[pos].IsBomb);
    field->Cells[pos].IsBomb = TRUE;
  }
  return TRUE;
}

BOOL FieldUncover (PFIELD field, int x, int y) {
  PCELL cell;
  int dx, dy;
  cell = FieldGetXY (field, x, y);
  if (cell == NULL) return FALSE;
  if (cell->IsMarked || cell->IsUncovered) return FALSE;
  cell->IsUncovered = TRUE;
  if (cell->IsBomb) return TRUE;
  if (cell->AdjacentBombs == 0)
    for (dx = -1; dx <= 1; dx++)
      for (dy = -1; dy <= 1; dy++)
        if (dx != 0 || dy != 0) FieldUncover (field, x + dx, y + dy);
  return FALSE;
}

BOOL FieldToggleMark (PFIELD field, int x, int y) {
  PCELL cell;
  cell = FieldGetXY (field, x, y);
  if (cell == NULL) return FALSE;
  if (cell->IsUncovered) return FALSE;
  cell->IsMarked = !cell->IsMarked;
  return TRUE;
}

BOOL FieldIsWon (PCFIELD field) {
  int i;
  BOOL uncovered = TRUE, marked = TRUE;
  PCCELL cell;
  for (i = 0; i <= field->Width * field->Height -1; i++) {
    cell = &field->Cells[i];
    if (!cell->IsBomb && !cell->IsUncovered) uncovered = FALSE;
    if (!!cell->IsMarked != !!cell->IsBomb) marked = FALSE;
  }
  return uncovered || marked;
}

BOOL FieldReset (PFIELD field) {
  int i;
  PCELL cell;
  for (i = 0; i <= field->Width * field->Height -1; i++) {
    cell = &field->Cells[i];
    CellInit (cell);
  }
  return TRUE;
}

void FieldUncoverAll (PFIELD field) {
  int i;
  PCELL cell;
  for (i = 0; i <= field->Width * field->Height -1; i++) {
    cell = &field->Cells[i];
    cell->IsUncovered = TRUE;
  }
}

int FieldRemainingBombs (PCFIELD field, int bombs) {
  int i; PCCELL cell;
  for (i = 0; i <= field->Width * field->Height -1; i++) {
    cell = &field->Cells[i];
    if (cell->IsMarked) bombs--;
  }
  return bombs;
}


