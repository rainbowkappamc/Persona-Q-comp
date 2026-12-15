@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "TOOLBIN="
if exist "%~dp0llvm\bin\clang.exe" set "TOOLBIN=%~dp0llvm\bin\"
if exist "%~dp0..\..\platform\3ds\llvm\bin\clang.exe" set "TOOLBIN=%~dp0..\..\platform\3ds\llvm\bin\"
if exist "%~dp0..\platform\3ds\llvm\bin\clang.exe" set "TOOLBIN=%~dp0..\platform\3ds\llvm\bin\"
if not exist build mkdir build
for %%L in (msvcrt kernel32 ole32 user32) do (
  "%TOOLBIN%lld-link.exe" /lib /def:tools/%%L.def /machine:x64 /out:build/%%L.lib
  if errorlevel 1 goto failed
)
"%TOOLBIN%clang.exe" --target=x86_64-pc-windows-msvc -std=c99 -ffreestanding -fno-stack-protector -mno-stack-arg-probe -O2 -Wall -Wextra -Werror -c src/pqconvert.c -o build/pqconvert.obj
if errorlevel 1 goto failed
"%TOOLBIN%clang.exe" --target=x86_64-pc-windows-msvc -std=c99 -ffreestanding -fno-stack-protector -mno-stack-arg-probe -O2 -Wall -Wextra -Werror -c src/pqgui_launcher.c -o build/pqgui_launcher.obj
if errorlevel 1 goto failed
for %%S in (core convert PqAdx PqTextureDecode AsdGxTexture AsdTexTMX model AsdGfxModel) do (
  "%TOOLBIN%clang.exe" --target=x86_64-pc-windows-msvc -std=c99 -ffreestanding -fno-stack-protector -mno-stack-arg-probe -O2 -Wall -Wextra -Werror -I../pqview/include -c ../pqview/src/%%S.c -o build/%%S.obj
  if errorlevel 1 goto failed
)
"%TOOLBIN%lld-link.exe" /entry:mainCRTStartup /subsystem:console /machine:x64 /nodefaultlib /out:pqconvert.exe build/pqconvert.obj build/pqgui_launcher.obj build/core.obj build/convert.obj build/PqAdx.obj build/PqTextureDecode.obj build/AsdGxTexture.obj build/AsdTexTMX.obj build/model.obj build/AsdGfxModel.obj build/msvcrt.lib build/kernel32.lib build/ole32.lib build/user32.lib
if errorlevel 1 goto failed
set "CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC%" set "CSC=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if exist "%CSC%" (
  "%CSC%" /nologo /target:winexe /platform:anycpu /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Core.dll /out:"%~dp0pqconvert.winforms.exe" "%~dp0src\PQConvertForm.cs"
  if errorlevel 1 goto failed
) else (
  echo WinForms compiler unavailable. The launcher will try the installed .NET Framework when opened.
)
echo Built pqconvert.exe
popd
pause
exit /b 0
:failed
echo Build failed. Supply LLVM clang.exe and lld-link.exe on PATH or in llvm\bin.
popd
pause
exit /b 1
