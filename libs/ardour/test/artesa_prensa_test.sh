#!/bin/bash
# Artesa: tries the Prensa that comes with Artesa, in a session.
#
#   ./waf build && libs/ardour/test/artesa_prensa_test.sh [number of random settings] [rate] [folder]
#
# With a folder, it leaves there what each of the random settings gave, to compare it with the VST3.
set -e
TOP=$(cd "$(dirname "$0")/../../.." && pwd)
T=$TOP/libs/ardour/test
N=${1:-24}; RATE=${2:-48000}; DUMP=$3
O=$(mktemp -d)
trap 'rm -rf "$O"' EXIT

TOP=$TOP/ ; export TOP
. "$TOP/build/gtk2_ardour/ardev_common_waf.sh" > /dev/null
L=$TOP/build/libs

# the same definitions as libardour, or the classes have another layout
eval "$(python3 - "$TOP/build/c4che/_cache.py" <<'EOF'
import ast, shlex, sys
c = dict (l.split (' = ', 1) for l in open (sys.argv[1]) if l.startswith (('CXXFLAGS = ', 'DEFINES = ')))
c = {k: ast.literal_eval (v) for k, v in c.items ()}
d = [f for f in c['CXXFLAGS'] if f.startswith ('-D')] + ['-D' + x for x in c['DEFINES']] + ['-DLV2_SUPPORT=1']
print ('set -- ' + ' '.join (shlex.quote (x) for x in d))
EOF
)"

# parameters are set directly, without a control: -fno-access-control
g++ -std=c++17 -O2 -w -fno-access-control -DPACKAGE='"test"' "$@" -I"$TOP" -I"$TOP/libs/ardour" -I"$TOP/build/libs/ardour" -I"$TOP/build" \
	$(for d in "$TOP"/libs/*/; do echo "-I$d"; done) -I"$TOP/libs/libltc/ltc" -I"$TOP/libs/ysfx/include" \
	$(pkg-config --cflags glibmm-2.4 giomm-2.4 sigc++-2.0 libxml-2.0 sndfile) "$T/artesa_prensa_test.cc" -o "$O/test" \
	-L"$L/ardour" -lardour -L"$L/pbd" -lpbd -L"$L/temporal" -ltemporal -L"$L/evoral" -levoral -L"$L/midi++2" -lmidipp \
	-Wl,--allow-shlib-undefined $(pkg-config --libs glibmm-2.4 giomm-2.4 sigc++-2.0 libxml-2.0 sndfile) -lpthread
HOME=$O XDG_CONFIG_HOME=$O "$O/test" "$O/session" "$N" "$RATE" "$DUMP"
