#!/bin/bash
# build.sh -- builds the system from these sources: the commands, the kernel, the boot
# program, the drum and /usr's IBM 1301 module.
#
#     bash build.sh OUT
#
# OUT is created if not present.
# Needs gcc, perl, the PiDP-1 am1 assembler and the dsk1301 tool.
# AM1 names the assembler and AM1INC its include directory, they default to the PiDP-1
# install's /opt/pidp1-mods/bin/am1 and /opt/pidp1-mods/Am1Includes.
# DSK1301 names the IBM 1301 image tool, /opt/pidp1-mods/bin/dsk1301 by default.
# 1. Builds v0fs from ../Tools/v0fs and bn, the host's B compiler, from b/bn.c.
# 2. Assembles each command in cmd into OUT/cmd (the .dmp is what v0fs reads), the kernel
#    into OUT/kernel (unix.rim to load, unix.dmp for the drum's fields 28 to 31) and the
#    boot program into OUT/boot (boot.rim); then bas twice, its compiler into
#    OUT/cmd/bas.dmp and its run time into OUT/cmd/basr, and makes basx.oct, /etc/basx.
# 3. Assembles as1 and makes as1x.oct, the file its overlays are read from.
# 4. Compiles B's two passes with bn, assembles them with the restorers' as7
#    (../Tools/as7) after brtb.s, and makes b.dmp and bx.oct.
# 5. Makes OUT/unix.drum from proto, with the kernel in fields 28 to 31, and checks it
#    with v0fs check.
# 6. Makes /usr's file system from usrproto and the manual's pages and man's command file
#    in man (copied to OUT/man), OUT/usr.plain, 12,000 blocks with 187 i-node blocks as
#    mkfs makes /dev/dsk0, checks it, and puts it on IBM 1301 module 0's image,
#    OUT/usr.dsk.
# Exit status 0 only when every step passed.
# 23-Nov-2026 Claude/wje initial version.
# 26-Nov-2026, Claude: V1's commands mkdir, rmdir, pwd, mount, umount, df and mkfs added.
# 03-Dec-2026, Claude: V1's commands and login, b's byte run time, and /usr's module added.
# 08-Dec-2026, Claude: comments cleaned for the release.
# 08-Dec-2026, wje: minor text rewording

set -u
HERE=$(cd "$(dirname "$0")" && pwd)
TOOLS=$(cd "$HERE/../Tools" && pwd)
AM1=${AM1:-/opt/pidp1-mods/bin/am1}
AM1INC=${AM1INC:-/opt/pidp1-mods/Am1Includes}
DSK1301=${DSK1301:-/opt/pidp1-mods/bin/dsk1301}
PROGS="chrm rn pd roff nm un db as salv st psych ttt p mkdir rmdir pwd mount umount df mkfs du ls init sh getty login glob msh echo cat rm ln cp mv chmod chown od cmp wc sum dsw find check date cal tty who mesg write su mail sort pr ed sync form dc man more ps kill"

