#include <windows.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <ctl3d.h>
#include <memory.h>
#include <string.h>
#include "mine.h"
#include "resource.h"

/*
 * Definitions
 */
 
#define INI_FILE            "winmine.ini"

#define FIELDS_NUMOF        16
#define FIELD_BOMBEXPLODE   3
#define FIELD_BOMB          5
#define FIELD_NEIGHBOUR     15
#define FIELD_MARKED        1
#define FIELD_COVERED       0
#define FIELD_BADMARK       4

#define NUMBERS_NUMOF       12
#define NUMBERS_EMPTY       1
#define NUMBERS_HYPHEN      0

#define TIMER               1
#define MAX_TIME            3599
#define NAME_UNKNOWN        "< unbekannt >"

/*
 * Functions
 */
 
long FAR PASCAL _export WndProc (HWND, UINT, UINT, LONG);
BOOL FAR PASCAL _export AboutDlgProc( HWND, UINT, UINT, LONG);
BOOL FAR PASCAL _export BestDlgProc( HWND, UINT, UINT, LONG);
BOOL FAR PASCAL _export NewBestDlgProc( HWND, UINT, UINT, LONG);

void OnBestDlgPaint(HWND);
void SetBestTime(time_t &tm);

/*
 * Global vars
 */
 
static FARPROC  lpfnNewBestDlgProc;

static char szAppName[] = "MySweeper" ;
CField      field;
int         nWidth, nHeight, nBombs;
BOOL        bGameStarted = FALSE;
char        sNewBestName[20];

int         aCounter[3], aTimer[5];
RECT        rcCounter, rcTimer, rcField;
BITMAP      bm;
HBITMAP     hFields, hNumbers;
short       cxSize, cySize, cyOffset;
BOOL        bCapture = FALSE;
HANDLE      hinst;
HWND        hwndMain;

/*
 * General tools
 */

void SetLevel( WORD level )
{
    // Schwierigkeitsgrad merken
    char szBuf[2];
    wsprintf(szBuf, "%u", (unsigned int) (level-IDM_GAME_BEGINNER));
    WritePrivateProfileString(szAppName, "Difficulty", szBuf, INI_FILE);
    
    // Level-Einstellungen
    switch(level)
    {
        case IDM_GAME_BEGINNER:
            nWidth = 8; nHeight = 8; nBombs = 10;
            break;
        case IDM_GAME_ADVANCED:
            nWidth = 16; nHeight = 16; nBombs = 40;
            break;
        case IDM_GAME_PROFESSIONAL:
            nWidth = 30; nHeight = 16; nBombs = 99;
            break;
    }
}
    
void ScreenToXY(POINT ptScreen, POINT &ptXY, const int cxSize, 
    const int cySize, const int cyOffset)
{
    div_t divX, divY;
    
    divX = div(ptScreen.x, cxSize);
    divY = div(ptScreen.y-cyOffset, cySize);
    
    ptXY.x = divX.quot;
    ptXY.y = divY.quot;
}

void XYtoScreenRect(POINT ptXY, RECT &rcScreen, const int cxSize,
    const int cySize, const int cyOffset)
{
    rcScreen.left   = ptXY.x * cxSize;
    rcScreen.top    = cyOffset + ptXY.y * cySize;
    rcScreen.right  = rcScreen.left + cxSize;
    rcScreen.bottom = rcScreen.top + cySize;
}

void GetCounterDigits( int aDigits[], int nSize, int nNum )
{
    div_t d;
    
    for( int i=nSize-1; i >= 0 ; i-- )
    {
        d = div(nNum, (int) pow(10.0, i));
        aDigits[i] = d.quot;
        nNum = d.rem;
    }
}

void GetTimerDigits(int aTimer[], int nSize, time_t tm)
{
    if(!bGameStarted && !field.IsExploded())
    {
        // Leere Zellen anzeigen
        for(int i=0; i < nSize; i++)
            aTimer[i] = NUMBERS_EMPTY;
        return;
    }
    
    // Minuten und Sekunden ermitteln
    int     nMin, nSec;
    time_t  tmNow;
    double  dSecs;
    
    if(!bGameStarted)
        return;
        
    time(&tmNow);   
    dSecs = difftime(tmNow, tm);
    max(dSecs, 99*60+59);   // maximimum
    int nSecs = (int) dSecs;
    
    // in Minuten und Sekunden umrechnen
    div_t divTime;
    divTime = div(nSecs, 60);
    nMin = divTime.quot;
    nSec = divTime.rem;
    
    // Zehner- und Einerstellen ermittlen
    div_t divMin, divSec;
    divMin = div(nMin, 10);
    divSec = div(nSec, 10);
    if(nSize == 5)
    {
        aTimer[0] = (NUMBERS_NUMOF-1) - divMin.quot;
        if(divMin.quot == 0)
            aTimer[0] = NUMBERS_EMPTY;
        aTimer[1] = (NUMBERS_NUMOF-1) - divMin.rem;
        aTimer[2] = NUMBERS_HYPHEN; // Bindestrich
        aTimer[3] = (NUMBERS_NUMOF-1) - divSec.quot;
        aTimer[4] = (NUMBERS_NUMOF-1) - divSec.rem;
    }
}

