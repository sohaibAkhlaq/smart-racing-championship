@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /Od /EHsc /std:c++20 /Iinclude tests\UnitTests.cpp src\core\*.cpp src\algorithms\graph\*.cpp src\algorithms\resources\*.cpp src\algorithms\ordering\*.cpp /Fe:UnitTests.exe /link /STACK:67108864 >nul
del *.obj
UnitTests.exe