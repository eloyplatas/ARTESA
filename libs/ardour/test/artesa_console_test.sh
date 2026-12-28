#!/bin/sh
# Build and run artesa_console_test.cc. Artesa has to be built, with the dummy backend:
#   ./waf configure --with-backends=alsa,jack,dummy ...
#
# usage: artesa_console_test.sh <checkout of github.com/airwindows/airwindows> [tables]
set -e
MODE=$2
AW=$(cd "$1" && pwd)/plugins/LinuxVST/src
TOP=$(cd "$(dirname "$0")/../../.." && pwd)
T=$TOP/libs/ardour/test
O=$(mktemp -d)

cat > "$O/audioeffectx.h" <<'EOF'
#pragma once
#define __audioeffect__
typedef int32_t VstInt32;
typedef void* audioMasterCallback;
typedef int VstPlugCategory;
enum { kPlugCategEffect = 1, kVstMaxProgNameLen = 24, kVstMaxParamStrLen = 32, kVstMaxProductStrLen = 64, kVstMaxVendorStrLen = 64 };
extern double reference_rate;
struct AudioEffect { virtual ~AudioEffect () {} };
struct AudioEffectX : public AudioEffect {
	AudioEffectX (audioMasterCallback, int, int) {}
	void setNumInputs (int) {}
	void setNumOutputs (int) {}
	void setUniqueID (unsigned long) {}
	void canProcessReplacing () {}
	void canDoubleReplacing () {}
	void programsAreChunks (bool) {}
	double getSampleRate () { return reference_rate; }
	void vst_strncpy (char* a, char const* b, int n) { strncpy (a, b, n); }
	void float2string (float, char* t, int) { *t = 0; }
	virtual void setParameter (VstInt32, float) {}
	virtual void processDoubleReplacing (double**, double**, VstInt32) {}
};
EOF

# one thing is mended in Artesa: a limit of the compressor of ConsoleX3 that started over with every buffer
cp -r "$AW/ConsoleX3" "$O/ConsoleX3"
sed -i 's|double sqrThresh = 1.0;|double sqrThresh = sqrt(bezier[bezierThresh]);|' "$O/ConsoleX3/ConsoleX3Proc.cpp"
grep -q 'sqrThresh = sqrt(bezier\[bezierThresh\]);' "$O/ConsoleX3/ConsoleX3Proc.cpp"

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

build () {
	g++ -std=c++17 -O2 -w -DPACKAGE='"test"' "$@" -I"$TOP" -I"$TOP/libs/ardour" -I"$TOP/build/libs/ardour" -I"$TOP/build" \
		$(for d in "$TOP"/libs/*/; do echo "-I$d"; done) -I"$TOP/libs/libltc/ltc" $(pkg-config --cflags glibmm-2.4 giomm-2.4 sigc++-2.0 libxml-2.0 sndfile)
}
link () {
	g++ "$@" -L"$L/ardour" -lardour -L"$L/pbd" -lpbd -L"$L/temporal" -ltemporal -L"$L/evoral" -levoral -L"$L/midi++2" -lmidipp \
		-Wl,--allow-shlib-undefined $(pkg-config --libs glibmm-2.4 giomm-2.4 sigc++-2.0 libxml-2.0 sndfile) -lpthread
}

if [ "$MODE" = tables ]; then
	build "$@" -c "$T/artesa_console_tables.cc" -o "$O/tables.o"
	link "$O/tables.o" -o "$O/tables"
	exec "$O/tables"
fi

g++ -std=c++17 -O2 -w -I"$O" -I"$AW" -c "$T/artesa_console_test_ref.cc" -o "$O/ref.o"
build "$@" -c "$T/artesa_console_test.cc" -o "$O/test.o"
link "$O/test.o" "$O/ref.o" -o "$O/test"
HOME=$O XDG_CONFIG_HOME=$O "$O/test"
