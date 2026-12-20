@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>nul
if errorlevel 1 (
    echo Run from an x64 Native Tools Command Prompt for Visual Studio.
    exit /b 1
)
if not exist build mkdir build
pwsh -NoProfile -File scripts\Build-F8Menu.ps1 || exit /b 1
set "F8_MENU_LINK_ARGS="
set /p "F8_MENU_LINK_ARGS="<"build\F8MenuLink.txt" || exit /b 1
pwsh -NoProfile -File scripts\Build-StoryHelper.ps1 || exit /b 1
rc /nologo /fo build\story_saves.res src\story_saves.rc || exit /b 1
lib /nologo /machine:x64 /def:sdk\vicehook\ViceHook.def /out:build\ViceHook.lib || exit /b 1
cl /nologo /std:c++17 /O2 /MP4 /EHsc /MT /LD /utf-8 /W3 /Gy /Gw /D_CRT_SECURE_NO_WARNINGS /I sdk\vicehook\inc /I src /Fo:build\ src\*.cpp /link /MACHINE:X64 /OPT:REF build\ViceHook.lib build\story_saves.res user32.lib gdi32.lib %F8_MENU_LINK_ARGS% /OUT:build\VodkaTrainer.asi
exit /b %errorlevel%