BOOL InvalidateFields( CField &field, HWND hwnd, const int nX, const int nY)
{
    POINT   ptXY;
    RECT    rcScreen;
    if( nX < 0 || nY < 0 || nX >= nWidth || nY >= nHeight )
        return FALSE;
        
    CMine* pMine = field.GetXY(nX, nY);
    ptXY.x = nX;
    ptXY.y = nY;
    if(pMine->IsUncovered())
        return (pMine->IsBomb());
        
    XYtoScreenRect(ptXY, rcScreen, cxSize, cySize, cyOffset);
    InvalidateRect(hwnd, &rcScreen, TRUE);
    pMine->Uncover();
    
    if(pMine->GetNumOfNeighbourBombs() == 0)
    {
        for( int nNeY=nY-1; nNeY-nY <= 1; nNeY++ )
            for( int nNeX=nX-1; nNeX-nX <=1; nNeX++ )
            {
                // nicht nX, nY selbst
                if(!(nNeX == nX && nNeY == nY))
                    InvalidateFields(field, hwnd, nNeX, nNeY);
            }
    }
                
    return (pMine->IsBomb());
}

void Draw3DBorder(HDC hdc, RECT &rc)
{
    HPEN hPen, hPenOld;
    
    hPen = CreatePen(PS_SOLID, 1, RGB(128,128,128));
    hPenOld = SelectObject(hdc, hPen);
    MoveTo(hdc, rc.right-1, rc.top-1);
    LineTo(hdc, rc.left-1,  rc.top-1);
    LineTo(hdc, rc.left-1,  rc.bottom);
    
    SelectObject(hdc, GetStockObject(WHITE_PEN));
    MoveTo(hdc, rc.right, rc.top);
    LineTo(hdc, rc.right, rc.bottom);
    LineTo(hdc, rc.left-1,  rc.bottom);
    
    DeleteObject(hPen);
    SelectObject(hdc, hPenOld);
}
    
void SetWindowSize(const HWND hwnd)
{
    RECT    rc;
    short   nW, nH;
            
    GetWindowRect(hwnd, &rc);
    nW = cxSize*nWidth + 2*GetSystemMetrics(SM_CXBORDER);
    nH = cyOffset + cySize*nHeight + 2*GetSystemMetrics(SM_CYBORDER)+
            GetSystemMetrics(SM_CYCAPTION)+
            GetSystemMetrics(SM_CYMENU);
            
    rc.right = min(rc.left+nW, GetSystemMetrics(SM_CXSCREEN));
    rc.bottom = min(rc.top+nH, GetSystemMetrics(SM_CYSCREEN));
    
    rc.left = rc.right - nW;
    rc.top = rc.bottom - nH;
            
    SetWindowPos( hwnd, HWND_TOP, rc.left, rc.top, 
        rc.right-rc.left, rc.bottom-rc.top, SWP_SHOWWINDOW );

    // Bombenzähler
    GetObject(hNumbers, sizeof(BITMAP), (LPSTR) &bm);

    rcCounter.left      = 3;
    rcCounter.top       = 3;
    rcCounter.right     = rcCounter.left + 
        (sizeof(aCounter)/sizeof(aCounter[0])) * bm.bmWidth;
    rcCounter.bottom    = rcCounter.top + bm.bmHeight / NUMBERS_NUMOF;
            
    // Zeit
    GetClientRect(hwnd, &rc);
    rcTimer.right   = rc.right - 3;
    rcTimer.left    = rcTimer.right - 
        (sizeof(aTimer)/sizeof(aTimer[0])) * bm.bmWidth;
    rcTimer.top     = 3;
    rcTimer.bottom  = rcTimer.top + bm.bmHeight / NUMBERS_NUMOF;

    // Spielfeldgröße
    rcField.left    = 0;
    rcField.top     = cyOffset;
    rcField.right   = nWidth * cxSize;
    rcField.bottom  = cyOffset + nHeight * cySize;
}

