
#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
GAME="$(cd "$(dirname "$0")" && pwd)"

BUILD="$GAME/build"
OBJDIR="$BUILD/obj"

CC="${CC:-gcc}"
NM="${NM:-nm}"
SIZE="${SIZE:-size}"
PYTHON="${PYTHON:-python3}"

# ------------------------------------------------------------
# Tool checks
# ------------------------------------------------------------

for TOOL in "$CC" "$NM" "$SIZE" "$PYTHON"; do
    if ! command -v "$TOOL" >/dev/null 2>&1; then
        echo "ERROR: Required tool not found: $TOOL"
        exit 1
    fi
done

mkdir -p "$OBJDIR"

# ------------------------------------------------------------
# Compiler flags
# ------------------------------------------------------------

CFLAGS=(
    -m32
    -std=c99
    -ffreestanding
    -fno-builtin
    -fno-stack-protector
    -fno-pic
    -fno-pie
    -fno-asynchronous-unwind-tables
    -fno-unwind-tables
    -ffunction-sections
    -fdata-sections
    -O2
    -Wall
    -Wextra
    -Werror=implicit-function-declaration
    -mno-sse
    -mno-sse2
    -mno-mmx
    -msoft-float

    -I"$ROOT"
    -I"$ROOT/include"
    -I"$GAME"
)

# ------------------------------------------------------------
# Game sources
# ------------------------------------------------------------

GAME_SOURCES=(
    hyper_wurm.c
    camera.c
    rect.c
    wurm_pno.c
    wurm_platform.c
)

# ------------------------------------------------------------
# Shared sources
# ------------------------------------------------------------

SHARED_SOURCES=(
    PNO_ABI.c
    font.c
    libc_compat.c
)

SOURCES=()

for FILE in "${GAME_SOURCES[@]}"; do
    SOURCES+=("$GAME/$FILE")
done

for FILE in "${SHARED_SOURCES[@]}"; do
    SOURCES+=("$ROOT/$FILE")
done

# ------------------------------------------------------------
# Verify sources
# ------------------------------------------------------------

for SOURCE in "${SOURCES[@]}"; do
    if [[ ! -f "$SOURCE" ]]; then
        echo "ERROR: Missing source: $SOURCE"
        exit 1
    fi
done

# ------------------------------------------------------------
# Compile
# ------------------------------------------------------------

OBJECTS=()

for SOURCE in "${SOURCES[@]}"; do

    RELATIVE="${SOURCE#"$ROOT"/}"

    OBJECT="$OBJDIR/${RELATIVE//\//_}"
    OBJECT="${OBJECT%.c}.o"

    echo "[CC] $RELATIVE"

    "$CC" "${CFLAGS[@]}" \
        -MMD -MP \
        -c "$SOURCE" \
        -o "$OBJECT"

    OBJECTS+=("$OBJECT")

done

# ------------------------------------------------------------
# Link
# ------------------------------------------------------------


"$CC" \
    -m32 \
    -nostdlib \
    -static \
    -no-pie \
    -Wl,-T,"$GAME/pno_wurm.ld" \
    -Wl,--emit-relocs \
    -Wl,--gc-sections \
    -Wl,--build-id=none \
    -Wl,--no-undefined \
    -Wl,-Map,"$BUILD/Hyper_Wurm.map" \
    "${OBJECTS[@]}" \
    -lgcc \
    -o "$BUILD/Hyper_Wurm.elf"



# ------------------------------------------------------------
# Check ELF symbols
# ------------------------------------------------------------

echo "[CHECK] ELF dependencies"

"$NM" -u "$BUILD/Hyper_Wurm.elf" \
    > "$BUILD/unresolved.txt"

if [[ -s "$BUILD/unresolved.txt" ]]; then
    cat "$BUILD/unresolved.txt"
    echo
    echo "ERROR: Unresolved ELF symbols"
    exit 1
fi

# ------------------------------------------------------------
# Package PNO
# ------------------------------------------------------------

echo "[PNO] wurm.pno"

"$PYTHON" "$GAME/pno_pack.py" \
    "$BUILD/Hyper_Wurm.elf" \
    "$BUILD/wurm.pno" \
    --name wurm.pno

# ------------------------------------------------------------
# Summary
# ------------------------------------------------------------

echo
echo "========================================"
echo " Hyper-Wurm PNO build successful"
echo "========================================"
echo

"$SIZE" "$BUILD/Hyper_Wurm.elf"

echo
echo "ELF: $BUILD/Hyper_Wurm.elf"
echo "PNO: $BUILD/wurm.pno"
echo "MAP: $BUILD/Hyper_Wurm.map"
