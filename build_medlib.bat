@echo off
:: build_medlib.bat: builds the MED library (medlib & medrec) as one static library, Windows x64
::   Windows\libmed_m13_win.lib
::
::   build_medlib.bat                Visual Studio's C compiler (cl)
::   build_medlib.bat clang          Visual Studio's clang (clang-cl)
::   build_medlib.bat debug          debug build (also: build_medlib.bat clang debug)
::
:: Needs Visual Studio 2022 or its Build Tools, with "Desktop development with C++" (for clang-cl also "C++ Clang tools for Windows").
:: Runs from any command prompt: it enters the x64 build environment itself.
:: macOS & Linux: build_medlib.sh
:: Any failure stops the build, leaves the old library as it was & exits 1.

setlocal EnableExtensions DisableDelayedExpansion
set "SRC=%~dp0"
set "SRC=%SRC:~0,-1%"
set "OUT=%SRC%\Windows"
set "ARCHIVE=libmed_m13_win.lib"
set "WORK="
set "INWORK="
set "CCN=cl"
set "MODE=release"
set "STEP="

:: options
:options
if "%~1"=="" goto options_done
if /i "%~1"=="cl" (set "CCN=cl" & shift & goto options)
if /i "%~1"=="clang" (set "CCN=clang" & shift & goto options)
if /i "%~1"=="debug" (set "MODE=debug" & shift & goto options)
set "STEP=unknown option %~1 (the options are clang, cl, debug)"
goto fail
:options_done

:: sources
for %%F in (medlib_m13.c medlib_m13.h medrec_m13.c medrec_m13.h Windows\targets_m13.h) do if not exist "%SRC%\%%F" (
	set "STEP=%%F is missing from %SRC%"
	goto fail
)
:: a targets_m13.h beside the sources would be used in place of Windows'
set "STEP=%SRC%\targets_m13.h would be used in place of Windows\targets_m13.h: remove it"
if exist "%SRC%\targets_m13.h" goto fail

:: work folder: beside the library, so the new library moves into place in one step (a left-over one is an interrupted run's)
for /d %%D in ("%OUT%\.build_medlib_*") do rmdir /s /q "%%D"
set "WORK=%OUT%\.build_medlib_%RANDOM%%RANDOM%"
set "STEP=cannot make a work folder in %OUT%"
mkdir "%WORK%"
if errorlevel 1 goto fail

:: the x64 build environment: entered here unless this prompt already is one
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto have_x64
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "STEP=Visual Studio not found (no vswhere.exe): install Visual Studio 2022 or its Build Tools, with Desktop development with C++"
if not exist "%VSWHERE%" goto fail
"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%WORK%\vs.txt"
set "VSDIR="
set /p VSDIR=< "%WORK%\vs.txt"
set "STEP=no Visual Studio with the x64 C compiler: add Desktop development with C++ in the Visual Studio Installer"
if not defined VSDIR goto fail
set "STEP=the x64 build environment did not start: %VSDIR%\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" goto fail
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" > nul
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" goto fail
:have_x64

:: compiler & flags
if /i "%CCN%"=="clang" goto use_clang
set "CC=cl"
set "STEP=cl not found in the x64 build environment"
where cl > nul 2>&1
if errorlevel 1 goto fail
set "CFLAGS=/nologo /c /std:c17 /experimental:c11atomics /W3 /MD /D_CONSOLE"
if "%MODE%"=="release" set "CFLAGS=%CFLAGS% /O2 /DNDEBUG"
if "%MODE%"=="debug" set "CFLAGS=%CFLAGS% /Od /Z7"
:: no path of the building machine in the objects: its folders are recorded as obj & . (and no /GL: it keeps the whole compile command)
set "CFLAGS=%CFLAGS% /experimental:deterministic /pathmap:"%WORK%"=obj /pathmap:"%SRC%"=."
set "LIBFLAGS=/nologo"
goto have_cc
:use_clang
set "CC=%VCINSTALLDIR%Tools\Llvm\x64\bin\clang-cl.exe"
set "STEP=clang-cl not found (%VCINSTALLDIR%Tools\Llvm\x64\bin): add C++ Clang tools for Windows in the Visual Studio Installer"
if not exist "%CC%" goto fail
set "CFLAGS=/nologo /c /std:c17 /W3 /MD /D_CONSOLE /clang:-Wno-microsoft-anon-tag"
if "%MODE%"=="release" set "CFLAGS=%CFLAGS% /clang:-O3 /DNDEBUG"
if "%MODE%"=="debug" set "CFLAGS=%CFLAGS% /Od /Z7"
:: debug: no path of the building machine in the debug information (a release build records none)
if "%MODE%"=="debug" set "CFLAGS=%CFLAGS% /clang:-ffile-prefix-map="%SRC%"=. -gno-codeview-command-line -fdebug-compilation-dir=."
set "LIBFLAGS=/nologo"
:have_cc
echo build_medlib: Windows x64 %MODE% build, %CCN%
if /i "%CCN%"=="cl" cl 2>&1 | findstr /c:"Version"
if /i "%CCN%"=="clang" "%CC%" --version | findstr /c:"version" /c:"Target"
echo flags: %CFLAGS%

:: compile & archive inside the work folder, so the library's members are plain names (not this folder's path)
set "STEP=cannot enter the work folder %WORK%"
pushd "%WORK%"
if errorlevel 1 goto fail
set "INWORK=1"
for %%F in (medlib_m13 medrec_m13) do (
	echo compile %%F.c
	"%CC%" %CFLAGS% /I"%SRC%" /I"%OUT%" /Fo"%%F.obj" "%SRC%\%%F.c"
	if errorlevel 1 (set "STEP=compile %%F.c" & goto fail)
)
echo archive %ARCHIVE%
set "STEP=lib %ARCHIVE%"
lib %LIBFLAGS% /OUT:"%ARCHIVE%" medlib_m13.obj medrec_m13.obj
if errorlevel 1 goto fail
popd
set "INWORK="

