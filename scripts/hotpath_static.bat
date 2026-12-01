@echo off
rem Static hot-path survey of a sccz80 .asm listing. Implementation: hotpath_static.py
rem Usage: hotpath_static.bat <game.asm> [top]
where py >nul 2>nul && (py -3 "%~dp0hotpath_static.py" %*) || (python "%~dp0hotpath_static.py" %*)
