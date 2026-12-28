/* Prints libs/ardour/artesa_console_tables.inc.h: the frequencies that the
 * controls stand for, as measured. Run it with
 *   artesa_console_test.sh <airwindows> tables */

#include <cmath>
#include <cstdio>
#include <vector>

#include "ardour/artesa_console_channel.h"

using namespace ARDOUR;
typedef ArtesaConsoleParam P;

int  vstfx_init (void*) { return 0; }
void vstfx_exit () {}

static void
table (char const* name, ArtesaConsole::Model m, int freq, int gain, bool cut, bool low)
{
	std::vector<float> f;
	for (double x = 10; x < 23000; x *= 1.01) {
		f.push_back (x);
	}
	printf ("static float const %s[11] = { ", name);
	float last = 0;
	for (int i = 0; i <= 10; ++i) {
		float v[P::N];
		for (int p = 0; p < P::N; ++p) {
			v[p] = P::get (p).normal;
		}
		v[freq] = std::max (.02f, std::min (i / 10.f, cut && !low ? .995f : 1.f));
		std::vector<float> rest;
		if (gain >= 0) {
			rest    = ArtesaConsoleStripDSP::response (m, 48000, v, f);
			v[gain] = m == ArtesaConsole::MC ? 1 : .5; /* there it is too wide to tell otherwise */
		}
		std::vector<float> r = ArtesaConsoleStripDSP::response (m, 48000, v, f);
		float              found = 0;
		if (!cut) {
			float best = -100;
			for (size_t k = 0; k < f.size (); ++k) {
				if (r[k] - rest[k] > best) {
					best  = r[k] - rest[k];
					found = f[k];
				}
			}
		} else if (low) {
			/* highpass: 3 dB down */
			found = f.back ();
			for (size_t k = 0; k < f.size (); ++k) {
				if (r[k] > -3) {
					found = f[k];
					break;
				}
			}
		} else {
			found = 20000;
			for (size_t k = 0; k < f.size (); ++k) {
				if (r[k] < -3) {
					found = f[k];
					break;
				}
			}
		}
		found = std::max (found, last);
		last  = found;
		printf ("%.4g%s", found, i < 10 ? ", " : " };\n");
	}
}

int
main ()
{
	printf ("/* measured by libs/ardour/test/artesa_console_tables.cc */\n");
	table ("mc_mid_freq", ArtesaConsole::MC, P::MCMidFreq, P::MCMidPeak, false, false);
	table ("r_highpass", ArtesaConsole::R, P::RHighpass, -1, true, true);
	table ("r_high_freq", ArtesaConsole::R, P::RHighF, P::RHigh, false, false);
	table ("r_mid_freq", ArtesaConsole::R, P::RMidF, P::RMid, false, false);
	table ("r_low_freq", ArtesaConsole::R, P::RLowF, P::RLow, false, false);
	table ("x_lowpass", ArtesaConsole::X3, P::XLowpass, -1, true, false);
	table ("x_highpass", ArtesaConsole::X3, P::XHighpass, -1, true, true);
}
