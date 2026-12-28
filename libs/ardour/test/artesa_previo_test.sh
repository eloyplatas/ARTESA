#!/bin/sh
# Artesa: compares the Previo that comes with Artesa to the original plugin.
#
#   libs/ardour/test/artesa_previo_test.sh <folder with the source of Previo 0.4>
#
# Needs cargo. Nothing of it is needed to build Artesa.
set -e
previo=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir "$tmp/src"
sed "s|@PREVIO@|$previo|" "$here/artesa_previo_test_ref.rs" > "$tmp/src/main.rs"
cat > "$tmp/Cargo.toml" <<EOF
[package]
name = "previo-ref"
version = "0.0.0"
edition = "2021"
[workspace]
[dependencies]
hybrideq-engine = { path = "$previo/vendor/hybrideq-engine" }
openplugin-dsp = { path = "$previo/vendor/openplugin-dsp" }
EOF
(cd "$tmp" && cargo build --release -q 2>/dev/null)
# the flags of an optimised build of Artesa
g++ -std=c++17 -O3 -ffast-math -fno-finite-math-only -msse2 -mfpmath=sse -I"$here/.." \
	"$here/artesa_previo_test.cc" "$here/../artesa_previo_dsp.cc" "$here/../artesa_previo_circuits.cc" -o "$tmp/test"
cd "$tmp" && ./test "$tmp/target/release/previo-ref"
