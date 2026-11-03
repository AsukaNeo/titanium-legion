#!/bin/bash
# usage: ./lift.sh [run.log]  -- (seed from a run's log,) lift the XBE to C
set -eo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
XBE="$ROOT/game/default.xbe"
# Code sections besides .text: the XDK libraries and Bink. seg00-seg50 are
# mission data (no code), loaded with XeLoadSection, and the audio section
# holds DSP code.
SECTIONS=D3D,XGRPH,DSOUND,XPP,BINK,BINK32,BINK32A,BINK16,BINK4444,BINK5551,BINKYUY2,BINK16MX,BINK16X2,BINK16M,BINK32MX,BINK32X2,BINK32M
# Loops that wait on hardware: their back edges yield (RECOMP_SPIN_WAIT) and
# call tl_spin_wait_hook (recomp_manual.c). 0x0022A6FA is DirectSound's AC97
# channel reset.
SPIN="--spin-wait 0x0022A6FA"
cd "$ROOT/../xboxrecomp"
AJ=tools/disasm/output/default_analysis.json
mkdir -p tools/disasm/output
[ -f $AJ ] || py -3 -m tools.xbe_parser "$XBE" --json $AJ --quiet
if [ -n "$1" ]; then
  py -3 -m tools.seed_from_log "$ROOT/$1" "$XBE" --functions tools/disasm/output/functions.json --seeds "$ROOT/seeds/seed_functions.json" --analysis-json $AJ
fi
py -3 -m tools.disasm "$XBE" --analysis-json $AJ --text-only --extra-sections $SECTIONS --seed-functions "$ROOT/seeds/seed_functions.json" | tail -5
py -3 -m tools.func_id "$XBE" | tail -3
py -3 -m tools.abi_analysis "$XBE" | tail -3
py -3 -m tools.recomp "$XBE" --all --split 250 --back-edge-yield $SPIN --gen-dir "$ROOT/src/recomp/gen" --exclude-manual "$ROOT/src/recomp_manual.c" 2>&1 | tail -8
