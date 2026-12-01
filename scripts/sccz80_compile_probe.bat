@echo off
rem sccz80 compile probe of an AGNES dev\ folder. Implementation: sccz80_compile_probe.py
rem Usage: sccz80_compile_probe.bat <dev dir> <log file> [--keep-asm out.asm]
rem Needs z88dk\bin on PATH, ZCCCFG=<z88dk>\lib\config, and Python 3.
where py >nul 2>nul && (py -3 "%~dp0sccz80_compile_probe.py" %*) || (python "%~dp0sccz80_compile_probe.py" %*)
