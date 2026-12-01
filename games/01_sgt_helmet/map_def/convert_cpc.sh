#!/bin/sh
# One-off: expand the CPC maps (15x10 rooms) and enemy sets to 16x12 rooms.
# map_def/ is source from then on (fine-tune the .map files by hand); running
# this again overwrites those edits.
# Map A = mapa0 (enems 0, 2), B = mapa1 (enems 1, 3), C = mapa2 (enems 4).
set -e
cd "$(dirname "$0")"
T=../../../tools
C=../cpc
"$T/cpcmap2sms" $C/map/mapa0.MAP map0.map 1 24 -ene $C/enems/enems0.ene enems0.ene -ene $C/enems/enems2.ene enems2.ene -pair 9 10 -base0 -h xcol0.h MAP0
"$T/cpcmap2sms" $C/map/mapa1.MAP map1.map 1 24 -ene $C/enems/enems1.ene enems1.ene -ene $C/enems/enems3.ene enems3.ene -pair 9 10 -base0 -h xcol1.h MAP1
"$T/cpcmap2sms" $C/map/mapa2.MAP map2.map 1 24 -ene $C/enems/enems4.ene enems4.ene -pair 9 10 -base0 -h xcol2.h MAP2
