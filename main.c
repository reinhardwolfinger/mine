#include <stdlib.h>
#include <time.h>
#include "mine.h"

int main (void) {
  FIELD field;
  PCELL cells;
  int i, bomb = -1, count = 0, expected, clear;
  BOOL passed;

  srand ((unsigned) time (NULL));
  if (!FieldCreate (&field, 3, 2)) return 1;

  if (!FieldPlaceBombs (&field, 1)) {
    FieldDestroy (&field);
    return 1;
  }

  for (i = 0; i < 6; i++)
    if (field.Cells[i].IsBomb) {
      bomb = i;
      count++;
    }

  passed = count == 1 &&
           FieldGetXY (&field, 0, 0) == &field.Cells[0] &&
           FieldGetXY (&field, 2, 1) == &field.Cells[5] &&
           FieldGetXY (&field, 3, 1) == NULL &&
           FieldGetXY (&field, -1, 0) == NULL &&
           FieldGetXY (&field, 0, 2) == NULL;

  FieldCountAdjacentBombs (&field);
  for (i = 0; passed && i < 6; i++) {
    /* In two rows, only the column distance can exceed one. */
    expected = i != bomb && abs (i % 3 - bomb % 3) <= 1;
    if (field.Cells[i].AdjacentBombs != expected)
      passed = FALSE;
  }

  if (passed) {
    clear = (bomb + 1) % 6;
    passed = FieldToggleMark (&field, clear % field.Width, clear / field.Width) &&
             field.Cells[clear].IsMarked &&
             !FieldUncover (&field, clear % field.Width, clear / field.Width) &&
             !field.Cells[clear].IsUncovered &&
             FieldToggleMark (&field, clear % field.Width, clear / field.Width) &&
             !field.Cells[clear].IsMarked &&
             !FieldUncover (&field, clear % field.Width, clear / field.Width) &&
             field.Cells[clear].IsUncovered &&
             !FieldToggleMark (&field, clear % field.Width, clear / field.Width) &&
             !field.Cells[clear].IsMarked;
  }

  if (passed)
    passed = FieldUncover (&field, bomb % field.Width, bomb / field.Width) &&
             field.Cells[bomb].IsUncovered;

  /* Reset must preserve the allocation and clear every cell. */
  cells = field.Cells;
  if (passed) {
    field.Cells[0].IsMarked = TRUE;
    passed = FieldReset (&field) &&
             field.Cells == cells && field.Width == 3 && field.Height == 2;
  }
  for (i = 0; passed && i < 6; i++)
    if (field.Cells[i].IsBomb || field.Cells[i].IsMarked ||
        field.Cells[i].IsUncovered || field.Cells[i].AdjacentBombs != 0)
      passed = FALSE;

  /* A corner mine leaves a zero area in the rightmost column. */
  if (passed) {
    field.Cells[0].IsBomb = TRUE;
    FieldCountAdjacentBombs (&field);
    passed = !FieldIsWon (&field) &&
             FieldToggleMark (&field, 0, 0) &&
             FieldIsWon (&field) &&
             FieldToggleMark (&field, 1, 0) &&
             !FieldIsWon (&field) &&
             FieldToggleMark (&field, 1, 0) &&
             FieldIsWon (&field) &&
             FieldToggleMark (&field, 0, 0) &&
             !FieldIsWon (&field);
  }
  if (passed) {
    passed = !FieldIsWon (&field) &&
             FieldToggleMark (&field, 1, 0) &&
             !FieldUncover (&field, 2, 1);
  }
  for (i = 0; passed && i < 6; i++)
    if (field.Cells[i].IsUncovered != (i == 2 || i == 4 || i == 5))
      passed = FALSE;

  if (passed)
    passed = !FieldIsWon (&field) &&
             FieldToggleMark (&field, 1, 0) &&
             !FieldUncover (&field, 1, 0) &&
             !FieldIsWon (&field) &&
             !FieldUncover (&field, 0, 1) &&
             FieldIsWon (&field) &&
             !field.Cells[0].IsUncovered;

  /* Reveal also includes marked mines without removing their flags. */
  if (passed) {
    passed = FieldToggleMark (&field, 0, 0);
    FieldUncoverAll (&field);
    passed = passed && field.Cells[0].IsMarked;
  }
  for (i = 0; passed && i < 6; i++)
    if (!field.Cells[i].IsUncovered)
      passed = FALSE;

  FieldDestroy (&field);
  return passed ? 0 : 1;
}