int iGetCurrentLevel()
{
    for(UINT w = IDM_GAME_BEGINNER; w <= IDM_GAME_PROFESSIONAL; w++)
    {
      if( GetMenuState(GetMenu(hwndMain), w, MF_BYCOMMAND & MF_CHECKED) 
          & MF_CHECKED )
        break;
    }
    return (int) (w-IDM_GAME_BEGINNER);
}

void EndGame(HWND hwnd)
{
    if(bGameStarted)
    {
        bGameStarted = FALSE;
        KillTimer(hwnd, TIMER);
    }
}

void OnTimer(HWND hwnd, WPARAM wParam)
{
    if(wParam == TIMER)
    {
        InvalidateRect(hwnd, &rcTimer, FALSE);
    }
}

void StartGame(HWND hwnd, time_t &tm)
{
    if(bGameStarted)
        EndGame(hwnd);
    bGameStarted = TRUE;
    time(&tm);
    if(!SetTimer(hwnd, TIMER, 1000, NULL))
        MessageBox(hwnd, "Keine Timer verfügbar. Zeitnehmung funktioniert nicht", "Minesweeper",
            MB_ICONSTOP | MB_OK);
    else
        OnTimer(hwnd, TIMER);
}

long OnMouse(UINT message, LPARAM lParam, HWND hwnd)
{
    HDC             hdcCursor, hdcMem;
    static RECT     rcCursor, rcOldCursor;

    POINT           ptXY, ptScreen, ptOrg;
    HBITMAP         hBitmapOld;
    CMine*          pMine;

    switch( message )
    {
        case WM_LBUTTONDOWN:    
            if(!bCapture)
            {
                bCapture = TRUE;
                SetCapture(hwnd);
                rcCursor.left   = 0;
                rcCursor.right  = 0;
                rcCursor.top    = 0;
                rcCursor.bottom = 0;
            }
            return 0;
            
        case WM_MOUSEMOVE:
            if(!bCapture)
                return 0;
        
            ptScreen = MAKEPOINT(lParam);
            if(field.IsExploded() || !PtInRect(&rcField, ptScreen))
                return 0;
            ScreenToXY(ptScreen, ptXY, cxSize, cySize, cyOffset);
            pMine = field.GetXY(ptXY.x, ptXY.y);
            
            CopyRect(&rcOldCursor, &rcCursor);
            rcCursor.left   = ptXY.x * cxSize;
            rcCursor.right  = rcCursor.left + cxSize;
            rcCursor.top    = cyOffset + ptXY.y * cySize;
            rcCursor.bottom = rcCursor.top + cySize;
                                    
            if(!EqualRect(&rcCursor, &rcOldCursor))
            {
                if(!IsRectEmpty(&rcOldCursor))
                {
                    InvalidateRect(hwnd, &rcOldCursor, TRUE);
                    rcOldCursor.left    = 0;
                    rcOldCursor.top     = 0;
                    rcOldCursor.right   = 0;
                    rcOldCursor.bottom  = 0;
                }
            
                if(!pMine->IsUncovered())
                {
                    hdcCursor = GetDC(hwnd);
                    hdcMem = CreateCompatibleDC( hdcCursor );
                    hBitmapOld = SelectObject(hdcMem, hFields);
                    ptOrg.x = 0;
                    ptOrg.y = (FIELDS_NUMOF-1) * cySize;
                    BitBlt(hdcCursor, rcCursor.left, rcCursor.top, 
                        rcCursor.right-rcCursor.left,
                        rcCursor.bottom-rcCursor.top,
                        hdcMem, ptOrg.x, ptOrg.y, SRCCOPY);
                                        
                    SelectObject(hdcMem, hBitmapOld);
                    DeleteDC(hdcMem);
                    ReleaseDC(hwnd, hdcCursor);
                }
            }
            return 0;
            
        case WM_LBUTTONUP:
            bCapture = FALSE;
            ReleaseCapture();
            if(!IsRectEmpty(&rcCursor))
                InvalidateRect(hwnd, &rcCursor, FALSE);
            return 0;
    }
    return 0;
}

