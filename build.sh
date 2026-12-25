#!/usr/bin/env bash
# Build script for BevyBlood (Bevy Engine clone written in Blood)
# Usage:
#   ./build.sh                 # build showcase_3d, breakout_2d, and engine_tests
#   ./build.sh showcase_3d     # build only examples/showcase_3d.blood
#   ./build.sh breakout_2d     # build only examples/breakout_2d.blood
#   ./build.sh tests           # build and run tests/engine_tests.blood
#   ./build.sh check <file>    # run Blood typecheck on a target file
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT_DIR"

BLOOD_SEED="${BLOOD_SEED:-/home/daniil/Проекты/CaelumOS/blood/toolchain/seed}"
BLOOD_RUNTIME="${BLOOD_RUNTIME:-/home/daniil/Проекты/CaelumOS/blood/toolchain/libblood_runtime_blood.a}"
DEBIAN_ROOTFS="${DEBIAN_ROOTFS:-/home/daniil/Проекты/CaelumOS/.build/debian-rootfs}"
BUILD_DIR="build"
OPT_LEVEL="${OPT_LEVEL:--O2}"

mkdir -p "$BUILD_DIR/bin" "$BUILD_DIR/obj" "$BUILD_DIR/shim"

if [ ! -x "$BLOOD_SEED" ]; then
    echo "error: Blood seed compiler not found at $BLOOD_SEED (set BLOOD_SEED)" >&2
    exit 1
fi
if [ ! -f "$BLOOD_RUNTIME" ]; then
    echo "error: Blood runtime archive not found at $BLOOD_RUNTIME (set BLOOD_RUNTIME)" >&2
    exit 1
fi

setup_llc() {
    if command -v llc-18 >/dev/null 2>&1; then
        LLC_BIN="$(command -v llc-18)"
        return
    fi
    if [ -x "$DEBIAN_ROOTFS/usr/lib/llvm-18/bin/llc" ]; then
        cat > "$BUILD_DIR/shim/llc-18" <<EOF
#!/usr/bin/env bash
exec "$DEBIAN_ROOTFS/lib/x86_64-linux-gnu/ld-linux-x86-64.so.2" \\
  --library-path "$DEBIAN_ROOTFS/lib/x86_64-linux-gnu:$DEBIAN_ROOTFS/usr/lib/x86_64-linux-gnu:$DEBIAN_ROOTFS/usr/lib/llvm-18/lib" \\
  "$DEBIAN_ROOTFS/usr/lib/llvm-18/bin/llc" "\$@"
EOF
        chmod +x "$BUILD_DIR/shim/llc-18"
        LLC_BIN="$BUILD_DIR/shim/llc-18"
        return
    fi
    echo "error: llc-18 not found (install llvm-18 or set DEBIAN_ROOTFS)" >&2
    exit 1
}

compile_platform() {
    local sdl_cflags
    sdl_cflags="$(pkg-config --cflags sdl3)"
    echo "==> Compiling C platform shim (SDL3 + libm + clock + PPM)"
    # shellcheck disable=SC2086
    gcc -O2 -fPIC -Wall -Wextra -c platform/bevy_platform.c $sdl_cflags -o "$BUILD_DIR/obj/bevy_platform.o"
}

compile_blood_target() {
    local src="$1"
    local name="$2"
    local ll="$BUILD_DIR/obj/${name}.ll"
    local obj="$BUILD_DIR/obj/${name}.o"
    local out="$BUILD_DIR/bin/${name}"
    local sdl_libs
    sdl_libs="$(pkg-config --libs sdl3)"

    echo "==> Compiling Blood target: $src -> $out ($OPT_LEVEL)"
    BLOOD_RUST_RUNTIME="$BLOOD_RUNTIME" \
        "$BLOOD_SEED" build "$src" -o "$ll" --emit llvm-ir --no-cache "$OPT_LEVEL"
    # Blood seed 363a8e14 emits f32 literals using full f64 hex mantissa bits;
    # LLVM 18 requires float hex constants to be exact IEEE-754 single-precision values.
    python3 - "$ll" <<'PY'
import re, struct, sys
path = sys.argv[1]
with open(path, "r") as f:
    text = f.read()
def fix(m):
    bits = int(m.group(1), 16)
    d = struct.unpack(">d", struct.pack(">Q", bits))[0]
    try:
        f32 = struct.unpack(">f", struct.pack(">f", d))[0]
    except OverflowError:
        f32 = 3.4028234663852886e+38 if d > 0 else -3.4028234663852886e+38
    rounded_bits = struct.unpack(">Q", struct.pack(">d", f32))[0]
    return f"float 0x{rounded_bits:016X}"
fixed = re.sub(r"\bfloat 0x([0-9A-Fa-f]{16})\b", fix, text)
with open(path, "w") as f:
    f.write(fixed)
PY
    "$LLC_BIN" "$ll" "$OPT_LEVEL" -filetype=obj -relocation-model=pic -o "$obj"
    # shellcheck disable=SC2086
    gcc "$obj" "$BUILD_DIR/obj/bevy_platform.o" "$BLOOD_RUNTIME" \
        -Wl,-z,muldefs $sdl_libs -lm -ldl -lpthread -pie -o "$out"
    echo "    Built: $out ($(stat -c %s "$out") bytes)"
}

check_target() {
    local src="$1"
    echo "==> Checking Blood source: $src"
    BLOOD_RUST_RUNTIME="$BLOOD_RUNTIME" "$BLOOD_SEED" check "$src"
}

setup_llc
TARGET="${1:-all}"

case "$TARGET" in
    all)
        compile_platform
        compile_blood_target "examples/showcase_3d.blood" "showcase_3d"
        compile_blood_target "examples/breakout_2d.blood" "breakout_2d"
        compile_blood_target "tests/engine_tests.blood" "engine_tests"
        ;;
    showcase_3d)
        compile_platform
        compile_blood_target "examples/showcase_3d.blood" "showcase_3d"
        ;;
    breakout_2d)
        compile_platform
        compile_blood_target "examples/breakout_2d.blood" "breakout_2d"
        ;;
    tests)
        compile_platform
        compile_blood_target "tests/engine_tests.blood" "engine_tests"
        echo "==> Running engine_tests"
        "./$BUILD_DIR/bin/engine_tests"
        ;;
    check)
        shift
        check_target "${1:-examples/showcase_3d.blood}"
        ;;
    *)
        echo "usage: $0 [all | showcase_3d | breakout_2d | tests | check <file>]" >&2
        exit 2
        ;;
esac
