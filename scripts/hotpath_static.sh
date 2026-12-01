#!/bin/bash
# Static hot-path survey of a sccz80 .asm listing. Implementation: hotpath_static.py
exec python3 "$(dirname "$0")/hotpath_static.py" "$@"
