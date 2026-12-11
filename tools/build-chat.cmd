@echo off
setlocal
set "ROOT=%~dp0.."
set "QT=C:\Qt\6.12.1\mingw_64"
set "MINGW=C:\Qt\Tools\mingw1510_64"
set "CMAKE=C:\Program Files\CMake\bin\cmake.exe"
set "NINJA=C:\Qt\Tools\Ninja\ninja.exe"
set "CUDA_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.5"
set "CUDA_PATH_V13_5=%CUDA_PATH%"
set "DIST=%ROOT%\dist\GRUG Chat"
set "PATH=%MINGW%\bin;%QT%\bin;C:\Program Files\CMake\bin;%PATH%"
pushd "%ROOT%"

call "%CMAKE%" --preset cuda
if errorlevel 1 goto :failed
call "%CMAKE%" --build --preset cuda --target grug_service --parallel 1
if errorlevel 1 goto :failed
call "%CMAKE%" -S app\desktop -B build-qt -G Ninja -DCMAKE_MAKE_PROGRAM="%NINJA%" -DCMAKE_PREFIX_PATH="%QT%" -DCMAKE_CXX_COMPILER="%MINGW%\bin\g++.exe"
if errorlevel 1 goto :failed
call "%CMAKE%" --build build-qt --parallel 2
if errorlevel 1 goto :failed

if not exist "%DIST%" mkdir "%DIST%"
copy /Y "build-qt\grug_chat.exe" "%DIST%\GRUG Chat.exe" >nul
if errorlevel 1 goto :failed
call "%QT%\bin\windeployqt.exe" --release --qmldir app\desktop --translations en --skip-plugin-types qmltooling "%DIST%\GRUG Chat.exe"
if errorlevel 1 goto :failed
if exist "%DIST%\qmltooling" rmdir /s /q "%DIST%\qmltooling"
for %%F in ("%DIST%\translations\*.qm") do if /I not "%%~nxF"=="qt_en.qm" del /q "%%~fF"
copy /Y "build-vs-cuda\Release\grug_service.exe" "%DIST%\grug_service.exe" >nul
if errorlevel 1 goto :failed
if not exist "%DIST%\Licenses" mkdir "%DIST%\Licenses"
xcopy /Y /E /I "C:\Qt\Licenses\*" "%DIST%\Licenses\" >nul
copy /Y THIRD_PARTY_LICENSES.md "%DIST%\THIRD_PARTY_LICENSES.md" >nul
copy /Y tools\GRUG-Chat-README.txt "%DIST%\README.txt" >nul
echo GRUG Chat is ready at "%DIST%\GRUG Chat.exe"
popd
exit /b 0

:failed
echo Build failed with exit code %errorlevel%.
popd
exit /b 1