int PASCAL WinMain (HANDLE hInstance, HANDLE hPrevInstance,
                    LPSTR lpszCmdLine, int nCmdShow)
    {
    HWND        hwnd ;
    MSG         msg ;
    WNDCLASS    wndclass ;
    HANDLE      hAccel;
    
    hinst = hInstance;

    if (!Ctl3dRegister(hinst))
    {
        MessageBox(NULL, "Failure: Ctl3dRegister()", szAppName,
            MB_OK | MB_ICONSTOP);
        return FALSE;
    }
    if (!Ctl3dAutoSubclass(hinst))
    {
        MessageBox(NULL, "Failure: Ctl3dAutoSubclass()", szAppName,
            MB_OK | MB_ICONSTOP);
        return FALSE;
    }

    if (!hPrevInstance) 
    {
        wndclass.style         = CS_HREDRAW | CS_VREDRAW ;
        wndclass.lpfnWndProc   = WndProc ;
        wndclass.cbClsExtra    = 0 ;
        wndclass.cbWndExtra    = 0 ;
        wndclass.hInstance     = hInstance ;
        wndclass.hIcon         = LoadIcon( hInstance, MAKEINTRESOURCE(IDI_MINESWEEPER));
        wndclass.hCursor       = LoadCursor (NULL, IDC_ARROW) ;
        wndclass.hbrBackground = GetStockObject (LTGRAY_BRUSH) ;
        wndclass.lpszMenuName  = MAKEINTRESOURCE(IDM_MINE);
        wndclass.lpszClassName = szAppName ;
        
        RegisterClass (&wndclass) ;
    }

    hwnd = CreateWindow (szAppName, szAppName,
                      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                      CW_USEDEFAULT, CW_USEDEFAULT,
                      CW_USEDEFAULT, CW_USEDEFAULT,
                      NULL, NULL, hInstance, NULL) ;

    hwndMain = hwnd;
    
    ShowWindow (hwnd, nCmdShow) ;
    UpdateWindow (hwnd) ;

    hAccel = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDR_ACC1));
            
    while (GetMessage (&msg, NULL, 0, 0))
    {
        if(!TranslateAccelerator(hwnd, hAccel, &msg))
        {
            TranslateMessage (&msg) ;
            DispatchMessage (&msg) ;
        }
    }

    Ctl3dUnregister(hinst);

    return msg.wParam ;
}

