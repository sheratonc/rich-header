@echo off
rem Rebuilds the test fixtures with MSVC (Visual Studio 2022 or the Build
rem Tools), rustc and Python. /Brepro makes the output reproducible: the
rem TimeDateStamp becomes a content hash instead of the build time.
rem
rem   sample64.dll   x64 DLL: C, C++, ml64, a resource (rc + cvtres), an import
rem                  library made with lib, plus the CRT and SDK libraries
rem   sample32.dll   the same for x86, with ml
rem   corrupt64.dll  sample64.dll with one Rich entry's count changed
rem   rust-link.exe  a no_std Rust program linked by link.exe (has a Rich header)
rem   rust-lld.exe   the same program linked by rust-lld (has none)
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VS=%%i"
if not defined VS (echo error: Visual Studio not found & exit /b 1)
rem vcvarsall.bat looks for vswhere on the PATH.
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
cd /d "%~dp0"

call :build x64 sample64.dll ml64 || exit /b 1
call :build x86 sample32.dll ml @4 || exit /b 1
python corrupt.py sample64.dll corrupt64.dll || exit /b 1
call :rust rust-link.exe || exit /b 1
call :rust rust-lld.exe "-Clinker=rust-lld" || exit /b 1
rmdir /s /q obj 2>nul
dir /b *.dll *.exe
exit /b 0

rem :build <arch> <output> <assembler> [x86 stdcall suffix]
:build
setlocal
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" %1 >nul || exit /b 1
mkdir obj 2>nul
cl /nologo /c /O2 /MD /Brepro /Foobj\ sample_c.c || exit /b 1
cl /nologo /c /O2 /MD /EHsc /Brepro /Foobj\ sample_cpp.cpp || exit /b 1
%3 /nologo /c /Foobj\sample_asm.obj sample_%1.asm || exit /b 1
rc /nologo /fo obj\sample.res sample.rc || exit /b 1
cvtres /nologo /machine:%1 /out:obj\sample_res.obj obj\sample.res || exit /b 1
(echo LIBRARY USER32.dll& echo EXPORTS& echo     MessageBeep%4) > obj\user32.def
lib /nologo /machine:%1 /def:obj\user32.def /out:obj\user32.lib || exit /b 1
link /nologo /dll /Brepro /out:%2 /export:sample_add obj\sample_c.obj obj\sample_cpp.obj ^
     obj\sample_asm.obj obj\sample_res.obj obj\user32.lib /noimplib /noexp || exit /b 1
endlocal & exit /b 0

rem :rust <output> [extra rustc flag]
:rust
setlocal
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul || exit /b 1
rustc --edition 2021 -Copt-level=s -Cpanic=abort -Cdebuginfo=0 %~2 ^
      -Clink-arg=/entry:start -Clink-arg=/subsystem:console -Clink-arg=/nodefaultlib ^
      -Clink-arg=/debug:none -Clink-arg=/Brepro -o %1 rust_min.rs || exit /b 1
endlocal & exit /b 0
