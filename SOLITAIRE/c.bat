@echo off
set TARGET=SOLITR
set GRPDIR=GAME
set MEMMAP=
if "%1"=="" (call ..\..\..\_c1.bat picopad10) else (call ..\..\..\_c1.bat %1)
