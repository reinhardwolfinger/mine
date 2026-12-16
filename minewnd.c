/*            |\
 *            | \
 *            |__\
 *            |
 *    +-----+-----+-----+
 *    |  1  |  F  |  #  |
 *    +-----+-----+-----+    M I N E S W E E P E R
 *    |  1  |  2  |  #  |
 *    +-----+-----+-----+    minewnd.c
 *    |     |  1  |  #  |    Win32 window and input handling
 *    +-----+-----+-----+    Copyright (c) 2026 Reinhard Wolfinger
 */

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
#include <time.h>
#include "mine.h"
#include "resource.h"

#define TILE_COVERED   0
#define TILE_MARKED    1
#define TILE_EXPLODED  3
#define TILE_BADMARK   4
#define TILE_BOMB      5
#define TILE_EMPTY    15

#define TILE_SCALE 2
#define WINDOW_STYLE (WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX))
#define TIMER_CLOCK 1

typedef enum _GAME_STATE {
  GameReady,
  GamePlaying,
  GameWon,
  GameLost
} GAME_STATE;

typedef struct _LEVEL {
  int Width;
  int Height;
  int Bombs;
} LEVEL;

static FIELD field;
static GAME_STATE state = GameReady;
static ULONGLONG startTime, endTime;
static PCCELL exploded;
static HBITMAP bm, numbers;
static int numwidth, numheight, fieldtop;
static int bmWidth, bmHeight;

static const LEVEL levels[] = {
  {9, 9, 10},
  {16, 16, 40},
  {30, 16, 99}
};

static int level;

static void ResizeWindow (HWND hwnd);

/* Game control */

static void StartGame (HWND hwnd) {
  if (state != GameReady) return;
  startTime = GetTickCount64 ();
  state = GamePlaying;
  SetTimer (hwnd, TIMER_CLOCK, 1000, NULL);
}

static void EndGame (HWND hwnd) {
  KillTimer (hwnd, TIMER_CLOCK);
  endTime = GetTickCount64 ();
}

static BOOL NewGame (HWND hwnd) {
  FIELD replacement;
  if (field.Cells == NULL ||
      field.Width != levels[level].Width ||
      field.Height != levels[level].Height) {
    if (!FieldCreate (&replacement,
        levels[level].Width, levels[level].Height)) return FALSE;
    FieldDestroy (&field);
    field = replacement;
  } else FieldReset (&field);

  if (!FieldPlaceBombs (&field, levels[level].Bombs)) return FALSE;
  FieldCountAdjacentBombs (&field);
  exploded = NULL;
  state = GameReady;
  EndGame (hwnd);
  InvalidateRect (hwnd, NULL, FALSE);
  return TRUE;
}

static LONG ReadTime (HKEY key, int place, DWORD *elapsed) {
  WCHAR name[] = L"Time1";
  DWORD size = sizeof (*elapsed);
  name[4] = (WCHAR) (L'0' + place);
  return RegGetValue (key, NULL, name, RRF_RT_REG_DWORD, NULL,
    elapsed, &size);
}

static LONG WriteTime (HKEY key, int place, DWORD elapsed) {
  WCHAR name[] = L"Time1";
  name[4] = (WCHAR) (L'0' + place);
  return RegSetValueEx (key, name, 0, REG_DWORD,
    (const BYTE *) &elapsed, sizeof (elapsed));
}

