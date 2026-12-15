#ifndef WINMINI_H
#define WINMINI_H
/* Minimal Windows x64 ABI declarations for SDK-free LLVM builds. */
#include <stdint.h>
#include <stddef.h>
#define WIN __declspec(dllimport)
typedef void *HANDLE,*HWND,*HINSTANCE,*HDC,*HBRUSH,*HFONT,*HGDIOBJ,*HICON,*HCURSOR,*HMENU,*HWAVEOUT;
typedef uint32_t DWORD,UINT;typedef int32_t BOOL,LONG;typedef uintptr_t WPARAM;typedef intptr_t LPARAM,LRESULT;typedef const wchar_t *LPCWSTR;
typedef struct {LONG x,y;} POINT;
typedef struct {LONG left,top,right,bottom;} RECT;
typedef LRESULT (*WNDPROC)(HWND,UINT,WPARAM,LPARAM);
typedef struct {UINT style;WNDPROC lpfnWndProc;int cbClsExtra,cbWndExtra;HINSTANCE hInstance;HICON hIcon;HCURSOR hCursor;HBRUSH hbrBackground;LPCWSTR lpszMenuName,lpszClassName;} WNDCLASSW;
typedef struct {HWND hwnd;UINT message;WPARAM wParam;LPARAM lParam;DWORD time;POINT pt;DWORD lPrivate;} MSG;
typedef struct {HDC hdc;BOOL fErase;RECT rcPaint;BOOL fRestore,fIncUpdate;uint8_t rgbReserved[32];} PAINTSTRUCT;
typedef struct {DWORD lStructSize;HWND hwndOwner;HINSTANCE hInstance;LPCWSTR lpstrFilter;wchar_t *lpstrCustomFilter;DWORD nMaxCustFilter,nFilterIndex;wchar_t *lpstrFile;DWORD nMaxFile;wchar_t *lpstrFileTitle;DWORD nMaxFileTitle;LPCWSTR lpstrInitialDir,lpstrTitle;DWORD Flags;uint16_t nFileOffset,nFileExtension;LPCWSTR lpstrDefExt;LPARAM lCustData;void *lpfnHook;LPCWSTR lpTemplateName;void *pvReserved;DWORD dwReserved,FlagsEx;} OPENFILENAMEW;
typedef struct {DWORD biSize;LONG biWidth,biHeight;uint16_t biPlanes,biBitCount;DWORD biCompression,biSizeImage;LONG biXPelsPerMeter,biYPelsPerMeter;DWORD biClrUsed,biClrImportant;} BITMAPINFOHEADER;
typedef struct {BITMAPINFOHEADER bmiHeader;DWORD bmiColors[1];} BITMAPINFO;
#pragma pack(push,1)
typedef struct {uint16_t wFormatTag,nChannels;DWORD nSamplesPerSec,nAvgBytesPerSec;uint16_t nBlockAlign,wBitsPerSample,cbSize;} WAVEFORMATEX;
#pragma pack(pop)
typedef struct WaveHdr {char *lpData;DWORD dwBufferLength,dwBytesRecorded;uintptr_t dwUser;DWORD dwFlags,dwLoops;struct WaveHdr *lpNext;uintptr_t reserved;} WAVEHDR;
WIN HINSTANCE GetModuleHandleW(LPCWSTR);WIN wchar_t *GetCommandLineW(void);WIN void ExitProcess(UINT);WIN HANDLE LocalFree(HANDLE);
WIN wchar_t **CommandLineToArgvW(LPCWSTR,int*);WIN void DragAcceptFiles(HWND,BOOL);WIN UINT DragQueryFileW(HANDLE,UINT,wchar_t*,UINT);WIN void DragFinish(HANDLE);
WIN uint16_t RegisterClassW(const WNDCLASSW*);WIN HWND CreateWindowExW(DWORD,LPCWSTR,LPCWSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,void*);
WIN LRESULT DefWindowProcW(HWND,UINT,WPARAM,LPARAM);WIN BOOL ShowWindow(HWND,int),UpdateWindow(HWND),GetClientRect(HWND,RECT*),InvalidateRect(HWND,const RECT*,BOOL),MoveWindow(HWND,int,int,int,int,BOOL),EnableWindow(HWND,BOOL),SetWindowTextW(HWND,LPCWSTR),DestroyWindow(HWND);
WIN HCURSOR LoadCursorW(HINSTANCE,LPCWSTR);WIN HICON LoadIconW(HINSTANCE,LPCWSTR);WIN HDC BeginPaint(HWND,PAINTSTRUCT*);WIN BOOL EndPaint(HWND,const PAINTSTRUCT*);WIN int FillRect(HDC,const RECT*,HBRUSH),GetMessageW(MSG*,HWND,UINT,UINT),MessageBoxW(HWND,LPCWSTR,LPCWSTR,UINT),wsprintfW(wchar_t*,LPCWSTR,...);WIN BOOL TranslateMessage(const MSG*);WIN LRESULT DispatchMessageW(const MSG*),SendMessageW(HWND,UINT,WPARAM,LPARAM);WIN void PostQuitMessage(int);
WIN HGDIOBJ GetStockObject(int);WIN int SetStretchBltMode(HDC,int),StretchDIBits(HDC,int,int,int,int,int,int,int,int,const void*,const BITMAPINFO*,UINT,DWORD);
WIN BOOL GetOpenFileNameW(OPENFILENAMEW*);
WIN UINT waveOutOpen(HWAVEOUT*,UINT,const WAVEFORMATEX*,uintptr_t,uintptr_t,DWORD),waveOutPrepareHeader(HWAVEOUT,WAVEHDR*,UINT),waveOutWrite(HWAVEOUT,WAVEHDR*,UINT),waveOutUnprepareHeader(HWAVEOUT,WAVEHDR*,UINT),waveOutReset(HWAVEOUT),waveOutClose(HWAVEOUT),waveOutPause(HWAVEOUT),waveOutRestart(HWAVEOUT);
WIN HWND SetCapture(HWND),GetCapture(void);WIN BOOL ReleaseCapture(void);
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_CAPTURECHANGED 0x0215
#define WM_CANCELMODE 0x001f
#define WM_DESTROY 2
#define WM_SIZE 5
#define WM_PAINT 15
#define WM_CLOSE 16
#define WM_ERASEBKGND 20
#define WM_SETFONT 48
#define WM_COMMAND 273
#define WM_DROPFILES 563
#define MM_WOM_DONE 957
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_OVERLAPPEDWINDOW 0x00cf0000u
#define WS_CLIPCHILDREN 0x02000000u
#define BS_AUTOCHECKBOX 3
#define BM_GETCHECK 0x00f0
#define BM_SETCHECK 0x00f1
#define WHDR_DONE 1
#define WHDR_BEGINLOOP 4
#define WHDR_ENDLOOP 8
#define CALLBACK_WINDOW 0x10000u
#define CW_USEDEFAULT ((int)0x80000000u)
#endif
