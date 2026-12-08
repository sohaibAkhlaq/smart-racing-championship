@echo off
echo ========================================================
echo   SMART RACING CHAMPIONSHIP: MSVC DIRECT BUILD
echo ========================================================

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"

echo.
echo [1/3] Compiling Unit Tests...
cl /O2 /EHsc /std:c++20 /Iinclude tests\UnitTests.cpp src\core\*.cpp src\algorithms\graph\*.cpp src\algorithms\resources\*.cpp src\algorithms\ordering\*.cpp /Fe:UnitTests.exe /link /STACK:67108864
if %errorlevel% neq 0 (
    echo Error compiling UnitTests!
    exit /b %errorlevel%
)

echo.
echo [2/3] Compiling Benchmark Runner (5 Experiments)...
cl /O2 /EHsc /std:c++20 /Iinclude tests\BenchmarkRunner.cpp src\core\*.cpp src\algorithms\graph\*.cpp src\algorithms\resources\*.cpp src\algorithms\ordering\*.cpp /Fe:BenchmarkRunner.exe /link /STACK:67108864
if %errorlevel% neq 0 (
    echo Error compiling BenchmarkRunner!
    exit /b %errorlevel%
)

echo.
echo [3/3] Compiling Smart Racing GUI Application (SFML)...
cl /O2 /EHsc /std:c++20 /Iinclude /Ithird_party\SFML-2.6.1\include src\main.cpp src\core\*.cpp src\algorithms\graph\*.cpp src\algorithms\resources\*.cpp src\algorithms\ordering\*.cpp src\screens\*.cpp /Fe:SmartRacing.exe /link /LIBPATH:third_party\SFML-2.6.1\lib sfml-graphics.lib sfml-window.lib sfml-system.lib sfml-audio.lib /STACK:67108864
if %errorlevel% neq 0 (
    echo Error compiling SmartRacing!
    exit /b %errorlevel%
)

echo.
echo Cleaning temporary object files...
del /Q *.obj

echo ========================================================
echo   SUCCESS! All 3 executables are ready:
echo     - SmartRacing.exe (Main GUI Game)
echo     - UnitTests.exe (Automated Unit Tests)
echo     - BenchmarkRunner.exe (5 Empirical Experiments)
echo ========================================================
