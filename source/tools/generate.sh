#!/bin/bash
# ROM -> build/RecompiledFuncs + build/rsp. N64RECOMP: folder with N64Recomp and RSPRecomp.
set -e
cd "$(dirname "$0")/.."
bin=${N64RECOMP:?folder holding the N64Recomp and RSPRecomp binaries}
mkdir -p build/RecompiledFuncs build/rsp
python3 tools/gen_syms.py
cd config
"$bin/N64Recomp" winks.toml
"$bin/RSPRecomp" aspMain.toml
bash ../platform/3ds/preempt_checks.sh ../build/RecompiledFuncs
