@echo off
rem ==========================================================================
rem  traitement-images-c : compilation sous Windows (MinGW / GCC)
rem
rem    build.bat            compile la bibliotheque, les exemples et les tests
rem    build.bat test       compile puis lance les tests unitaires
rem    build.bat photos     compile puis traite les photos du dossier images\
rem    build.bat demo       compile puis lance la demonstration complete
rem    build.bat clean      supprime le dossier build\ et les resultats
rem
rem  Le compilateur est cherche dans le PATH, puis dans les dossiers
rem  d'installation de Code::Blocks (version "mingw-setup", qui inclut GCC).
rem  Aucune connexion internet n'est necessaire.
rem ==========================================================================
setlocal EnableDelayedExpansion
cd /d "%~dp0"

if /i "%~1"=="clean" (
    if exist build rmdir /s /q build
    if exist resultats rmdir /s /q resultats
    echo Nettoyage termine.
    exit /b 0
)

rem ---------------------------------------------------------------- compilateur
set "GCC_BIN="
where gcc >nul 2>nul && for /f "delims=" %%G in ('where gcc') do if not defined GCC_BIN set "GCC_BIN=%%~dpG"
for %%D in ("%ProgramFiles%\CodeBlocks\MinGW\bin" "%ProgramFiles(x86)%\CodeBlocks\MinGW\bin" "C:\CodeBlocks\MinGW\bin" "C:\MinGW\bin" "C:\msys64\ucrt64\bin" "C:\msys64\mingw64\bin") do (
    if not defined GCC_BIN if exist "%%~D\gcc.exe" set "GCC_BIN=%%~D\"
)
if not defined GCC_BIN (
    echo [ERREUR] gcc introuvable.
    echo Installez Code::Blocks dans sa version "mingw-setup" (qui contient GCC^),
    echo ou ajoutez le dossier bin de MinGW au PATH, puis relancez build.bat.
    exit /b 1
)
set "PATH=%GCC_BIN%;%PATH%"
for /f "delims=" %%V in ('gcc -dumpfullversion -dumpversion') do set "GCC_VERSION=%%V"
echo Compilateur : %GCC_BIN%gcc.exe (GCC !GCC_VERSION!)

set "CFLAGS=-std=c99 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes"
set "CPPFLAGS=-Iinclude -Ithird_party/stb -D_USE_MATH_DEFINES"

if not exist build\obj mkdir build\obj

rem ---------------------------------------------------------------- bibliotheque
echo.
echo [1/3] Bibliotheque
set "OBJETS="
for %%F in (src\*.c) do (
    echo   %%F
    gcc %CPPFLAGS% %CFLAGS% -c "%%F" -o "build\obj\%%~nF.o" || goto erreur
    set "OBJETS=!OBJETS! build\obj\%%~nF.o"
)
if exist build\libtraitement_images.a del build\libtraitement_images.a
ar rcs build\libtraitement_images.a !OBJETS! || goto erreur

rem ---------------------------------------------------------------- executables
echo.
echo [2/3] Exemples et tests
for %%F in (exemples\*.c tests\tests.c) do (
    echo   %%F
    gcc %CPPFLAGS% %CFLAGS% "%%F" build\libtraitement_images.a -lm -o "build\%%~nF.exe" || goto erreur
)

echo.
echo [3/3] Compilation terminee : executables dans build\
if /i "%~1"=="test"   ( build\tests.exe  || goto erreur )
if /i "%~1"=="photos" ( build\photos.exe || goto erreur )
if /i "%~1"=="demo"   ( build\demo.exe   || goto erreur )
exit /b 0

:erreur
echo.
echo [ERREUR] la compilation ou l'execution a echoue.
exit /b 1
