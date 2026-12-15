@echo off
rem Build CLI oracle tools (MSVC, /O2 /fp:precise). Usage: build_cli.bat <name>  (name = module_cli | strip_cli)
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
if not exist ..\build mkdir ..\build
cl /nologo /std:c++17 /O2 /fp:precise /EHsc /utf-8 /W3 %1.cpp /Fe..\build\%1.exe /Fo..\build\
