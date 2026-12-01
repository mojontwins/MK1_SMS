#!/bin/bash
# Regenerates inventory/*.txt from an MK1_NES checkout. Implementation: inventory.py
# Usage: inventory.sh <MK1_NES repo root> <output dir>
exec python3 "$(dirname "$0")/inventory.py" "$@"