long FAR PASCAL _export WndProc (HWND hwnd, UINT message, UINT wParam,
                                                          LONG lParam)
{
    static FARPROC  lpfnAboutDlgProc;
    static FARPROC  lpfnBestDlgProc;
    static HANDLE   hInstance;
    static HICON    hIcon;

    HBITMAP         hBitmapOld;
    HDC             hdc, hdcMem;
    POINT           ptSize, ptOrg, ptScreen, ptXY;
    short           nFieldType;
    int             i;
    RECT            rcIntersect, rcScreen;

    PAINTSTRUCT     ps;
    CMine           *pMine;
    static time_t   tm;
    static WORD     wSelection = (WORD) IDM_GAME_BEGINNER + 
                        (WORD) GetPrivateProfileInt(szAppName, "Difficulty", 0, 
                                                INI_FILE);
    static HMENU    hMenu = GetMenu(hwnd);
    
    switch (message)
    {
        case WM_CREATE:
            hInstance = ((LPCREATESTRUCT) lParam)->hInstance;
            lpfnAboutDlgProc = MakeProcInstance((FARPROC) AboutDlgProc,
                hInstance);
            lpfnBestDlgProc = MakeProcInstance((FARPROC) BestDlgProc,
                hInstance);
            lpfnNewBestDlgProc = MakeProcInstance((FARPROC) NewBestDlgProc,
                hInstance);

            // Spielfeld erzeugen
            SetLevel( wSelection );
            CheckMenuItem(hMenu, wSelection, MF_CHECKED);
            field.Create(nWidth, nHeight, nBombs);

            cxSize = cySize = 16;
            cyOffset = 29;

            hFields  = LoadBitmap( hInstance, MAKEINTRESOURCE(BMP_FIELDS) );
            hNumbers = LoadBitmap( hInstance, MAKEINTRESOURCE(BMP_NUMBERS) );
            hIcon    = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MINESWEEPER));

            SetWindowSize(hwnd);
                
            InvalidateRect(hwnd, NULL, TRUE);
            return 0 ;

            case WM_QUERYDRAGICON:
                return (hIcon);
                
            case WM_PAINT:
                if(!GetUpdateRect(hwnd, NULL, TRUE))
                    return 0;
                
                hdc = BeginPaint (hwnd, &ps);
                hdcMem = CreateCompatibleDC( hdc );
                
                // Anzahl der Bomben anzeigen
                if(IntersectRect(&rcIntersect, &rcCounter, &ps.rcPaint))
                {
                    Draw3DBorder(hdc, rcCounter);
                    hBitmapOld = SelectObject(hdcMem, hNumbers);
                    GetCounterDigits( aCounter, sizeof(aCounter)/sizeof(aCounter[0]),
                        field.GetNumOfHidden() );
                        
                    // Bitmap-ID's zuordnen und ausgeben
                    ptSize.x = (rcCounter.right - rcCounter.left)/
                        (sizeof(aCounter)/sizeof(aCounter[0]));
                    ptSize.y = rcCounter.bottom - rcCounter.top;
                    for(i=0; i < sizeof(aCounter)/sizeof(aCounter[0]); i++)
                    {
                        aCounter[i] = (NUMBERS_NUMOF-1) - aCounter[i];
                        ptOrg.x = 0;
                        ptOrg.y = ptSize.y * aCounter[i];
                        BitBlt(hdc, 
                            3 + (sizeof(aCounter)/sizeof(aCounter[0])-i-1)*ptSize.x,
                            3, ptSize.x, ptSize.y,
                            hdcMem, ptOrg.x, ptOrg.y, SRCCOPY);
                    }
                    SelectObject(hdcMem, hBitmapOld);
                }
                
                // Zeit ausgeben
                if(IntersectRect(&rcIntersect, &rcTimer, &ps.rcPaint))
                {
                    Draw3DBorder(hdc, rcTimer);
                    GetTimerDigits(aTimer, sizeof(aTimer)/sizeof(aTimer[0]), tm);
                    hBitmapOld = SelectObject(hdcMem, hNumbers);
                    ptSize.x = (rcCounter.right - rcCounter.left)/
                        (sizeof(aCounter)/sizeof(aCounter[0]));
                    ptSize.y = rcCounter.bottom - rcCounter.top;

                    for(i=0; i < sizeof(aTimer)/sizeof(aTimer[0]); i++)
                    {
                        ptOrg.x = 0;
                        ptOrg.y = ptSize.y * aTimer[i];
                        BitBlt(hdc, 
                            rcTimer.left + i*ptSize.x,
                            rcTimer.top, ptSize.x, ptSize.y,
                            hdcMem, ptOrg.x, ptOrg.y, SRCCOPY);
                    }
                    SelectObject(hdcMem, hBitmapOld);
                }

                hBitmapOld = SelectObject( hdcMem, hFields );
                SetMapMode( hdcMem, GetMapMode(hdc) );
                GetObject(hFields, sizeof(BITMAP), (LPSTR) &bm);
                
                ptSize.x = bm.bmWidth;
                ptSize.y = bm.bmHeight / FIELDS_NUMOF;
                
                // Minenfelder zeichnen
                int nX, nY;
                pMine;
                for( nY=0; nY < nHeight; nY++ )
                {
                    for( nX=0; nX < nWidth; nX++ )
                    {
                        ptXY.x = nX;
                        ptXY.y = nY;
                        XYtoScreenRect(ptXY, rcScreen, cxSize, cySize, cyOffset);
                        if(IntersectRect(&rcIntersect, &rcScreen, &ps.rcPaint))
                        {
                            pMine = field.GetXY(nX, nY);
                            if( pMine->IsUncovered() )
                            {
                                if( pMine->IsBomb() )
                                {
                                    nFieldType = FIELD_BOMBEXPLODE;
                                }
                                else
                                    nFieldType = FIELD_NEIGHBOUR - 
                                        pMine->GetNumOfNeighbourBombs();
                            }
                            else
                            {
                                if( field.IsExploded() )
                                {
                                    if( pMine->IsMarked() )
                                        if( pMine->IsBomb() )
                                            nFieldType = FIELD_MARKED;
                                        else
                                            nFieldType = FIELD_BADMARK;
                                    else
                                        if( pMine->IsBomb() )
                                            nFieldType = FIELD_BOMB;
                                        else
                                            nFieldType = FIELD_COVERED;
                                }
                                else
                                {
                                    if( pMine->IsMarked() )
                                        nFieldType = FIELD_MARKED;
                                    else
                                        nFieldType = FIELD_COVERED;
                                }
                            }
                            // Bitmap zeichnen
                            ptOrg.x = 0;
                            ptOrg.y = nFieldType * cySize;
                            
                            //DPtoLP(hdc, &ptOrg, 1);
                            BitBlt( hdc, nX*cxSize, cyOffset + nY*cySize, ptSize.x, ptSize.y,
                                hdcMem, ptOrg.x, ptOrg.y, SRCCOPY);
                        }
                    }
                }
                
                SelectObject( hdcMem, hBitmapOld );
                DeleteDC(hdcMem);

                EndPaint (hwnd, &ps) ;
                return 0 ;
                
            case WM_TIMER:
                OnTimer(hwnd, wParam);
                return 0;

            case WM_DESTROY:
                DeleteObject(hNumbers);
                DeleteObject( hFields );
                if(bGameStarted)
                    EndGame(hwnd);
                PostQuitMessage (0) ;
                return 0 ;
               
            case WM_LBUTTONDOWN:
                OnMouse(message, lParam, hwnd);
                OnMouse(WM_MOUSEMOVE, lParam, hwnd);
                
            case WM_MOUSEMOVE:
                return OnMouse(message, lParam, hwnd);
                
            case WM_CANCELMODE:
                return OnMouse(WM_LBUTTONUP, NULL, hwnd);
                
            case WM_LBUTTONUP:
                if(bCapture)
                    OnMouse(message, lParam, hwnd);
                else
                    return 0;
                
                if( field.IsExploded() )
                {
                    //MessageBeep(MB_OK);
                    return 0;
                }
                
                ptScreen = MAKEPOINT(lParam);
                if(!PtInRect(&rcField, ptScreen))
                    return 0;

                if(!bGameStarted)
                    StartGame(hwnd, tm);
                
                ScreenToXY(ptScreen, ptXY, cxSize, cySize, cyOffset);

                pMine = field.GetXY(ptXY.x, ptXY.y);
                if(pMine)
                {
                    if( !pMine->IsUncovered() )
                    {
                        if( pMine->IsBomb())
                        {
                            EndGame(hwnd);
                            field.SetExploded();
                            pMine->Uncover();
                            //XYtoScreenRect(ptXY, rcScreen, cxSize, cySize, cyOffset);
                            InvalidateRect(hwnd, NULL, TRUE);
                            //MessageBeep(MB_OK);
                        }
                        else
                        {
                            InvalidateFields( field, hwnd, ptXY.x, ptXY.y);
                        }
                    }
                }
                return 0;
                
            case WM_RBUTTONUP:
                if( field.IsExploded() )
                {
                    //MessageBeep(MB_OK);
                    return 0;
                }
                
                ptScreen = MAKEPOINT(lParam);
                if(ptScreen.y < cyOffset)
                    return 0;

                if(!bGameStarted)
                    StartGame(hwnd, tm);
                
                ScreenToXY(ptScreen, ptXY, cxSize, cySize, cyOffset);
                
                pMine = field.GetXY(ptXY.x, ptXY.y);
                if(pMine)
                {
                    if(!pMine->IsUncovered())
                    {
                        if(field.ToogleMark(ptXY.x, ptXY.y))
                        {
                            XYtoScreenRect(ptXY, rcScreen, cxSize, cySize, cyOffset);
                            InvalidateRect(hwnd, &rcScreen, TRUE);
                            if( field.GetNumOfFound() == field.GetNumOfBombs() )
                            {
                                EndGame(hwnd);
                                field.SetExploded();
                                SetBestTime(tm);
                            }
                            InvalidateRect(hwnd, &rcCounter, TRUE);
                        }
                        else
                            ;
                            //MessageBeep( MB_OK );
                    }
                }
                return 0;
            case WM_COMMAND:
                if(!LOWORD(lParam))
                {
                    switch( wParam )
                    {
                        case IDM_GAMENEW:
                            // behandlung unten
                            break;
                        case IDM_GAME_BEGINNER:
                        case IDM_GAME_ADVANCED:
                        case IDM_GAME_PROFESSIONAL:
                            SetLevel(wParam);
                            break;
                        case IDM_ABOUT:
                            DialogBox(hInstance, MAKEINTRESOURCE(IDD_ABOUT),
                                hwnd, lpfnAboutDlgProc);
                            break;
                        case IDM_GAME_BESTTIMES:
                            DialogBox(hInstance, MAKEINTRESOURCE(IDD_BESTTIMES),
                                hwnd, lpfnBestDlgProc);
                            break;
                        /*case IDM_GAME_NEWBEST:
                            SetBestTime(tm);
                            break;*/
                        case IDM_QUIT:
                            DestroyWindow(hwnd);
                            break;
                    }
                    if( wParam >= IDM_GAMENEW &&
                        wParam <= IDM_GAME_PROFESSIONAL )
                    {
                        if( wParam != IDM_GAMENEW )
                        {
                            CheckMenuItem(hMenu, wSelection, MF_UNCHECKED);
                            CheckMenuItem(hMenu, wParam, MF_CHECKED);
                            wSelection = wParam;
                        }
                        field.Reset( nWidth, nHeight, nBombs );
                        SetWindowSize(hwnd);
                        InvalidateRect( hwnd, NULL, TRUE );
                        EndGame(hwnd);
                    }
                }
                return 0;
          }

     return DefWindowProc (hwnd, message, wParam, lParam) ;
}

