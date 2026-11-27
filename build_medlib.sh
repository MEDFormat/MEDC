#!/bin/bash
# build_medlib.sh: builds the MED library (medlib & medrec) as one static archive, 64-bit
#   macOS: MacOS/libmed_m13_mac.a   (universal: x86_64 & arm64; macOS 12 or later)
#   Linux: Linux/libmed_m13_lin.a
#
#   ./build_medlib.sh               release build (-O3)
#   ./build_medlib.sh debug         debug build (-g, no optimization)
#   CC=gcc ./build_medlib.sh        another compiler (default clang)
#   CFLAGS=-fPIC ./build_medlib.sh  extra compiler flags (-fPIC: for linking into a shared library on Linux)
#
# Windows: build_medlib.bat
# Any failure stops the build, leaves the old archive as it was & exits 1.

set -u

SRC=$(cd "$(dirname "$0")" && pwd) || { echo "build_medlib: FAILED: cannot find the folder this script is in"; exit 1; }

case "$(uname -s)" in
	Darwin)	OS=MacOS; ARCHIVE=libmed_m13_mac.a ;;
	Linux)	OS=Linux; ARCHIVE=libmed_m13_lin.a ;;
	*)	echo "build_medlib: FAILED: $(uname -s) is not supported by this script (macOS & Linux; on Windows use build_medlib.bat)"; exit 1 ;;
esac
OUT=$SRC/$OS
TMP=""

# any failure: the old archive stays, the work folder goes, exit 1
fail() {
	trap - INT TERM HUP
	echo ""
	echo "build_medlib: FAILED: $*"
	if [ -f "$OUT/$ARCHIVE" ]; then echo "build_medlib: the old $OS/$ARCHIVE is untouched"; else echo "build_medlib: no archive was made"; fi
	[ -n "$TMP" ] && rm -rf "$TMP"
	exit 1
}
trap 'fail "interrupted"' INT TERM HUP

# options
OPT="-O3"; MODE=release
case "${1:-}" in
	"")	;;
	debug)	OPT="-g"; MODE=debug ;;
	*)	fail "unknown option '$1' (the only option is debug)" ;;
esac
[ $# -le 1 ] || fail "too many options (the only option is debug)"

# sources
for f in medlib_m13.c medlib_m13.h medrec_m13.c medrec_m13.h $OS/targets_m13.h; do
	[ -f "$SRC/$f" ] || fail "$f is missing from $SRC"
done
# a targets_m13.h beside the sources would be used in place of $OS's
[ -e "$SRC/targets_m13.h" ] && fail "$SRC/targets_m13.h would be used in place of $OS/targets_m13.h: remove it"

# compiler
CC=${CC:-clang}
if ! command -v "$CC" > /dev/null 2>&1; then
	[ "$CC" != clang ] && fail "compiler '$CC' not found"
	[ $OS = MacOS ] && fail "clang not found: install Apple's command line tools (xcode-select --install)"
	fail "clang not found: install clang (or use gcc: CC=gcc ./build_medlib.sh)"
fi
echo "build_medlib: $OS $MODE build, $("$CC" --version 2>&1 | head -1)"

# flags
FLAGS=(-c $OPT -Wall -Wsign-compare -fms-extensions -fsigned-char)
"$CC" --version 2>&1 | grep -q clang && FLAGS+=(-Wno-microsoft-anon-tag)
if [ $OS = MacOS ]; then
	FLAGS+=(-mmacosx-version-min=12.0 -DMED_SKC_KEYCHAIN_m13)  # session key cache in the macOS Keychain
	ARCHS="x86_64 arm64"
else
	ARCHS=""
fi
FLAGS+=(${CFLAGS:-} -I"$SRC" -I"$OUT")

# work folder: beside the archive, so the new archive moves into place in one step
TMP=$(mktemp -d "$OUT/.build_medlib.XXXXXX") || fail "cannot make a work folder in $OUT"

# compile & archive: macOS one archive per architecture, joined by lipo
echo "flags: ${FLAGS[*]}"
if [ $OS = MacOS ]; then
	for a in $ARCHS; do
		for f in medlib_m13 medrec_m13; do
			echo "compile $f.c ($a)"
			"$CC" "${FLAGS[@]}" -arch $a "$SRC/$f.c" -o "$TMP/${f}_$a.o" || fail "compile $f.c ($a)"
		done
		echo "archive $a"
		ar rcs "$TMP/lib_$a.a" "$TMP/medlib_m13_$a.o" "$TMP/medrec_m13_$a.o" || fail "ar ($a)"
	done
	echo "lipo $ARCHIVE"
	lipo -create -output "$TMP/$ARCHIVE" "$TMP/lib_x86_64.a" "$TMP/lib_arm64.a" || fail "lipo $ARCHIVE"
else
	for f in medlib_m13 medrec_m13; do
		echo "compile $f.c"
		"$CC" "${FLAGS[@]}" "$SRC/$f.c" -o "$TMP/$f.o" || fail "compile $f.c"
	done
	echo "archive $ARCHIVE"
	ar rcs "$TMP/$ARCHIVE" "$TMP/medlib_m13.o" "$TMP/medrec_m13.o" || fail "ar $ARCHIVE"
fi

# check: medlib & medrec in the archive (each architecture on macOS)
[ -s "$TMP/$ARCHIVE" ] || fail "the new $ARCHIVE is missing or empty"
for a in ${ARCHS:-native}; do
	if [ $a = native ]; then SYMS=$(nm -g "$TMP/$ARCHIVE" 2> /dev/null); else SYMS=$(nm -g -arch $a "$TMP/$ARCHIVE" 2> /dev/null); fi
	for s in G_init_medlib_m13 REC_show_record_m13; do
		echo "$SYMS" | grep -Eq " T _?$s\$" || fail "the new $ARCHIVE has no $s${ARCHS:+ ($a)}"
	done
done

# into place: the only moment the old archive changes
mv -f "$TMP/$ARCHIVE" "$OUT/$ARCHIVE" || fail "cannot move the new $ARCHIVE into $OS"
rm -rf "$TMP"; TMP=""
trap - INT TERM HUP

echo ""
echo "build_medlib: OK - $OS/$ARCHIVE built $(date '+%F %T') ($MODE${ARCHS:+, $ARCHS})"
# the line a program compiles & links with (as BUILD.md's)
UF="-fms-extensions"; "$CC" --version 2>&1 | grep -q clang && UF="$UF -Wno-microsoft-anon-tag"
if [ $OS = MacOS ]; then
	echo "link: $CC $UF -I$(printf %q "$SRC") -I$(printf %q "$OUT") your_program.c -L$(printf %q "$OUT") -lmed_m13_mac -framework Security -framework CoreFoundation"
else
	echo "link: $CC $UF -fsigned-char -I$(printf %q "$SRC") -I$(printf %q "$OUT") your_program.c -L$(printf %q "$OUT") -lmed_m13_lin -lm -lpthread"
fi
exit 0
