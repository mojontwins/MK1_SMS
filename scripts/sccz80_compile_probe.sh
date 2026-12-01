#!/bin/bash
# sccz80 compile probe of an AGNES dev/ folder. Implementation: sccz80_compile_probe.py
# Usage: sccz80_compile_probe.sh <dev dir> <log file> [--keep-asm out.asm]
# Needs z88dk's bin on PATH and ZCCCFG set.
exec python3 "$(dirname "$0")/sccz80_compile_probe.py" "$@"
