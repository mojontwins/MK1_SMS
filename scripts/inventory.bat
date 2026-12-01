@echo off
rem Regenerates inventory\*.txt from an MK1_NES checkout. Implementation: inventory.py
rem Usage: inventory.bat <MK1_NES repo root> <output dir>
rem Needs Python 3 on PATH (python.exe or the "py" launcher).
where py >nul 2>nul && (py -3 "%~dp0inventory.py" %*) || (python "%~dp0inventory.py" %*)
