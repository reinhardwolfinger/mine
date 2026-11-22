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

#define CELL_SIZE 24

static FIELD field;

static BOOL OnCreate (HWND hwnd, LPCREATESTRUCT create) {
  if (!FieldCreate (&field, 9, 9)) return FALSE;
  if (!FieldPlaceBombs (&field, 10)) { FieldDestroy (&field); return FALSE; }
  FieldCountAdjacentBombs (&field);
  return TRUE;
}

static void OnDestroy (HWND hwnd) {
  FieldDestroy (&field);
  PostQuitMessage (0);
}

static void PaintContent (HWND hwnd, const PAINTSTRUCT *ps) {
  int x, y; RECT rc;
  for (x = 0; x < field.Width; x++)
    for (y = 0; y < field.Height; y++) {
      rc.left = x * CELL_SIZE;
      rc.top = y * CELL_SIZE;
      rc.right = rc.left + CELL_SIZE;
      rc.bottom = rc.top + CELL_SIZE;
      DrawFrameControl (ps->hdc, &rc, DFC_BUTTON, DFCS_BUTTONPUSH);
    }
}

static void OnPaint (HWND hwnd) {
  PAINTSTRUCT ps;
  BeginPaint (hwnd, &ps);
  PaintContent (hwnd, &ps);
  EndPaint (hwnd, &ps);
}

static void OnLButtonUp (HWND hwnd, int x, int y, UINT flags) {
  if (x < 0 || y < 0) return;
  if (FieldUncover (&field, x / CELL_SIZE, y / CELL_SIZE))
    FieldUncoverAll (&field);
  InvalidateRect (hwnd, NULL, FALSE);
}

static LRESULT CALLBACK WndProc (
    HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
  switch (message) {
    HANDLE_MSG (hwnd, WM_CREATE, OnCreate);
    HANDLE_MSG (hwnd, WM_DESTROY, OnDestroy);
    HANDLE_MSG (hwnd, WM_PAINT, OnPaint);
    HANDLE_MSG (hwnd, WM_LBUTTONUP, OnLButtonUp);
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
