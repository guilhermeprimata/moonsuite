#!/bin/sh
# Build MOONSUITE 4-in-1 Firmware for M-VAVE FM-1 (build/moonsuite.fwsc, product FM-1_700) - NEVER flashes hardware
set -e

TC="${JIELI_TOOLCHAIN:?JIELI_TOOLCHAIN must point at the JieLi Linux x86-64 toolchain}"
SDK="${AC79_SDK:?AC79_SDK must point at the JieLi AC79 SDK checkout}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BSP="$ROOT/third_party/felucca-bsp"
OUT="$ROOT/build/fm1"
rm -rf "$OUT"
mkdir -p "$OUT"

CC="$TC/pi32v2/bin/clang -target pi32v2"
CFLAGS_CORE="-Os -mcpu=r3 -mfprev1 -ffp-contract=off -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Werror"
CFLAGS_DSP="-O2 -mcpu=r3 -mfprev1 -ffp-contract=off -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Werror"
CFLAGS_HAL="-Os -mcpu=r3 -mfprev1 -ffp-contract=off -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Wno-unused-function"

echo "[1/6] Assembling BSP startup & IRQ vectors..."
$CC -c "$BSP/chip/crt0.S" -o "$OUT/crt0.o"
$CC -c "$BSP/chip/fm1_vec.S" -o "$OUT/vec.o"
$CC -c "$BSP/chip/fm1_isr.S" -o "$OUT/isr.o"
OBJS="$OUT/crt0.o $OUT/vec.o $OUT/isr.o"

echo "[2/6] Compiling 4 portable instrument cores (MoonAcid, MoonLoFi, MoonDrum, MoonHop)..."
INC_COMMON="-I$ROOT/platform/fm1/include -I$ROOT/hal"

# MoonAcid (mna_)
INC_MNA="$INC_COMMON -I$ROOT/cores/moonacid/include -I$ROOT/cores/moonacid/dsp -I$ROOT/cores/moonacid/ui"
for src in $(find "$ROOT/cores/moonacid" -name '*.c' | sort); do
    base="$(basename "$src" .c)"
    obj="$OUT/mna_${base}.o"
    case "$base" in
        mna_dsp_math|mna_filter|mna_env|mna_osc|mna_sat|mna_smooth|mna_noise|mna_acid|mna_drums|mna_rave_hi|mna_fx|mna_chop|mna_seq|mna_engine)
            $CC $CFLAGS_DSP -DMNA_TARGET_FM1=1 $INC_MNA -c "$src" -o "$obj" ;;
        *)
            $CC $CFLAGS_CORE -DMNA_TARGET_FM1=1 $INC_MNA -c "$src" -o "$obj" ;;
    esac
    OBJS="$OBJS $obj"
done

# MoonLoFi (mlf_)
INC_MLF="$INC_COMMON -I$ROOT/cores/moonlofi/include -I$ROOT/cores/moonlofi/dsp -I$ROOT/cores/moonlofi/ui"
for src in $(find "$ROOT/cores/moonlofi" -name '*.c' | sort); do
    base="$(basename "$src" .c)"
    obj="$OUT/mlf_${base}.o"
    case "$base" in
        mlf_dsp|mlf_drums|mlf_bass|mlf_chords_lead|mlf_fx|mlf_chop|mlf_seq|mlf_engine)
            $CC $CFLAGS_DSP -DMLF_TARGET_FM1=1 $INC_MLF -c "$src" -o "$obj" ;;
        *)
            $CC $CFLAGS_CORE -DMLF_TARGET_FM1=1 $INC_MLF -c "$src" -o "$obj" ;;
    esac
    OBJS="$OBJS $obj"
done

