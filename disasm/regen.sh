#!/bin/bash
# Regenerate the documented x86 sources of ASPSX from your own copies of the
# executables (nothing of SN's code is stored here: only names, comments,
# kept encodings and code / data boundaries in 1x/ and 2x/).
#
#   disasm/regen.sh 105 107 208 221 234 256 256D 267 272D 277 279 279D 281 286
#   (each argument the path of that version's ASPSX.EXE / ASPSXD.EXE)
#
# Writes disasm/out/1x/aspsx.asm and disasm/out/2x/{aspsx.asm,os.inc,rt*.inc}.
# Needs python3 with capstone and pefile (pip install capstone pefile).
set -e
D=$(cd "$(dirname "$0")" && pwd)
T=$D/tools
[ $# -eq 14 ] || { sed -n '2,10p' "$0" >&2; exit 2; }
TAGS=(105 107 208 221 234 256 256D 267 272 277 279 279D 281 286)
SHA=(647c43aa8846c34daea494a01e39473baa1d4f0d 777c93da190d13bb0836bc1719ec68e7f341f167
     67c8744dce0478bf1b4ae63425a5f2e9a6282289 e8ecc5524151d3e7fca304f33aefa73d86a5acb6
     efeddd97d33c5f91ab9b545355f7ad10a7ca228e 7c2c48d4cd36106f4f5eaed537d253705c292e50
     4d5ef2feefb5a284f2df26c9d3ece5d1b7bf5ab2 822d47af177a35677d35b8175fde57c65b98352d
     ff2b5897364cf2d3d16935951e246e90ccc78e43 f615dcbff8e2e2bc76b3f4bbb03f80a5feb2301d
     0322137ea6bdfc7beb93474900fe922df6be1436 6a62084749a3da7081e692eda5d0321d5475aaa0
     0cd61f4a794f8f243deaa48217bb61be59608740 6bd89c639055cabd66edb196fcb325601cdb75d7)
k=0
for f in "$@"; do
    h=$(python3 -c "import hashlib,sys;print(hashlib.sha1(open(sys.argv[1],'rb').read()).hexdigest())" "$f")
    [ "$h" = "${SHA[$k]}" ] ||
        { echo "regen: $f is not ASPSX ${TAGS[$k]} (sha1 $h, expected ${SHA[$k]})" >&2; exit 1; }
    export "ASPSX_EXE_${TAGS[$k]}=$(cd "$(dirname "$f")" && pwd)/$(basename "$f")"
    k=$((k + 1))
done
exe() {     # tag: its executable
    local n=ASPSX_EXE_$(echo "$1" | tr a-z A-Z)
    echo "${!n}"
}
O=$D/out
W=$O/work
mkdir -p "$O/1x" "$O/2x" "$W"

# 1.x: both versions in one tree (ASPSX_VER 105 / 107)
python3 "$T/emit16.py" "$(exe 105)" "$W/105.asm" --seed 522e --symbols
python3 "$T/emit16.py" "$(exe 107)" "$W/107.asm" --seed 534c --symbols
python3 "$T/strings.py" "$W/105.asm"
python3 "$T/strings.py" "$W/107.asm"
python3 "$T/merge1x.py" "$W/105.asm" "$W/107.asm" "$O/1x/aspsx.asm"
python3 "$T/names.py" "$O/1x/aspsx.asm" "$D/1x/names.txt"
python3 "$T/regsum.py" 105 "$O/1x/aspsx.asm"

# 2.x: one tree for the twelve 32-bit versions plus os.inc and rt<n>.inc
x32() {     # tag code-end [emit32 args]: the X-32 builds
    local v=$1 ce=$2 hint=
    shift 2
    [ -f "$D/2x/hints$v.txt" ] && hint="--hints $D/2x/hints$v.txt"
    python3 "$T/emit32x.py" "$(exe $v)" "$W/aspsx$v.asm" --code-end "$ce" \
        --raw "$D/2x/raw$v.txt" --symbols $hint "$@"
}
pe() {      # tag: the Win32 builds
    local v=$1 data=
    [ -f "$D/2x/data$v.txt" ] && data="--data $D/2x/data$v.txt"
    python3 "$T/emitpe.py" "$(exe $v)" "$W/aspsx$v.asm" --raw "$D/2x/raw$v.txt" $data
    sed -i.bak "1s/ASPSX 2\.56/ASPSX ${v:0:1}.${v:1}/" "$W/aspsx$v.asm" && rm "$W/aspsx$v.asm.bak"
}
x32 221 89b4
# seeds: the two interrupt stubs the extender calls and an unreachable
# `mov esi, offset msg` in parse_cmdline
x32 208 7900 --seed 6B74 --seed 6B85 --seed 633D
x32 234 c516
x32 256d ffa6
x32 272 101f6
x32 279d 10516
for v in 256 267 277 279 281 286; do pe $v; done
for v in 221 208 234 256d 272 279d 256 267 277 279 281 286; do
    python3 "$T/names.py" "$W/aspsx$v.asm" "$D/2x/names$v.txt"
    python3 "$T/regsum.py" $v "$W/aspsx$v.asm"
    python3 "$T/strings.py" "$W/aspsx$v.asm"
done
python3 "$T/merge2x.py" "$W" "$O/2x"
rm -rf "$W"
echo "regen: sources in $O"