BOOL FAR PASCAL _export AboutDlgProc( HWND hDlg, UINT message, 
    UINT wParam, LONG lParam)
{
    switch( message )
    {
        case WM_INITDIALOG:
            return TRUE;
        
        case WM_COMMAND:
            switch( wParam )
            {
                case IDOK:
                case IDCANCEL:
                    EndDialog( hDlg, 0 );
                    return TRUE;
            }
            break;
    }
    return FALSE;
}

void DeleteBestTimes()
{                                 
  char sEntry[10];
  int iLevel = iGetCurrentLevel();
  
  for(int i=0; i < 3; i++)
  {
    wsprintf(sEntry, "Name%u_%u", iLevel, i+1);
    WritePrivateProfileString(szAppName, sEntry, NULL, INI_FILE);
    wsprintf(sEntry, "Time%u_%u", iLevel, i+1);
    WritePrivateProfileString(szAppName, sEntry, NULL, INI_FILE);
  }
} 
  
BOOL FAR PASCAL _export BestDlgProc( HWND hDlg, UINT message, 
    UINT wParam, LONG lParam)
{
    switch( message )
    {
        case WM_INITDIALOG:
            return TRUE;
        
        case WM_COMMAND:
            switch( wParam )
            {
                case IDOK:
                    EndDialog( hDlg, 0 );
                    return TRUE;
                case IDC_B_DELBEST:
                    DeleteBestTimes();
                    InvalidateRect(hDlg, NULL, FALSE);
                    UpdateWindow(hDlg);
                    break;
            }
            break;
        case WM_PAINT:
            OnBestDlgPaint(hDlg);
            break;
    }
    return FALSE;
}

