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

#define TILE_COVERED 0
#define TILE_MARKED  1
#define TILE_BOMB    5
#define TILE_EMPTY  15

#define TILE_SCALE 2

static FIELD field;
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

static void OnLButtonUp (HWND hwnd, int x, int y, UINT flags) {
  if (x < 0 || y < 0) return;
  if (FieldUncover (&field, x / (bmWidth * TILE_SCALE),
      y / (bmHeight * TILE_SCALE)))
    FieldUncoverAll (&field);
  InvalidateRect (hwnd, NULL, FALSE);
}

static void OnRButtonUp (HWND hwnd, int x, int y, UINT flags) {
  if (x < 0 || y < 0) return;
  if (FieldToggleMark (&field,
      x / (bmWidth * TILE_SCALE), y / (bmHeight * TILE_SCALE)))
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

  ShowWindow (hwnd, show);
  UpdateWindow (hwnd);

  while ((result = GetMessage (&message, NULL, 0, 0)) > 0) {
    TranslateMessage (&message);
    DispatchMessage (&message);
  }

  if (result == -1) { DestroyWindow (hwnd); return 1; }
  return (int) message.wParam;
}