# MoonDrum (md_)
INC_MD="$INC_COMMON -I$ROOT/cores/moondrum/include"
for src in $(find "$ROOT/cores/moondrum" -name '*.c' | sort); do
    base="$(basename "$src" .c)"
    obj="$OUT/md_${base}.o"
    case "$base" in
        md_core|md_voices|md_mixer|md_chop|md_seq)
            $CC $CFLAGS_DSP -DMD_TARGET_FM1=1 $INC_MD -c "$src" -o "$obj" ;;
        *)
            $CC $CFLAGS_CORE -DMD_TARGET_FM1=1 $INC_MD -c "$src" -o "$obj" ;;
    esac
    OBJS="$OBJS $obj"
done

# MoonHop (mhp_)
INC_MHP="$INC_COMMON -I$ROOT/cores/moonhop/include"
for src in $(find "$ROOT/cores/moonhop" -name '*.c' | sort); do
    base="$(basename "$src" .c)"
    obj="$OUT/mhp_${base}.o"
    case "$base" in
        mhp_dsp|mhp_drums|mhp_bass|mhp_mid_hi|mhp_fx|mhp_chop|mhp_seq|mhp_engine)
            $CC $CFLAGS_DSP -DMHP_TARGET_FM1=1 $INC_MHP -c "$src" -o "$obj" ;;
        *)
            $CC $CFLAGS_CORE -DMHP_TARGET_FM1=1 $INC_MHP -c "$src" -o "$obj" ;;
    esac
    OBJS="$OBJS $obj"
done

echo "[3/6] Compiling MoonSuite core, launcher & FM-1 HAL..."
INC_MS="$INC_COMMON -I$ROOT/core/include -I$ROOT/cores/moonacid/include -I$ROOT/cores/moonacid/dsp -I$ROOT/cores/moonlofi/include -I$ROOT/cores/moondrum/include -I$ROOT/cores/moonhop/include"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/core/ms_app.c" -o "$OUT/ms_app.o"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/core/ms_launcher.c" -o "$OUT/ms_launcher.o"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/platform/fm1/fm1_libc_math.c" -o "$OUT/fm1_libc_math.o"
$CC $CFLAGS_HAL  $INC_MS -I"$BSP/chip" -I"$BSP/boards/fm1" -c "$ROOT/platform/fm1/ms_hal_fm1.c" -o "$OUT/ms_hal_fm1.o"
$CC $CFLAGS_CORE $INC_MS -c "$ROOT/platform/fm1/main_fm1.c" -o "$OUT/main_fm1.o"
OBJS="$OBJS $OUT/ms_app.o $OUT/ms_launcher.o $OUT/fm1_libc_math.o $OUT/ms_hal_fm1.o $OUT/main_fm1.o"

echo "[4/6] Linking moonsuite.elf & auditing symbols / mul64+ld16..."
"$TC/pi32v2/bin/ld" --gc-sections -e _start -T "$ROOT/platform/fm1/app.ld" $OBJS -o "$OUT/moonsuite.elf"
"$TC/common/bin/objdump" -h "$OUT/moonsuite.elf"

"$TC/common/bin/objcopy" -O binary -j .text     "$OUT/moonsuite.elf" "$OUT/text.bin"
"$TC/common/bin/objcopy" -O binary -j .data     "$OUT/moonsuite.elf" "$OUT/data.bin"
"$TC/common/bin/objcopy" -O binary -j .ram_text "$OUT/moonsuite.elf" "$OUT/rt.bin"

python3 - "$TC" "$OUT" "$OUT/moonsuite.bin" <<'PY'
import re, subprocess, sys
tc, out, dest = sys.argv[1:]
syms = subprocess.run([f"{tc}/common/bin/objdump", "-t", f"{out}/moonsuite.elf"], capture_output=True, text=True, check=True).stdout
for bad in ("__adddf3", "__subdf3", "__muldf3", "__divdf3", "__extendsfdf2", "__truncdfsf2"):
    assert bad not in syms, f"unexpected soft-double symbol in moonsuite.elf: {bad}"

