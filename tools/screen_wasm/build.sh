#!/usr/bin/env bash
# Requires clang-18, lld, wasi-libc, libclang-rt-18-dev-wasm32 and the shared LVGL/cJSON sources.
set -euo pipefail
cd "$(dirname "$0")/../.."
build=${1:?Specify an absolute build directory}
sysroot=${WASI_SYSROOT:-/usr}
mkdir -p "$build/source"
archive=$(python3 -c 'from pathlib import Path; from tools.screen_preview import source_archive; print(source_archive(Path.cwd())[1])')
tar -xzf "$archive" -C "$build/source" --strip-components=1
cmake -S tools/screen_wasm -B "$build/wasm" -DSCREEN_SOURCE="$build/source" \
  -DCMAKE_C_COMPILER=clang-18 -DCMAKE_C_COMPILER_TARGET=wasm32-wasi \
  -DCMAKE_SYSTEM_NAME=Generic -DCMAKE_SYSROOT="$sysroot" \
  -DCMAKE_C_FLAGS="-I$sysroot/include/wasm32-wasi -resource-dir=$sysroot/lib/llvm-18/lib/clang/18 -isystem $(clang-18 -print-resource-dir)/include" \
  -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build "$build/wasm" --target screen -j8
install -m 644 "$build/wasm/screen.wasm" site/screen/screen.wasm
cp "${LVGL_DIR:-$HOME/.cache/phicomm/sources/lvgl-8.3.11}/LICENCE.txt" site/screen/LVGL.txt
python3 - <<'PY'
import hashlib, json
from pathlib import Path
lock = Path('screen-preview.lock.json')
data = json.loads(lock.read_text())
data['wasm_sha256'] = hashlib.sha256(Path('site/screen/screen.wasm').read_bytes()).hexdigest()
lock.write_text(json.dumps(data, indent=2) + '\n')
PY
