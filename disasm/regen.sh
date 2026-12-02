#!/bin/bash
# Regenerate the documented x86 sources of ASPSX from your own copies of the
# executables (nothing of SN's code is stored here: only names, comments and
# a few kept encodings in 1x/ and 2x/).
#
#   disasm/regen.sh ASPSX105.EXE ASPSX107.EXE ASPSX221.EXE ASPSX234.EXE ASPSX256.EXE
#
# Writes disasm/out/1x/aspsx.asm and disasm/out/2x/{aspsx.asm,os.inc,rt*.inc}.
# Needs python3 with capstone (pip install capstone).
set -e
D=$(cd "$(dirname "$0")" && pwd)
T=$D/tools
[ $# -eq 5 ] || { sed -n '2,9p' "$0" >&2; exit 2; }
check() {   # file sha1 version
    local h
    h=$(python3 -c "import hashlib,sys;print(hashlib.sha1(open(sys.argv[1],'rb').read()).hexdigest())" "$1")
    [ "$h" = "$2" ] || { echo "regen: $1 is not ASPSX $3 (sha1 $h, expected $2)" >&2; exit 1; }
}
check "$1" 647c43aa8846c34daea494a01e39473baa1d4f0d 1.05
check "$2" 777c93da190d13bb0836bc1719ec68e7f341f167 1.07
check "$3" e8ecc5524151d3e7fca304f33aefa73d86a5acb6 2.21
check "$4" efeddd97d33c5f91ab9b545355f7ad10a7ca228e 2.34
check "$5" 7c2c48d4cd36106f4f5eaed537d253705c292e50 2.56
export ASPSX_EXE_105=$1 ASPSX_EXE_107=$2 ASPSX_EXE_221=$3 ASPSX_EXE_234=$4 ASPSX_EXE_256=$5
O=$D/out
W=$O/work
mkdir -p "$O/1x" "$O/2x" "$W"

# 1.x: both versions in one tree (ASPSX_VER 105 / 107)
python3 "$T/emit16.py" "$1" "$W/105.asm" --seed 522e --symbols
python3 "$T/emit16.py" "$2" "$W/107.asm" --seed 534c --symbols
python3 "$T/strings.py" "$W/105.asm"
python3 "$T/strings.py" "$W/107.asm"
python3 "$T/merge1x.py" "$W/105.asm" "$W/107.asm" "$O/1x/aspsx.asm"
python3 "$T/names.py" "$O/1x/aspsx.asm" "$D/1x/names.txt"
python3 "$T/regsum.py" 105 "$O/1x/aspsx.asm"

# 2.x: one tree (ASPSX_VER 221 / 234 / 256) plus os.inc and rt<ver>.inc
gen() {     # ver exe code-end
    local hint=
    [ -f "$D/2x/hints$1.txt" ] && hint="--hints $D/2x/hints$1.txt"
    python3 "$T/emit32.py" "$2" "$W/aspsx$1.asm" --code-end "$3" \
        --raw "$D/2x/raw$1.txt" --symbols $hint
}
gen 221 "$3" 89b4
gen 234 "$4" c516
python3 "$T/emitpe.py" "$5" "$W/aspsx256.asm" --raw "$D/2x/raw256.txt"
for v in 221 234 256; do
    python3 "$T/names.py" "$W/aspsx$v.asm" "$D/2x/names$v.txt"
    python3 "$T/regsum.py" $v "$W/aspsx$v.asm"
    python3 "$T/strings.py" "$W/aspsx$v.asm"
done
python3 "$T/merge2x.py" "$W/aspsx221.asm" "$W/aspsx234.asm" "$W/aspsx256.asm" "$O/2x"
rm -rf "$W"
echo "regen: sources in $O"