void PaintTime(HWND hctrl, int aTime[])
{
    HDC         hdc, hdcMem;
    RECT        rc;
    BITMAP      bm;
    HBITMAP     hBitmapOld;

    GetObject(hNumbers, sizeof(BITMAP), (LPSTR) &bm);
    bm.bmHeight /= NUMBERS_NUMOF;

    hdc = GetDC(hctrl);
    hdcMem = CreateCompatibleDC( hdc );
        
    GetClientRect(hctrl, &rc);
    rc.right = rc.left + 5 * bm.bmWidth;
    rc.bottom = rc.top + bm.bmHeight;
        
    Draw3DBorder(hdc, rc);
        
    hBitmapOld = SelectObject(hdcMem, hNumbers);
    
    for(int j=0; j < 5; j++)
    {
        BitBlt(hdc, 
            rc.left + j*bm.bmWidth, rc.top, 
            bm.bmWidth, bm.bmHeight,
            hdcMem, 0, bm.bmHeight * aTime[j], SRCCOPY);
    }
    SelectObject(hdcMem, hBitmapOld);
    
    DeleteDC(hdcMem);
    ReleaseDC(hctrl, hdc);
}

void OnBestDlgPaint(HWND hdlg)
{
    HWND        hctrl;
    int         aTime[5], iSec;
    div_t       time, dig;
    char        sEntry[10];
    WORD        w;
    char        sName[20];
    
    // Spielstufe anzeigen
    for(w = IDM_GAME_BEGINNER; w <= IDM_GAME_PROFESSIONAL; w++)
    {
        if( GetMenuState(GetMenu(hwndMain), w, MF_BYCOMMAND & MF_CHECKED) 
            & MF_CHECKED )
        {
            switch(w)
            {
                case IDM_GAME_BEGINNER:
                    SetWindowText(GetDlgItem(hdlg, IDS_BESTTIMES_LEVEL), 
                        "Anfänger");
                    break;
                case IDM_GAME_ADVANCED:
                    SetWindowText(GetDlgItem(hdlg, IDS_BESTTIMES_LEVEL), 
                        "Fortgeschrittene");
                    break;
                case IDM_GAME_PROFESSIONAL:
                    SetWindowText(GetDlgItem(hdlg, IDS_BESTTIMES_LEVEL), 
                        "Profis");
                    break;
            }
            break;
        }
    }

    // Zeiten ausgeben
    aTime[2] = 0; // Trennstrich
    w -= IDM_GAME_BEGINNER;
        
    for(int i=0; i < 3; i++)
    {
        wsprintf(sEntry, "Name%u_%u", w, i+1);
        GetPrivateProfileString(szAppName, sEntry, NAME_UNKNOWN,
          sName, 20, INI_FILE);
        SetWindowText(GetDlgItem(hdlg, IDC_S_NAME1 + i), sName);
        
        hctrl = GetDlgItem(hdlg, IDC_S_TIME1+i);
        InvalidateRect(hctrl, NULL, TRUE);
        UpdateWindow(hctrl);
        
        // Bestzeiten aus INI-lesen
        wsprintf(sEntry, "Time%u_%u", w, i+1);
        iSec = GetPrivateProfileInt(szAppName,sEntry, MAX_TIME, INI_FILE);
        if(iSec == MAX_TIME)
        {
          aTime[0] = 1;
          aTime[1] = 1;
          aTime[2] = 1;
          aTime[3] = 1;
          aTime[4] = 1;
        }
        else
        {
          time = div(iSec, 60);
          //time.rem = iSec - time.quot*60;
          dig = div(time.quot, 10);
          aTime[0] = (NUMBERS_NUMOF-1)-dig.quot;
          aTime[1] = (NUMBERS_NUMOF-1)-dig.rem;
          dig = div(time.rem, 10);
          aTime[3] = (NUMBERS_NUMOF-1)-dig.quot;
          aTime[4] = (NUMBERS_NUMOF-1)-dig.rem;
        }
        PaintTime(hctrl, aTime);
    }
}