dis = subprocess.run([f"{tc}/common/bin/objdump", "-d", "-mcpu=r3", f"{out}/moonsuite.elf"], capture_output=True, text=True, check=True).stdout
cur_fn = None
has_mul64 = False
has_ld16 = False
bad_fns = []
for line in dis.splitlines():
    m = re.match(r"^[0-9a-f]+ <([^>]+)>:", line)
    if m:
        if cur_fn and has_mul64 and has_ld16:
            bad_fns.append(cur_fn)
        cur_fn = m.group(1)
        has_mul64 = False
        has_ld16 = False
    elif cur_fn:
        if "mul64" in line:
            has_mul64 = True
        if "ld16" in line:
            has_ld16 = True
if cur_fn and has_mul64 and has_ld16:
    bad_fns.append(cur_fn)
assert not bad_fns, f"mul64+ld16 co-occurrence in functions: {bad_fns}"
print("Audit OK: 0 soft-double symbols, 0 mul64+ld16 functions")

def sym(name):
    m = re.search(rf"^([0-9a-f]+) .*\s{re.escape(name)}$", syms, re.M)
    assert m, f"missing symbol: {name}"
    return int(m.group(1), 16)
load = sym("_data_load")
rt_load = sym("_rt_load")
start = sym("_start")
data_start = sym("_data_start")
data_end = sym("_data_end")
bss_start = sym("_bss_start")
bss_end = sym("_bss_end")
assert start == 0x02000120, f"unexpected _start: {hex(start)}"
img = bytearray(open(f"{out}/text.bin", "rb").read())
data = open(f"{out}/data.bin", "rb").read()
rt = open(f"{out}/rt.bin", "rb").read()
for at, part in sorted([(rt_load, rt), (load, data)]):
    if part:
        assert at - 0x02000120 >= len(img), f"sections overlap at {hex(at)} vs {len(img)}"
        img += b"\xff" * (at - 0x02000120 - len(img)) + part
img += b"\xff" * (-len(img) % 4)
open(dest, "wb").write(img)
ram_used = (data_end - data_start) + (bss_end - bss_start)
print(f"moonsuite.bin (XIP Flash): {len(img)} bytes / 581564 max ({len(img)*100.0/581564.0:.1f}%)")
print(f"moonsuite.elf (Static SRAM): {ram_used} bytes / 442368 max ({ram_used*100.0/442368.0:.1f}%)")
assert len(img) <= 581564, f"Flash image too large: {len(img)}"
assert ram_used <= 442368, f"SRAM usage too high: {ram_used}"
PY

echo "[5/6] Building felucca-bsp update loader (loader.bin -> LZ4 ota.bin)..."
$CC -c "$BSP/loader/crt0_ldr.S" -o "$OUT/crt0_ldr.o"
$CC -Os -ffunction-sections -fno-builtin -DLDR_SLOT_SWITCH=1 -Wall -Wno-unused-function \
    -I"$BSP/chip" -I"$BSP/boards/fm1" -I"$BSP/loader" \
    -c "$BSP/loader/loader.c" -o "$OUT/loader.o"
"$TC/pi32v2/bin/ld" --gc-sections -e _start -T "$BSP/loader/loader.ld" \
    "$OUT/crt0_ldr.o" "$OUT/loader.o" -o "$OUT/loader.elf"
"$TC/common/bin/objcopy" -O binary -j .text "$OUT/loader.elf" "$OUT/loader.bin"
python3 "$ROOT/tools/pack_ota.py" "$OUT/loader.bin" "$OUT/ota.bin"

echo "[6/6] Packaging build/moonsuite.fwsc..."
AC79_SDK="$SDK" python3 "$BSP/tools/fm1pkg.py" \
    "$OUT/moonsuite.bin" "$OUT/ota.bin" "$ROOT/build/moonsuite.fwsc" \
    --product FM-1_700
cp "$OUT/moonsuite.bin" "$ROOT/build/moonsuite.bin"
sha256sum "$ROOT/build/moonsuite.fwsc" > "$ROOT/build/moonsuite.fwsc.sha256"
echo "Done: $ROOT/build/moonsuite.fwsc"
