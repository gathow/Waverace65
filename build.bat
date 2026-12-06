@echo off
setlocal
pushd "%~dp0"

cmake -S . -B build
if errorlevel 1 goto failed

cmake --build build --config Release --parallel
if errorlevel 1 goto failed

if exist "build\Release\main.exe" (
    copy /Y "build\Release\main.exe" "main.exe" >nul
) else if exist "build\main.exe" (
    copy /Y "build\main.exe" "main.exe" >nul
) else (
    echo Build succeeded, but main.exe was not found in the expected build folders.
    goto failed
)

echo Built executable: "%CD%\main.exe"
popd
pause
exit /b 0

:failed
echo CMake configure or build failed.
popd
pause
exit /b 1