:: check: medlib & medrec in the library
set "STEP=the new %ARCHIVE% is missing or empty"
if not exist "%WORK%\%ARCHIVE%" goto fail
for %%A in ("%WORK%\%ARCHIVE%") do if %%~zA EQU 0 goto fail
set "STEP=the new %ARCHIVE% does not hold medlib_m13.obj & medrec_m13.obj"
lib /nologo /list "%WORK%\%ARCHIVE%" > "%WORK%\members.txt"
if errorlevel 1 goto fail
findstr /i /c:"medlib_m13.obj" "%WORK%\members.txt" > nul
if errorlevel 1 goto fail
findstr /i /c:"medrec_m13.obj" "%WORK%\members.txt" > nul
if errorlevel 1 goto fail

:: into place: the only moment the old library changes
set "STEP=cannot move the new %ARCHIVE% into Windows"
move /y "%WORK%\%ARCHIVE%" "%OUT%\%ARCHIVE%" > nul
if errorlevel 1 goto fail
rmdir /s /q "%WORK%"
set "WORK="

echo.
echo build_medlib: OK - Windows\%ARCHIVE% built %DATE% %TIME% (%CCN%, x64, %MODE%)
if /i "%CCN%"=="cl" echo link: cl /nologo /std:c17 /experimental:c11atomics /MD /I"%SRC%" /I"%OUT%" your_program.c "%OUT%\%ARCHIVE%"
if /i "%CCN%"=="clang" echo link: clang-cl /nologo /std:c17 /MD /clang:-Wno-microsoft-anon-tag /I"%SRC%" /I"%OUT%" your_program.c "%OUT%\%ARCHIVE%"
endlocal
exit /b 0


:: any failure: the old library stays, the work folder goes, exit 1
:fail
echo.
echo build_medlib: FAILED: %STEP%
if exist "%OUT%\%ARCHIVE%" echo build_medlib: the old Windows\%ARCHIVE% is untouched
if not exist "%OUT%\%ARCHIVE%" echo build_medlib: no library was made
if defined INWORK popd
if defined WORK if exist "%WORK%" rmdir /s /q "%WORK%"
endlocal
exit /b 1
