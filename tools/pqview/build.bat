@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "TOOLBIN="
if exist "%~dp0llvm\bin\clang.exe" set "TOOLBIN=%~dp0llvm\bin\"
if exist "%~dp0..\..\platform\3ds\llvm\bin\clang.exe" set "TOOLBIN=%~dp0..\..\platform\3ds\llvm\bin\"
if not exist build mkdir build
for %%L in (msvcrt kernel32 shell32 user32 gdi32 comdlg32 winmm ole32) do (
  "%TOOLBIN%lld-link.exe" /lib /def:tools/%%L.def /machine:x64 /out:build/%%L.lib
  if errorlevel 1 goto failed
)
for %%S in (pqview core convert encoder PqAdx PqTextureDecode AsdGxTexture AsdTexTMX model AsdGfxModel) do (
  "%TOOLBIN%clang.exe" --target=x86_64-pc-windows-msvc -std=c99 -ffreestanding -fno-stack-protector -mno-stack-arg-probe -fno-math-errno -O2 -Wall -Wextra -Werror -Iinclude -c src/%%S.c -o build/%%S.obj
  if errorlevel 1 goto failed
)
"%TOOLBIN%lld-link.exe" /entry:mainCRTStartup /subsystem:console /machine:x64 /nodefaultlib /out:pqview.exe build/pqview.obj build/core.obj build/convert.obj build/encoder.obj build/PqAdx.obj build/PqTextureDecode.obj build/AsdGxTexture.obj build/AsdTexTMX.obj build/model.obj build/AsdGfxModel.obj build/msvcrt.lib build/kernel32.lib build/shell32.lib build/user32.lib build/gdi32.lib build/comdlg32.lib build/winmm.lib build/ole32.lib
if errorlevel 1 goto failed
echo Built pqview.exe
popd
pause
exit /b 0
:failed
echo Build failed. Supply LLVM clang.exe and lld-link.exe on PATH or in llvm\bin.
popd
pause
exit /b 1
