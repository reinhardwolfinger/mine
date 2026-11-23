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

typedef enum _GAME_STATE {
  GamePlaying,
  GameWon,
  GameLost
} GAME_STATE;

static FIELD field;
static GAME_STATE state = GamePlaying;
static PCCELL exploded;
static HBITMAP bm;
static int bmWidth, bmHeight;

static BOOL OnCreate (HWND hwnd, LPCREATESTRUCT create) {
  BITMAP info;
  bm = LoadBitmap (create->hInstance, MAKEINTRESOURCE (BMP_FIELDS));
  if (bm == NULL) return FALSE;
  if (GetObject (bm, sizeof (info), &info) == 0) {
    DeleteObject (bm); return FALSE;
  }
  bmWidth = info.bmWidth;
  bmHeight = info.bmHeight / 16;
  if (!FieldCreate (&field, 9, 9)) { DeleteObject (bm); return FALSE;}
  if (!FieldPlaceBombs (&field, 10)) {
    DeleteObject (bm); FieldDestroy (&field); return FALSE;
  }
  FieldCountAdjacentBombs (&field);
  state = GamePlaying;
  return TRUE;
}

static void OnDestroy (HWND hwnd) {
  FieldDestroy (&field);
  DeleteObject (bm);
  PostQuitMessage (0);
}

static void PaintContent (HWND hwnd, const PAINTSTRUCT *ps) {
  int x, y; PCELL cell;
  HDC mem; HBITMAP old; int tile;
  mem = CreateCompatibleDC (ps->hdc);
  if (mem == NULL) return;
  old = (HBITMAP) SelectObject (mem, bm);
  SetStretchBltMode (ps->hdc, COLORONCOLOR);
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
      StretchBlt (ps->hdc, x * bmWidth * TILE_SCALE, y * bmHeight * TILE_SCALE, 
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

static void FinishMove (HWND hwnd) {
  if (state == GamePlaying && FieldIsWon (&field)) state = GameWon;
  InvalidateRect (hwnd, NULL, FALSE);
  if (state == GameWon) {
    UpdateWindow (hwnd);
    MessageBox (hwnd, L"Gewonnen!", L"Minesweeper",
                MB_OK | MB_ICONINFORMATION);
  }
}

static void OnLButtonUp (HWND hwnd, int x, int y, UINT flags) {
  if (x < 0 || y < 0 || state != GamePlaying) return;
  x /= bmWidth * TILE_SCALE;
  y /= bmHeight * TILE_SCALE;
  if (FieldUncover (&field, x, y)) {
    exploded = FieldGetXY (&field, x, y);
    state = GameLost;
    FieldUncoverAll (&field);
  }
  FinishMove (hwnd);
}

static void OnRButtonUp (HWND hwnd, int x, int y, UINT flags) {
  if (x < 0 || y < 0 || state != GamePlaying) return;
  x /= bmWidth * TILE_SCALE;
  y /= bmHeight * TILE_SCALE;
  if (!FieldToggleMark (&field, x, y)) return;
  FinishMove (hwnd);
}

static void OnKeyDown (HWND hwnd, UINT key, BOOL down, int repeat, UINT flags) {
  if (key != VK_F2) return;
  FieldReset (&field);
  FieldPlaceBombs (&field, 10);
  FieldCountAdjacentBombs (&field);
  exploded = NULL;
  state = GamePlaying;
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
    HANDLE_MSG (hwnd, WM_KEYDOWN, OnKeyDown);
  }
  return DefWindowProc (hwnd, message, wParam, lParam);
}

int WINAPI wWinMain (
    HINSTANCE instance, HINSTANCE previous, PWSTR command, int show) {
  const WCHAR classname[] = L"MineWindow";
  WNDCLASS wndclass = {0};
  HWND hwnd;
  MSG message;
  int result;
  RECT rc;

  wndclass.lpfnWndProc = WndProc;
  wndclass.hInstance = instance;
  wndclass.hCursor = LoadCursor (NULL, IDC_ARROW);
  wndclass.hbrBackground = (HBRUSH) (COLOR_WINDOW + 1);
  wndclass.lpszClassName = classname;

  if (!RegisterClass (&wndclass)) return 1;

  srand ((unsigned) time(NULL));

  hwnd = CreateWindowEx (
      0, classname, L"Minesweeper", WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
      NULL, NULL, instance, NULL);
  if (hwnd == NULL) return 1;

  SetRect (&rc, 0, 0, 
    field.Width * bmWidth * TILE_SCALE,
    field.Height * bmHeight * TILE_SCALE);
  if (AdjustWindowRectEx (&rc, WS_OVERLAPPEDWINDOW, FALSE, 0))
    SetWindowPos (hwnd, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  ShowWindow (hwnd, show);
  UpdateWindow (hwnd);

  while ((result = GetMessage (&message, NULL, 0, 0)) > 0) {
    TranslateMessage (&message);
    DispatchMessage (&message);
  }

  if (result == -1) { DestroyWindow (hwnd); return 1; }
  return (int) message.wParam;
}