static void SetBestTime (DWORD elapsed) {
  WCHAR path[64]; HKEY key;
  LONG result; DWORD stored;
  int place, slot = 4;
  wsprintf (path, L"Software\\MySweeper\\BestTimes\\%d", level);
  result = RegCreateKeyEx (HKEY_CURRENT_USER, path, 0, NULL,
    REG_OPTION_NON_VOLATILE, KEY_QUERY_VALUE | KEY_SET_VALUE,
    NULL, &key, NULL);
  if (result != ERROR_SUCCESS) return;
  for (place = 1; place <=3; place++) {
    result = ReadTime (key, place, &stored);
    if (result == ERROR_FILE_NOT_FOUND) {
      slot = place;
      break;
    } else if (result != ERROR_SUCCESS) {
      break;
    } else if (elapsed < stored) {
      slot = place;
      break;
    }
  }
  for (place = 3; place > slot; place--) {
    result = ReadTime (key, place - 1, &stored);
    if (result == ERROR_FILE_NOT_FOUND) continue;
    if (result != ERROR_SUCCESS) break;
    result = WriteTime (key, place, stored);
    if (result != ERROR_SUCCESS) break;
  }
  if (place == slot) WriteTime (key, slot, elapsed);
  RegCloseKey (key);
}

static void FinishMove (HWND hwnd) {
  if (state == GamePlaying && FieldIsWon (&field)) {
    state = GameWon;
    FieldUncoverAll (&field);
  }
  InvalidateRect (hwnd, NULL, FALSE);
  if (state == GameWon || state == GameLost) EndGame (hwnd);
  if (state == GameWon) {
    UpdateWindow (hwnd);
    SetBestTime (endTime - startTime);
    MessageBox (hwnd, L"Gewonnen!", L"Minesweeper",
                MB_OK | MB_ICONINFORMATION);
  }
}

static void ChangeLevel (HWND hwnd, int next) {
  int oldlevel = level;
  level = next;
  if (!NewGame (hwnd)) level = oldlevel;
  else {
    CheckMenuRadioItem (GetMenu (hwnd),
        IDM_GAME_BEGINNER, IDM_GAME_PROFESSIONAL,
        IDM_GAME_BEGINNER + level, MF_BYCOMMAND);
    ResizeWindow (hwnd);
  }
}

/* Window and input handling */