[ $# -eq 1 ] || { echo "usage: build.sh OUT"; exit 2; }
[ -x "$AM1" ] || { echo "no am1 at $AM1: set AM1"; exit 2; }
[ -d "$AM1INC" ] || { echo "no am1 include directory at $AM1INC: set AM1INC"; exit 2; }
[ -x "$DSK1301" ] || { echo "no dsk1301 at $DSK1301: set DSK1301"; exit 2; }
mkdir -p "$1" || exit 1
OUT=$(cd "$1" && pwd)

fails=0
fail() {
    echo "FAIL $*"
    fails=$((fails + 1))
}

# am1 in directory $1 on source $2, then any defines; stops on an error or warning.
assemble() {
    local d=$1 src=$2 out
    shift 2
    for flags in "-s -l -S" "-T"; do
        out=$(cd "$d" && "$AM1" -i "$AM1INC" -I "$HERE/include" "$@" $flags "$src" 2>&1)
        if [ $? -ne 0 ] || echo "$out" | grep -qi "error\|warning"; then
            fail "am1 $flags $src: $out"
            return 1
        fi
    done
    return 0
}

# 1. The tools.
mkdir -p "$OUT/tools" "$OUT/cmd" "$OUT/kernel" "$OUT/boot" "$OUT/fs" "$OUT/b"
gcc -O2 -Wall -Wextra -std=gnu11 -o "$OUT/tools/v0fs" "$TOOLS/v0fs/v0fs.c" || exit 1
gcc -std=gnu89 -w -o "$OUT/tools/bn" "$HERE/b/bn.c" || exit 1

# 2. The commands, the kernel and the boot program.
for p in $PROGS; do
    cp "$HERE/cmd/$p.am1" "$OUT/cmd/$p.am1"
    assemble "$OUT/cmd" "$p.am1" && echo "built $p"
done
assemble "$OUT/kernel" "$HERE/kernel/unix.am1" && echo "built the kernel"
assemble "$OUT/boot" "$HERE/boot/boot.am1" && echo "built boot"

# 2a. bas is two images that take turns at OV, its compiler and its run time.
# cmd/bas.am1 assembled as it is gives cmd/bas.dmp, /bin/bas, with the common part, the
# compiler at OV and the start.
# With BASR defined it gives cmd/basr, the common part and the run time.
# The two must hold the same words below OV, and the run time none past OV+OVSZ-1 (bas.am1
# asserts the compiler's end).
# cmd/basx.oct, /etc/basx, is the run time's OVSZ words from OV.
# bas reads the compiler back from /bin/bas's words from OV, so bas.dmp must hold a nonzero
# word past them, or v0fs, which leaves trailing zeros off, would cut them.
BASX='
function oct(s,  i, n) {
    n = 0
    for (i = 1; i <= length(s); i++) {
        n = n * 8 + substr(s, i, 1)
    }
    return n
}
function take(  f, a) {
    split(prev, f, " ")
    a = oct(f[1]) % 4096
    w[nf, a] = oct(f[2])
    has[nf, a] = 1
    if (!(nf in top) || a > top[nf]) {
        top[nf] = a
    }
    if (w[nf, a] != 0 && (!(nf in nz) || a > nz[nf])) {
        nz[nf] = a
    }
}
NF == 0 { next }
FNR == 1 { prev = ""; nf++; name[nf] = FILENAME }
{ if (prev != "") take(); prev = $0 }
END {
    # prev, each file s start address, is not a word
    ov = oct(ov); ovsz = oct(ovsz)
    bad = 0
    for (a = 0; a < ov; a++) {
        if (has[1, a] != has[2, a] || w[1, a] + 0 != w[2, a] + 0) {
            printf "the images differ below OV, at %o\n", a
            bad = 1
            break
        }
    }
    if (top[2] >= ov + ovsz) {
        printf "%s ends at %o, past %o\n", name[2], top[2], ov + ovsz - 1
        bad = 1
    }
    if (nz[1] < ov + ovsz) {
        printf "%s ends at %o, its last nonzero word, not past the compiler at %o\n", name[1], nz[1], ov + ovsz - 1
        bad = 1
    }
    printf "bas: OV %05o, OVSZ %05o; bas ends %05o, its run time %05o\n", ov, ovsz, top[1], top[2]
    for (a = ov; a < ov + ovsz; a++) print sprintf("%06o", w[2, a] + 0) > out
    exit bad
}'
basdef() {
    sed -n "s/^#define $1  *\([0-7]*\).*/\1/p" "$HERE/cmd/bas.am1"
}
buildbas() {
    mkdir -p "$OUT/cmd/basr"
    cp "$HERE/cmd/bas.am1" "$OUT/cmd/bas.am1"
    cp "$HERE/cmd/bas.am1" "$OUT/cmd/basr/bas.am1"
    assemble "$OUT/cmd" bas.am1 -I "$HERE/cmd" || return
    assemble "$OUT/cmd/basr" bas.am1 -I "$HERE/cmd" -DBASR || return
    out=$(cd "$OUT/cmd" && awk -v ov="$(basdef OV)" -v ovsz="$(basdef OVSZ)" -v out=basx.oct \
        "$BASX" bas.dmp basr/bas.dmp 2>&1)
    if [ $? -ne 0 ]; then
        fail "basx: $out"
    else
        echo "$out"
        echo "built bas and basx"
    fi
}
buildbas

# 3. as1.dmp is the core part with the first overlay.  as1x.oct holds as1m's texts, MSGSZ
# words, then each overlay's words from OV, OVSZ each, in as1c.ac's OVK order, then one
# block whose first word is "cal 016", so that a load past the last overlay ends the run.
# A stub of as1c.ac alone gives the core part's end, which must be below OV.  Every overlay
# must hold the same words below OV as as1.dmp, and none past OV+OVSZ-1.
AS1OVS="as1k as1f as1l as1g as1d as1h as1e as1p as1o"
as1def() {
    sed -n "s/^#define $1  *\([0-7]*\).*/\1/p" "$HERE/cmd/as1c.ac"
}
AS1X='
function oct(s,  i, n) {
    n = 0
    for (i = 1; i <= length(s); i++) {
        n = n * 8 + substr(s, i, 1)
    }
    return n
}
function take(  f, a) {
    split(prev, f, " ")
    a = oct(f[1]) % 4096
    w[nf, a] = oct(f[2])
    has[nf, a] = 1
    if (!(nf in top) || a > top[nf]) {
        top[nf] = a
    }
}
NF == 0 { next }
FNR == 1 { prev = ""; nf++; name[nf] = FILENAME }
{ if (prev != "") take(); prev = $0 }
END {
    # prev, the last file s start address, is not a word
    ov = oct(ov); ovsz = oct(ovsz); msgsz = oct(msgsz)
    bad = 0
    if (top[1] >= ov) { printf "the core part ends at %o, past OV %o\n", top[1], ov; bad = 1 }
    if (top[2] >= ov + ovsz) { printf "%s ends at %o, past %o\n", name[2], top[2], ov + ovsz - 1; bad = 1 }
    if (top[3] >= msgsz) { printf "%s ends at %o, past %o\n", name[3], top[3], msgsz - 1; bad = 1 }
    printf "the core part ends %05o, OV %05o, OVSZ %05o; %s %d words\n", top[1], ov, ovsz, name[2], top[2] - ov + 1
    for (a = 0; a < msgsz; a++) print sprintf("%06o", w[3, a] + 0) > out
    for (k = 4; k <= nf; k++) {
        for (a = 0; a < ov; a++) {
            if (has[k, a] != has[2, a] || w[k, a] + 0 != w[2, a] + 0) {
                printf "%s: the core part differs from %s at %o\n", name[k], name[2], a; bad = 1
                break
            }
        }
        if (top[k] >= ov + ovsz) { printf "%s ends at %o, past %o\n", name[k], top[k], ov + ovsz - 1; bad = 1 }
        printf "%s %d words\n", name[k], top[k] - ov + 1
        for (a = ov; a < ov + ovsz; a++) print sprintf("%06o", w[k, a] + 0) > out
    }
    print "160016" > out
    for (a = 1; a < ovsz; a++) print "000000" > out
    exit bad
}'
printf 'as1stub\n#include "unixsys.ah"\n        octal\n        bank 2\n#include "as1c.ac"\nstart 020000\n' \
    > "$OUT/cmd/as1stub.am1"
as1ok=1
for p in as1stub as1 as1m $AS1OVS; do
    [ $p = as1stub ] || cp "$HERE/cmd/$p.am1" "$OUT/cmd/$p.am1"
    assemble "$OUT/cmd" "$p.am1" -I "$HERE/cmd" || as1ok=0
done
if [ $as1ok -eq 1 ]; then
    out=$(cd "$OUT/cmd" && awk -v ov="$(as1def OV)" -v ovsz="$(as1def OVSZ)" -v msgsz="$(as1def MSGSZ)" \
        -v out=as1x.oct "$AS1X" as1stub.dmp as1.dmp as1m.dmp $(for p in $AS1OVS; do echo $p.dmp; done) 2>&1)
    if [ $? -ne 0 ]; then
        fail "as1x: $out"
    else
        echo "$out"
        echo "built as1 and as1x"
    fi
fi

# 4. b's two passes, compiled by bn and assembled by as7 after bop.s, brtb.s and bx.s.
# brtb.s is brt.s counting bytes, for b and bx alone; the users' brt.s counts words.
# Each line it adds ends "B+, and each it takes out is kept as "B- and the line, so taking
# them back must give brt.s line for line from its line 2.
# cmd/b.dmp is pass 1, the command, from word 0.
# cmd/bx.oct is pass 2's words from bgo on, which pass 1 reads over itself.
# The two images must hold the same words below bgo but word 020 (bsp, each pass's end).
# Each pass must leave its stack room below brt.s's buffers at 07570, pass 1 BSTK1 words
# and pass 2 BSTK2.
BSTK1=200
BSTK2=96
BX='
function oct(s,  i, n) {
    n = 0
    for (i = 1; i <= length(s); i++) {
        n = n * 8 + substr(s, i, 1)
    }
    return n
}
FNR == 1 { nf++ }
/^[0-7]+: [0-7]+/ {
    a = oct(substr($1, 1, length($1) - 1))
    w[nf, a] = oct($2)
    if (a > top[nf]) top[nf] = a
    if ($3 == "bgo:") bgo[nf] = a
    if ($3 == "bsp:") bend[nf] = oct($2)
}
END {
    bad = 0
    if (!(1 in bgo) || !(2 in bgo) || bgo[1] != bgo[2]) {
        print "bgo not found in both passes, or not at one address"
        exit 1
    }
    for (a = 0; a < bgo[1]; a++) {
        if (a != 16 && w[1, a] + 0 != w[2, a] + 0) {
            printf "the passes differ below bgo, at %o\n", a
            bad = 1
            break
        }
    }
    need[1] = stk1; need[2] = stk2
    for (k = 1; k <= 2; k++) {
        printf "pass %d ends %05o, %d words of stack room\n", k, bend[k], 3960 - bend[k]
        if (3960 - bend[k] < need[k]) {
            printf "pass %d leaves less than %d\n", k, need[k]
            bad = 1
        }
    }
    printf "bgo %05o; bx %d words\n", bgo[2], top[2] - bgo[2] + 1
    for (a = 0; a <= top[1]; a++) printf "%06o %06o\n", a, w[1, a] + 0 > dmp
    print "000000 000000" > dmp
    for (a = bgo[2]; a <= top[2]; a++) printf "%06o\n", w[2, a] + 0 > bx
    exit bad
}'
bok=1
out=$(diff <(tail -n +2 "$HERE/b/brt.s") \
    <(tail -n +2 "$HERE/b/brtb.s" | grep -v '"B+' | sed 's/^"B- //') 2>&1)
if [ $? -ne 0 ]; then
    fail "brtb.s is not brt.s but its marked lines: $out"
    bok=0
fi
for p in b1 b2; do
    [ $bok -eq 1 ] || break
    out=$("$OUT/tools/bn" "$HERE/b/$p.b" "$OUT/b/$p.s" 2>&1)
    if [ $? -ne 0 ] || [ -n "$out" ]; then
        fail "bn $p.b: $out"
        bok=0
        break
    fi
    out=$(perl "$TOOLS/as7" -o "$OUT/b/$p.a7" "$HERE/b/bop.s" "$HERE/b/brtb.s" "$HERE/b/bx.s" \
        "$OUT/b/$p.s" 2>&1)
    st=$?
    out=$(echo "$out" | grep -v '^I*$' | grep -v '\.s$')
    if [ $st -ne 0 ] || [ -n "$out" ]; then
        fail "as7 $p: $out"
        bok=0
    fi
done
if [ $bok -eq 1 ]; then
    out=$(awk -v stk1=$BSTK1 -v stk2=$BSTK2 -v dmp="$OUT/cmd/b.dmp" -v bx="$OUT/cmd/bx.oct" "$BX" \
        "$OUT/b/b1.a7" "$OUT/b/b2.a7" 2>&1)
    if [ $? -ne 0 ]; then
        fail "b: $out"
    else
        echo "$out"
        echo "built b and bx"
    fi
fi

# 5. The drum, from the prototype beside the programs and the text files it names.
cp "$HERE"/fs/* "$OUT/fs/"
cp "$HERE/b/bop.s" "$HERE/b/brt.s" "$OUT/fs/"
cp "$HERE/proto" "$OUT/proto"
out=$(cd "$OUT" && tools/v0fs make -k kernel/unix.dmp proto unix.drum 2>&1)
if [ $? -ne 0 ]; then
    fail "v0fs make: $out"
else
    out=$("$OUT/tools/v0fs" check "$OUT/unix.drum" 2>&1)
    if [ $? -ne 0 ]; then
        fail "v0fs check: $out"
    else
        echo "PASS the drum: $OUT/unix.drum, v0fs check clean"
    fi
fi

# 6. /usr, on IBM 1301 module 0, which init mounts at boot.
USRBLKS=12000
USRIBLKS=187
cp "$HERE/usrproto" "$OUT/usrproto"
# The manual's pages and man's command file, /usr/man; man/README.md is not a page.
rm -rf "$OUT/man"
mkdir -p "$OUT/man"
cp -r "$HERE"/man/man? "$OUT/man/"
rm -f "$OUT/usr.plain" "$OUT/usr.dsk"
out=$(cd "$OUT" && tools/v0fs make -n $USRBLKS -i $USRIBLKS usrproto usr.plain 2>&1)
if [ $? -ne 0 ]; then
    fail "v0fs make of /usr: $out"
else
    out=$("$OUT/tools/v0fs" check -p "$OUT/usr.plain" 2>&1)
    if [ $? -ne 0 ]; then
        fail "v0fs check of /usr: $out"
    else
        out=$(DSK1301=$DSK1301 "$OUT/tools/v0fs" dsk -m 0 "$OUT/usr.plain" "$OUT/usr.dsk" 2>&1)
        if [ $? -ne 0 ]; then
            fail "v0fs dsk of /usr: $out"
        else
            echo "PASS /usr: $OUT/usr.dsk, module 0, v0fs check -p clean"
        fi
    fi
fi

if [ $fails -eq 0 ]; then
    echo "PASS: all built"
else
    echo "FAIL: $fails failed"
fi
[ $fails -eq 0 ]
