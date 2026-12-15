/* Windows launcher for the WinForms frontend. No SDK required. */
#include <stdint.h>
#include <stddef.h>
#define WIN __declspec(dllimport)
typedef wchar_t W;
typedef void *Handle;
typedef uint32_t D;
typedef struct { D cb; W *reserved,*desktop,*title; D x,y,xsize,ysize,xc,yc,fill,flags; uint16_t show,reserved2; uint8_t *bytes; Handle in,out,err; } Startup;
typedef struct { Handle process,thread; D pid,tid; } Process;
WIN D GetModuleFileNameW(Handle,W*,D),GetWindowsDirectoryW(W*,D),GetTempPathW(D,W*),GetTempFileNameW(const W*,const W*,D,W*),GetFileAttributesW(const W*),GetConsoleProcessList(D*,D);
WIN int DeleteFileW(const W*),CreateDirectoryW(const W*,void*),RemoveDirectoryW(const W*),CreateProcessW(const W*,W*,void*,void*,int,D,void*,const W*,Startup*,Process*),CloseHandle(Handle),GetExitCodeProcess(Handle,D*);
WIN D WaitForSingleObject(Handle,D);
typedef struct { D low,high; } FileTime;
typedef struct { D attributes; FileTime created,accessed,written; D sizeHigh,sizeLow; } FileAttrs;
WIN int GetFileAttributesExW(const W*,int,FileAttrs*);
static int newer(const W *source,const W *exe){FileAttrs a,b;if(!GetFileAttributesExW(source,0,&a)||!GetFileAttributesExW(exe,0,&b))return 0;return a.written.high>b.written.high||(a.written.high==b.written.high&&a.written.low>b.written.low);}
WIN Handle GetConsoleWindow(void);
WIN int ShowWindow(Handle,int),MessageBoxW(Handle,const W*,const W*,D);
#define CAP 4096
static size_t length(const W*s){size_t i=0;while(s[i])i++;return i;}
static int append(W*d,const W*s,size_t cap){size_t a=length(d),b=length(s),i;if(a+b>=cap)return 0;for(i=0;i<=b;i++)d[a+i]=s[i];return 1;}
static int copy(W*d,const W*s,size_t cap){d[0]=0;return append(d,s,cap);}
static int join(W*d,const W*a,const W*b){return copy(d,a,CAP)&&append(d,b,CAP);}
static int file(const W*p){D a=GetFileAttributesW(p);return a!=0xffffffffu&&!(a&16u);}
static int arg(W*cmd,const W*s,size_t cap){/* Paths cannot contain literal quotes, and none end in a slash. */return (!cmd[0]||append(cmd,L" ",cap))&&append(cmd,L"\"",cap)&&append(cmd,s,cap)&&append(cmd,L"\"",cap);}
static int run(const W*exe,W*cmd){Startup si={0};Process pi={0};D rc=1;si.cb=sizeof(si);if(!CreateProcessW(exe,cmd,NULL,NULL,0,0x08000000u,NULL,NULL,&si,&pi))return 0;CloseHandle(pi.thread);if(WaitForSingleObject(pi.process,0xffffffffu)==0)GetExitCodeProcess(pi.process,&rc);CloseHandle(pi.process);return rc==0;}
static int error(const W*msg){MessageBoxW(NULL,msg,L"PQConvert",0x10);return 1;}
int pq_launch_gui(void){static W exe[CAP]={0},dir[CAP]={0},gui[CAP]={0},source[CAP]={0},compiler[CAP]={0},win[CAP]={0},temp[CAP]={0},tmpdir[CAP]={0},outarg[CAP]={0},cmd[CAP*4]={0};D n,pids[2];int rc=1,temporary=0;
    if(GetConsoleProcessList(pids,2)==1)ShowWindow(GetConsoleWindow(),0);
    n=GetModuleFileNameW(NULL,exe,CAP);if(!n||n>=CAP||!copy(dir,exe,CAP))return error(L"Cannot locate PQConvert.");
    while(n&&dir[n-1]!=L'\\'&&dir[n-1]!=L'/')n--;dir[n]=0;
    if(!join(gui,dir,L"pqconvert.winforms.exe")||!join(source,dir,L"src\\PQConvertForm.cs"))return error(L"PQConvert path is too long.");
    /* Recompile only if an existing frontend predates the updated source. */
    if(!file(gui)||newer(source,gui)){
        if(!file(source))return error(L"The WinForms source is missing. Extract the complete update.");
        n=GetWindowsDirectoryW(win,CAP);if(!n||n>=CAP)return error(L"Cannot locate Windows.");
        if(!join(compiler,win,L"\\Microsoft.NET\\Framework64\\v4.0.30319\\csc.exe")||!file(compiler)){
            if(!join(compiler,win,L"\\Microsoft.NET\\Framework\\v4.0.30319\\csc.exe")||!file(compiler))return error(L"Microsoft .NET Framework 4.x compiler was not found. The command-line converter is still available with arguments.");
        }
        n=GetTempPathW(CAP,temp);if(!n||n>=CAP||!GetTempFileNameW(temp,L"PQC",0,tmpdir))return error(L"Cannot create temporary WinForms build.");
        if(!DeleteFileW(tmpdir)||!CreateDirectoryW(tmpdir,NULL))return error(L"Cannot create temporary WinForms directory.");
        temporary=1;
        if(!join(gui,tmpdir,L"\\pqconvert.winforms.exe")||!join(outarg,L"/out:",gui))goto failed;
        if(!arg(cmd,compiler,CAP*4)||!append(cmd,L" /nologo /target:winexe /platform:anycpu /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Core.dll",CAP*4)||!arg(cmd,outarg,CAP*4)||!arg(cmd,source,CAP*4)||!run(compiler,cmd)||!file(gui))goto failed;
    }
    cmd[0]=0;if(!arg(cmd,gui,CAP*4)||!arg(cmd,exe,CAP*4)||!run(gui,cmd))goto failed;
    rc=0;goto done;
failed: error(L"Could not build or launch the WinForms interface. Make sure .NET Framework 4.5 or later is installed. You can still use pqconvert.exe INPUT from Command Prompt.");
done:if(temporary){DeleteFileW(gui);RemoveDirectoryW(tmpdir);}return rc;
}