static void ResizeWindow (HWND hwnd) {
  RECT rc;
  SetRect (&rc, 0, 0,
    field.Width * bmWidth * TILE_SCALE,
    fieldtop + field.Height * bmHeight * TILE_SCALE);
  if (AdjustWindowRectEx (&rc, WINDOW_STYLE, TRUE, 0))
    SetWindowPos (hwnd, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static void FreeResources (void) {
  FieldDestroy (&field);
  if (bm != NULL) DeleteObject (bm);
  if (numbers != NULL) DeleteObject (numbers);
  bm = NULL;
  numbers = NULL;
}

static BOOL OnCreate (HWND hwnd, LPCREATESTRUCT create) {
  BITMAP info;
  bm = LoadBitmap (create->hInstance, MAKEINTRESOURCE (BMP_FIELDS));
  if (bm == NULL) return FALSE;
  if (GetObject (bm, sizeof (info), &info) == 0) {
    FreeResources (); return FALSE;
  }
  bmWidth = info.bmWidth;
  bmHeight = info.bmHeight / 16;
  numbers = LoadBitmap (create->hInstance, MAKEINTRESOURCE (BMP_NUMBERS));
  if (numbers == NULL) { FreeResources (); return FALSE; }
  if (GetObject (numbers, sizeof (info), &info) == 0) {
    FreeResources (); return FALSE;
  }
  numwidth = info.bmWidth;
  numheight = info.bmHeight / 12;
  fieldtop = (numheight + 6) * TILE_SCALE;
  if (!NewGame (hwnd)) {
    FreeResources ();
    return FALSE;
  }
  return TRUE;
}

static void OnDestroy (HWND hwnd) {
  FreeResources ();
  EndGame (hwnd);
  PostQuitMessage (0);
}

static void PaintCounter (HDC hdc, HDC mem) {
  int remaining, digits[4], i;
  remaining = FieldRemainingBombs (&field, levels[level].Bombs);
  digits[0] = remaining < 0 ? 0 : 1;
  if (remaining < 0) remaining = -remaining;
  for (i = 3; i > 0; i--) {
    digits[i] = 11 - remaining % 10;
    remaining /= 10;
  }
  SelectObject (mem, numbers);
  for (i = 0; i < 4; i++)
    StretchBlt (hdc, (3 + i * numwidth) * TILE_SCALE, 3 * TILE_SCALE,
        numwidth * TILE_SCALE, numheight * TILE_SCALE,
        mem, 0, digits[i] * numheight, numwidth, numheight, SRCCOPY);
}

static void PaintTime (HDC hdc, HDC mem) {
  ULONGLONG elapsed = 0;
  int sec, min, digits[5], i, left;
  if (state == GamePlaying) elapsed = GetTickCount64 () - startTime;
  else if (state == GameWon || state == GameLost)
    elapsed = endTime - startTime;
  if (elapsed > (99UL * 60 + 59) * 1000)
    elapsed = (99UL * 60 + 59) * 1000;
  sec = (int) (elapsed / 1000);
  min = sec / 60;
  sec %= 60;
  digits[0] = 11 - min / 10;
  digits[1] = 11 - min % 10;
  digits[2] = 0;
  digits[3] = 11 - sec / 10;
  digits[4] = 11 - sec % 10;
  left = field.Width * bmWidth - 3 - 5 * numwidth;
  SelectObject (mem, numbers);
  for (i = 0; i < 5; i++)
    StretchBlt (hdc, (left + i * numwidth) * TILE_SCALE, 3 * TILE_SCALE,
      numwidth * TILE_SCALE, numheight * TILE_SCALE,
      mem, 0, digits[i] * numheight, numwidth, numheight, SRCCOPY);
}

static void PaintContent (HWND hwnd, const PAINTSTRUCT *ps) {
  int x, y; PCELL cell;
  HDC mem; HBITMAP old; int tile; RECT header;
  mem = CreateCompatibleDC (ps->hdc);
  if (mem == NULL) return;
  old = (HBITMAP) SelectObject (mem, bm);
  SetStretchBltMode (ps->hdc, COLORONCOLOR);
  SetRect (&header, 0, 0, field.Width * bmWidth * TILE_SCALE, fieldtop);
  FillRect (ps->hdc, &header, GetSysColorBrush (COLOR_BTNFACE));
  PaintCounter (ps->hdc, mem);
  PaintTime (ps->hdc, mem);
  SelectObject (mem, bm);
  for (x = 0; x < field.Width; x++)
    for (y = 0; y < field.Height; y++) {
      cell = FieldGetXY (&field, x, y);
      if (cell->IsUncovered)
        tile = cell->IsBomb ? TILE_BOMB : TILE_EMPTY - cell->AdjacentBombs;
      else
        tile = cell->IsMarked ? TILE_MARKED : TILE_COVERED;
      if (state == GameLost) {
        if (cell == exploded)
          tile = TILE_EXPLODED;
        else if (cell->IsMarked)
          tile = cell->IsBomb ? TILE_MARKED : TILE_BADMARK;
      }
      StretchBlt (ps->hdc, x * bmWidth * TILE_SCALE, fieldtop + y * bmHeight * TILE_SCALE, 
        bmWidth * TILE_SCALE, bmHeight * TILE_SCALE,
        mem, 0, tile * bmHeight, bmWidth, bmHeight, SRCCOPY);
    }
  SelectObject (mem, old);
  DeleteDC (mem);
}

static void OnPaint (HWND hwnd) {
  PAINTSTRUCT ps;
  BeginPaint (hwnd, &ps);
  PaintContent (hwnd, &ps);
  EndPaint (hwnd, &ps);
}

static void OnLButtonUp (HWND hwnd, int x, int y, UINT flags) {
  if (x < 0 || y < fieldtop || state == GameWon || state == GameLost) return;
  y -= fieldtop;
  x /= bmWidth * TILE_SCALE;
  y /= bmHeight * TILE_SCALE;
  if (FieldGetXY (&field, x, y) == NULL) return;
  StartGame (hwnd);
  if (FieldUncover (&field, x, y)) {
    exploded = FieldGetXY (&field, x, y);
    state = GameLost;
    FieldUncoverAll (&field);
  }
  FinishMove (hwnd);
}

static void OnRButtonUp (HWND hwnd, int x, int y, UINT flags) {
  if (x < 0 || y < fieldtop || state == GameWon || state == GameLost) return;
  y -= fieldtop;
  x /= bmWidth * TILE_SCALE;
  y /= bmHeight * TILE_SCALE;
  if (!FieldToggleMark (&field, x, y)) return;
  StartGame (hwnd);
  FinishMove (hwnd);
}

static void OnCommand (HWND hwnd, int id, HWND control, UINT notify) {
  switch (id) {
    case IDM_GAMENEW:
      NewGame (hwnd);
      break;
    case IDM_GAME_BEGINNER:
    case IDM_GAME_ADVANCED:
    case IDM_GAME_PROFESSIONAL:
      ChangeLevel (hwnd, id - IDM_GAME_BEGINNER);
      break;
    case IDM_QUIT:
      DestroyWindow (hwnd);
      break;
  }
}

static void OnTimer (HWND hwnd, UINT_PTR id) {
  if (id != TIMER_CLOCK || state != GamePlaying) return;
  InvalidateRect (hwnd, NULL, FALSE);
}

static LRESULT CALLBACK WndProc (
    HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
  switch (message) {
    HANDLE_MSG (hwnd, WM_CREATE, OnCreate);
    HANDLE_MSG (hwnd, WM_DESTROY, OnDestroy);
    HANDLE_MSG (hwnd, WM_PAINT, OnPaint);
    HANDLE_MSG (hwnd, WM_LBUTTONUP, OnLButtonUp);
    HANDLE_MSG (hwnd, WM_RBUTTONUP, OnRButtonUp);
    HANDLE_MSG (hwnd, WM_COMMAND, OnCommand);
    HANDLE_MSG (hwnd, WM_TIMER, OnTimer);
  }
  return DefWindowProc (hwnd, message, wParam, lParam);
}

int WINAPI wWinMain (
    HINSTANCE instance, HINSTANCE previous, PWSTR command, int show) {
  const WCHAR classname[] = L"MineWindow";
  WNDCLASS wndclass = {0}; HWND hwnd; HACCEL accel; MSG message;
  int result;

  wndclass.lpfnWndProc = WndProc;
  wndclass.hInstance = instance;
  wndclass.hCursor = LoadCursor (NULL, IDC_ARROW);
  wndclass.hbrBackground = (HBRUSH) (COLOR_WINDOW + 1);
  wndclass.lpszClassName = classname;
  wndclass.lpszMenuName = MAKEINTRESOURCE (IDM_MINE);
  wndclass.hIcon = LoadIcon (instance, MAKEINTRESOURCE (IDI_MINESWEEPER));

  if (!RegisterClass (&wndclass)) return 1;
  accel = LoadAccelerators (instance, MAKEINTRESOURCE (IDR_ACC1));
  if (accel == NULL) return 1;
  
  srand ((unsigned) time(NULL));

  hwnd = CreateWindowEx (
      0, classname, L"Minesweeper", WINDOW_STYLE,
      CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
      NULL, NULL, instance, NULL);
  if (hwnd == NULL) return 1;

  ResizeWindow (hwnd);
  ShowWindow (hwnd, show);
  UpdateWindow (hwnd);

  while ((result = GetMessage (&message, NULL, 0, 0)) > 0)
    if (!TranslateAccelerator (hwnd, accel, &message)) {
      TranslateMessage (&message);
      DispatchMessage (&message);
    }

  if (result == -1) { DestroyWindow (hwnd); return 1; }
  return (int) message.wParam;
}