BOOL FAR PASCAL _export NewBestDlgProc( HWND hdlg, UINT message, 
    UINT wParam, LONG lParam)
{
    switch( message )
    {
        case WM_INITDIALOG:
            SendMessage(GetDlgItem(hdlg, IDC_E_NAME), EM_LIMITTEXT,
              (WPARAM) 20, 0);
            SetFocus(GetDlgItem(hdlg, IDC_E_NAME));
            return FALSE;
        
        case WM_COMMAND:
            switch( wParam )
            {
                case IDOK:
                    GetWindowText(GetDlgItem(hdlg, IDC_E_NAME), 
                      sNewBestName, 20);
                    EndDialog( hdlg, 0 );
                    return TRUE;
            }
            break;
    }
    return FALSE;
}

void SetBestTime(time_t &tm)
{
  time_t  tmNow;
  double  dSecs;
  int     nSecs, nBest, iLevel;
  char    sEntry[10], sValue[10], sBestName[20];
  BOOL    bBest = FALSE;
    
  iLevel = iGetCurrentLevel();
    
  time(&tmNow);   
  dSecs = difftime(tmNow, tm);
  max(dSecs, 99*60+59);   // maximimum
  nSecs = (int) dSecs;
    
  for(int i=0; i < 3; i++)
  {
    wsprintf(sEntry, "Time%u_%u", iLevel, i+1);
    nBest = GetPrivateProfileInt(szAppName, sEntry, MAX_TIME, INI_FILE);
    if(!bBest && nSecs < nBest)
    {
      sNewBestName[0] = 0;
      DialogBox(hinst, MAKEINTRESOURCE(IDD_NEWBESTTIME),
        hwndMain, lpfnNewBestDlgProc);
      bBest = TRUE;
    }
        
    if(bBest)
    {        
      wsprintf(sEntry, "Name%u_%u", iLevel, i+1);
      GetPrivateProfileString(szAppName, sEntry, NAME_UNKNOWN,
        sBestName, 20, INI_FILE);
           
      WritePrivateProfileString(szAppName, sEntry, sNewBestName, INI_FILE);
      wsprintf(sEntry, "Time%u_%u", iLevel, i+1);
      wsprintf(sValue, "%u", nSecs);
      WritePrivateProfileString(szAppName, sEntry, sValue, INI_FILE);

      strcpy(sNewBestName, sBestName);
      nSecs = nBest;
    }
  }
}

