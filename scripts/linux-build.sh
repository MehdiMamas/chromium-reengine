#!/bin/bash
# Linux control build inside Docker (ubuntu:22.04), fed on stdin by linux-run.cmd.
# Everything lives on the named volume /cr, so a rerun resumes where the last one stopped.
# The desktop VM is small (2 GB RAM + 16 GB swap), so: -j2, one link at a time.
set -euxo pipefail
export DEBIAN_FRONTEND=noninteractive
if ! command -v git >/dev/null; then
  apt-get update
  apt-get install -y --no-install-recommends git python3 curl ca-certificates lsb-release sudo file xz-utils
fi
cd /cr
[ -d depot_tools ] || git clone --depth 1 https://chromium.googlesource.com/chromium/tools/depot_tools.git
export PATH=/cr/depot_tools:$PATH
git config --global --add safe.directory '*'
[ -f .gclient ] || cat > .gclient <<'EOF'
solutions = [{ "name": "src", "url": "https://chromium.googlesource.com/chromium/src.git",
  "managed": False, "custom_deps": {}, "custom_vars": {} }]
EOF
gclient sync --revision src@refs/tags/159.0.8154.59 --no-history --nohooks -j 4
# Pinned tag: same as Windows (foundation.md).
[ -f .deps-done ] || { src/build/install-build-deps.sh --no-prompt --no-chromeos-fonts --no-arm --no-nacl && touch .deps-done; }
gclient runhooks
cd src
mkdir -p out/control
[ -f out/control/args.gn ] || printf '%s\n' 'is_debug = false' 'is_component_build = true' 'symbol_level = 1' \
  'blink_symbol_level = 0' 'v8_symbol_level = 0' 'concurrent_links = 1' > out/control/args.gn
gn gen out/control
autoninja -C out/control -j 2 components_unittests
out/control/components_unittests --gtest_filter='Apdu*:QueryParser*:*Snippet*' | tee /cr/control-tests.txt
