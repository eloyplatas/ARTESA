// Made by tools/cincel/jsfx2cpp.py from Cincel.jsfx 1.2.2. Don't change it here: change the JSFX and run it again.

/*
 * Initialise memory allocator
 */
template <class S> double init_memory (S& self)
{
	return self.index_ = 0.0;
}

/*
 * Initialise spectrum memory allocater
 * We pass in an existing memory index so that we can integrate with
 * other allocaters
 */
template <class S> double spectrum_init_memory (S& self, double i)
{
	return self.mem_index = i;
}

/*
 * Initialise all variables and allocate buffers
 */
double spectrum_init ()
{
	spectrum.max_buffer = 16384.0;
	spectrum.ceiling = 0.0;
	spectrum.noise_floor = (-90.0);
	spectrum.max_freq = 30000.0;
	spectrum.min_freq = 10.0;
	spectrum.freq_log_max = log ((spectrum.max_freq / spectrum.min_freq));
	spectrum.top_margin = 10.0;
	spectrum.bottom_margin = 0.0;
	spectrum.left_margin = 0.0;
	spectrum.right_margin = 0.0;
	spectrum.tilt = 4.5;
	spectrum.piano_y = 50.0;
	spectrum.small_mag = 1e-26;
	spectrum.max_fft_size = 32768.0;
	spectrum.fftsize = 8192.0;
	spectrum.histsize = (spectrum.max_fft_size + ((spectrum.max_fft_size * 0.5) - 1.0));
	spectrum.windowsize = 0.0;
	spectrum.Show_Peaks = 0.0;
	spectrum.windowtype = 2.0;
	spectrum.window = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.fftworkspace = spectrum_alloc_memory (spectrum, ((spectrum.max_fft_size * 0.5) + 1.0));
	spectrum.default_r = (46.0 / 255.0);
	spectrum.default_g = (71.0 / 255.0);
	spectrum.default_b = (83.0 / 255.0);
	spectrum.default_a = 1.0;
	spectrum.red = spectrum_alloc_memory (spectrum, 7.0);
	spectrum.green = spectrum_alloc_memory (spectrum, 7.0);
	spectrum.blue = spectrum_alloc_memory (spectrum, 7.0);
	spectrum.alpha = spectrum_alloc_memory (spectrum, 7.0);
	spectrum.fill = spectrum_alloc_memory (spectrum, 7.0);
	spectrum.ghost_w = spectrum_alloc_memory (spectrum, 16384.0);
	spectrum.point_x = spectrum_alloc_memory (spectrum, 16384.0);
	spectrum.point_y = spectrum_alloc_memory (spectrum, 16384.0);
	spectrum.samples0 = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.bin_mag0 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_freq0 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_y0 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakmag0 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakfreq0 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.pos0 = spectrum.samples0;
	spectrum.end0 = (spectrum.samples0 + spectrum.histsize);
	spectrum_set_color (0.0, spectrum.default_r, spectrum.default_g, spectrum.default_b, spectrum.default_a);
	spectrum_set_fill (0.0, 1.0);
	spectrum.samples1 = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.bin_mag1 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_freq1 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_y1 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakmag1 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakfreq1 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.pos1 = spectrum.samples1;
	spectrum.end1 = (spectrum.samples1 + spectrum.histsize);
	spectrum_set_color (1.0, spectrum.default_r, spectrum.default_g, spectrum.default_b, spectrum.default_a);
	spectrum_set_fill (1.0, 1.0);
	spectrum.samples2 = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.bin_mag2 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_freq2 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_y2 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakmag2 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakfreq2 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.pos2 = spectrum.samples2;
	spectrum.end2 = (spectrum.samples2 + spectrum.histsize);
	spectrum_set_color (2.0, spectrum.default_r, spectrum.default_g, spectrum.default_b, spectrum.default_a);
	spectrum_set_fill (2.0, 1.0);
	spectrum.samples3 = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.bin_mag3 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_freq3 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_y3 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakmag3 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakfreq3 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.pos3 = spectrum.samples3;
	spectrum.end3 = (spectrum.samples3 + spectrum.histsize);
	spectrum_set_color (3.0, spectrum.default_r, spectrum.default_g, spectrum.default_b, spectrum.default_a);
	spectrum_set_fill (3.0, 1.0);
	spectrum.samples4 = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.bin_mag4 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_freq4 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_y4 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakmag4 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakfreq4 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.pos4 = spectrum.samples4;
	spectrum.end4 = (spectrum.samples4 + spectrum.histsize);
	spectrum_set_color (4.0, spectrum.default_r, spectrum.default_g, spectrum.default_b, spectrum.default_a);
	spectrum_set_fill (4.0, 1.0);
	spectrum.samples5 = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.bin_mag5 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_freq5 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_y5 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakmag5 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakfreq5 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.pos5 = spectrum.samples5;
	spectrum.end5 = (spectrum.samples5 + spectrum.histsize);
	spectrum_set_color (5.0, spectrum.default_r, spectrum.default_g, spectrum.default_b, spectrum.default_a);
	spectrum_set_fill (5.0, 1.0);
	spectrum.samples6 = spectrum_alloc_memory (spectrum, spectrum.histsize);
	spectrum.bin_mag6 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_freq6 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_y6 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakmag6 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.bin_peakfreq6 = spectrum_alloc_memory (spectrum, spectrum.max_buffer);
	spectrum.pos6 = spectrum.samples6;
	spectrum.end6 = (spectrum.samples6 + spectrum.histsize);
	spectrum_set_color (6.0, 0.86, 0.89, 0.9, 1.0);
	spectrum_set_fill (6.0, 3.0);
	return spectrum.last_time = spectrum_alloc_memory (spectrum, 7.0);
}

/*
 * Allocate memory for spectrum analyzer
 */
template <class S> double spectrum_alloc_memory (S& self, double amount)
{
	double i = 0;
	i = self.mem_index;
	self.mem_index += amount;
	return i;
}

/*
 * Set a spectrum's color
 */
double spectrum_set_color (double buf_index, double r, double g, double b, double a)
{
	m (spectrum.red + buf_index) = r;
	m (spectrum.green + buf_index) = g;
	m (spectrum.blue + buf_index) = b;
	return m (spectrum.alpha + buf_index) = a;
}

/*
 * Set whether a spectrum is line or filled
 */
double spectrum_set_fill (double buf_index, double fill)
{
	return m (spectrum.fill + buf_index) = fill;
}

/*
 * Return the memory index so that we can integrate with other allocaters
 */
template <class S> double spectrum_get_memory_index (S& self)
{
	return self.mem_index;
}

/*
 * Allocate memory
 */
template <class S> double alloc_memory (S& self, double amount)
{
	double i = 0;
	i = self.index_;
	self.index_ += amount;
	return i;
}

/*
 * Dynamics defaults for a band: off, -24dB threshold, 4:1, -6dB range, Auto timing, detecting its own
 * input, linked to the band
 */
double band_dyn_defaults (double b)
{
	m (Band_Dyn_On + b) = 0.0;
	m (Band_Dyn_Thresh + b) = (-24.0);
	m (Band_Dyn_Ratio + b) = 4.0;
	m (Band_Dynamic_Range + b) = (-6.0);
	m (Band_Dyn_Attack + b) = 5.0;
	m (Band_Dyn_Release + b) = 80.0;
	m (Band_Dyn_Auto + b) = 1.0;
	m (Band_Dyn_Source + b) = 0.0;
	m (Band_Dyn_Link + b) = 1.0;
	m (Band_Dyn_DetFreq + b) = 1000.0;
	m (Band_Dyn_DetWidth + b) = 0.0;
	m (Band_Dyn_Gain + b) = 0.0;
	m (Band_Dyn_Level + b) = (-150.0);
	m (Band_GainQ + b) = 0.0;
	m (Band_Dyn_AutoThr + b) = 0.0;
	m (Band_Spectral + b) = 0.0;
	m (Band_SpecDensity + b) = 50.0;
	m (Band_SpecTilt + b) = 1.0;
	m (Band_SpecSkew + b) = 1.0;
	m (Band_Char + b) = 0.0;
	m (Band_Ofs + b) = 0.0;
	m (Band_SpecMode + b) = 0.0;
	{ double& t_1 = m (Band_Lin + b); t_1 = (m (Band_Brick + b) = 0.0); };
	return m (Band_Dyn_AutoLvl + b) = (-60.0);
}

/*
 * The built-in palette
 */
double pal_defaults ()
{
	pal_set (T_TEXT, 14673641.0, 1.0);
	pal_set (T_TEXT_SECONDARY, 10134954.0, 1.0);
	pal_set (T_TEXT_DIM, 8687509.0, 1.0);
	pal_set (T_TEXT_FAINT, 7371391.0, 1.0);
	pal_set (T_TEXT_DISABLED, 3423297.0, 1.0);
	pal_set (T_BADGE_TEXT, 1053204.0, 1.0);
	pal_set (T_BAR, 856082.0, 1.0);
	pal_set (T_CONTROL, 856082.0, 1.0);
	pal_set (T_CONTROL_HOVER, 1711906.0, 1.0);
	pal_set (T_TILE, 1053461.0, 1.0);
	pal_set (T_PANEL, 1185048.0, 0.78);
	pal_set (T_POPOVER, 1185048.0, 1.0);
	pal_set (T_SCRIM, 0.0, 0.45);
	pal_set (T_HOVER_WASH, 16777215.0, 1.0);
	pal_set (T_BORDER, 2765109.0, 1.0);
	pal_set (T_BORDER_SUBTLE, 2106922.0, 1.0);
	pal_set (T_BORDER_HOVER, 3423296.0, 1.0);
	pal_set (T_DIAL_FACE, 1382426.0, 1.0);
	pal_set (T_DIAL_FACE_LIT, 2238250.0, 1.0);
	pal_set (T_DIAL_TRACK, 2238765.0, 1.0);
	pal_set (T_DIAL_RIM, 658445.0, 1.0);
	pal_set (T_DIAL_EDGE, 3159867.0, 1.0);
	pal_set (T_DIAL_POINTER, 15659764.0, 1.0);
	pal_set (T_DIAL_SHADOW, 0.0, 0.6);
	pal_set (T_METER_OK, 6274938.0, 1.0);
	pal_set (T_METER_WARN, 14919755.0, 1.0);
	pal_set (T_ACCENT, 6080746.0, 1.0);
	pal_set (T_ACCENT_FILL, 993843.0, 1.0);
	pal_set (T_ACCENT_BORDER, 1923693.0, 1.0);
	pal_set (T_SELECTED, 15981746.0, 1.0);
	pal_set (T_DANGER, 15762319.0, 1.0);
	pal_set (T_DANGER_FILL, 2757141.0, 1.0);
	pal_set (T_DANGER_BORDER, 6957617.0, 1.0);
	pal_set (T_CLIP, 14830410.0, 1.0);
	pal_set (T_GRAPH_BG, 1053462.0, 1.0);
	pal_set (T_GRAPH_BG_LOW, 526602.0, 1.0);
	pal_set (T_GRAPH_SHADE, 0.0, 0.55);
	pal_set (T_GRID, 16777215.0, 0.07);
	pal_set (T_GRID_DECADE, 16777215.0, 0.13);
	pal_set (T_ZERO_LINE, 16777215.0, 0.16);
	pal_set (T_DB_LABEL, 12566272.0, 1.0);
	pal_set (T_AXIS_LABEL, 7371391.0, 1.0);
	pal_set (T_CURVE, 16777215.0, 1.0);
	pal_set (T_CURVE_MID, 6078050.0, 1.0);
	pal_set (T_CURVE_SIDE, 6024444.0, 1.0);
	pal_set (T_CURVE_LEFT, 15780123.0, 1.0);
	pal_set (T_CURVE_RIGHT, 13975874.0, 1.0);
	pal_set (T_BAND_AREA, 0.0, 0.5);
	pal_set (T_HIGHLIGHT, 16777215.0, 1.0);
	pal_set (T_NODE_EDGE, 0.0, 0.6);
	pal_set (T_LISTEN, 15754572.0, 1.0);
	pal_set (T_LISTEN_SHADOW, 0.0, 0.2);
	pal_set (T_BAND1, 14919755.0, 1.0);
	pal_set (T_BAND2, 10192616.0, 1.0);
	pal_set (T_BAND3, 7127694.0, 1.0);
	pal_set (T_BAND4, 14711456.0, 1.0);
	pal_set (T_BAND5, 6200550.0, 1.0);
	pal_set (T_BAND6, 11915098.0, 1.0);
	pal_set (T_BAND7, 15239007.0, 1.0);
	pal_set (T_BAND8, 4571054.0, 1.0);
	pal_set (T_AN_FILL, 6130336.0, 0.35);
	pal_set (T_AN_FILL_2, 11572846.0, 0.28);
	pal_set (T_AN_LINE, 7526397.0, 1.0);
	pal_set (T_AN_LINE_2, 16627989.0, 1.0);
	pal_set (T_AN_HEAT_LOW, 6042710.0, 1.0);
	pal_set (T_AN_HEAT_HIGH, 15750754.0, 0.85);
	pal_set (T_AN_HEAT_2, 11572846.0, 0.12);
	pal_set (T_AN_PRE_EQ, 9082009.0, 0.5);
	pal_set (T_AN_PRE_EQ_2, 9082009.0, 0.4);
	pal_set (T_AN_GHOST, 14410725.0, 1.0);
	pal_set (T_AN_LISTEN, 15754572.0, 1.0);
	pal_set (T_WORDMARK_RE, 15265520.0, 1.0);
	return pal_set (T_WORDMARK_EQ, 14919755.0, 1.0);
}

/*
 * Palette token t from a 0xRRGGBB number and an alpha
 */
double pal_set (double t, double hex, double a)
{
	m (Pal + (t * 4.0)) = band (shr (hex, 16.0), 255.0);
	m (Pal + ((t * 4.0) + 1.0)) = band (shr (hex, 8.0), 255.0);
	m (Pal + ((t * 4.0) + 2.0)) = band (hex, 255.0);
	return m (Pal + ((t * 4.0) + 3.0)) = a;
}

double theme_load ()
{
	return 0.0;
}

/*
 * Everything worked out from the palette: call after the palette changes
 */
double apply_palette ()
{
	return spectrum_colours ();
}

/*
 * The analyser's colours and fills for the display mode, from the palette. Listening halves the
 * analyser's brightness.
 */
double spectrum_colours ()
{
	double dm = 0, fade = 0, i = 0, listline_r = 0, listline_g = 0, listline_b = 0;
	fade = (yes (do_listen) ? 0.5 : 1.0);
	i = (T_AN_LISTEN * 4.0);
	listline_r = ((m (Pal + i) / 255.0) * 0.8);
	listline_g = ((m (Pal + (i + 1.0)) / 255.0) * 0.8);
	listline_b = ((m (Pal + (i + 2.0)) / 255.0) * 0.8);
	dm = Display_Mode;
	if (same (dm, 0.0)) {
		spectrum_set_fill (0.0, 1.0);
		an_set_color (0.0, T_AN_FILL, fade);
		spectrum_set_fill (2.0, 0.0);
		an_set_color (2.0, T_AN_PRE_EQ, 1.0);
		spectrum_set_fill (1.0, 1.0);
		an_set_color (1.0, T_AN_FILL_2, fade);
		spectrum_set_fill (3.0, 0.0);
		an_set_color (3.0, T_AN_PRE_EQ_2, 1.0);
		spectrum_set_fill (4.0, 0.0);
		spectrum_set_color (4.0, listline_r, listline_g, listline_b, m (Pal + (i + 3.0)));
		spectrum_set_fill (5.0, 0.0);
		spectrum_set_color (5.0, (listline_r * 0.8), (listline_g * 0.8), (listline_b * 0.8), m (Pal + (i + 3.0)));
	} else if (same (dm, 3.0)) {
		spectrum.heat_r0 = ((m (Pal + (T_AN_HEAT_LOW * 4.0)) / 255.0) * fade);
		spectrum.heat_g0 = ((m (Pal + ((T_AN_HEAT_LOW * 4.0) + 1.0)) / 255.0) * fade);
		spectrum.heat_b0 = ((m (Pal + ((T_AN_HEAT_LOW * 4.0) + 2.0)) / 255.0) * fade);
		spectrum_set_fill (0.0, 2.0);
		an_set_color (0.0, T_AN_HEAT_HIGH, fade);
		spectrum_set_fill (1.0, 1.0);
		an_set_color (1.0, T_AN_HEAT_2, fade);
		spectrum_set_fill (2.0, 0.0);
		an_set_color (2.0, T_AN_PRE_EQ, 1.0);
		spectrum_set_fill (3.0, 0.0);
		an_set_color (3.0, T_AN_PRE_EQ_2, 1.0);
		spectrum_set_fill (4.0, 0.0);
		spectrum_set_color (4.0, listline_r, listline_g, listline_b, m (Pal + (i + 3.0)));
		spectrum_set_fill (5.0, 0.0);
		spectrum_set_color (5.0, (listline_r * 0.8), (listline_g * 0.8), (listline_b * 0.8), m (Pal + (i + 3.0)));
	} else if (same (dm, 1.0)) {
		spectrum_set_fill (0.0, 0.0);
		an_set_color (0.0, T_AN_LINE, fade);
		spectrum_set_fill (2.0, 0.0);
		an_set_color (2.0, T_AN_PRE_EQ, 1.0);
		spectrum_set_fill (1.0, 0.0);
		an_set_color (1.0, T_AN_LINE_2, fade);
		spectrum_set_fill (3.0, 0.0);
		an_set_color (3.0, T_AN_PRE_EQ_2, 1.0);
		spectrum_set_fill (4.0, 0.0);
		spectrum_set_color (4.0, listline_r, listline_g, listline_b, m (Pal + (i + 3.0)));
		spectrum_set_fill (5.0, 0.0);
		spectrum_set_color (5.0, (listline_r * 0.8), (listline_g * 0.8), (listline_b * 0.8), m (Pal + (i + 3.0)));
	}
	return an_set_color (6.0, T_AN_GHOST, 1.0);
}

/*
 * Analyser buffer k in token t's colour, scaled by f, at the token's alpha
 */
double an_set_color (double k, double t, double f)
{
	double i = 0;
	i = (t * 4.0);
	return spectrum_set_color (k, ((m (Pal + i) / 255.0) * f), ((m (Pal + (i + 1.0)) / 255.0) * f), ((m (Pal + (i + 2.0)) / 255.0) * f), m (Pal + (i + 3.0)));
}

double settings_load ()
{
	return 0.0;
}

/*
 * ReEQ3 3.8 Auto gain, Loudness: BS.1770's K-weighting (its high shelf and high pass, as the RBJ
 * biquads its constants describe), per channel, for the input and the output
 */
template <class S> double ag_kw_shelf (S& self, double sr)
{
	double a = 0, w = 0, c = 0, al = 0, sa = 0, a0 = 0;
	a = power (10.0, (3.999843853973347 / 40.0));
	w = ((2.0 * 3.141592653589793) * (1681.974450955533 / sr));
	c = cos (w);
	al = (sin (w) / (2.0 * 0.7071752369554196));
	sa = sqrt (a);
	a0 = (((a + 1.0) - ((a - 1.0) * c)) + ((2.0 * sa) * al));
	self.b0 = (a * ((((a + 1.0) + ((a - 1.0) * c)) + ((2.0 * sa) * al)) / a0));
	self.b1 = (((-2.0) * a) * (((a - 1.0) + ((a + 1.0) * c)) / a0));
	self.b2 = (a * (((a + 1.0) + (((a - 1.0) * c) - ((2.0 * sa) * al))) / a0));
	self.a1 = (2.0 * (((a - 1.0) - ((a + 1.0) * c)) / a0));
	return self.a2 = ((((a + 1.0) - ((a - 1.0) * c)) - ((2.0 * sa) * al)) / a0);
}

template <class S> double ag_kw_hp (S& self, double sr)
{
	double w = 0, c = 0, al = 0, a0 = 0;
	w = ((2.0 * 3.141592653589793) * (38.13547087602444 / sr));
	c = cos (w);
	al = (sin (w) / (2.0 * 0.5003270373238773));
	a0 = (1.0 + al);
	self.b0 = (((1.0 + c) / 2.0) / a0);
	self.b1 = ((-(1.0 + c)) / a0);
	self.b2 = self.b0;
	self.a1 = ((-2.0) * (c / a0));
	return self.a2 = ((1.0 - al) / a0);
}

/*
 * Frequencies and weights. Pink noise has equal power per octave, so on a log
 * spaced grid its weight is flat and only the K-weighting (ITU-R BS.1770, its
 * 48kHz coefficients) remains. Points at or above Nyquist are left out.
 */
double ag_init_weights ()
{
	double i = 0, w = 0;
	i = 0.0;
	for (int t_2 = times (AG_POINTS); t_2 > 0; --t_2) {
		m (AG_Freq + i) = (20.0 * power (1000.0, (i / (AG_POINTS - 1.0))));
		w = ((2.0 * 3.141592653589793) * (m (AG_Freq + i) / 48000.0));
		m (AG_Weight + i) = ((m (AG_Freq + i) < (srate * 0.5)) ? (biquad_power (1.53512485958697, (-2.69169618940638), 1.19839281085285, (-1.69065929318241), 0.73248077421585, w) * biquad_power (1.0, (-2.0), 1.0, (-1.99004745483398), 0.99007225036621, w)) : 0.0);
		i += 1.0;
	}
	return 0;
}

/*
 * Power response of a biquad at w radians per sample
 */
double biquad_power (double b0, double b1, double b2, double a1, double a2, double w)
{
	double c1 = 0, s1 = 0, c2 = 0, s2 = 0, nr = 0, ni = 0, dr = 0, di = 0;
	c1 = cos (w);
	s1 = sin (w);
	c2 = cos ((2.0 * w));
	s2 = sin ((2.0 * w));
	nr = ((b0 + (b1 * c1)) + (b2 * c2));
	ni = (-((b1 * s1) + (b2 * s2)));
	dr = ((1.0 + (a1 * c1)) + (a2 * c2));
	di = (-((a1 * s1) + (a2 * s2)));
	return ((nr * nr) + (ni * ni)) / ((dr * dr) + (di * di));
}

template <class S> double band_init (S& self)
{
	ivf_init (self.det, srate);
	self.dlive = 0.0;
	return create_color (self.color, 0.0, 0.0, 0.0);
}

/*
 * Set up a band: idle, at rest, and gliding at the right rate
 */
template <class S> double ivf_init (S& self, double rate)
{
	ivf_set_sample_rate (self, rate);
	ivf_bypass (self);
	return ivf_set_to_target (self);
}

/*
 * Set the glide rate. The filters run at srate.
 */
template <class S> double ivf_set_sample_rate (S& self, double rate)
{
	return self.iter_step = (1.0 / ((SMOOTHING_TIME_MS * 0.001) * rate));
}

/*
 * Glide to nothing (the filter passes its input)
 */
template <class S> double ivf_bypass (S& self)
{
	return ivf_commit (self, 0.0, 0.0);
}

/*
 * Start gliding to a design of n second order sections (and the first order
 * section if op_on). Sections dropped from the design glide to idle and stop
 * once the glide ends.
 */
template <class S> double ivf_commit (S& self, double n, double op_on)
{
	ivf_sec_prep (self.s1, 1.0, n, self.n_run);
	ivf_sec_prep (self.s2, 2.0, n, self.n_run);
	ivf_sec_prep (self.s3, 3.0, n, self.n_run);
	ivf_sec_prep (self.s4, 4.0, n, self.n_run);
	ivf_sec_prep (self.s5, 5.0, n, self.n_run);
	ivf_sec_prep (self.s6, 6.0, n, self.n_run);
	ivf_sec_prep (self.s7, 7.0, n, self.n_run);
	ivf_sec_prep (self.s8, 8.0, n, self.n_run);
	ivf_sec_prep (self.s9, 9.0, n, self.n_run);
	ivf_sec_prep (self.s10, 10.0, n, self.n_run);
	ivf_op_prep (self.op, op_on, self.op_run);
	self.n_run = most (self.n_run, n);
	self.n_target = n;
	self.op_run = ((yes (self.op_run) || yes (op_on)) ? 1.0 : 0.0);
	self.op_target = op_on;
	return self.iter_t = 0.0;
}

/*
 * Ready a section for a new target. A section that wasn't running starts as a
 * pass-through with its new poles and a clear state, and a section dropped
 * from the design keeps its poles and becomes a pass-through. Either way only
 * the output coefficients move, so the glide is a crossfade between the dry
 * signal and the filter.
 */
template <class S> double ivf_sec_prep (S& self, double i, double n, double n_run)
{
	if (i > n_run) {
		self.P = self.tP;
		self.Q = self.tQ;
		self.D = 1.0;
		self.E = 1.0;
		self.c = 1.0;
		self.E2 = 0.0;
		self.c2 = 0.0;
		self.z0a = (self.z1a = (self.z0b = (self.z1b = 0.0)));
	}
	if (i > n) {
		self.tP = self.P;
		self.tQ = self.Q;
		self.tD = 1.0;
		self.tE = 1.0;
		self.tC = 1.0;
	}
	self.sP = self.P;
	self.sQ = self.Q;
	self.sD = self.D;
	self.sE = self.E;
	return self.sC = self.c;
}

template <class S> double ivf_op_prep (S& self, double on, double running)
{
	if (!yes (running)) {
		self.P = self.tP;
		self.b = 1.0;
		self.c = 1.0;
		self.c2 = 0.0;
		self.z0a = (self.z0b = 0.0);
	}
	if (!yes (on)) {
		self.tP = self.P;
		self.tB = 1.0;
		self.tC = 1.0;
	}
	self.sP = self.P;
	self.sB = self.b;
	return self.sC = self.c;
}

/*
 * Jump straight to the target
 */
template <class S> double ivf_set_to_target (S& self)
{
	ivf_sec_target (self.s1);
	ivf_sec_target (self.s2);
	ivf_sec_target (self.s3);
	ivf_sec_target (self.s4);
	ivf_sec_target (self.s5);
	ivf_sec_target (self.s6);
	ivf_sec_target (self.s7);
	ivf_sec_target (self.s8);
	ivf_sec_target (self.s9);
	ivf_sec_target (self.s10);
	ivf_op_target (self.op);
	self.iter_t = 1.0;
	self.n_run = self.n_target;
	return self.op_run = self.op_target;
}

template <class S> double ivf_sec_target (S& self)
{
	self.P = self.tP;
	self.Q = self.tQ;
	self.D = self.tD;
	self.E = self.tE;
	self.c = self.tC;
	self.E2 = (self.E - self.D);
	return self.c2 = (self.c - self.D);
}

template <class S> double ivf_op_target (S& self)
{
	self.P = self.tP;
	self.b = self.tB;
	self.c = self.tC;
	return self.c2 = (self.c - self.b);
}

/*
 * Color object
 */
template <class S> double create_color (S& self, double r, double g, double b)
{
	self.red = (r / 255.0);
	self.green = (g / 255.0);
	return self.blue = (b / 255.0);
}

/*
 * Get gain (for filters) from dB
 */
double db_to_gain (double db)
{
	return power (10.0, (db / 40.0));
}

double ef_tables_init (double base, double notchbase)
{
	cs_tables_init ((base + 90740.0));
	jf_tables_init (base);
	fu_tables_init ((base + 32768.0));
	fb_tables_init ((base + 65536.0));
	fn_tables_init (notchbase);
	return na_tables_init (AF_Anchor);
}

double cs_tables_init (double ptr)
{
	cs_data_0 (ptr);
	cs_data_1 (ptr);
	cs_data_2 (ptr);
	cs_data_3 (ptr);
	cs_data_4 (ptr);
	cs_data_5 (ptr);
	cs_data_6 (ptr);
	cs_data_7 (ptr);
	cs_data_8 (ptr);
	cs_data_9 (ptr);
	cs_data_10 (ptr);
	cs_data_11 (ptr);
	cs_data_12 (ptr);
	cs_data_13 (ptr);
	cs_data_14 (ptr);
	cs_data_15 (ptr);
	cs_data_16 (ptr);
	cs_data_17 (ptr);
	cs_data_18 (ptr);
	cs_data_19 (ptr);
	cs_data_20 (ptr);
	cs_data_21 (ptr);
	cs_data_22 (ptr);
	cs_data_23 (ptr);
	cs_data_24 (ptr);
	cs_data_25 (ptr);
	cs_data_26 (ptr);
	cs_data_27 (ptr);
	cs_data_28 (ptr);
	cs_data_29 (ptr);
	cs_data_30 (ptr);
	cs_data_31 (ptr);
	cs_data_32 (ptr);
	cs_data_33 (ptr);
	cs_data_34 (ptr);
	cs_data_35 (ptr);
	cs_data_36 (ptr);
	cs_data_37 (ptr);
	cs_data_38 (ptr);
	cs_data_39 (ptr);
	cs_data_40 (ptr);
	cs_data_41 (ptr);
	cs_data_42 (ptr);
	cs_data_43 (ptr);
	cs_data_44 (ptr);
	cs_data_45 (ptr);
	cs_data_46 (ptr);
	cs_data_47 (ptr);
	cs_data_48 (ptr);
	cs_data_49 (ptr);
	cs_data_50 (ptr);
	cs_data_51 (ptr);
	cs_data_52 (ptr);
	cs_data_53 (ptr);
	cs_data_54 (ptr);
	cs_data_55 (ptr);
	cs_data_56 (ptr);
	cs_data_57 (ptr);
	cs_data_58 (ptr);
	cs_data_59 (ptr);
	cs_data_60 (ptr);
	cs_data_61 (ptr);
	cs_data_62 (ptr);
	cs_data_63 (ptr);
	cs_data_64 (ptr);
	cs_data_65 (ptr);
	cs_data_66 (ptr);
	cs_data_67 (ptr);
	cs_data_68 (ptr);
	cs_data_69 (ptr);
	cs_data_70 (ptr);
	cs_data_71 (ptr);
	cs_data_72 (ptr);
	cs_data_73 (ptr);
	cs_data_74 (ptr);
	cs_data_75 (ptr);
	cs_data_76 (ptr);
	cs_data_77 (ptr);
	cs_data_78 (ptr);
	cs_data_79 (ptr);
	cs_data_80 (ptr);
	cs_data_81 (ptr);
	cs_data_82 (ptr);
	cs_data_83 (ptr);
	cs_data_84 (ptr);
	cs_data_85 (ptr);
	cs_data_86 (ptr);
	cs_data_87 (ptr);
	cs_data_88 (ptr);
	cs_data_89 (ptr);
	cs_data_90 (ptr);
	cs_data_91 (ptr);
	cs_data_92 (ptr);
	cs_data_93 (ptr);
	cs_data_94 (ptr);
	cs_data_95 (ptr);
	cs_data_96 (ptr);
	cs_data_97 (ptr);
	cs_data_98 (ptr);
	cs_data_99 (ptr);
	cs_data_100 (ptr);
	cs_data_101 (ptr);
	cs_data_102 (ptr);
	cs_data_103 (ptr);
	cs_data_104 (ptr);
	cs_data_105 (ptr);
	cs_data_106 (ptr);
	cs_data_107 (ptr);
	cs_data_108 (ptr);
	cs_data_109 (ptr);
	cs_data_110 (ptr);
	cs_data_111 (ptr);
	cs_data_112 (ptr);
	cs_data_113 (ptr);
	cs_data_114 (ptr);
	cs_data_115 (ptr);
	cs_data_116 (ptr);
	cs_data_117 (ptr);
	cs_data_118 (ptr);
	cs_data_119 (ptr);
	cs_data_120 (ptr);
	cs_data_121 (ptr);
	cs_data_122 (ptr);
	cs_data_123 (ptr);
	cs_data_124 (ptr);
	cs_data_125 (ptr);
	cs_data_126 (ptr);
	cs_data_127 (ptr);
	cs_data_128 (ptr);
	cs_data_129 (ptr);
	cs_data_130 (ptr);
	cs_data_131 (ptr);
	return cs_data_132 (ptr);
}

double ri_unpack64 (double base, double offset, char const* data, double count)
{
	double i = 0;
	i = 0.0;
	for (int t_3 = times (count); t_3 > 0; --t_3) {
		m (base + (offset + i)) = bin64 (data, (i * 8.0));
		i += 1.0;
	}
	return 0;
}

double jf_tables_init (double ptr)
{
	jf_data_0 (ptr);
	jf_data_1 (ptr);
	jf_data_2 (ptr);
	jf_data_3 (ptr);
	jf_data_4 (ptr);
	jf_data_5 (ptr);
	jf_data_6 (ptr);
	jf_data_7 (ptr);
	jf_data_8 (ptr);
	jf_data_9 (ptr);
	jf_data_10 (ptr);
	jf_data_11 (ptr);
	jf_data_12 (ptr);
	jf_data_13 (ptr);
	jf_data_14 (ptr);
	jf_data_15 (ptr);
	jf_data_16 (ptr);
	jf_data_17 (ptr);
	jf_data_18 (ptr);
	jf_data_19 (ptr);
	jf_data_20 (ptr);
	jf_data_21 (ptr);
	jf_data_22 (ptr);
	jf_data_23 (ptr);
	jf_data_24 (ptr);
	jf_data_25 (ptr);
	jf_data_26 (ptr);
	jf_data_27 (ptr);
	jf_data_28 (ptr);
	jf_data_29 (ptr);
	jf_data_30 (ptr);
	jf_data_31 (ptr);
	jf_data_32 (ptr);
	jf_data_33 (ptr);
	jf_data_34 (ptr);
	jf_data_35 (ptr);
	jf_data_36 (ptr);
	jf_data_37 (ptr);
	jf_data_38 (ptr);
	jf_data_39 (ptr);
	jf_data_40 (ptr);
	jf_data_41 (ptr);
	jf_data_42 (ptr);
	jf_data_43 (ptr);
	jf_data_44 (ptr);
	jf_data_45 (ptr);
	jf_data_46 (ptr);
	jf_data_47 (ptr);
	jf_data_48 (ptr);
	jf_data_49 (ptr);
	jf_data_50 (ptr);
	jf_data_51 (ptr);
	jf_data_52 (ptr);
	return ptr + 26895.0;
}

double ri_unpack32 (double base, double offset, char const* data, double count)
{
	double i = 0;
	i = 0.0;
	for (int t_4 = times (count); t_4 > 0; --t_4) {
		m (base + (offset + i)) = bin32 (data, (i * 4.0));
		i += 1.0;
	}
	return 0;
}

double fu_tables_init (double ptr)
{
	fu_data_0 (ptr);
	fu_data_1 (ptr);
	fu_data_2 (ptr);
	fu_data_3 (ptr);
	fu_data_4 (ptr);
	fu_data_5 (ptr);
	fu_data_6 (ptr);
	fu_data_7 (ptr);
	fu_data_8 (ptr);
	fu_data_9 (ptr);
	fu_data_10 (ptr);
	fu_data_11 (ptr);
	fu_data_12 (ptr);
	fu_data_13 (ptr);
	fu_data_14 (ptr);
	fu_data_15 (ptr);
	fu_data_16 (ptr);
	fu_data_17 (ptr);
	fu_data_18 (ptr);
	fu_data_19 (ptr);
	fu_data_20 (ptr);
	fu_data_21 (ptr);
	fu_data_22 (ptr);
	fu_data_23 (ptr);
	fu_data_24 (ptr);
	fu_data_25 (ptr);
	fu_data_26 (ptr);
	fu_data_27 (ptr);
	fu_data_28 (ptr);
	fu_data_29 (ptr);
	fu_data_30 (ptr);
	fu_data_31 (ptr);
	fu_data_32 (ptr);
	fu_data_33 (ptr);
	fu_data_34 (ptr);
	fu_data_35 (ptr);
	fu_data_36 (ptr);
	fu_data_37 (ptr);
	fu_data_38 (ptr);
	fu_data_39 (ptr);
	fu_data_40 (ptr);
	fu_data_41 (ptr);
	fu_data_42 (ptr);
	fu_data_43 (ptr);
	fu_data_44 (ptr);
	fu_data_45 (ptr);
	fu_data_46 (ptr);
	fu_data_47 (ptr);
	fu_data_48 (ptr);
	fu_data_49 (ptr);
	fu_data_50 (ptr);
	fu_data_51 (ptr);
	fu_data_52 (ptr);
	fu_data_53 (ptr);
	fu_data_54 (ptr);
	fu_data_55 (ptr);
	fu_data_56 (ptr);
	fu_data_57 (ptr);
	fu_data_58 (ptr);
	fu_data_59 (ptr);
	fu_data_60 (ptr);
	fu_data_61 (ptr);
	fu_data_62 (ptr);
	fu_data_63 (ptr);
	return ptr + 32657.0;
}

double fb_tables_init (double ptr)
{
	fb_data_0 (ptr);
	fb_data_1 (ptr);
	fb_data_2 (ptr);
	fb_data_3 (ptr);
	fb_data_4 (ptr);
	fb_data_5 (ptr);
	fb_data_6 (ptr);
	fb_data_7 (ptr);
	fb_data_8 (ptr);
	fb_data_9 (ptr);
	fb_data_10 (ptr);
	fb_data_11 (ptr);
	fb_data_12 (ptr);
	fb_data_13 (ptr);
	fb_data_14 (ptr);
	fb_data_15 (ptr);
	fb_data_16 (ptr);
	fb_data_17 (ptr);
	fb_data_18 (ptr);
	fb_data_19 (ptr);
	fb_data_20 (ptr);
	fb_data_21 (ptr);
	fb_data_22 (ptr);
	fb_data_23 (ptr);
	fb_data_24 (ptr);
	fb_data_25 (ptr);
	fb_data_26 (ptr);
	fb_data_27 (ptr);
	fb_data_28 (ptr);
	fb_data_29 (ptr);
	fb_data_30 (ptr);
	fb_data_31 (ptr);
	fb_data_32 (ptr);
	fb_data_33 (ptr);
	fb_data_34 (ptr);
	fb_data_35 (ptr);
	fb_data_36 (ptr);
	fb_data_37 (ptr);
	fb_data_38 (ptr);
	fb_data_39 (ptr);
	fb_data_40 (ptr);
	fb_data_41 (ptr);
	fb_data_42 (ptr);
	fb_data_43 (ptr);
	fb_data_44 (ptr);
	fb_data_45 (ptr);
	fb_data_46 (ptr);
	fb_data_47 (ptr);
	fb_data_48 (ptr);
	fb_data_49 (ptr);
	return ptr + 25204.0;
}

double fn_tables_init (double P)
{
	fn_data_0 (P);
	fn_data_1 (P);
	fn_data_2 (P);
	fn_data_3 (P);
	fn_data_4 (P);
	fn_data_5 (P);
	fn_data_6 (P);
	fn_data_7 (P);
	fn_data_8 (P);
	fn_data_9 (P);
	fn_data_10 (P);
	fn_data_11 (P);
	fn_data_12 (P);
	fn_data_13 (P);
	fn_data_14 (P);
	fn_data_15 (P);
	fn_data_16 (P);
	fn_data_17 (P);
	fn_data_18 (P);
	fn_data_19 (P);
	fn_data_20 (P);
	fn_data_21 (P);
	fn_data_22 (P);
	fn_data_23 (P);
	fn_data_24 (P);
	fn_data_25 (P);
	fn_data_26 (P);
	fn_data_27 (P);
	fn_data_28 (P);
	fn_data_29 (P);
	fn_data_30 (P);
	fn_data_31 (P);
	fn_data_32 (P);
	fn_data_33 (P);
	fn_data_34 (P);
	fn_data_35 (P);
	fn_data_36 (P);
	fn_data_37 (P);
	fn_data_38 (P);
	fn_data_39 (P);
	fn_data_40 (P);
	fn_data_41 (P);
	fn_data_42 (P);
	fn_data_43 (P);
	fn_data_44 (P);
	fn_data_45 (P);
	fn_data_46 (P);
	fn_data_47 (P);
	fn_data_48 (P);
	fn_data_49 (P);
	fn_data_50 (P);
	fn_data_51 (P);
	fn_data_52 (P);
	fn_data_53 (P);
	fn_data_54 (P);
	fn_data_55 (P);
	fn_data_56 (P);
	return P + 28950.0;
}

double na_tables_init (double base)
{
	double i = 0;
	m (base + 0.0) = (-2.0);
	m (base + 1.0) = (-1.892079834443617);
	m (base + 2.0) = (-1.7841596688872339);
	m (base + 3.0) = (-1.6762395033308506);
	m (base + 4.0) = (-1.5683193377744675);
	m (base + 5.0) = (-1.4603991722180845);
	m (base + 6.0) = (-1.3524790066617014);
	m (base + 7.0) = (-1.3219281435012817);
	m (base + 8.0) = (-1.2292834095251084);
	m (base + 9.0) = (-1.136638675548935);
	m (base + 10.0) = (-1.028718509992552);
	m (base + 11.0) = (-0.9207983444361689);
	m (base + 12.0) = (-0.8128781788797859);
	m (base + 13.0) = (-0.7049580133234028);
	m (base + 14.0) = (-0.6214883923530579);
	m (base + 15.0) = (-0.5553030372818472);
	m (base + 16.0) = (-0.48911768221063645);
	m (base + 17.0) = (-0.3811975166542534);
	m (base + 18.0) = (-0.2732773510978703);
	m (base + 19.0) = (-0.16535718554148726);
	m (base + 20.0) = (-0.0574370199851042);
	m (base + 21.0) = 0.0;
	m (base + 22.0) = 0.07920165556383107;
	m (base + 23.0) = 0.15840331112766215;
	m (base + 24.0) = 0.2663234766840452;
	m (base + 25.0) = 0.3742436422404283;
	m (base + 26.0) = 0.4796030647305962;
	m (base + 27.0) = 0.5849624872207642;
	m (base + 28.0) = 0.5900839733531944;
	m (base + 29.0) = 0.6980041389095775;
	m (base + 30.0) = 0.8059243044659605;
	m (base + 31.0) = 0.9029621522329803;
	m (base + 32.0) = 1.0;
	m (base + 33.0) = 1.021764635578727;
	m (base + 34.0) = 1.1296848011351102;
	m (base + 35.0) = 1.2376049666914932;
	m (base + 36.0) = 1.3455251322478763;
	m (base + 37.0) = 1.4534452978042594;
	m (base + 38.0) = 1.5192038925125118;
	m (base + 39.0) = 1.5849624872207642;
	m (base + 40.0) = 1.6692856289170255;
	m (base + 41.0) = 1.7772057944734085;
	m (base + 42.0) = 1.8851259600297916;
	m (base + 43.0) = 1.9930461255861747;
	m (base + 44.0) = 2.1009662911425577;
	m (base + 45.0) = 2.208886456698941;
	m (base + 46.0) = 2.3168066222553243;
	m (base + 47.0) = 2.321928024291992;
	m (base + 48.0) = 2.427287488830041;
	m (base + 49.0) = 2.53264695336809;
	m (base + 50.0) = 2.6405671189244733;
	m (base + 51.0) = 2.7484872844808566;
	m (base + 52.0) = 2.85640745003724;
	m (base + 53.0) = 2.964327615593623;
	m (base + 54.0) = 3.0;
	m (base + 55.0) = 3.0900839733531944;
	m (base + 56.0) = 3.180167946706389;
	m (base + 57.0) = 3.288088112262772;
	m (base + 58.0) = 3.3960082778191554;
	m (base + 59.0) = 3.4904854421246045;
	m (base + 60.0) = 3.5849626064300537;
	m (base + 61.0) = 3.611848608931921;
	m (base + 62.0) = 3.7197687744883043;
	m (base + 63.0) = 3.8276889400446876;
	m (base + 64.0) = 3.935609105601071;
	m (base + 65.0) = 4.043529271157454;
	m (base + 66.0) = 4.151449436713837;
	m (base + 67.0) = 4.25936960227022;
	m (base + 68.0) = 4.321928024291992;
	m (base + 69.0) = 4.398568978837489;
	m (base + 70.0) = 4.4752099333829864;
	m (base + 71.0) = 4.583130098939369;
	m (base + 72.0) = 4.691050264495752;
	m (base + 73.0) = 4.7989703283996095;
	m (base + 74.0) = 4.906890392303467;
	m (base + 75.0) = 4.906890595608519;
	m (base + 76.0) = 9.266108839293324;
	m (base + 77.0) = 9.266108839293324;
	m (base + 78.0) = 9.266108839293304;
	m (base + 79.0) = 9.266108839293324;
	m (base + 80.0) = 9.266108839293324;
	m (base + 81.0) = 9.266108839293324;
	m (base + 82.0) = 32.73229940342751;
	m (base + 83.0) = 10.793921651900723;
	m (base + 84.0) = 10.793921651900723;
	m (base + 85.0) = 9.266108839293324;
	m (base + 86.0) = 9.266108839293324;
	m (base + 87.0) = 9.266108839293324;
	m (base + 88.0) = 9.266108839293324;
	m (base + 89.0) = 11.98040662428885;
	m (base + 90.0) = 15.109082650143247;
	m (base + 91.0) = 15.109082650143247;
	m (base + 92.0) = 9.266108839293324;
	m (base + 93.0) = 9.266108839293324;
	m (base + 94.0) = 9.266108839293324;
	m (base + 95.0) = 9.266108839293324;
	m (base + 96.0) = 17.41037401068756;
	m (base + 97.0) = 12.62599869764173;
	m (base + 98.0) = 12.62599869764173;
	m (base + 99.0) = 9.266108839293324;
	m (base + 100.0) = 9.266108839293324;
	m (base + 101.0) = 9.49132005818767;
	m (base + 102.0) = 9.49132005818767;
	m (base + 103.0) = 195.2558249973199;
	m (base + 104.0) = 9.266108839293324;
	m (base + 105.0) = 9.266108839293324;
	m (base + 106.0) = 10.305257412560525;
	m (base + 107.0) = 10.305257412560525;
	m (base + 108.0) = 45.946094359485016;
	m (base + 109.0) = 9.266108839293324;
	m (base + 110.0) = 9.266108839293324;
	m (base + 111.0) = 9.266108839293324;
	m (base + 112.0) = 9.266108839293324;
	m (base + 113.0) = 15.207137628725885;
	m (base + 114.0) = 15.207137628725885;
	m (base + 115.0) = 11.859140680527295;
	m (base + 116.0) = 9.266108839293324;
	m (base + 117.0) = 9.266108839293324;
	m (base + 118.0) = 9.266108839293324;
	m (base + 119.0) = 9.266108839293324;
	m (base + 120.0) = 9.266108839293304;
	m (base + 121.0) = 9.266108839293304;
	m (base + 122.0) = 195.2590311872147;
	m (base + 123.0) = 9.491316270299247;
	m (base + 124.0) = 9.491316270299247;
	m (base + 125.0) = 9.266108839293304;
	m (base + 126.0) = 9.266108839293304;
	m (base + 127.0) = 9.266108839293304;
	m (base + 128.0) = 9.266108839293304;
	m (base + 129.0) = 28.032889212228763;
	m (base + 130.0) = 11.100753694325581;
	m (base + 131.0) = 11.100753694325581;
	m (base + 132.0) = 9.266108839293304;
	m (base + 133.0) = 9.266108839293304;
	m (base + 134.0) = 10.584568317132725;
	m (base + 135.0) = 10.584568317132725;
	m (base + 136.0) = 37.19407524158885;
	m (base + 137.0) = 9.266108839293304;
	m (base + 138.0) = 9.266108839293304;
	m (base + 139.0) = 9.266108839293304;
	m (base + 140.0) = 9.266108839293304;
	m (base + 141.0) = 9.266108839293343;
	m (base + 142.0) = 9.266108839293343;
	m (base + 143.0) = 15.985057929561721;
	m (base + 144.0) = 13.04785419140833;
	m (base + 145.0) = 13.04785419140833;
	m (base + 146.0) = 9.266108839293343;
	m (base + 147.0) = 9.266108839293343;
	m (base + 148.0) = 9.266117567265983;
	m (base + 149.0) = 9.266117567265983;
	m (base + 150.0) = 4918716.926273678;
	m (base + 151.0) = 2.5638501467261515e-15;
	m (base + 152.0) = (-5.106637163677307e-05);
	m (base + 153.0) = 2.5423689187698434e-05;
	m (base + 154.0) = 6.15666242075649e-08;
	m (base + 155.0) = (-3.144917396034071e-09);
	m (base + 156.0) = (-1.3108440464853714e-10);
	m (base + 157.0) = 4.827752238777128e-13;
	m (base + 158.0) = (-0.0012201351803205252);
	m (base + 159.0) = 0.0005809460249318474;
	m (base + 160.0) = 1.385746367587868e-05;
	m (base + 161.0) = 3.493932610249966e-07;
	m (base + 162.0) = 1.4689305594494654e-09;
	m (base + 163.0) = (-4.3334205581530005e-17);
	m (base + 164.0) = 7.083740070911414e-05;
	m (base + 165.0) = (-3.5021333107103996e-05);
	m (base + 166.0) = (-1.9618450055632684e-07);
	m (base + 167.0) = (-1.2326413168283402e-09);
	m (base + 168.0) = (-8.438851563590942e-12);
	m (base + 169.0) = 2.192738248597227;
	m (base + 170.0) = (-0.00854487717616231);
	m (base + 171.0) = 7.144827142895268e-07;
	m (base + 172.0) = (-6.002448483813928e-11);
	m (base + 173.0) = 2.1832987330273024e-13;
	m (base + 174.0) = (-6.543455403379336e-14);
	m (base + 175.0) = (-2.558439182299611e-05);
	m (base + 176.0) = (-4.7528680147840104e-08);
	m (base + 177.0) = 2.5588208869314734e-05;
	m (base + 178.0) = 4.766366771984929e-08;
	m (base + 179.0) = (-3.799119396898093e-09);
	m (base + 180.0) = (-1.5291205049544918e-10);
	m (base + 181.0) = (-0.0006249808288488675);
	m (base + 182.0) = (-1.526590964431965e-05);
	m (base + 183.0) = 0.0006246296194631329;
	m (base + 184.0) = 1.52653474727914e-05;
	m (base + 185.0) = 3.5782278659489496e-07;
	m (base + 186.0) = (-6.050495726990982e-09);
	m (base + 187.0) = 3.5618642020667814e-05;
	m (base + 188.0) = 2.0120820925686984e-07;
	m (base + 189.0) = (-3.561736686454096e-05);
	m (base + 190.0) = (-2.0119970329107674e-07);
	m (base + 191.0) = (-1.274875019921519e-09);
	m (base + 192.0) = (-8.787874202357087e-12);
	m (base + 193.0) = 2.184194085843906;
	m (base + 194.0) = (-0.00854344839020406);
	m (base + 195.0) = 7.143030268800428e-07;
	m (base + 196.0) = (-5.900291868688585e-11);
	m (base + 197.0) = (-7.141220339531843e-13);
	m (base + 198.0) = 2.584396713294844e-13;
	m (base + 199.0) = 2.0250965346909483e-15;
	m (base + 200.0) = (-5.149806987990785e-05);
	m (base + 201.0) = 2.5706876291458298e-05;
	m (base + 202.0) = 3.092312115257708e-08;
	m (base + 203.0) = (-4.5622113196711856e-09);
	m (base + 204.0) = (-1.784405041309276e-10);
	m (base + 205.0) = 8.723519953277026e-13;
	m (base + 206.0) = (-0.001413908354933064);
	m (base + 207.0) = 0.0006725122070959549;
	m (base + 208.0) = 1.6630367196842877e-05;
	m (base + 209.0) = 3.283666227386034e-07;
	m (base + 210.0) = (-1.5977280285196663e-08);
	m (base + 211.0) = (-6.31886578651708e-17);
	m (base + 212.0) = 7.329365381695316e-05;
	m (base + 213.0) = (-3.622870308653711e-05);
	m (base + 214.0) = (-2.0638740259002672e-07);
	m (base + 215.0) = (-1.3187925835083342e-09);
	m (base + 216.0) = (-9.221264671832026e-12);
	m (base + 217.0) = 2.1756513516972693;
	m (base + 218.0) = (-0.00854201996278256);
	m (base + 219.0) = 7.141243530491542e-07;
	m (base + 220.0) = (-5.993681349127065e-11);
	m (base + 221.0) = 1.8887960996269898e-13;
	m (base + 222.0) = (-6.186832256458134e-14);
	m (base + 223.0) = (-2.5765011116120487e-05);
	m (base + 224.0) = (-1.0689312501035173e-08);
	m (base + 225.0) = 2.5770488224194202e-05;
	m (base + 226.0) = 1.087280828663323e-08;
	m (base + 227.0) = (-5.452695359657982e-09);
	m (base + 228.0) = (-2.0790674760902393e-10);
	m (base + 229.0) = (-0.0007244533903865235);
	m (base + 230.0) = (-1.775938992025299e-05);
	m (base + 231.0) = 0.0007242137677896665;
	m (base + 232.0) = 1.7777535370314425e-05;
	m (base + 233.0) = 2.487069222370517e-07;
	m (base + 234.0) = (-2.7228850966320816e-08);
	m (base + 235.0) = 3.685723531365513e-05;
	m (base + 236.0) = 2.1176418696626864e-07;
	m (base + 237.0) = (-3.685587027569835e-05);
	m (base + 238.0) = (-2.1175475833692766e-07);
	m (base + 239.0) = (-1.3649249325878574e-09);
	m (base + 240.0) = (-9.541811413057888e-12);
	m (base + 241.0) = 2.1671100457990304;
	m (base + 242.0) = (-0.008540591893381655);
	m (base + 243.0) = 7.13944884272922e-07;
	m (base + 244.0) = (-5.91669154105631e-11);
	m (base + 245.0) = (-4.672009132921532e-13);
	m (base + 246.0) = 1.55445428394489e-13;
	m (base + 247.0) = 3.374501334829985e-15;
	m (base + 248.0) = (-5.142864995482875e-05);
	m (base + 249.0) = 2.57683118046917e-05;
	m (base + 250.0) = (-1.3036991030842761e-08);
	m (base + 251.0) = (-6.490157813034223e-09);
	m (base + 252.0) = (-2.421420421476507e-10);
	m (base + 253.0) = 8.310920311324632e-13;
	m (base + 254.0) = (-0.0016317864149437947);
	m (base + 255.0) = 0.0007787662506952877;
	m (base + 256.0) = 1.8493768765566838e-05;
	m (base + 257.0) = 1.1202864051789987e-07;
	m (base + 258.0) = (-3.811494904273483e-08);
	m (base + 259.0) = (-8.483102729387598e-16);
	m (base + 260.0) = 7.587954264310886e-05;
	m (base + 261.0) = (-3.74994195861246e-05);
	m (base + 262.0) = (-2.1731020732635397e-07);
	m (base + 263.0) = (-1.4127556917317638e-09);
	m (base + 264.0) = (-1.0020487355379714e-11);
	m (base + 265.0) = 2.1585701677910527;
	m (base + 266.0) = (-0.008539164182234781);
	m (base + 267.0) = 7.137661324400476e-07;
	m (base + 268.0) = (-5.952861956746033e-11);
	m (base + 269.0) = (-2.444963458321637e-13);
	m (base + 270.0) = 1.1712405071543265e-13;
	m (base + 271.0) = (-2.5680107438151415e-05);
	m (base + 272.0) = 4.1690908306076636e-08;
	m (base + 273.0) = 2.5687838742480457e-05;
	m (base + 274.0) = (-4.144194983628309e-08);
	m (base + 275.0) = (-7.698557167602268e-09);
	m (base + 276.0) = (-2.8170575298433534e-10);
	m (base + 277.0) = (-0.0008344524811907255);
	m (base + 278.0) = (-1.8515166554076068e-05);
	m (base + 279.0) = 0.000834538391036092;
	m (base + 280.0) = 1.85557876232353e-05;
	m (base + 281.0) = (-7.986665165059967e-08);
	m (base + 282.0) = (-4.666373848385883e-08);
	m (base + 283.0) = 3.816139007464716e-05;
	m (base + 284.0) = 2.2307170699990047e-07;
	m (base + 285.0) = (-3.8159926750833625e-05);
	m (base + 286.0) = (-2.2306197477123938e-07);
	m (base + 287.0) = (-1.4624480915179565e-09);
	m (base + 288.0) = (-1.0607158315432386e-11);
	m (base + 289.0) = 2.150031717315293;
	m (base + 290.0) = (-0.008537736828902671);
	m (base + 291.0) = 7.135868380389126e-07;
	m (base + 292.0) = (-5.891348827530625e-11);
	m (base + 293.0) = (-7.188686461627957e-13);
	m (base + 294.0) = 2.5768505714857337e-13;
	m (base + 295.0) = (-4.3716386847331146e-15);
	m (base + 296.0) = (-0.00019034305576546092);
	m (base + 297.0) = 2.044696330997803e-06;
	m (base + 298.0) = (-1.7025543064437016e-09);
	m (base + 299.0) = (-5.902163575288267e-11);
	m (base + 300.0) = (-4.399025713802295e-13);
	m (base + 301.0) = 2.5435382966509934e-16;
	m (base + 302.0) = 0.0014920933576265671;
	m (base + 303.0) = 7.126401203370314e-05;
	m (base + 304.0) = 4.0308517457763545e-07;
	m (base + 305.0) = (-2.0322652124997448e-09);
	m (base + 306.0) = (-9.10975352840696e-11);
	m (base + 307.0) = 1.6434065479992155e-15;
	m (base + 308.0) = (-0.0001841736758403197);
	m (base + 309.0) = (-3.112422447172003e-06);
	m (base + 310.0) = (-5.195698687039792e-09);
	m (base + 311.0) = (-9.582283499587861e-12);
	m (base + 312.0) = (-7.412549597500801e-14);
	m (base + 313.0) = 2.141494694013851;
	m (base + 314.0) = (-0.0024165236614824234);
	m (base + 315.0) = 5.717133688941438e-08;
	m (base + 316.0) = (-7.416834434964438e-13);
	m (base + 317.0) = (-6.731914708039028e-13);
	m (base + 318.0) = 2.4783827920245217e-13;
	m (base + 319.0) = (-0.00018830004999674844);
	m (base + 320.0) = 5.984942036135986e-05;
	m (base + 321.0) = 1.733435875493088e-05;
	m (base + 322.0) = (-8.054309612886166e-08);
	m (base + 323.0) = (-5.421692308858989e-09);
	m (base + 324.0) = (-1.5935477086149426e-10);
	m (base + 325.0) = 0.0015637581340084113;
	m (base + 326.0) = (-0.001928967219742859);
	m (base + 327.0) = 0.0005562911550004594;
	m (base + 328.0) = 9.203315615760265e-06;
	m (base + 329.0) = (-2.394945875921604e-07);
	m (base + 330.0) = (-2.446925747874304e-08);
	m (base + 331.0) = (-0.00018729142910198975);
	m (base + 332.0) = 0.0001416932941852558;
	m (base + 333.0) = (-2.3801742780972652e-05);
	m (base + 334.0) = (-1.0987301949936676e-07);
	m (base + 335.0) = (-5.684068140126149e-10);
	m (base + 336.0) = (-3.4708199045084533e-12);
	m (base + 337.0) = 2.1390782274070177;
	m (base + 338.0) = (-0.004453219273737523);
	m (base + 339.0) = 1.9415852348619125e-07;
	m (base + 340.0) = (-8.957786027761217e-12);
	m (base + 341.0) = 6.125580493475529e-13;
	m (base + 342.0) = (-2.277315946994704e-13);
	m (base + 343.0) = (-0.00011120239502663442);
	m (base + 344.0) = 9.425402480300268e-05;
	m (base + 345.0) = 1.7058605404434285e-05;
	m (base + 346.0) = (-1.0383568448665051e-07);
	m (base + 347.0) = (-6.218502972601009e-09);
	m (base + 348.0) = (-1.8099373836769834e-10);
	m (base + 349.0) = 0.00020002142090238723;
	m (base + 350.0) = (-0.0007898552804422509);
	m (base + 351.0) = 0.0005822193324471409;
	m (base + 352.0) = 8.000998014627637e-06;
	m (base + 353.0) = (-3.6260702652139923e-07);
	m (base + 354.0) = (-2.3864033933002786e-08);
	m (base + 355.0) = (-6.951032259505216e-05);
	m (base + 356.0) = 9.375789860233304e-05;
	m (base + 357.0) = (-2.4134806755893775e-05);
	m (base + 358.0) = (-1.1218091785967906e-07);
	m (base + 359.0) = (-5.849947948279459e-10);
	m (base + 360.0) = (-3.3385140626559627e-12);
	m (base + 361.0) = 2.134625202283225;
	m (base + 362.0) = (-0.004452830982230724);
	m (base + 363.0) = 1.9413250478101913e-07;
	m (base + 364.0) = (-7.282357802600939e-12);
	m (base + 365.0) = (-1.0973762169019634e-12);
	m (base + 366.0) = 3.641514555179119e-13;
	m (base + 367.0) = 3.897256188557449e-15;
	m (base + 368.0) = (-4.4406374524939803e-05);
	m (base + 369.0) = 2.267188626967017e-05;
	m (base + 370.0) = (-2.0634110781433395e-07);
	m (base + 371.0) = (-1.310495689696543e-08);
	m (base + 372.0) = (-4.4626995471332676e-10);
	m (base + 373.0) = (-6.853104238604968e-13);
	m (base + 374.0) = (-0.0016707590561178846);
	m (base + 375.0) = 0.0008193366936169963;
	m (base + 376.0) = 9.980398976671507e-06;
	m (base + 377.0) = (-8.90000944303462e-07);
	m (base + 378.0) = (-4.522990233489088e-08);
	m (base + 379.0) = 8.976313073914832e-16;
	m (base + 380.0) = 6.715567224053112e-05;
	m (base + 381.0) = (-3.321119695721283e-05);
	m (base + 382.0) = (-1.810743947963703e-07);
	m (base + 383.0) = (-1.1078874118007044e-09);
	m (base + 384.0) = (-7.32155038858731e-12);
	m (base + 385.0) = 2.1301725654254855;
	m (base + 386.0) = (-0.005186569567349968);
	m (base + 387.0) = 2.633946838558484e-07;
	m (base + 388.0) = (-1.4066009752724558e-11);
	m (base + 389.0) = 4.875277642904444e-13;
	m (base + 390.0) = (-1.1454854993220183e-13);
	m (base + 391.0) = (-2.1954380584265857e-05);
	m (base + 392.0) = 2.637227067637261e-07;
	m (base + 393.0) = 2.1969771285159132e-05;
	m (base + 394.0) = (-2.632646244387084e-07);
	m (base + 395.0) = (-1.533188849596035e-08);
	m (base + 396.0) = (-5.168862686216672e-10);
	m (base + 397.0) = (-0.0008423771953359784);
	m (base + 398.0) = (-5.930498447271487e-06);
	m (base + 399.0) = 0.0008434853572854408;
	m (base + 400.0) = 5.9744186108471146e-06;
	m (base + 401.0) = (-1.117753144253463e-06);
	m (base + 402.0) = (-3.4330025405658586e-08);
	m (base + 403.0) = 3.376228568086941e-05;
	m (base + 404.0) = 1.8558694607324574e-07;
	m (base + 405.0) = (-3.37611406111543e-05);
	m (base + 406.0) = (-1.8557993966232088e-07);
	m (base + 407.0) = (-1.1441897488044615e-09);
	m (base + 408.0) = (-7.886859014676713e-12);
	m (base + 409.0) = 2.1249862592391278;
	m (base + 410.0) = (-0.005186042818898342);
	m (base + 411.0) = 2.63354515732896e-07;
	m (base + 412.0) = (-1.3966406135883645e-11);
	m (base + 413.0) = 4.0605855721213844e-13;
	m (base + 414.0) = (-9.191788474358673e-14);
	m (base + 415.0) = 1.1044769225175728e-14;
	m (base + 416.0) = (-4.069345722161051e-05);
	m (base + 417.0) = 2.1082818309751245e-05;
	m (base + 418.0) = (-3.2981018746745853e-07);
	m (base + 419.0) = (-1.7910382707072987e-08);
	m (base + 420.0) = (-5.990985292291078e-10);
	m (base + 421.0) = (-1.2061583285968847e-12);
	m (base + 422.0) = (-0.0017027550899029835);
	m (base + 423.0) = 0.0008543586720202451;
	m (base + 424.0) = 1.1682328823315083e-06;
	m (base + 425.0) = (-1.2902579778840588e-06);
	m (base + 426.0) = (-2.0320941105690013e-08);
	m (base + 427.0) = (-3.03336050938921e-16);
	m (base + 428.0) = 6.942018318504409e-05;
	m (base + 429.0) = (-3.43248244048524e-05);
	m (base + 430.0) = (-1.9023493539403032e-07);
	m (base + 431.0) = (-1.1834754276946535e-09);
	m (base + 432.0) = (-7.887897986191678e-12);
	m (base + 433.0) = 2.119800479761095;
	m (base + 434.0) = (-0.005185516150736427);
	m (base + 435.0) = 2.633148847507939e-07;
	m (base + 436.0) = (-1.5634339032395358e-11);
	m (base + 437.0) = 2.5372438902640636e-12;
	m (base + 438.0) = (-9.965332003357144e-13);
	m (base + 439.0) = (-1.9958958566319393e-05);
	m (base + 440.0) = 4.0811071863724965e-07;
	m (base + 441.0) = 1.9979936077117942e-05;
	m (base + 442.0) = (-4.0749750681410673e-07);
	m (base + 443.0) = (-2.0897731841291453e-08);
	m (base + 444.0) = (-6.929829748101937e-10);
	m (base + 445.0) = (-0.0008485387651298196);
	m (base + 446.0) = 4.204492061221849e-06;
	m (base + 447.0) = 0.000849918609791184;
	m (base + 448.0) = (-4.187239322455913e-06);
	m (base + 449.0) = (-1.39188746284893e-06);
	m (base + 450.0) = (-5.2111500037206155e-09);
	m (base + 451.0) = 3.490393248131046e-05;
	m (base + 452.0) = 1.9505619887092581e-07;
	m (base + 453.0) = (-3.490270896338908e-05);
	m (base + 454.0) = (-1.9504816372484185e-07);
	m (base + 455.0) = (-1.2232233110750793e-09);
	m (base + 456.0) = (-8.329332862590185e-12);
	m (base + 457.0) = 2.114615226911153;
	m (base + 458.0) = (-0.005184989562764816);
	m (base + 459.0) = 2.632748560846035e-07;
	m (base + 460.0) = (-1.58744146532133e-11);
	m (base + 461.0) = 2.8408616838454492e-12;
	m (base + 462.0) = (-1.1291178461028e-12);
	m (base + 463.0) = 2.4572358037211472e-15;
	m (base + 464.0) = 0.005532224024611701;
	m (base + 465.0) = 1.1141683824008258e-05;
	m (base + 466.0) = (-2.3044051372113238e-07);
	m (base + 467.0) = (-8.72597040656345e-09);
	m (base + 468.0) = (-2.1738295976064092e-10);
	m (base + 469.0) = (-2.373318555570769e-13);
	m (base + 470.0) = 0.008528815514632781;
	m (base + 471.0) = 0.0004958863820408152;
	m (base + 472.0) = (-4.5345649113452e-06);
	m (base + 473.0) = (-5.060848629992569e-07);
	m (base + 474.0) = 2.0760538986265204e-09;
	m (base + 475.0) = 2.7007476116613915e-16;
	m (base + 476.0) = 0.0007858531611880353;
	m (base + 477.0) = (-2.1233531841267137e-05);
	m (base + 478.0) = (-9.254664317709675e-08);
	m (base + 479.0) = (-4.527283111171931e-10);
	m (base + 480.0) = (-2.4143860773132953e-12);
	m (base + 481.0) = 2.109430500609083;
	m (base + 482.0) = (-0.004009863808906759);
	m (base + 483.0) = 1.5746765722507242e-07;
	m (base + 484.0) = (-4.062169703668052e-12);
	m (base + 485.0) = (-2.472018649093668e-12);
	m (base + 486.0) = 1.00820243232993e-12;
	m (base + 487.0) = 0.005543126579697903;
	m (base + 488.0) = (-0.0027078047121908313);
	m (base + 489.0) = (-3.1102230516639016e-05);
	m (base + 490.0) = (-3.7690053863276584e-07);
	m (base + 491.0) = (-5.635339230961331e-09);
	m (base + 492.0) = (-8.909210747377157e-11);
	m (base + 493.0) = 0.00901966226823167;
	m (base + 494.0) = (-0.004533914776822691);
	m (base + 495.0) = 3.222605680443543e-05;
	m (base + 496.0) = (-9.405131725283434e-06);
	m (base + 497.0) = (-3.389373182221859e-07);
	m (base + 498.0) = (-2.2789581389004898e-09);
	m (base + 499.0) = 0.0007645262744764953;
	m (base + 500.0) = (-0.00034482293577171175);
	m (base + 501.0) = (-1.8567359087455558e-05);
	m (base + 502.0) = (-7.567154091261366e-08);
	m (base + 503.0) = (-3.462955523698623e-10);
	m (base + 504.0) = (-1.6614370032303074e-12);
	m (base + 505.0) = 2.105420794056066;
	m (base + 506.0) = (-0.020118659354378343);
	m (base + 507.0) = 3.964142436861658e-06;
	m (base + 508.0) = (-7.802806663408472e-10);
	m (base + 509.0) = (-8.528179975803454e-13);
	m (base + 510.0) = 4.1768904127572973e-13;
	m (base + 511.0) = 0.0028038370120214437;
	m (base + 512.0) = (-0.0027711628617429723);
	m (base + 513.0) = (-3.22676352121001e-05);
	m (base + 514.0) = (-4.003371407730273e-07);
	m (base + 515.0) = (-6.0813333607098155e-09);
	m (base + 516.0) = (-9.659140780117874e-11);
	m (base + 517.0) = 0.004508227200227281;
	m (base + 518.0) = (-0.004499045202943412);
	m (base + 519.0) = 1.9542606650555535e-06;
	m (base + 520.0) = (-1.078369467325311e-05);
	m (base + 521.0) = (-3.50244299233562e-07);
	m (base + 522.0) = (-2.318962365157191e-09);
	m (base + 523.0) = 0.00040105996011903283;
	m (base + 524.0) = (-0.00038218606206167504);
	m (base + 525.0) = (-1.879646812086062e-05);
	m (base + 526.0) = (-7.707348315515864e-08);
	m (base + 527.0) = (-3.546517220540088e-10);
	m (base + 528.0) = (-1.801577881889198e-12);
	m (base + 529.0) = 2.0853060980634077;
	m (base + 530.0) = (-0.020110733411724334);
	m (base + 531.0) = 3.9618002139745366e-06;
	m (base + 532.0) = (-7.7997751875935e-10);
	m (base + 533.0) = (-4.963791493600347e-13);
	m (base + 534.0) = 2.7315465259159797e-13;
	m (base + 535.0) = 1.1955172095345912e-14;
	m (base + 536.0) = 0.0001859422612963596;
	m (base + 537.0) = (-8.908513509404749e-05);
	m (base + 538.0) = (-1.8452985166127735e-06);
	m (base + 539.0) = (-4.634858336243033e-08);
	m (base + 540.0) = (-1.2420593648165354e-09);
	m (base + 541.0) = 7.117315092321219e-13;
	m (base + 542.0) = 0.0004055922212342122;
	m (base + 543.0) = (-8.646669854086873e-05);
	m (base + 544.0) = (-5.292779453617281e-05);
	m (base + 545.0) = (-2.5540535833527898e-06);
	m (base + 546.0) = (-3.1637825430269254e-08);
	m (base + 547.0) = 9.969442263911554e-16;
	m (base + 548.0) = 0.00010257441896825936;
	m (base + 549.0) = (-5.0596026243725205e-05);
	m (base + 550.0) = (-3.4036716610665284e-07);
	m (base + 551.0) = (-2.5696353808022568e-09);
	m (base + 552.0) = (-2.1244196387011928e-11);
	m (base + 553.0) = 2.065199325671696;
	m (base + 554.0) = (-0.032779136913956244);
	m (base + 555.0) = 1.0527308154984937e-05;
	m (base + 556.0) = (-3.380650764671994e-09);
	m (base + 557.0) = 8.413535049153498e-13;
	m (base + 558.0) = 5.715764658001532e-14;
	m (base + 559.0) = 9.496423705929923e-05;
	m (base + 560.0) = 2.0444888439464856e-06;
	m (base + 561.0) = (-9.491154132968091e-05);
	m (base + 562.0) = (-2.0432164068415986e-06);
	m (base + 563.0) = (-5.255007182178677e-08);
	m (base + 564.0) = (-1.4180790572140322e-09);
	m (base + 565.0) = 0.000263612038131986;
	m (base + 566.0) = 6.350087165503464e-05;
	m (base + 567.0) = (-0.0002608902337525912);
	m (base + 568.0) = (-6.346860914044904e-05);
	m (base + 569.0) = (-2.708402916327777e-06);
	m (base + 570.0) = (-4.5662369817734465e-08);
	m (base + 571.0) = 5.1635434679316144e-05;
	m (base + 572.0) = 3.5088022773471707e-07;
	m (base + 573.0) = (-5.16327580606453e-05);
	m (base + 574.0) = (-3.508584857455375e-07);
	m (base + 575.0) = (-2.6761871091615778e-09);
	m (base + 576.0) = (-2.2173143045318713e-11);
	m (base + 577.0) = 2.032430712686147;
	m (base + 578.0) = (-0.0327580924359912);
	m (base + 579.0) = 1.0517172282617459e-05;
	m (base + 580.0) = (-3.377048912652036e-09);
	m (base + 581.0) = 1.3532695911994143e-12;
	m (base + 582.0) = (-4.774971543872466e-14);
	m (base + 583.0) = 1.7646244166412417e-14;
	m (base + 584.0) = 0.0002123152892882394;
	m (base + 585.0) = (-0.00010137067003385831);
	m (base + 586.0) = (-2.267714421818777e-06);
	m (base + 587.0) = (-5.962967242907601e-08);
	m (base + 588.0) = (-1.617605497940439e-09);
	m (base + 589.0) = 2.430993232237222e-12;
	m (base + 590.0) = 0.0012597067234094853;
	m (base + 591.0) = (-0.00046800243085960073);
	m (base + 592.0) = (-7.47733030172244e-05);
	m (base + 593.0) = (-2.9320117448532894e-06);
	m (base + 594.0) = (-7.035144221813585e-08);
	m (base + 595.0) = (-7.226478530159008e-16);
	m (base + 596.0) = 0.00010687304697396333;
	m (base + 597.0) = (-5.270161271134592e-05);
	m (base + 598.0) = (-3.617858379409947e-07);
	m (base + 599.0) = (-2.787759323413878e-09);
	m (base + 600.0) = (-2.3432054322861815e-11);
	m (base + 601.0) = 1.9996831340466936;
	m (base + 602.0) = (-0.032737068217445486);
	m (base + 603.0) = 1.0507048849178296e-05;
	m (base + 604.0) = (-3.3728226854142916e-09);
	m (base + 605.0) = 1.720314753366323e-12;
	m (base + 606.0) = (-2.3773362144983033e-13);
	m (base + 607.0) = 0.00010861565757366143;
	m (base + 608.0) = 2.5241966370400095e-06;
	m (base + 609.0) = (-0.00010854776576579488);
	m (base + 610.0) = (-2.5225397576056333e-06);
	m (base + 611.0) = (-6.770630066007237e-08);
	m (base + 612.0) = (-1.8423708993686012e-09);
	m (base + 613.0) = 0.0007139286298285003;
	m (base + 614.0) = 8.730170051303253e-05;
	m (base + 615.0) = (-0.0007106170660040867);
	m (base + 616.0) = (-8.722713382645905e-05);
	m (base + 617.0) = (-3.2777559144103224e-06);
	m (base + 618.0) = (-1.0837075733373106e-07);
	m (base + 619.0) = 5.380683723191293e-05;
	m (base + 620.0) = 3.731958073841496e-07;
	m (base + 621.0) = (-5.380393110448361e-05);
	m (base + 622.0) = (-3.731721529550604e-07);
	m (base + 623.0) = (-2.9049568622521207e-09);
	m (base + 624.0) = (-2.4824470351267834e-11);
	m (base + 625.0) = 1.966956569506755;
	m (base + 626.0) = (-0.03271606423254427);
	m (base + 627.0) = 1.0496938319818059e-05;
	m (base + 628.0) = (-3.3677884434506225e-09);
	m (base + 629.0) = 9.514021237780908e-13;
	m (base + 630.0) = 2.5064537304919646e-14;
	m (base + 631.0) = (-7.693498615957139e-16);
	m (base + 632.0) = (-0.013118732471618289);
	m (base + 633.0) = (-3.301063135603584e-05);
	m (base + 634.0) = (-4.2390073095392324e-07);
	m (base + 635.0) = (-6.178094450631217e-09);
	m (base + 636.0) = (-8.720118115662224e-11);
	m (base + 637.0) = 1.1123220400310885e-13;
	m (base + 638.0) = (-0.023786325609969478);
	m (base + 639.0) = (-0.0002812874899470041);
	m (base + 640.0) = (-1.5292215567410285e-05);
	m (base + 641.0) = (-3.0789385432206696e-07);
	m (base + 642.0) = (-6.3610788299809174e-09);
	m (base + 643.0) = 1.222980050563649e-15;
	m (base + 644.0) = 0.02432874365462205;
	m (base + 645.0) = (-1.556238466217579e-05);
	m (base + 646.0) = (-5.8046274626745714e-08);
	m (base + 647.0) = (-2.4299900926039716e-10);
	m (base + 648.0) = (-1.1470250506511115e-12);
	m (base + 649.0) = 1.9342509988457217;
	m (base + 650.0) = (-0.017400899821236344);
	m (base + 651.0) = 2.9704579093042596e-06;
	m (base + 652.0) = (-5.09450766744345e-10);
	m (base + 653.0) = 2.77016999081137e-12;
	m (base + 654.0) = (-1.0616134360695389e-12);
	m (base + 655.0) = (-0.013152173521415737);
	m (base + 656.0) = 0.005095607768649351;
	m (base + 657.0) = 0.0006790298425557644;
	m (base + 658.0) = 2.803539417536241e-05;
	m (base + 659.0) = 1.1689513176795757e-06;
	m (base + 660.0) = 5.707882126332116e-08;
	m (base + 661.0) = (-0.024083222183884485);
	m (base + 662.0) = 0.011204799462552395;
	m (base + 663.0) = 0.0004400270104774619;
	m (base + 664.0) = (-1.0649808108714295e-05);
	m (base + 665.0) = (-9.286970967630888e-08);
	m (base + 666.0) = 6.2824643904057236e-09;
	m (base + 667.0) = 0.02431312252397229;
	m (base + 668.0) = (-0.009583249663187608);
	m (base + 669.0) = (-0.0012016006660722515);
	m (base + 670.0) = (-3.938554355886928e-05);
	m (base + 671.0) = (-1.4403841941466359e-06);
	m (base + 672.0) = (-6.44497452845706e-08);
	m (base + 673.0) = 1.916853067617379;
	m (base + 674.0) = (-0.061958303488177886);
	m (base + 675.0) = 3.766630603835829e-05;
	m (base + 676.0) = (-2.2898720053639776e-08);
	m (base + 677.0) = 1.4206146905642174e-11;
	m (base + 678.0) = (-1.0691457862707215e-13);
	m (base + 679.0) = (-0.0073482744862912956);
	m (base + 680.0) = 0.006542735044327031;
	m (base + 681.0) = 0.0007707202002776252;
	m (base + 682.0) = 3.32923595280086e-05;
	m (base + 683.0) = 1.4521002987028407e-06;
	m (base + 684.0) = 7.478013736278942e-08;
	m (base + 685.0) = (-0.012449132106201983);
	m (base + 686.0) = 0.012052563981766648;
	m (base + 687.0) = 0.00040758319801122573;
	m (base + 688.0) = (-1.0959004868048784e-05);
	m (base + 689.0) = (-6.141912125468284e-08);
	m (base + 690.0) = 5.350493435770681e-09;
	m (base + 691.0) = 0.013487381817624485;
	m (base + 692.0) = (-0.012110691635154502);
	m (base + 693.0) = (-0.001329043764518113);
	m (base + 694.0) = (-4.580269617299093e-05);
	m (base + 695.0) = (-1.7602897742730435e-06);
	m (base + 696.0) = (-8.343016507636843e-08);
	m (base + 697.0) = 1.8549324075506124;
	m (base + 698.0) = (-0.06188303951597469);
	m (base + 699.0) = 3.759769369986442e-05;
	m (base + 700.0) = (-2.2842032139252502e-08);
	m (base + 701.0) = 1.2884014611907863e-11;
	m (base + 702.0) = 4.000144079319347e-13;
	m (base + 703.0) = (-1.552359889939181e-11);
	m (base + 704.0) = (-0.0037294000520967535);
	m (base + 705.0) = 0.0016339738270090343;
	m (base + 706.0) = 0.00010088384903400833;
	m (base + 707.0) = 6.233078970698915e-06;
	m (base + 708.0) = 4.923368605350181e-07;
	m (base + 709.0) = 5.295888510711833e-13;
	m (base + 710.0) = (-0.0012767582135634432);
	m (base + 711.0) = 0.0006951243272861805;
	m (base + 712.0) = (-2.8214088887775017e-05);
	m (base + 713.0) = (-1.1775967094423587e-07);
	m (base + 714.0) = 1.957381428414253e-08;
	m (base + 715.0) = 1.643120882410809e-11;
	m (base + 716.0) = 0.006099640978323349;
	m (base + 717.0) = (-0.0027438774229884655);
	m (base + 718.0) = (-0.0001358757722967405);
	m (base + 719.0) = (-7.441223719591965e-06);
	m (base + 720.0) = (-5.417869168116674e-07);
	m (base + 721.0) = 1.7930869428995846;
	m (base + 722.0) = (-0.08421945366071704);
	m (base + 723.0) = 6.967974493346449e-05;
	m (base + 724.0) = (-5.764934166334499e-08);
	m (base + 725.0) = 4.700168599515482e-11;
	m (base + 726.0) = 1.5594562633705472e-13;
	m (base + 727.0) = (-0.0019878169844403945);
	m (base + 728.0) = (-0.00013140383425685196);
	m (base + 729.0) = 0.0019789401251252454;
	m (base + 730.0) = 0.00013088921720348239;
	m (base + 731.0) = 8.645167257054502e-06;
	m (base + 732.0) = 7.462818961142778e-07;
	m (base + 733.0) = (-0.0006099461605024825);
	m (base + 734.0) = 2.8474929179100482e-05;
	m (base + 735.0) = 0.0006099712318446924;
	m (base + 736.0) = (-2.849315292207658e-05);
	m (base + 737.0) = (-1.995346192304928e-08);
	m (base + 738.0) = 1.3106377938125987e-08;
	m (base + 739.0) = 0.0032119047977916867;
	m (base + 740.0) = 0.00017178181406937026;
	m (base + 741.0) = (-0.0032015626452209667);
	m (base + 742.0) = (-0.00017121594698354383);
	m (base + 743.0) = (-1.0099060782459436e-05);
	m (base + 744.0) = (-8.089303948259619e-07);
	m (base + 745.0) = 1.7089371113816174;
	m (base + 746.0) = (-0.0840802669301097);
	m (base + 747.0) = 6.950708069233919e-05;
	m (base + 748.0) = (-5.745971549567712e-08);
	m (base + 749.0) = 4.708262132765173e-11;
	m (base + 750.0) = 2.3523103308502414e-13;
	m (base + 751.0) = (-3.697847453590364e-11);
	m (base + 752.0) = (-0.00598674321570261);
	m (base + 753.0) = 0.00231693797943821;
	m (base + 754.0) = 0.00016113497492588853;
	m (base + 755.0) = 1.117486792012282e-05;
	m (base + 756.0) = 1.032155440947679e-06;
	m (base + 757.0) = 4.163610645493976e-13;
	m (base + 758.0) = (-0.0012686141964719008);
	m (base + 759.0) = 0.000499907412080608;
	m (base + 760.0) = (-2.6468155442608466e-05);
	m (base + 761.0) = 4.108375316591609e-08;
	m (base + 762.0) = 6.249645229933621e-09;
	m (base + 763.0) = 3.838544976667024e-11;
	m (base + 764.0) = 0.0032739355708280788;
	m (base + 765.0) = (-0.003606446062989719);
	m (base + 766.0) = (-0.00020466218190933383);
	m (base + 767.0) = (-1.2778728365746696e-05);
	m (base + 768.0) = (-1.103193206859662e-06);
	m (base + 769.0) = 1.6249262941197935;
	m (base + 770.0) = (-0.08194965242144263);
	m (base + 771.0) = 6.608364368634888e-05;
	m (base + 772.0) = (-5.328640433417109e-08);
	m (base + 773.0) = 3.958135054913535e-11;
	m (base + 774.0) = 1.327214846890099e-12;
	m (base + 775.0) = (-0.0034964632999173635);
	m (base + 776.0) = (-0.0008195945360909408);
	m (base + 777.0) = 0.0028776933094949476;
	m (base + 778.0) = 0.00021653011661260566;
	m (base + 779.0) = 1.6193364296162734e-05;
	m (base + 780.0) = 1.6647018647446016e-06;
	m (base + 781.0) = (-0.0007951276060591448);
	m (base + 782.0) = (-0.00034800831157578234);
	m (base + 783.0) = 0.0004208119117860257;
	m (base + 784.0) = (-2.6244120977346615e-05);
	m (base + 785.0) = 7.210066213388819e-08;
	m (base + 786.0) = 1.4506892420153391e-09;
	m (base + 787.0) = (-0.0005510545318511209);
	m (base + 788.0) = (-0.004609581771702266);
	m (base + 789.0) = (-0.004308116190039543);
	m (base + 790.0) = (-0.0002671952819461821);
	m (base + 791.0) = (-1.8149860544804196e-05);
	m (base + 792.0) = (-1.7564584205636983e-06);
	m (base + 793.0) = 1.543042672096539;
	m (base + 794.0) = (-0.08181764482856005);
	m (base + 795.0) = 6.59240345614077e-05;
	m (base + 796.0) = (-5.311916539878446e-08);
	m (base + 797.0) = 4.425069125081e-11;
	m (base + 798.0) = (-6.004556990219647e-13);
	m (base + 799.0) = (-0.0012039681619342194);
	m (base + 800.0) = 0.001227119480370117;
	m (base + 801.0) = (-2.3312137912174387e-05);
	m (base + 802.0) = 1.619743286392524e-07;
	m (base + 803.0) = (-1.163703656597805e-09);
	m (base + 804.0) = 8.854486367862253e-12;
	m (base + 805.0) = (-0.000748494873084857);
	m (base + 806.0) = 0.0007478893891644327;
	m (base + 807.0) = 6.083757006299926e-07;
	m (base + 808.0) = (-2.892223495958579e-09);
	m (base + 809.0) = 4.688158986408634e-13;
	m (base + 810.0) = (-2.457762632301782e-14);
	m (base + 811.0) = (-0.00975587149111788);
	m (base + 812.0) = 0.009769366317010048;
	m (base + 813.0) = (-1.3541676492079451e-05);
	m (base + 814.0) = 4.703306620948307e-08;
	m (base + 815.0) = (-1.8295290647911804e-10);
	m (base + 816.0) = 4.859858396735926e-13;
	m (base + 817.0) = 1.4612908847644452;
	m (base + 818.0) = 0.012698586764548223;
	m (base + 819.0) = 1.5893160541986114e-06;
	m (base + 820.0) = 1.9992975752928238e-10;
	m (base + 821.0) = (-9.701822045468465e-13);
	m (base + 822.0) = 3.6297118907603473e-13;
	m (base + 823.0) = 1.627365387411872e-09;
	m (base + 824.0) = 0.015743086324824056;
	m (base + 825.0) = (-0.010137220892923744);
	m (base + 826.0) = 0.001466750369229784;
	m (base + 827.0) = (-0.00020883036169457212);
	m (base + 828.0) = 2.169782350141254e-05;
	m (base + 829.0) = 3.644256933981599e-13;
	m (base + 830.0) = (-0.00042495711282918925);
	m (base + 831.0) = 0.0002662863483360266;
	m (base + 832.0) = (-2.704743684567951e-05);
	m (base + 833.0) = 7.870116961045098e-08;
	m (base + 834.0) = (-3.2537938694809167e-09);
	m (base + 835.0) = 1.0491829844153089e-10;
	m (base + 836.0) = 0.010410163757248264;
	m (base + 837.0) = (-0.005950666868009409);
	m (base + 838.0) = 0.00043289059870938026;
	m (base + 839.0) = (-3.4701976131564276e-05);
	m (base + 840.0) = 2.3806757981931858e-06;
	m (base + 841.0) = 1.4739910610443658;
	m (base + 842.0) = 0.2676521332916679;
	m (base + 843.0) = 0.0007059706985893922;
	m (base + 844.0) = 1.862101221584855e-06;
	m (base + 845.0) = 4.908345766491388e-09;
	m (base + 846.0) = 1.4299897429345503e-11;
	m (base + 847.0) = 0.006885484110972545;
	m (base + 848.0) = (-0.0008580832664649516);
	m (base + 849.0) = (-0.006773608709482218);
	m (base + 850.0) = 0.0008411912009579643;
	m (base + 851.0) = (-0.00010476102574390661);
	m (base + 852.0) = 9.778244898192078e-06;
	m (base + 853.0) = (-0.00018564275365201576);
	m (base + 854.0) = 2.677176185266096e-05;
	m (base + 855.0) = 0.0001855836631254667;
	m (base + 856.0) = (-2.6767518118469023e-05);
	m (base + 857.0) = 6.212554764397181e-08;
	m (base + 858.0) = (-7.278464991614368e-09);
	m (base + 859.0) = 0.004860066254351745;
	m (base + 860.0) = (-0.0003194137809528555);
	m (base + 861.0) = (-0.004836431306944332);
	m (base + 862.0) = 0.0003173407921234504;
	m (base + 863.0) = (-2.3016163785541995e-05);
	m (base + 864.0) = 1.4542585672110805e-06;
	m (base + 865.0) = 1.7423510320584819;
	m (base + 866.0) = 0.2690696806973575;
	m (base + 867.0) = 0.0007115865934148092;
	m (base + 868.0) = 1.8818776081879003e-06;
	m (base + 869.0) = 4.97364858320033e-09;
	m (base + 870.0) = 1.451681108873317e-11;
	m (base + 871.0) = 1.4995368185014013e-10;
	m (base + 872.0) = 0.00941571544625962;
	m (base + 873.0) = (-0.0038655121639963957);
	m (base + 874.0) = 0.00037601465156866364;
	m (base + 875.0) = (-3.7785597628421385e-05);
	m (base + 876.0) = 2.955128501236665e-06;
	m (base + 877.0) = 1.2723069126030495e-13;
	m (base + 878.0) = 0.005692664456761872;
	m (base + 879.0) = 8.536163805989353e-05;
	m (base + 880.0) = (-1.933262513646694e-05);
	m (base + 881.0) = 1.6426216743013818e-08;
	m (base + 882.0) = (-6.116398696198553e-09);
	m (base + 883.0) = 1.8173570287549623e-11;
	m (base + 884.0) = 0.014927209199971099;
	m (base + 885.0) = (-0.003240437216671382);
	m (base + 886.0) = 0.0001741379809481173;
	m (base + 887.0) = (-1.0393310511962883e-05);
	m (base + 888.0) = 5.575227642259388e-07;
	m (base + 889.0) = 2.0121341862150235;
	m (base + 890.0) = 0.24322233031766632;
	m (base + 891.0) = 0.0005799026012502524;
	m (base + 892.0) = 1.3826321917471266e-06;
	m (base + 893.0) = 3.296443940125363e-09;
	m (base + 894.0) = 7.940436918254113e-12;
	m (base + 895.0) = 0.005891387555820311;
	m (base + 896.0) = 0.002676353020360829;
	m (base + 897.0) = (-0.002934678487484899);
	m (base + 898.0) = 0.00025366600675116136;
	m (base + 899.0) = (-2.334500967253438e-05);
	m (base + 900.0) = 1.6805787262760205e-06;
	m (base + 901.0) = 0.005758703779608239;
	m (base + 902.0) = 0.005805424963982286;
	m (base + 903.0) = 2.740113764075905e-05;
	m (base + 904.0) = (-1.9328899036143144e-05);
	m (base + 905.0) = (-1.4284200756851761e-08);
	m (base + 906.0) = (-7.512633107200051e-09);
	m (base + 907.0) = 0.011851074189252919;
	m (base + 908.0) = 0.008929961023343586;
	m (base + 909.0) = (-0.002774812329728644);
	m (base + 910.0) = 0.00013803779994478677;
	m (base + 911.0) = (-7.636620327380225e-06);
	m (base + 912.0) = 3.839029823303632e-07;
	m (base + 913.0) = 2.2559378050705168;
	m (base + 914.0) = 0.244386296642251;
	m (base + 915.0) = 0.0005840703558339606;
	m (base + 916.0) = 1.395897331372067e-06;
	m (base + 917.0) = 3.3361484824084833e-09;
	m (base + 918.0) = 8.013138082799235e-12;
	m (base + 919.0) = 0.005865065106826232;
	m (base + 920.0) = (-0.005860519711417471);
	m (base + 921.0) = (-4.493241630939089e-06);
	m (base + 922.0) = (-5.1788751342963215e-08);
	m (base + 923.0) = (-3.6362418772348484e-10);
	m (base + 924.0) = (-1.3995951701577789e-12);
	m (base + 925.0) = 0.011572179852350682;
	m (base + 926.0) = (-0.011520997184714016);
	m (base + 927.0) = (-5.059687142317233e-05);
	m (base + 928.0) = (-5.829025249569906e-07);
	m (base + 929.0) = (-2.8658724579167683e-09);
	m (base + 930.0) = (-2.7816233452495345e-11);
	m (base + 931.0) = 0.018137012123332266;
	m (base + 932.0) = (-0.018133327780653467);
	m (base + 933.0) = (-3.6776644095968668e-06);
	m (base + 934.0) = (-6.664789747288841e-09);
	m (base + 935.0) = (-1.3373955175356748e-11);
	m (base + 936.0) = (-1.073529481565906e-13);
	m (base + 937.0) = 2.5009095855186634;
	m (base + 938.0) = (-0.0056305612830037455);
	m (base + 939.0) = 3.0929697260057084e-07;
	m (base + 940.0) = (-1.666304643990667e-11);
	m (base + 941.0) = (-6.189188751624482e-13);
	m (base + 942.0) = 3.267639766707304e-13;
	m (base + 943.0) = 2.719207508900673e-14;
	m (base + 944.0) = 0.0002565510530319209;
	m (base + 945.0) = (-0.00011434846955535582);
	m (base + 946.0) = (-6.493011590784258e-06);
	m (base + 947.0) = (-2.2441535417063746e-07);
	m (base + 948.0) = (-5.406066934071433e-09);
	m (base + 949.0) = 1.8275164367920205e-12;
	m (base + 950.0) = 0.002880877833672015;
	m (base + 951.0) = (-0.0012874395461924676);
	m (base + 952.0) = (-7.250198641507835e-05);
	m (base + 953.0) = (-1.8045009099610307e-06);
	m (base + 954.0) = (-9.59625088901852e-08);
	m (base + 955.0) = 1.1995070735293378e-15;
	m (base + 956.0) = 0.00018517578754968116;
	m (base + 957.0) = (-9.091567693864118e-05);
	m (base + 958.0) = (-8.191638329729356e-07);
	m (base + 959.0) = (-8.28632594491279e-09);
	m (base + 960.0) = (-9.267551683918722e-11);
	m (base + 961.0) = 2.495279333515673;
	m (base + 962.0) = (-0.027916127994723348);
	m (base + 963.0) = 7.603376707925521e-06;
	m (base + 964.0) = (-2.0714259925955582e-09);
	m (base + 965.0) = 1.1641435868526944e-12;
	m (base + 966.0) = (-2.186077325439669e-13);
	m (base + 967.0) = 0.00013547975048566424;
	m (base + 968.0) = 7.450384106389156e-06;
	m (base + 969.0) = (-0.0001352280623745994);
	m (base + 970.0) = (-7.444898475838355e-06);
	m (base + 971.0) = (-2.514828914831815e-07);
	m (base + 972.0) = (-5.6908300549480256e-09);
	m (base + 973.0) = 0.0015190358399989473;
	m (base + 974.0) = 8.079465444280445e-05;
	m (base + 975.0) = (-0.001516731706483001);
	m (base + 976.0) = (-8.069509553352487e-05);
	m (base + 977.0) = (-2.2813062425527335e-06);
	m (base + 978.0) = (-1.2238364941369027e-07);
	m (base + 979.0) = 9.343256777748641e-05;
	m (base + 980.0) = 8.533334191714498e-07;
	m (base + 981.0) = (-9.342381312108322e-05);
	m (base + 982.0) = (-8.532396096180324e-07);
	m (base + 983.0) = (-8.749338900083734e-09);
	m (base + 984.0) = (-9.912739540312854e-11);
	m (base + 985.0) = 2.467370806827178;
	m (base + 986.0) = (-0.027900927452043558);
	m (base + 987.0) = 7.597167082058624e-06;
	m (base + 988.0) = (-2.0680853643943367e-09);
	m (base + 989.0) = (-1.4744532559385827e-13);
	m (base + 990.0) = 3.1223509460944e-13;
	m (base + 991.0) = 1.1493898281061954e-14;
	m (base + 992.0) = 0.00035462219087310223;
	m (base + 993.0) = (-0.00015912857129964385);
	m (base + 994.0) = (-8.507834850163693e-06);
	m (base + 995.0) = (-2.7999389828091664e-07);
	m (base + 996.0) = (-5.857386518925395e-09);
	m (base + 997.0) = 3.329150757153121e-12;
	m (base + 998.0) = 0.003937392706509279;
	m (base + 999.0) = (-0.0017737280169104813);
	m (base + 1000.0) = (-9.106513704797442e-05);
	m (base + 1001.0) = (-2.8886734774347856e-06);
	m (base + 1002.0) = (-1.5816985818392374e-07);
	m (base + 1003.0) = (-9.720008001604108e-16);
	m (base + 1004.0) = 0.00019570663247109449;
	m (base + 1005.0) = (-9.603701926644752e-05);
	m (base + 1006.0) = (-8.892324683224869e-07);
	m (base + 1007.0) = (-9.244633340679452e-09);
	m (base + 1008.0) = (-1.0633941653196351e-10);
	m (base + 1009.0) = 2.4394774744742964;
	m (base + 1010.0) = (-0.02788573932140773);
	m (base + 1011.0) = 7.590965787045339e-06;
	m (base + 1012.0) = (-2.0689882866234847e-09);
	m (base + 1013.0) = 3.17367372176964e-12;
	m (base + 1014.0) = (-9.298352017165493e-13);
	m (base + 1015.0) = 0.00018669993343323958;
	m (base + 1016.0) = 9.692281305390645e-06;
	m (base + 1017.0) = (-0.00018639062494314455);
	m (base + 1018.0) = (-9.686377975784696e-06);
	m (base + 1019.0) = (-3.0936292812664497e-07);
	m (base + 1020.0) = (-5.848903124322874e-09);
	m (base + 1021.0) = 0.0020695527137675534;
	m (base + 1022.0) = 0.00010439512733670668;
	m (base + 1023.0) = (-0.00206583617018172);
	m (base + 1024.0) = (-0.00010423089717066325);
	m (base + 1025.0) = (-3.6725421114415006e-06);
	m (base + 1026.0) = (-2.082266728172003e-07);
	m (base + 1027.0) = 9.87710297642028e-05;
	m (base + 1028.0) = 9.273862659695879e-07;
	m (base + 1029.0) = (-9.87612478219966e-05);
	m (base + 1030.0) = (-9.272781497330176e-07);
	m (base + 1031.0) = (-9.776227466467516e-09);
	m (base + 1032.0) = (-1.1382980073236463e-10);
	m (base + 1033.0) = 2.4115993240519313;
	m (base + 1034.0) = (-0.027870563588728286);
	m (base + 1035.0) = 7.584768681341526e-06;
	m (base + 1036.0) = (-2.0634198004033955e-09);
	m (base + 1037.0) = (-3.020904020647026e-13);
	m (base + 1038.0) = 3.6018434176095296e-13;
	m (base + 1039.0) = (-4.269154474378922e-15);
	m (base + 1040.0) = 0.006106537438585956;
	m (base + 1041.0) = (-8.07027430436921e-05);
	m (base + 1042.0) = (-2.48451308905148e-06);
	m (base + 1043.0) = (-4.667346473738595e-08);
	m (base + 1044.0) = (-4.762089382692643e-10);
	m (base + 1045.0) = 3.287945003066506e-13;
	m (base + 1046.0) = 0.0021775563045456775;
	m (base + 1047.0) = (-0.0008920523082432107);
	m (base + 1048.0) = (-2.7379807746358864e-05);
	m (base + 1049.0) = (-6.5239808101164e-07);
	m (base + 1050.0) = (-2.2164239987814345e-08);
	m (base + 1051.0) = 8.468974219827397e-16;
	m (base + 1052.0) = (-0.00013391494646815697);
	m (base + 1053.0) = (-3.772296788353136e-05);
	m (base + 1054.0) = (-2.1888277034305637e-07);
	m (base + 1055.0) = (-1.4266444719625412e-09);
	m (base + 1056.0) = (-1.0092474909354989e-11);
	m (base + 1057.0) = 2.3837363431685183;
	m (base + 1058.0) = (-0.016973027843725078);
	m (base + 1059.0) = 2.8137638880750123e-06;
	m (base + 1060.0) = (-4.661123716175459e-10);
	m (base + 1061.0) = (-3.489312292576812e-13);
	m (base + 1062.0) = 1.976753568511958e-13;
	m (base + 1063.0) = 0.006023303032773311;
	m (base + 1064.0) = 0.005937489338576889;
	m (base + 1065.0) = (-8.844108594520015e-05);
	m (base + 1066.0) = (-2.6759562457073312e-06);
	m (base + 1067.0) = (-4.905881967248946e-08);
	m (base + 1068.0) = (-4.5396931015675736e-10);
	m (base + 1069.0) = 0.0012574496266415137;
	m (base + 1070.0) = 0.0003085917964983719;
	m (base + 1071.0) = (-0.0009783276982177778);
	m (base + 1072.0) = (-3.021376738914212e-05);
	m (base + 1073.0) = (-7.627689778346299e-07);
	m (base + 1074.0) = (-2.682328535858585e-08);
	m (base + 1075.0) = (-0.0001718582338594698);
	m (base + 1076.0) = (-0.00021002328758199366);
	m (base + 1077.0) = (-3.838827715373941e-05);
	m (base + 1078.0) = (-2.246902969259347e-07);
	m (base + 1079.0) = (-1.4776222213040596e-09);
	m (base + 1080.0) = (-1.0422697883066929e-11);
	m (base + 1081.0) = 2.366766128622412;
	m (base + 1082.0) = (-0.016967401714756775);
	m (base + 1083.0) = 2.812365038622083e-06;
	m (base + 1084.0) = (-4.660294286707918e-10);
	m (base + 1085.0) = (-6.546196368865472e-14);
	m (base + 1086.0) = 7.521317241592541e-14;
	m (base + 1087.0) = 0.011869626329256932;
	m (base + 1088.0) = (-0.011378009224389469);
	m (base + 1089.0) = (-0.00047920110321646804);
	m (base + 1090.0) = (-1.2149650717244513e-05);
	m (base + 1091.0) = (-2.62097646004564e-07);
	m (base + 1092.0) = (-4.2532735469519375e-09);
	m (base + 1093.0) = 0.0005566990999141379;
	m (base + 1094.0) = 0.0010957398467723164;
	m (base + 1095.0) = (-0.0015890853237355322);
	m (base + 1096.0) = (-6.134310308973221e-05);
	m (base + 1097.0) = (-1.9244582515183247e-06);
	m (base + 1098.0) = (-8.605985395580691e-08);
	m (base + 1099.0) = (-0.00042049839588828694);
	m (base + 1100.0) = 0.0004762272074696356;
	m (base + 1101.0) = (-5.533685588752706e-05);
	m (base + 1102.0) = (-3.888600599336391e-07);
	m (base + 1103.0) = (-3.069048923127212e-09);
	m (base + 1104.0) = (-2.6584994165277967e-11);
	m (base + 1105.0) = 2.3498015343277565;
	m (base + 1106.0) = (-0.06383408741078563);
	m (base + 1107.0) = 3.981239489951395e-05;
	m (base + 1108.0) = (-2.4830255869267354e-08);
	m (base + 1109.0) = 1.5227384796262353e-11;
	m (base + 1110.0) = 1.0516283425756844e-13;
	m (base + 1111.0) = 6.182099103468897e-14;
	m (base + 1112.0) = 0.0018119084970283559;
	m (base + 1113.0) = (-0.0008472759343918401);
	m (base + 1114.0) = (-2.7757458791731906e-05);
	m (base + 1115.0) = (-7.601189573027609e-07);
	m (base + 1116.0) = (-1.5327651007012633e-08);
	m (base + 1117.0) = 1.0623008115523414e-11;
	m (base + 1118.0) = 0.00649237529809228;
	m (base + 1119.0) = (-0.002924663403238154);
	m (base + 1120.0) = (-0.00014659020891864415);
	m (base + 1121.0) = (-6.280030018340612e-06);
	m (base + 1122.0) = (-3.955699613670094e-07);
	m (base + 1123.0) = 5.3139458978945786e-17;
	m (base + 1124.0) = 0.00018860171804814253;
	m (base + 1125.0) = (-9.258274663276e-05);
	m (base + 1126.0) = (-8.414886266948047e-07);
	m (base + 1127.0) = (-8.589722673499946e-09);
	m (base + 1128.0) = (-9.665656374752483e-11);
	m (base + 1129.0) = 2.286007234496952;
	m (base + 1130.0) = (-0.08159563383240251);
	m (base + 1131.0) = 6.509050132139754e-05;
	m (base + 1132.0) = (-5.1924681466625075e-08);
	m (base + 1133.0) = 4.2112803558458466e-11;
	m (base + 1134.0) = (-2.8876950430346207e-13);
	m (base + 1135.0) = 0.000936099657290883;
	m (base + 1136.0) = 3.0967129241318944e-05;
	m (base + 1137.0) = (-0.000935262305424112);
	m (base + 1138.0) = (-3.095163640682416e-05);
	m (base + 1139.0) = (-8.36788765807032e-07);
	m (base + 1140.0) = (-1.6055882617552628e-08);
	m (base + 1141.0) = 0.003414446101886467;
	m (base + 1142.0) = 0.00017617788590584328;
	m (base + 1143.0) = (-0.0034060655789761736);
	m (base + 1144.0) = (-0.00017576576610061058);
	m (base + 1145.0) = (-8.227584284588783e-06);
	m (base + 1146.0) = (-5.65040675970175e-07);
	m (base + 1147.0) = 9.516879641036265e-05;
	m (base + 1148.0) = 8.769166534950283e-07;
	m (base + 1149.0) = (-9.515971765472586e-05);
	m (base + 1150.0) = (-8.768180469508529e-07);
	m (base + 1151.0) = (-9.073811122123579e-09);
	m (base + 1152.0) = (-1.0354960799904147e-10);
	m (base + 1153.0) = 2.20447663928301;
	m (base + 1154.0) = (-0.08146560843683505);
	m (base + 1155.0) = 6.493497734358818e-05;
	m (base + 1156.0) = (-5.1759077420955544e-08);
	m (base + 1157.0) = 4.169380805799464e-11;
	m (base + 1158.0) = (-1.9746807938033293e-13);
	m (base + 1159.0) = 5.127658280618119e-14;
	m (base + 1160.0) = 0.0022120407385343294;
	m (base + 1161.0) = (-0.0010332985077175893);
	m (base + 1162.0) = (-3.4459741148712026e-05);
	m (base + 1163.0) = (-9.170804532544972e-07);
	m (base + 1164.0) = (-1.6723827570109083e-08);
	m (base + 1165.0) = 2.6949985645896568e-11;
	m (base + 1166.0) = 0.008936372803659137;
	m (base + 1167.0) = (-0.003988371290699519);
	m (base + 1168.0) = (-0.0002144861960041889);
	m (base + 1169.0) = (-1.1000341590315073e-05);
	m (base + 1170.0) = (-8.35976175554092e-07);
	m (base + 1171.0) = 1.0942174900538393e-15;
	m (base + 1172.0) = 0.00019942643795119966;
	m (base + 1173.0) = (-9.784565007249545e-05);
	m (base + 1174.0) = (-9.141544752449325e-07);
	m (base + 1175.0) = (-9.59103015493178e-09);
	m (base + 1176.0) = (-1.11651383572809e-10);
	m (base + 1177.0) = 2.123075914105938;
	m (base + 1178.0) = (-0.08133589359362678);
	m (base + 1179.0) = 6.4779948612513e-05;
	m (base + 1180.0) = (-5.159455134561863e-08);
	m (base + 1181.0) = 4.1723386699624e-11;
	m (base + 1182.0) = (-2.7563787594724237e-13);
	m (base + 1183.0) = 0.0011433486854457071;
	m (base + 1184.0) = 3.831255042835305e-05;
	m (base + 1185.0) = (-0.0011423474466373896);
	m (base + 1186.0) = (-3.829571012345197e-05);
	m (base + 1187.0) = (-1.0006623092540692e-06);
	m (base + 1188.0) = (-1.741674746737589e-08);
	m (base + 1189.0) = 0.004721679042789413;
	m (base + 1190.0) = 0.0002679850172733903;
	m (base + 1191.0) = (-0.004706178109874488);
	m (base + 1192.0) = (-0.0002671136352268634);
	m (base + 1193.0) = (-1.5085276119593987e-05);
	m (base + 1194.0) = (-1.286989464050031e-06);
	m (base + 1195.0) = 0.0001006569307227696;
	m (base + 1196.0) = 9.53751966627369e-07;
	m (base + 1197.0) = (-0.00010064677607391818);
	m (base + 1198.0) = (-9.536386920733294e-07);
	m (base + 1199.0) = (-1.0148626001363068e-08);
	m (base + 1200.0) = (-1.192950082663597e-10);
	m (base + 1201.0) = 2.04180474890782;
	m (base + 1202.0) = (-0.08120648831457038);
	m (base + 1203.0) = 6.462541299383164e-05;
	m (base + 1204.0) = (-5.143070145515247e-08);
	m (base + 1205.0) = 4.177138025374058e-11;
	m (base + 1206.0) = (-3.578204159320038e-13);
	m (base + 1207.0) = 7.855912101395468e-14;
	m (base + 1208.0) = 0.0027057124349846307;
	m (base + 1209.0) = (-0.0012634127002297433);
	m (base + 1210.0) = (-4.2473050903416205e-05);
	m (base + 1211.0) = (-1.0876170461870998e-06);
	m (base + 1212.0) = (-1.8308001275608892e-08);
	m (base + 1213.0) = 8.118989595212733e-11;
	m (base + 1214.0) = 0.012789759726138534;
	m (base + 1215.0) = (-0.005610874623124316);
	m (base + 1216.0) = (-0.00034079039984344546);
	m (base + 1217.0) = (-2.1338917367234966e-05);
	m (base + 1218.0) = (-2.0739143664743202e-06);
	m (base + 1219.0) = 2.496185766767689e-15;
	m (base + 1220.0) = 0.0002112093055956607;
	m (base + 1221.0) = (-0.00010356977664041405);
	m (base + 1222.0) = (-9.9543277363532e-07);
	m (base + 1223.0) = (-1.0744198924634968e-08);
	m (base + 1224.0) = (-1.288387219939179e-10);
	m (base + 1225.0) = 1.960662834616955;
	m (base + 1226.0) = (-0.08107739161521586);
	m (base + 1227.0) = 6.447136701551334e-05;
	m (base + 1228.0) = (-5.12634770410726e-08);
	m (base + 1229.0) = 3.7371818259278e-11;
	m (base + 1230.0) = 1.2933468559649096e-12;
	m (base + 1231.0) = 0.0013987207589346723;
	m (base + 1232.0) = 4.702585674285886e-05;
	m (base + 1233.0) = (-0.0013975405945935548);
	m (base + 1234.0) = (-4.700743376744957e-05);
	m (base + 1235.0) = (-1.178868973602222e-06);
	m (base + 1236.0) = (-1.971818681849382e-08);
	m (base + 1237.0) = 0.0068146820174790354;
	m (base + 1238.0) = 0.00044989662327076527;
	m (base + 1239.0) = (-0.006781965591446868);
	m (base + 1240.0) = (-0.0004477475126179624);
	m (base + 1241.0) = (-3.133915739600308e-05);
	m (base + 1242.0) = (-3.526210336892194e-06);
	m (base + 1243.0) = 0.00010663322314639545;
	m (base + 1244.0) = 1.0398329528942617e-06;
	m (base + 1245.0) = (-0.0001066218283238228);
	m (base + 1246.0) = (-1.0397024435710858e-06);
	m (base + 1247.0) = (-1.1387269524759724e-08);
	m (base + 1248.0) = (-1.380621137198308e-10);
	m (base + 1249.0) = 1.879649863143945;
	m (base + 1250.0) = (-0.08094860251568498);
	m (base + 1251.0) = 6.431781188080831e-05;
	m (base + 1252.0) = (-5.110092698552762e-08);
	m (base + 1253.0) = 3.714531968324866e-11;
	m (base + 1254.0) = 1.407149959788455e-12;
	m (base + 1255.0) = (-4.185237226228544e-15);
	m (base + 1256.0) = (-0.0024586270800887786);
	m (base + 1257.0) = (-3.4812498986858622e-06);
	m (base + 1258.0) = (-5.549484313738102e-09);
	m (base + 1259.0) = (-5.679617732300641e-12);
	m (base + 1260.0) = (-3.2402069033141e-13);
	m (base + 1261.0) = (-1.936818760928105e-15);
	m (base + 1262.0) = (-0.004496391384910434);
	m (base + 1263.0) = (-1.8801335838453396e-05);
	m (base + 1264.0) = (-6.508231054969811e-08);
	m (base + 1265.0) = (-2.5509919882676257e-10);
	m (base + 1266.0) = (-9.492534310500462e-13);
	m (base + 1267.0) = 1.6943911551603463e-15;
	m (base + 1268.0) = 0.0013975725806240956;
	m (base + 1269.0) = (-2.472956999119673e-07);
	m (base + 1270.0) = (-1.1674713311257337e-10);
	m (base + 1271.0) = 6.516342633633007e-13;
	m (base + 1272.0) = (-2.9096369654716917e-13);
	m (base + 1273.0) = 1.7987655273777603;
	m (base + 1274.0) = (-0.003835356675457244);
	m (base + 1275.0) = 1.4450123059960736e-07;
	m (base + 1276.0) = (-7.892220695760642e-12);
	m (base + 1277.0) = 2.8160152036354737e-12;
	m (base + 1278.0) = (-1.1166689532369628e-12);
	m (base + 1279.0) = (-0.002462108030781985);
	m (base + 1280.0) = 0.0012127684276008685;
	m (base + 1281.0) = 1.0706398681796183e-05;
	m (base + 1282.0) = (-1.6952756909521963e-06);
	m (base + 1283.0) = 3.764779772644591e-07;
	m (base + 1284.0) = 3.960644899557947e-08;
	m (base + 1285.0) = (-0.004515234531834418);
	m (base + 1286.0) = 0.005285337317625394;
	m (base + 1287.0) = (-0.0014117782849671497);
	m (base + 1288.0) = (-5.003299712140238e-05);
	m (base + 1289.0) = (-5.539000858220596e-07);
	m (base + 1290.0) = 2.450856170369287e-08;
	m (base + 1291.0) = 0.0013973281879382249;
	m (base + 1292.0) = 0.001101954266334347;
	m (base + 1293.0) = (-0.0008503709903315207);
	m (base + 1294.0) = (-2.3418470578250447e-05);
	m (base + 1295.0) = (-7.216023767666635e-07);
	m (base + 1296.0) = (-2.6559952641756745e-08);
	m (base + 1297.0) = 1.7949303311263782;
	m (base + 1298.0) = (-0.03528524237962108);
	m (base + 1299.0) = 1.223094657856714e-05;
	m (base + 1300.0) = (-4.2400244991286345e-09);
	m (base + 1301.0) = 1.7348303499580894e-12;
	m (base + 1302.0) = (-4.4037348596421864e-14);
	m (base + 1303.0) = (-0.0012399123958980994);
	m (base + 1304.0) = 0.0012307994714969722;
	m (base + 1305.0) = 8.27539474676535e-06;
	m (base + 1306.0) = 2.1314293965573964e-07;
	m (base + 1307.0) = 5.73745358492633e-07;
	m (base + 1308.0) = 5.0640367388141615e-08;
	m (base + 1309.0) = (-0.0006922378878575782);
	m (base + 1310.0) = 0.0023095888116484867;
	m (base + 1311.0) = (-0.001564955622108885);
	m (base + 1312.0) = (-5.199789218308334e-05);
	m (base + 1313.0) = (-4.3157073047698865e-07);
	m (base + 1314.0) = 3.416043148905246e-08;
	m (base + 1315.0) = 0.0016247448311485977;
	m (base + 1316.0) = (-0.000672062410439903);
	m (base + 1317.0) = (-0.0009252215220080504);
	m (base + 1318.0) = (-2.6574212903759255e-05);
	m (base + 1319.0) = (-8.537454520281775e-07);
	m (base + 1320.0) = (-3.2939745775899475e-08);
	m (base + 1321.0) = 1.7596573154549995;
	m (base + 1322.0) = (-0.03526079319989124);
	m (base + 1323.0) = 1.221823600808267e-05;
	m (base + 1324.0) = (-4.232405006708053e-09);
	m (base + 1325.0) = (-4.835099191604312e-13);
	m (base + 1326.0) = 8.959474480384463e-13;
	m (base + 1327.0) = (-1.324274965673524e-12);
	m (base + 1328.0) = (-4.842345653400691e-05);
	m (base + 1329.0) = 1.3496352503593336e-05;
	m (base + 1330.0) = 3.248256610186187e-06;
	m (base + 1331.0) = 9.089180634359146e-07;
	m (base + 1332.0) = 7.20480252819181e-08;
	m (base + 1333.0) = (-9.181186626933124e-13);
	m (base + 1334.0) = 0.0038469038358133617;
	m (base + 1335.0) = (-0.001807977709369411);
	m (base + 1336.0) = (-5.73638354952616e-05);
	m (base + 1337.0) = (-2.873134123151349e-07);
	m (base + 1338.0) = 4.9786422170426327e-08;
	m (base + 1339.0) = 8.766696136391916e-13;
	m (base + 1340.0) = 0.0022602834488935747;
	m (base + 1341.0) = (-0.0010601068591927435);
	m (base + 1342.0) = (-3.258883355247439e-05);
	m (base + 1343.0) = (-1.1198464165113403e-06);
	m (base + 1344.0) = (-4.6643037857440426e-08);
	m (base + 1345.0) = 1.7244087362591192;
	m (base + 1346.0) = (-0.03609276905849677);
	m (base + 1347.0) = 1.2806050786833193e-05;
	m (base + 1348.0) = (-4.542724829539182e-09);
	m (base + 1349.0) = 4.559147817687155e-13;
	m (base + 1350.0) = 4.743387877298499e-13;
	m (base + 1351.0) = (-3.069788288103485e-05);
	m (base + 1352.0) = (-7.689858489788681e-06);
	m (base + 1353.0) = 2.9414931705782577e-05;
	m (base + 1354.0) = 7.614898055379001e-06;
	m (base + 1355.0) = 1.267907232395224e-06;
	m (base + 1356.0) = 9.000276381742052e-08;
	m (base + 1357.0) = 0.0019813247631196226;
	m (base + 1358.0) = 5.7956714778984765e-05;
	m (base + 1359.0) = (-0.0019812951677080433);
	m (base + 1360.0) = (-5.800895665206225e-05);
	m (base + 1361.0) = (-3.7929334145584756e-08);
	m (base + 1362.0) = 6.057498436485783e-08;
	m (base + 1363.0) = 0.0011664212678299556;
	m (base + 1364.0) = 3.759047892487697e-05;
	m (base + 1365.0) = (-0.0011650586581749254);
	m (base + 1366.0) = (-3.754211134200944e-05);
	m (base + 1367.0) = (-1.3515885299917884e-06);
	m (base + 1368.0) = (-5.938748680281286e-08);
	m (base + 1369.0) = 1.6883287687096094;
	m (base + 1370.0) = (-0.03606717058092785);
	m (base + 1371.0) = 1.2792429309950008e-05;
	m (base + 1372.0) = (-4.536223482372851e-09);
	m (base + 1373.0) = 3.896510269396783e-13;
	m (base + 1374.0) = 5.001103287337729e-13;
	m (base + 1375.0) = (-1.90213872484999e-12);
	m (base + 1376.0) = (-0.00019146461690998178);
	m (base + 1377.0) = 6.076686504275447e-05;
	m (base + 1378.0) = 1.3599129176145471e-05;
	m (base + 1379.0) = 1.716300679797598e-06;
	m (base + 1380.0) = 1.1151471728273879e-07;
	m (base + 1381.0) = (-6.452217232721935e-13);
	m (base + 1382.0) = 0.004536839222685406;
	m (base + 1383.0) = (-0.002154943730956383);
	m (base + 1384.0) = (-5.754966450827625e-05);
	m (base + 1385.0) = 2.6587498860045713e-07;
	m (base + 1386.0) = 6.963914309237267e-08;
	m (base + 1387.0) = 1.589180610023222e-12;
	m (base + 1388.0) = 0.0027613990939319827;
	m (base + 1389.0) = (-0.0012863881003663232);
	m (base + 1390.0) = (-4.3552390878194475e-05);
	m (base + 1391.0) = (-1.6464423381915657e-06);
	m (base + 1392.0) = (-7.654738074235356e-08);
	m (base + 1393.0) = 1.6522743860226528;
	m (base + 1394.0) = (-0.03604159932702329);
	m (base + 1395.0) = 1.2778827875257778e-05;
	m (base + 1396.0) = (-4.532104613774348e-09);
	m (base + 1397.0) = 3.324731371332145e-12;
	m (base + 1398.0) = (-7.683720473067651e-13);
	m (base + 1399.0) = (-0.00011527080959846005);
	m (base + 1400.0) = (-2.1710412939134093e-05);
	m (base + 1401.0) = 0.0001129768773472905;
	m (base + 1402.0) = 2.15948952959026e-05;
	m (base + 1403.0) = 2.271589017859867e-06;
	m (base + 1404.0) = 1.3785844918562622e-07;
	m (base + 1405.0) = 0.0023246813409598392;
	m (base + 1406.0) = 5.571453372084064e-05;
	m (base + 1407.0) = (-0.002325300879036239);
	m (base + 1408.0) = (-5.57862398311581e-05);
	m (base + 1409.0) = 6.15500193558082e-07;
	m (base + 1410.0) = 7.574367377284714e-08;
	m (base + 1411.0) = 0.00142973561508558;
	m (base + 1412.0) = 5.0996937676679776e-05;
	m (base + 1413.0) = (-0.0014276889719338067);
	m (base + 1414.0) = (-5.091738521713763e-05);
	m (base + 1415.0) = (-2.0261784371026665e-06);
	m (base + 1416.0) = (-1.0001488836192767e-07);
	m (base + 1417.0) = 1.616245560993961;
	m (base + 1418.0) = (-0.03601605525801101);
	m (base + 1419.0) = 1.2765244686998001e-05;
	m (base + 1420.0) = (-4.524580941777407e-09);
	m (base + 1421.0) = 1.828860705602548e-12;
	m (base + 1422.0) = (-8.412754461031792e-14);
	m (base + 1423.0) = 1.5267734992940873e-15;
	m (base + 1424.0) = 0.0033640389201465204;
	m (base + 1425.0) = 2.106213329846849e-05;
	m (base + 1426.0) = 1.1581747280439358e-06;
	m (base + 1427.0) = 3.55247227986321e-08;
	m (base + 1428.0) = 6.27812101377247e-10;
	m (base + 1429.0) = 7.967476504944226e-15;
	m (base + 1430.0) = (-0.0017195526758356965);
	m (base + 1431.0) = (-0.0002718603752820001);
	m (base + 1432.0) = (-1.898413146571177e-06);
	m (base + 1433.0) = 1.1890142425173416e-08;
	m (base + 1434.0) = 3.0692570913448563e-10;
	m (base + 1435.0) = 2.6385144069607236e-15;
	m (base + 1436.0) = (-0.02318021963193682);
	m (base + 1437.0) = (-0.00017411591195755322);
	m (base + 1438.0) = (-2.1680211274179196e-06);
	m (base + 1439.0) = (-3.032617933410466e-08);
	m (base + 1440.0) = (-4.751059718675516e-10);
	m (base + 1441.0) = 1.5802422664578017;
	m (base + 1442.0) = (-0.011896463574515164);
	m (base + 1443.0) = 1.3932418200353288e-06;
	m (base + 1444.0) = (-1.628538423774688e-10);
	m (base + 1445.0) = (-5.415341754714061e-13);
	m (base + 1446.0) = 2.8887339490705276e-13;
	m (base + 1447.0) = 0.003386292673296906;
	m (base + 1448.0) = 0.0013991537798282907;
	m (base + 1449.0) = (-0.0015684035051683088);
	m (base + 1450.0) = 1.2234641834357547e-05;
	m (base + 1451.0) = (-6.462157319256337e-07);
	m (base + 1452.0) = 4.6469238336581837e-08;
	m (base + 1453.0) = (-0.0019932976995060956);
	m (base + 1454.0) = 0.004393970340151484;
	m (base + 1455.0) = (-0.0016449135332042234);
	m (base + 1456.0) = (-2.8136642698279277e-05);
	m (base + 1457.0) = 5.682072617832826e-07;
	m (base + 1458.0) = 3.170078205488472e-08;
	m (base + 1459.0) = (-0.02335652993031227);
	m (base + 1460.0) = 0.012144060657798801;
	m (base + 1461.0) = (-0.0002396782167462717);
	m (base + 1462.0) = 3.501287818829447e-06;
	m (base + 1463.0) = (-5.744999032808518e-08);
	m (base + 1464.0) = 9.543762763759554e-10;
	m (base + 1465.0) = 1.5683471986720867;
	m (base + 1466.0) = 0.07091282003186168;
	m (base + 1467.0) = 4.950979471186636e-05;
	m (base + 1468.0) = 3.4567196584364805e-08;
	m (base + 1469.0) = 2.365547302754499e-11;
	m (base + 1470.0) = 1.6979326263513323e-13;
	m (base + 1471.0) = 0.0032286778432486342;
	m (base + 1472.0) = (-0.0017033018996295353);
	m (base + 1473.0) = (-0.001535112223502192);
	m (base + 1474.0) = 1.0110597358440704e-05;
	m (base + 1475.0) = (-4.141643292498082e-07);
	m (base + 1476.0) = 3.984735638163316e-08;
	m (base + 1477.0) = 0.0007282223729019625;
	m (base + 1478.0) = 0.001022164662491638;
	m (base + 1479.0) = (-0.0017255971194819481);
	m (base + 1480.0) = (-2.55476020056237e-05);
	m (base + 1481.0) = 7.273408658189622e-07;
	m (base + 1482.0) = 3.034541208997727e-08;
	m (base + 1483.0) = (-0.011448702697055658);
	m (base + 1484.0) = 0.011674983058526493;
	m (base + 1485.0) = (-0.0002295095102440908);
	m (base + 1486.0) = 3.280974665773461e-06;
	m (base + 1487.0) = (-5.268314461377413e-08);
	m (base + 1488.0) = 8.572597009910128e-10;
	m (base + 1489.0) = 1.6393095630896872;
	m (base + 1490.0) = 0.07101194341828637;
	m (base + 1491.0) = 4.961364036788995e-05;
	m (base + 1492.0) = 3.466220070678127e-08;
	m (base + 1493.0) = 2.5637543338853644e-11;
	m (base + 1494.0) = (-5.915516840867028e-13);
	m (base + 1495.0) = 1.4281260635878867e-12;
	m (base + 1496.0) = 0.0042666626513042025;
	m (base + 1497.0) = (-0.002162643459415373);
	m (base + 1498.0) = 1.5212163637360477e-05;
	m (base + 1499.0) = (-4.3998173681238866e-07);
	m (base + 1500.0) = 8.183617949857394e-08;
	m (base + 1501.0) = 9.072239487428746e-13;
	m (base + 1502.0) = 0.005297778602208439;
	m (base + 1503.0) = (-0.002579861825982816);
	m (base + 1504.0) = (-3.840574660960039e-05);
	m (base + 1505.0) = 1.8139753839998757e-06;
	m (base + 1506.0) = 6.664895936315267e-08;
	m (base + 1507.0) = 2.007050667156285e-14;
	m (base + 1508.0) = 0.0006110037812584038;
	m (base + 1509.0) = (-0.0003157051763210569);
	m (base + 1510.0) = 5.293456409960376e-06;
	m (base + 1511.0) = (-9.965464727428594e-08);
	m (base + 1512.0) = 1.8851838332278455e-09;
	m (base + 1513.0) = 1.710371154835592;
	m (base + 1514.0) = 0.08519096418691782;
	m (base + 1515.0) = 7.135457625248977e-05;
	m (base + 1516.0) = 5.976412407656368e-08;
	m (base + 1517.0) = 5.1467153045522866e-11;
	m (base + 1518.0) = (-5.05703606896889e-13);
	m (base + 1519.0) = 0.002118873211379237;
	m (base + 1520.0) = (-1.4338726320497043e-05);
	m (base + 1521.0) = (-0.002118828513114185);
	m (base + 1522.0) = 1.4260462230679826e-05;
	m (base + 1523.0) = (-3.091219403230287e-08);
	m (base + 1524.0) = 6.447942425727994e-08;
	m (base + 1525.0) = 0.0026813916552301284;
	m (base + 1526.0) = 3.0426690509761847e-05;
	m (base + 1527.0) = (-0.002683528427489571);
	m (base + 1528.0) = (-3.049163592903635e-05);
	m (base + 1529.0) = 2.1492975753795306e-06;
	m (base + 1530.0) = 5.2421494040084155e-08;
	m (base + 1531.0) = 0.0003004942919018239;
	m (base + 1532.0) = (-4.915397334091142e-06);
	m (base + 1533.0) = (-0.0003004038849628195);
	m (base + 1534.0) = 4.913563779229414e-06;
	m (base + 1535.0) = (-9.024152085099534e-08);
	m (base + 1536.0) = 1.6681525221833554e-09;
	m (base + 1537.0) = 1.7956335334138467;
	m (base + 1538.0) = 0.08533385283526483;
	m (base + 1539.0) = 7.153417228400894e-05;
	m (base + 1540.0) = 5.996733951726655e-08;
	m (base + 1541.0) = 4.900792594904708e-11;
	m (base + 1542.0) = 5.111610700318069e-13;
	m (base + 1543.0) = 6.294788908872695e-13;
	m (base + 1544.0) = 0.003223028131960107;
	m (base + 1545.0) = (-0.0015907052198468085);
	m (base + 1546.0) = 9.911691727548854e-06;
	m (base + 1547.0) = 1.6985922329847112e-07;
	m (base + 1548.0) = 2.4852994921526685e-08;
	m (base + 1549.0) = 7.501345464927534e-13;
	m (base + 1550.0) = 0.004186161370182846;
	m (base + 1551.0) = (-0.0021164436147674956);
	m (base + 1552.0) = (-1.434381859099064e-05);
	m (base + 1553.0) = 1.415678237535616e-06;
	m (base + 1554.0) = 1.7906947961613217e-08;
	m (base + 1555.0) = 6.636076237132027e-15;
	m (base + 1556.0) = 0.001177978799473458;
	m (base + 1557.0) = (-0.00021933092200918453);
	m (base + 1558.0) = 3.065572117672011e-06;
	m (base + 1559.0) = (-4.812464613841156e-08);
	m (base + 1560.0) = 7.664970134819166e-10;
	m (base + 1561.0) = 1.881038980438252;
	m (base + 1562.0) = 0.07482970490624112;
	m (base + 1563.0) = 5.496100941880794e-05;
	m (base + 1564.0) = 4.036769030854422e-08;
	m (base + 1565.0) = 2.9771155101738187e-11;
	m (base + 1566.0) = (-1.2394632848199414e-14);
	m (base + 1567.0) = 0.0016424293166788168;
	m (base + 1568.0) = 7.215637955860501e-05;
	m (base + 1569.0) = (-0.0015597024673433125);
	m (base + 1570.0) = 1.083518905974199e-05;
	m (base + 1571.0) = 2.9406724995893385e-07;
	m (base + 1572.0) = 1.718446044152496e-08;
	m (base + 1573.0) = 0.002056807522821181;
	m (base + 1574.0) = (-8.400518168760491e-05);
	m (base + 1575.0) = (-0.002150801875671503);
	m (base + 1576.0) = (-8.507731033861048e-06);
	m (base + 1577.0) = 1.5056018967280237e-06;
	m (base + 1578.0) = 8.11360202533937e-09;
	m (base + 1579.0) = 0.0009616660914404124;
	m (base + 1580.0) = 0.0007483250048447927;
	m (base + 1581.0) = (-0.00021041528935166758);
	m (base + 1582.0) = 2.880695372993208e-06;
	m (base + 1583.0) = (-4.429667954825272e-08);
	m (base + 1584.0) = 6.92032885572383e-10;
	m (base + 1585.0) = 1.9559236867513636;
	m (base + 1586.0) = 0.07493974814711578;
	m (base + 1587.0) = 5.508229114039153e-05;
	m (base + 1588.0) = 4.0486172910232224e-08;
	m (base + 1589.0) = 3.0253290706200826e-11;
	m (base + 1590.0) = (-1.622905885886443e-13);
	m (base + 1591.0) = 0.00016602617230305127;
	m (base + 1592.0) = (-4.2629943362356007e-05);
	m (base + 1593.0) = (-0.0001236433637928618);
	m (base + 1594.0) = 2.4410026133099577e-07;
	m (base + 1595.0) = 3.0176320267843364e-09;
	m (base + 1596.0) = 1.6952738600281317e-11;
	m (base + 1597.0) = (-0.0001849918395623985);
	m (base + 1598.0) = 0.00035818163631759167;
	m (base + 1599.0) = (-0.00017314824047281652);
	m (base + 1600.0) = (-5.167272224669861e-08);
	m (base + 1601.0) = 1.0115006340482638e-08;
	m (base + 1602.0) = 1.4194168127793643e-12;
	m (base + 1603.0) = 0.0015024084688373218;
	m (base + 1604.0) = (-0.0014937246110728341);
	m (base + 1605.0) = (-8.708036126801492e-06);
	m (base + 1606.0) = 2.425390549852164e-08;
	m (base + 1607.0) = (-7.563837487195797e-11);
	m (base + 1608.0) = 9.423448410291229e-14;
	m (base + 1609.0) = 2.030918541609706;
	m (base + 1610.0) = 0.019784759587018155;
	m (base + 1611.0) = 3.836451433620264e-06;
	m (base + 1612.0) = 7.450878657042277e-10;
	m (base + 1613.0) = (-1.068943715731668e-12);
	m (base + 1614.0) = 4.501854134337548e-13;
	m (base + 1615.0) = 1.152964876349749e-12;
	m (base + 1616.0) = 0.003887199477152055;
	m (base + 1617.0) = (-0.0019800625927583236);
	m (base + 1618.0) = 1.6574274431650084e-05;
	m (base + 1619.0) = 8.128834872869734e-07;
	m (base + 1620.0) = 8.540415816456518e-09;
	m (base + 1621.0) = 1.876164588271445e-12;
	m (base + 1622.0) = 0.005564608222619038;
	m (base + 1623.0) = (-0.0027913035402324987);
	m (base + 1624.0) = (-7.3086253799077e-07);
	m (base + 1625.0) = 2.640852402018892e-06;
	m (base + 1626.0) = (-1.1650193707037943e-08);
	m (base + 1627.0) = 2.514712071390035e-15;
	m (base + 1628.0) = 0.00027223435746948803;
	m (base + 1629.0) = (-0.00013913988472653374);
	m (base + 1630.0) = 1.5491163739329027e-06;
	m (base + 1631.0) = (-1.9376050566809984e-08);
	m (base + 1632.0) = 2.4814622571341174e-10;
	m (base + 1633.0) = 2.0507071383926236;
	m (base + 1634.0) = 0.07944665005269749;
	m (base + 1635.0) = 6.184935301450944e-05;
	m (base + 1636.0) = 4.814941864922071e-08;
	m (base + 1637.0) = 3.8008485970057004e-11;
	m (base + 1638.0) = (-1.6277720118634205e-13);
	m (base + 1639.0) = 0.0019245325837680943;
	m (base + 1640.0) = (-1.9908806506340566e-05);
	m (base + 1641.0) = (-0.0019253771547690097);
	m (base + 1642.0) = 1.9903367156165604e-05;
	m (base + 1643.0) = 8.549549153178953e-07;
	m (base + 1644.0) = (-4.943549268281615e-09);
	m (base + 1645.0) = 0.0027752030237855286;
	m (base + 1646.0) = (-9.686544960588878e-06);
	m (base + 1647.0) = (-0.0027777676349488205);
	m (base + 1648.0) = 9.703180741021018e-06;
	m (base + 1649.0) = 2.5817633661056223e-06;
	m (base + 1650.0) = (-3.378630235964719e-08);
	m (base + 1651.0) = 0.00013462446121531905;
	m (base + 1652.0) = (-1.4743265478857164e-06);
	m (base + 1653.0) = (-0.000134606310312581);
	m (base + 1654.0) = 1.4740823285662534e-06;
	m (base + 1655.0) = (-1.813529503348658e-08);
	m (base + 1656.0) = 2.286125033893205e-10;
	m (base + 1657.0) = 2.1302156859855925;
	m (base + 1658.0) = 0.07957049335824647;
	m (base + 1659.0) = 6.19940269224869e-05;
	m (base + 1660.0) = 4.8301728538800745e-08;
	m (base + 1661.0) = 3.5996041509163466e-11;
	m (base + 1662.0) = 6.028447416979543e-13;
	m (base + 1663.0) = 8.50502394206254e-13;
	m (base + 1664.0) = 0.0036217419438784285;
	m (base + 1665.0) = (-0.0018605868943845066);
	m (base + 1666.0) = 2.326706075023563e-05;
	m (base + 1667.0) = 8.292899239801375e-07;
	m (base + 1668.0) = (-1.6438342761317512e-08);
	m (base + 1669.0) = 1.4186321388443002e-12;
	m (base + 1670.0) = 0.0053698548949544156;
	m (base + 1671.0) = (-0.0027335055980597764);
	m (base + 1672.0) = 1.968126021055279e-05;
	m (base + 1673.0) = 2.4112687308499696e-06;
	m (base + 1674.0) = (-5.288483443180579e-08);
	m (base + 1675.0) = 6.400045424181933e-16;
	m (base + 1676.0) = 0.0002550984863638868;
	m (base + 1677.0) = (-0.00013029058884377344);
	m (base + 1678.0) = 1.403816917751836e-06;
	m (base + 1679.0) = (-1.6992155039886597e-08);
	m (base + 1680.0) = 2.1084329369821628e-10;
	m (base + 1681.0) = 2.2098482217090907;
	m (base + 1682.0) = 0.07969462646420736;
	m (base + 1683.0) = 6.213915401917936e-05;
	m (base + 1684.0) = 4.845072097234982e-08;
	m (base + 1685.0) = 3.785164940458102e-11;
	m (base + 1686.0) = 2.244253487570405e-14;
	m (base + 1687.0) = 0.0017852349624744594;
	m (base + 1688.0) = (-2.639579801465709e-05);
	m (base + 1689.0) = (-0.001785974520748342);
	m (base + 1690.0) = 2.641468994213743e-05;
	m (base + 1691.0) = 7.459420061032629e-07;
	m (base + 1692.0) = (-2.527508246919032e-08);
	m (base + 1693.0) = 0.0026583889420747292;
	m (base + 1694.0) = (-2.8732039252380272e-05);
	m (base + 1695.0) = (-0.002660523345348174);
	m (base + 1696.0) = 2.8789046055584824e-05;
	m (base + 1697.0) = 2.1447909291766824e-06;
	m (base + 1698.0) = (-6.739351500124748e-08);
	m (base + 1699.0) = 0.00012619493312780302;
	m (base + 1700.0) = (-1.338155152131939e-06);
	m (base + 1701.0) = (-0.0001261789824061181);
	m (base + 1702.0) = 1.3379474808731588e-06;
	m (base + 1703.0) = (-1.593783286335649e-08);
	m (base + 1704.0) = 1.9478316598139948e-10;
	m (base + 1705.0) = 2.289605035815913;
	m (base + 1706.0) = 0.07981905027584976;
	m (base + 1707.0) = 6.228473369105472e-05;
	m (base + 1708.0) = 4.860195597819962e-08;
	m (base + 1709.0) = 3.8163013157352695e-11;
	m (base + 1710.0) = (-3.854870331793653e-14);
	m (base + 1711.0) = 3.6291195742998994e-13;
	m (base + 1712.0) = 0.003283999911131733;
	m (base + 1713.0) = (-0.0017025077253498752);
	m (base + 1714.0) = 2.914231366004933e-05;
	m (base + 1715.0) = 6.183350655989945e-07;
	m (base + 1716.0) = (-3.109380132535756e-08);
	m (base + 1717.0) = 5.318807460436004e-13;
	m (base + 1718.0) = 0.004963950162959162;
	m (base + 1719.0) = (-0.0025619617219980167);
	m (base + 1720.0) = 3.668899530378596e-05;
	m (base + 1721.0) = 1.8055565158057033e-06;
	m (base + 1722.0) = (-7.644680155817772e-08);
	m (base + 1723.0) = 3.3337861551213654e-16;
	m (base + 1724.0) = 0.0002395299366240852;
	m (base + 1725.0) = (-0.00012225881901395448);
	m (base + 1726.0) = 1.2761352775758663e-06;
	m (base + 1727.0) = (-1.4963766160392593e-08);
	m (base + 1728.0) = 1.800464112790191e-10;
	m (base + 1729.0) = 2.369486419465536;
	m (base + 1730.0) = 0.0799437657014794;
	m (base + 1731.0) = 6.243076862596309e-05;
	m (base + 1732.0) = 4.875317527753342e-08;
	m (base + 1733.0) = 3.918392552106395e-11;
	m (base + 1734.0) = (-3.512685240101752e-13);
	m (base + 1735.0) = 0.0016112217408602138;
	m (base + 1736.0) = (-3.127076012647361e-05);
	m (base + 1737.0) = (-0.0016116818800157844);
	m (base + 1738.0) = 3.130308568073333e-05;
	m (base + 1739.0) = 4.616917300303293e-07;
	m (base + 1740.0) = (-3.387803666686349e-08);
	m (base + 1741.0) = 0.002440406546123647;
	m (base + 1742.0) = (-4.3066343778385124e-05);
	m (base + 1743.0) = (-0.0024418261790251417);
	m (base + 1744.0) = 4.3144733867491934e-05;
	m (base + 1745.0) = 1.421132027030906e-06;
	m (base + 1746.0) = (-7.988918876911116e-08);
	m (base + 1747.0) = 0.00011853246916831032;
	m (base + 1748.0) = (-1.2182505538067747e-06);
	m (base + 1749.0) = (-0.00011851839513923342);
	m (base + 1750.0) = 1.2180730542839594e-06;
	m (base + 1751.0) = (-1.406329853237387e-08);
	m (base + 1752.0) = 1.667709557749812e-10;
	m (base + 1753.0) = 2.4494926647276425;
	m (base + 1754.0) = 0.08006877365328512;
	m (base + 1755.0) = 6.257725910006053e-05;
	m (base + 1756.0) = 4.890840619788464e-08;
	m (base + 1757.0) = 3.674429777449938e-11;
	m (base + 1758.0) = 5.376202350951826e-13;
	m (base + 1759.0) = (-3.0952887822288666e-15);
	m (base + 1760.0) = 0.0019386379114889021;
	m (base + 1761.0) = (-0.0005091864460421572);
	m (base + 1762.0) = 6.3909624941624465e-06;
	m (base + 1763.0) = 3.293356289044618e-08;
	m (base + 1764.0) = (-2.233962241902947e-09);
	m (base + 1765.0) = (-1.4630047932666368e-14);
	m (base + 1766.0) = 0.0006239148285249567;
	m (base + 1767.0) = (-0.0007744154466849504);
	m (base + 1768.0) = 9.355488422739158e-06;
	m (base + 1769.0) = 1.1529604805616145e-07;
	m (base + 1770.0) = (-5.167074980668858e-09);
	m (base + 1771.0) = (-6.977925182116707e-16);
	m (base + 1772.0) = 0.006706623753334851;
	m (base + 1773.0) = (-3.862456386485516e-05);
	m (base + 1774.0) = 2.2662649598770532e-07;
	m (base + 1775.0) = (-1.4947329340583415e-09);
	m (base + 1776.0) = 1.0446789351137892e-11;
	m (base + 1777.0) = 2.529624064585715;
	m (base + 1778.0) = 0.04648635187438481;
	m (base + 1779.0) = 2.1076649339064465e-05;
	m (base + 1780.0) = 9.55515185370927e-09;
	m (base + 1781.0) = 5.47880310758965e-12;
	m (base + 1782.0) = (-4.822813972129244e-13);
	m (base + 1783.0) = 0.001435868546535123;
	m (base + 1784.0) = 0.00045776968599609686;
	m (base + 1785.0) = (-0.0006068263608763348);
	m (base + 1786.0) = 9.319421737096588e-06;
	m (base + 1787.0) = 9.752658161073881e-08;
	m (base + 1788.0) = (-6.84085763768917e-09);
	m (base + 1789.0) = (-0.00014103421328162528);
	m (base + 1790.0) = 0.002234105801874035;
	m (base + 1791.0) = (-0.0011184079775751275);
	m (base + 1792.0) = 1.7959052292618395e-05;
	m (base + 1793.0) = 2.0130627540317374e-07;
	m (base + 1794.0) = (-1.3752570533153354e-08);
	m (base + 1795.0) = 0.006668219803201397;
	m (base + 1796.0) = (-0.003333913463510287);
	m (base + 1797.0) = (-9.816095261601396e-08);
	m (base + 1798.0) = (-2.892239216560934e-11);
	m (base + 1799.0) = (-2.0288447761979288e-13);
	m (base + 1800.0) = 9.63518904360627e-14;
	m (base + 1801.0) = 2.576131479202434;
	m (base + 1802.0) = 0.0257032335038269;
	m (base + 1803.0) = 6.440643238129494e-06;
	m (base + 1804.0) = 1.6125358065057155e-09;
	m (base + 1805.0) = 1.874566554249147e-12;
	m (base + 1806.0) = (-5.810914426192364e-13);
	m (base + 1807.0) = 0.0012962219791043997;
	m (base + 1808.0) = (-0.0007275688633166865);
	m (base + 1809.0) = (-0.0005783513530879369);
	m (base + 1810.0) = 9.64137556655687e-06;
	m (base + 1811.0) = 6.326369662424475e-08;
	m (base + 1812.0) = (-6.40201022902202e-09);
	m (base + 1813.0) = 0.0009928102170009918;
	m (base + 1814.0) = 5.1903476205927075e-05;
	m (base + 1815.0) = (-0.001063460522508383);
	m (base + 1816.0) = 1.8627264967163468e-05;
	m (base + 1817.0) = 1.3243478280707976e-07;
	m (base + 1818.0) = (-1.2870547629372836e-08);
	m (base + 1819.0) = 0.0033342081497109675;
	m (base + 1820.0) = (-0.0033341098725247695);
	m (base + 1821.0) = (-9.824812198241312e-08);
	m (base + 1822.0) = (-2.8961918780633888e-11);
	m (base + 1823.0) = (-1.875380157612642e-13);
	m (base + 1824.0) = 8.639030566645802e-14;
	m (base + 1825.0) = 2.6018411549633287;
	m (base + 1826.0) = 0.02571611963263555;
	m (base + 1827.0) = 6.445486328184725e-06;
	m (base + 1828.0) = 1.616472235659737e-09;
	m (base + 1829.0) = (-5.385883823726285e-13);
	m (base + 1830.0) = 3.417760563646706e-13;
	m (base + 1831.0) = (-4.041685605984946e-13);
	m (base + 1832.0) = 0.0020673152286871574;
	m (base + 1833.0) = (-0.001088790114285618);
	m (base + 1834.0) = 2.7448952340548905e-05;
	m (base + 1835.0) = 1.2134249077369298e-07;
	m (base + 1836.0) = (-3.16008558720176e-08);
	m (base + 1837.0) = (-8.262106276912817e-13);
	m (base + 1838.0) = 0.003779419604252239;
	m (base + 1839.0) = (-0.0019965278927415384);
	m (base + 1840.0) = 5.3131898263939756e-05;
	m (base + 1841.0) = 2.646024993608837e-07;
	m (base + 1842.0) = (-6.35231832765225e-08);
	m (base + 1843.0) = 9.716701396736264e-17;
	m (base + 1844.0) = 3.9028830866341085e-07;
	m (base + 1845.0) = (-1.9498175281393404e-07);
	m (base + 1846.0) = (-8.034415671175974e-11);
	m (base + 1847.0) = (-1.113049177260064e-12);
	m (base + 1848.0) = 4.3385098898605595e-13;
	m (base + 1849.0) = 2.62756372169856;
	m (base + 1850.0) = 0.036229710653967025;
	m (base + 1851.0) = 1.2789857041122711e-05;
	m (base + 1852.0) = 4.516802521102603e-09;
	m (base + 1853.0) = (-3.0596663217573666e-13);
	m (base + 1854.0) = 7.45905459072197e-13;
	m (base + 1855.0) = 0.0010060638079352313;
	m (base + 1856.0) = (-2.7590715758695882e-05);
	m (base + 1857.0) = (-0.0010060312430788438);
	m (base + 1858.0) = 2.762137364305751e-05;
	m (base + 1859.0) = (-3.688932655685579e-08);
	m (base + 1860.0) = (-2.6333868175274225e-08);
	m (base + 1861.0) = 0.0018362246881596005;
	m (base + 1862.0) = (-5.3499569746056144e-05);
	m (base + 1863.0) = (-0.0018361798832874545);
	m (base + 1864.0) = 5.3561202594933286e-05;
	m (base + 1865.0) = (-5.3476314415942586e-08);
	m (base + 1866.0) = (-5.296229939235663e-08);
	m (base + 1867.0) = 1.9522552993060145e-07;
	m (base + 1868.0) = 8.148372061889575e-11;
	m (base + 1869.0) = (-1.9522583702149462e-07);
	m (base + 1870.0) = (-8.049428095972767e-11);
	m (base + 1871.0) = (-1.109215515712209e-12);
	m (base + 1872.0) = 4.285279620916089e-13;
	m (base + 1873.0) = 2.6638062267268063;
	m (base + 1874.0) = 0.036255303920929155;
	m (base + 1875.0) = 1.2803412467925928e-05;
	m (base + 1876.0) = 4.52120381961e-09;
	m (base + 1877.0) = 2.210084081722966e-12;
	m (base + 1878.0) = (-3.2162381401784793e-13);
	m (base + 1879.0) = (-4.564805564793994e-13);
	m (base + 1880.0) = 0.0017401354247013672;
	m (base + 1881.0) = (-0.0009236500595150372);
	m (base + 1882.0) = 2.7213645251936085e-05;
	m (base + 1883.0) = (-1.68580804669897e-07);
	m (base + 1884.0) = (-2.0754217087865426e-08);
	m (base + 1885.0) = (-8.943384227633189e-13);
	m (base + 1886.0) = 0.003144601714153743;
	m (base + 1887.0) = (-0.0016763436006033998);
	m (base + 1888.0) = 5.282402965421698e-05;
	m (base + 1889.0) = (-3.183225451162478e-07);
	m (base + 1890.0) = (-4.17751716810817e-08);
	m (base + 1891.0) = 3.6348028710320266e-16;
	m (base + 1892.0) = 3.907012063191789e-07;
	m (base + 1893.0) = (-1.9546987603562432e-07);
	m (base + 1894.0) = (-8.096446127941517e-11);
	m (base + 1895.0) = (-7.709243967954741e-13);
	m (base + 1896.0) = 2.9321151503807147e-13;
	m (base + 1897.0) = 2.700074338583298;
	m (base + 1898.0) = 0.036280890142784857;
	m (base + 1899.0) = 1.281696321762834e-05;
	m (base + 1900.0) = 4.525569584959501e-09;
	m (base + 1901.0) = 4.17744986488029e-12;
	m (base + 1902.0) = (-1.0183979065300372e-12);
	m (base + 1903.0) = 0.0008435096749814388;
	m (base + 1904.0) = (-2.6301789203374477e-05);
	m (base + 1905.0) = (-0.0008432281320229017);
	m (base + 1906.0) = 2.633494971610068e-05;
	m (base + 1907.0) = (-2.722222574150379e-07);
	m (base + 1908.0) = (-1.5310253471383663e-08);
	m (base + 1909.0) = 0.001520722044639959;
	m (base + 1910.0) = (-5.109543597259865e-05);
	m (base + 1911.0) = (-0.0015201991598559575);
	m (base + 1912.0) = 5.113934577048143e-05;
	m (base + 1913.0) = (-5.269302140784981e-07);
	m (base + 1914.0) = (-3.086159323359385e-08);
	m (base + 1915.0) = 1.9514988912711783e-07;
	m (base + 1916.0) = (-4.830668875020304e-10);
	m (base + 1917.0) = (-1.957147501908961e-07);
	m (base + 1918.0) = (-8.157901121294915e-11);
	m (base + 1919.0) = (-1.7298008274040443e-13);
	m (base + 1920.0) = 3.887554390202968e-14;
	m (base + 1921.0) = 2.7363680502180263;
	m (base + 1922.0) = 0.03630653765772321;
	m (base + 1923.0) = 1.2830554822605262e-05;
	m (base + 1924.0) = 4.536190775804873e-09;
	m (base + 1925.0) = (-5.908549034966862e-13);
	m (base + 1926.0) = 8.90643449320293e-13;
	m (base + 1927.0) = 2.7248881116835516e-08;
	m (base + 1928.0) = (-5.943113453793351e-09);
	m (base + 1929.0) = (-1.0230771343657522e-07);
	m (base + 1930.0) = 2.008362125889986e-07;
	m (base + 1931.0) = (-1.802210488871541e-07);
	m (base + 1932.0) = 6.04167982557846e-08;
	m (base + 1933.0) = 9.014769934065906e-09;
	m (base + 1934.0) = (-5.95091567908473e-09);
	m (base + 1935.0) = (-1.4711083814716182e-08);
	m (base + 1936.0) = 2.8876439698459895e-08;
	m (base + 1937.0) = (-2.5910513580252833e-08);
	m (base + 1938.0) = 8.685617378360862e-09;
	m (base + 1939.0) = (-1.1332770331845993e-09);
	m (base + 1940.0) = 1.3361042969771726e-10;
	m (base + 1941.0) = 4.800250865222295e-09;
	m (base + 1942.0) = (-9.423127656824398e-09);
	m (base + 1943.0) = 8.455829733037824e-09;
	m (base + 1944.0) = (-2.8346948167875955e-09);
	m (base + 1945.0) = 2.7726874231718535;
	m (base + 1946.0) = 6.087814352557064e-08;
	m (base + 1947.0) = (-2.703574303643846e-07);
	m (base + 1948.0) = 5.307280063652965e-07;
	m (base + 1949.0) = (-4.762505657274779e-07);
	return m (base + 1950.0) = 1.596569063282159e-07;
}

double wf_tables_init (double base)
{
	wf_data_0 (base);
	wf_data_1 (base);
	wf_data_2 (base);
	wf_data_3 (base);
	wf_data_4 (base);
	wf_data_5 (base);
	wf_data_6 (base);
	wf_data_7 (base);
	wf_data_8 (base);
	wf_data_9 (base);
	wf_data_10 (base);
	wf_data_11 (base);
	wf_data_12 (base);
	wf_data_13 (base);
	wf_data_14 (base);
	wf_data_15 (base);
	wf_data_16 (base);
	wf_data_17 (base);
	wf_data_18 (base);
	wf_data_19 (base);
	wf_data_20 (base);
	wf_data_21 (base);
	wf_data_22 (base);
	wf_data_23 (base);
	wf_data_24 (base);
	wf_data_25 (base);
	wf_data_26 (base);
	wf_data_27 (base);
	wf_data_28 (base);
	wf_data_29 (base);
	wf_data_30 (base);
	wf_data_31 (base);
	wf_data_32 (base);
	wf_data_33 (base);
	wf_data_34 (base);
	wf_data_35 (base);
	wf_data_36 (base);
	wf_data_37 (base);
	wf_data_38 (base);
	wf_data_39 (base);
	wf_data_40 (base);
	wf_data_41 (base);
	wf_data_42 (base);
	wf_data_43 (base);
	wf_data_44 (base);
	wf_data_45 (base);
	wf_data_46 (base);
	wf_data_47 (base);
	wf_data_48 (base);
	wf_data_49 (base);
	wf_data_50 (base);
	wf_data_51 (base);
	wf_data_52 (base);
	wf_data_53 (base);
	wf_data_54 (base);
	wf_data_55 (base);
	wf_data_56 (base);
	wf_data_57 (base);
	wf_data_58 (base);
	wf_data_59 (base);
	wf_data_60 (base);
	wf_data_61 (base);
	wf_data_62 (base);
	wf_data_63 (base);
	wf_data_64 (base);
	wf_data_65 (base);
	wf_data_66 (base);
	wf_data_67 (base);
	wf_data_68 (base);
	wf_data_69 (base);
	wf_data_70 (base);
	wf_data_71 (base);
	wf_data_72 (base);
	wf_data_73 (base);
	wf_data_74 (base);
	wf_data_75 (base);
	wf_data_76 (base);
	wf_data_77 (base);
	wf_data_78 (base);
	wf_data_79 (base);
	wf_data_80 (base);
	wf_data_81 (base);
	wf_data_82 (base);
	wf_data_83 (base);
	wf_data_84 (base);
	wf_data_85 (base);
	wf_data_86 (base);
	wf_data_87 (base);
	wf_data_88 (base);
	wf_data_89 (base);
	wf_data_90 (base);
	wf_data_91 (base);
	wf_data_92 (base);
	wf_data_93 (base);
	wf_data_94 (base);
	wf_data_95 (base);
	wf_data_96 (base);
	wf_data_97 (base);
	wf_data_98 (base);
	wf_data_99 (base);
	wf_data_100 (base);
	wf_data_101 (base);
	wf_data_102 (base);
	wf_data_103 (base);
	wf_data_104 (base);
	wf_data_105 (base);
	wf_data_106 (base);
	wf_data_107 (base);
	wf_data_108 (base);
	wf_data_109 (base);
	wf_data_110 (base);
	wf_data_111 (base);
	wf_data_112 (base);
	wf_data_113 (base);
	return base + 45549.0;
}

// A plan contains a count and topology tag, then up to twenty sections (two-pole,
// or one-pole where a record's order is 1). Each record includes the display's power coefficients.
template <class S> double ri_bind (S& self, double plan_address, double curve_address, double band_index, double role)
{
	self.plan = plan_address;
	self.curve = curve_address;
	self.idx = band_index;
	self.domain = role;
	m (self.plan + 0.0) = 0.0;
	m (self.plan + 1.0) = 0.0;
	self.nrun = (self.tag = (self.wet = (self.fade_left = (self.goal = (self.ramp_left = 0.0)))));
	if (role == 2.0) {
		return self.n_run = (self.op_run = 0.0);
	}
	return 0;
}

// Half-band FIR (windowed sinc, CHR_TAPS taps) for 2x up and down sampling
double chr_init ()
{
	double i = 0, n = 0, c = 0, w = 0, x = 0;
	CHR_TAPS = 31.0;
	c = ((CHR_TAPS - 1.0) / 2.0);
	i = 0.0;
	for (int t_5 = times (CHR_TAPS); t_5 > 0; --t_5) {
		x = (i - c);
		w = ((0.42 - (0.5 * cos (((2.0 * 3.141592653589793) * (i / (CHR_TAPS - 1.0)))))) + (0.08 * cos (((4.0 * 3.141592653589793) * (i / (CHR_TAPS - 1.0))))));
		m (CHR_FIR + i) = ((same (x, 0.0) ? 0.5 : (sin (((3.141592653589793 * x) * 0.5)) / (3.141592653589793 * x))) * w);
		i += 1.0;
	}
	memset (CHR_HIST, 0.0, 128.0);
	return chr_pos = 0.0;
}

/*
 * Memory. JSFX's fft() needs its buffer inside one 65536-word block, so the big buffers start on such a
 * block. Returns the first free word after the engine's memory.
 */
double lp_alloc (double base, double lmax)
{
	double P = 0, nmax = 0;
	LP_LMAX = lmax;
	nmax = (2.0 * lmax);
	P = (ceil ((base / 65536.0)) * 65536.0);
	LP_FBUF = P;
	P += 65536.0;
	LP_DBUF = P;
	P += 65536.0;
	LP_SCBUF = P;
	P += 65536.0;
	LP_H11 = P;
	P += (nmax + 2.0);
	LP_H12 = P;
	P += (nmax + 2.0);
	LP_H21 = P;
	P += (nmax + 2.0);
	LP_H22 = P;
	P += (nmax + 2.0);
	LP_M11 = P;
	P += (lmax + 1.0);
	LP_M12 = P;
	P += (lmax + 1.0);
	LP_M21 = P;
	P += (lmax + 1.0);
	LP_M22 = P;
	P += (lmax + 1.0);
	LP_M11I = P;
	P += (lmax + 1.0);
	LP_M12I = P;
	P += (lmax + 1.0);
	LP_M21I = P;
	P += (lmax + 1.0);
	LP_M22I = P;
	P += (lmax + 1.0);
	LP_INL = P;
	P += lmax;
	LP_INR = P;
	P += lmax;
	LP_SCL = P;
	P += lmax;
	LP_SCR = P;
	P += lmax;
	LP_OUTL = P;
	P += nmax;
	LP_OUTR = P;
	P += nmax;
	LP_WIN = P;
	P += lmax;
	LP_IRWIN = P;
	P += lmax;
	LP_ROWL = (lmax + 1.0);
	LP_LV = P;
	P += (4.0 * LP_ROWL);
	LP_SLV = P;
	P += (4.0 * LP_ROWL);
	LP_DLY = P;
	P += (2.0 * ((lmax + (lmax / 2.0)) + 2.0));
	LP_L = 0.0;
	return P;
}

/*
 * ===================================================================================================
 * ReEQ3 3.9: Natural Phase (after ZL Equalizer's Matched Phase)
 * ===================================================================================================
 *
 * The bands run as in Zero Latency, and the FFT engine adds a short correction after them: per bin, the
 * analogue prototype's response over the digital filter's, so the whole EQ has the analogue response in
 * magnitude and in phase, also near Nyquist, where a minimum-phase digital filter must bend its phase to
 * keep its magnitude (an analogue filter's response goes on above Nyquist; a digital one's folds). The
 * digital filters are minimum phase, so their phase comes from their magnitude (by the real cepstrum);
 * the prototypes' phase is exact. The correction fades in from about 190 Hz to 3 kHz (below that the
 * digital filters already are the prototypes), so it stays short: a 512-sample frame at 44.1/48 kHz
 * (1024 at 88.2/96, 2048 above), 16 ms of latency. Spectral bands still run in the engine, at the
 * resolution's frame. Static settings only: a dynamic band is corrected at its static gain.
 */
double nat_alloc ()
{
	NAT_NFMAX = 16384.0;
	NAT_NBMAX = ((NAT_NFMAX / 2.0) + 1.0);
	NAT_D = alloc_memory (MEMORY, (NUM_BANDS * NAT_NBMAX));
	NAT_A = alloc_memory (MEMORY, (NUM_BANDS * NAT_NBMAX));
	NAT_P = alloc_memory (MEMORY, (NUM_BANDS * NAT_NBMAX));
	NAT_SD = alloc_memory (MEMORY, NAT_NBMAX);
	NAT_SA = alloc_memory (MEMORY, NAT_NBMAX);
	NAT_SP = alloc_memory (MEMORY, NAT_NBMAX);
	NAT_SIG = alloc_memory (MEMORY, (NUM_BANDS * 8.0));
	memset (NAT_SIG, (-1.0), (NUM_BANDS * 8.0));
	NAT_EL = alloc_memory (MEMORY, (2.0 * (LP_LMAX + 1.0)));
	NAT_ER = alloc_memory (MEMORY, (2.0 * (LP_LMAX + 1.0)));
	NAT_EM = alloc_memory (MEMORY, (2.0 * (LP_LMAX + 1.0)));
	NAT_ES = alloc_memory (MEMORY, (2.0 * (LP_LMAX + 1.0)));
	NAT_Elig = alloc_memory (MEMORY, NUM_BANDS);
	memset (NAT_Elig, 0.0, NUM_BANDS);
	NAT_LastN = 0.0;
	return NAT_Changed = 1.0;
}

double os_alloc (double mem_)
{
	OS_F1 = mem_;
	mem_ += 64.0;
	OS_T1 = 63.0;
	OS_F2 = mem_;
	mem_ += 32.0;
	OS_T2 = 25.0;
	os_halfband (OS_F1, OS_T1);
	os_halfband (OS_F2, OS_T2);
	OS_MEM = mem_;
	mem_ += (16.0 * 192.0);
	return mem_;
}

double os_halfband (double fir, double taps)
{
	double i = 0, c = 0, x = 0, w = 0, r = 0;
	c = ((taps - 1.0) / 2.0);
	i = 0.0;
	for (int t_6 = times (taps); t_6 > 0; --t_6) {
		x = (i - c);
		r = (x / c);
		w = (os_i0 ((8.0 * sqrt (most ((1.0 - (r * r)), 0.0)))) / os_i0 (8.0));
		m (fir + i) = ((same (x, 0.0) ? 0.5 : (sin (((3.141592653589793 * x) * 0.5)) / (3.141592653589793 * x))) * w);
		i += 1.0;
	}
	return 0;
}

// The modified Bessel function I0, by its series
double os_i0 (double x)
{
	double s = 0, t = 0, k = 0;
	s = (t = 1.0);
	k = 1.0;
	for (int t_7 = times (30.0); t_7 > 0; --t_7) {
		t *= square ((x / (2.0 * k)));
		s += t;
		k += 1.0;
	}
	return s;
}

/*
 * A stage's history: its own 192 words of OS_MEM (k: 0..15). A half-band filter's taps are zero at every
 * other place apart from its centre (0.5), so only half of them are multiplied: the taps that count are
 * kept doubled in fe (for going up), and the histories are rings written twice (so a run of them never
 * wraps): ha for the samples in, or the older of each pair coming down, hb for the newer of each pair.
 */
template <class S> double os_bind (S& self, double k, double fir, double taps)
{
	double i = 0;
	self.ha = (OS_MEM + (k * 192.0));
	self.hb = (self.ha + 64.0);
	self.fe = (self.ha + 128.0);
	self.f = fir;
	self.t = taps;
	self.c = ((taps - 1.0) / 2.0);
	self.par = band (self.c, 1.0);
	self.len = 32.0;
	self.P = 0.0;
	self.nz = (yes (self.par) ? ((taps + 1.0) / 2.0) : ((taps - 1.0) / 2.0));
	i = 0.0;
	for (int t_8 = times (self.nz); t_8 > 0; --t_8) {
		m (self.fe + i) = (2.0 * m (fir + (yes (self.par) ? (2.0 * i) : ((2.0 * i) + 1.0))));
		i += 1.0;
	}
	self.dly = (yes (self.par) ? ((self.c - 1.0) / 2.0) : (self.c / 2.0));
	self.nh = (self.nz / 2.0);
	return memset (self.ha, 0.0, 128.0);
}

/*
 * ReEQ3 3.8 antiderivative anti-aliasing (ADAA) of the BA283 stage, after Parker, Zavalishin and Le
 * Bivic (DAFx 2016) and Bilbao et al. (IEEE SPL 2017), as Jatin Chowdhury's notes present it: the
 * stage's departure from a straight line, g(v) = amp(v) - v, is replaced by the difference quotient of
 * its antiderivative, (G(v[n]) - G(v[n-1])) / (v[n] - v[n-1]); the straight part goes through a
 * half-sample all-pass (Thiran, a = 1/3) so the two stay lined up, and quiet material is untouched.
 * G is a table over +-NE_AAV volts (Hermite between its points, with g as the slopes), extended past it
 * with the stage held at its ends.
 */
double ne_aa_setup ()
{
	double i = 0, v = 0, h = 0, a = 0, b = 0;
	NE_AAN = 16384.0;
	NE_AAV = 400.0;
	h = (2.0 * (NE_AAV / (NE_AAN - 1.0)));
	NE_AAH = h;
	NE_AAK = ((ne_amp (0.001) - ne_amp ((-0.001))) / 0.002);
	i = 0.0;
	for (int t_9 = times (NE_AAN); t_9 > 0; --t_9) {
		v = ((-NE_AAV) + (i * h));
		m (NE_AAG + i) = (ne_amp (v) - (NE_AAK * v));
		i += 1.0;
	}
	m (NE_AAF + 0.0) = 0.0;
	i = 1.0;
	for (int t_10 = times ((NE_AAN - 1.0)); t_10 > 0; --t_10) {
		v = ((-NE_AAV) + ((i - 0.5) * h));
		m (NE_AAF + i) = (m (NE_AAF + (i - 1.0)) + ((h / 6.0) * ((m (NE_AAG + (i - 1.0)) + (4.0 * (ne_amp (v) - (NE_AAK * v)))) + m (NE_AAG + i))));
		i += 1.0;
	}
	return 0;
}

// The BA283 stage: its curvature, then asymmetric clipping (hard at the bottom, softer at the top)
double ne_amp (double v)
{
	double c = 0, k = 0;
	v += (v * (v / 6550.0));
	if (v > 0.0) {
		c = 19.0;
		k = 5.0;
	} else {
		c = 16.5;
		k = 10.0;
	}
	return v / power ((1.0 + power (fabs ((v / c)), k)), (1.0 / k));
}

double chr2_set ()
{
	double m_ = 0;
	m_ = 1.0;
	for (int t_11 = times (2.0); t_11 > 0; --t_11) {
		m (CH2_D + m_) = (same (m_, 1.0) ? 0.55 : 1.25);
		m (CH2_B + m_) = (same (m_, 1.0) ? 0.12 : 0.32);
		m (CH2_T + m_) = chr2_tanh ((m (CH2_D + m_) * m (CH2_B + m_)));
		m (CH2_K + m_) = (1.0 / (m (CH2_D + m_) * (1.0 - (m (CH2_T + m_) * m (CH2_T + m_)))));
		m_ += 1.0;
	}
	return 0;
}

/*
 * ===================================================================================================
 * ReEQ3 3.10: per band Character and M/S offset
 * ===================================================================================================
 *
 * Both act on the band's region of the signal, after the band's filter: a bell's, notch's, band-pass's
 * or all-pass's frequency and Q (a band-pass of unity peak), below a low shelf or high cut (low pass), above
 * a high shelf or low cut (high pass), everything for the tilts. The region comes from a state-variable
 * filter (Simper's trapezoidal SVF) and is only ever replaced by itself changed, so with nothing to do
 * the signal is untouched: out = x + (f(r) - r).
 *   Character: the region goes through the Subtle or Warm curve (Character's, with its bias taken out),
 *   in the band's placement; only what the curve adds is added back (with ADAA when it is on, so it is
 *   smooth at 1x), its DC taken out at 5 Hz.
 *   M/S offset: the region's Side (positive) or Mid (negative) is delayed by up to 20 ms (fractional, 4-point
 *   Hermite; the delay glides over 30 ms), whatever the band's placement.
 * (Cincel: the global M/S offset is now the M/S delay, above.)
 */
double chr2_tanh (double x)
{
	double E = 0;
	x = least (most (x, (-20.0)), 20.0);
	E = exp ((2.0 * x));
	return (E - 1.0) / (E + 1.0);
}

// The Kaiser window, tabled over |t| / half-width in 0..1 (linear interpolation between MSD_WN steps)
double msd_window_table ()
{
	double i = 0, u = 0, b = 0;
	b = msd_i0 (MSD_BETA);
	i = 0.0;
	for (int t_12 = times ((MSD_WN + 2.0)); t_12 > 0; --t_12) {
		u = least ((i / MSD_WN), 1.0);
		m (MSD_WT + i) = (msd_i0 ((MSD_BETA * sqrt (most ((1.0 - (u * u)), 0.0)))) / b);
		i += 1.0;
	}
	return 0;
}

/*
 * ===================================================================================================
 * Cincel: the M/S delay
 * ===================================================================================================
 *
 * The output's Side (positive time) or Mid (negative) comes later than the other, by any time up to 50 ms
 * with sub-sample precision. The later one goes through a windowed-sinc fractional delay: MSD_NT taps
 * (128) of sin(pi t)/(pi t) under a Kaiser window (beta 12), normalised to unity at DC, for the
 * fraction; the whole samples are read from further back in the ring. The other one is read MSD_C (63)
 * samples back, the filter's own centre, so the two only differ by the time asked for. That centre is
 * the latency REAPER is told while the delay is on.
 *   Whole-sample times (0 included) are pure delays: the taps are a single 1, nothing is filtered.
 *   Fractional times: within 0.0001 dB and 0.1 ns of the ideal delay up to 20 kHz at 44.1 kHz and above.
 * A change of time glides over about 30 ms (no clicks) and then lands on the exact value.
 */
double msd_i0 (double x)
{
	double acc = 0, t = 0, k = 0;
	acc = 1.0;
	t = 1.0;
	k = 1.0;
	for (int t_13 = times (80.0); t_13 > 0; --t_13) {
		t *= square ((x / (2.0 * k)));
		acc += t;
		k += 1.0;
	}
	return acc;
}

double msd_clear ()
{
	memset (MSD_BM, 0.0, MSD_RN);
	memset (MSD_BS, 0.0, MSD_RN);
	MSD_W = 0.0;
	MSD_D = msd_target ();
	return MSD_Mu = (-1.0);
}

// In samples: ms * srate / 1000 (a whole number of samples comes out whole: 0.001 * srate would not)
double msd_target ()
{
	return least (most (MSD_Time, (-50.0)), 50.0) * (srate / 1000.0);
}

double tx_setup (double sr)
{
	TX_L0 = 49.0;
	TX_RP = 316.0;
	TX_RS = 405.0;
	TX_RSRC = 40.0;
	TX_RL = 10000.0;
	TX_R1 = (TX_RSRC + TX_RP);
	TX_R2 = (TX_RS + TX_RL);
	TX_G = ((1.0 / TX_R1) + (1.0 / TX_R2));
	TX_VFS = ((0.7746 * power (10.0, (18.0 / 20.0))) * sqrt (2.0));
	TX_LK = (((1.11 * 0.7746) * power (10.0, (26.0 / 20.0))) * (sqrt (2.0) / ((2.0 * 3.141592653589793) * 50.0)));
	TX_P = 3.5;
	TX_LS = (3.0 * TX_LK);
	TX_T = (1.0 / sr);
	TX_NORM = ((TX_R1 + TX_R2) / TX_R2);
	tx_hf (sr, 0.008, 1.5e-10, (TX_R1 + TX_RS), TX_RL);
	TX_A1 = TXH_A1;
	TX_A2 = TXH_A2;
	TX_B0 = TXH_B0;
	TX_B1 = TXH_B1;
	return TX_B2 = TXH_B2;
}

/*
 * Leakage inductance Ll and capacitance C (referred to the primary) with the series resistance Rser into
 * the load RL: H(s) = RL / (s^2 Ll RL C + s (Ll + Rser RL C) + Rser + RL), DC gain taken out, as a second
 * order low pass matched to the analogue at DC, fs/4 and Nyquist. Sets TXH_A1, TXH_A2, TXH_B0..TXH_B2.
 */
double tx_hf (double sr, double Ll, double c, double Rser, double RL)
{
	double w0 = 0, zt = 0, wd = 0, t = 0, E = 0, Hsq = 0, f = 0, s2r = 0, dr = 0, di = 0, a0 = 0, a1 = 0, a2 = 0, b0 = 0, b1 = 0, b2 = 0, w = 0, ph = 0, HM = 0, HN = 0;
	w0 = sqrt (((Rser + RL) / ((Ll * RL) * c)));
	zt = (((Ll + ((Rser * RL) * c)) / ((Ll * RL) * c)) / (2.0 * w0));
	t = (1.0 / sr);
	E = exp ((((-zt) * w0) * t));
	if (zt < 1.0) {
		wd = (w0 * sqrt ((1.0 - (zt * zt))));
		TXH_A1 = (((-2.0) * E) * cos ((wd * t)));
	} else {
		wd = (w0 * sqrt (((zt * zt) - 1.0)));
		TXH_A1 = ((((-2.0) * E) * 0.5) * (exp ((wd * t)) + exp (((-wd) * t))));
	}
	TXH_A2 = (E * E);
	f = (sr / 4.0);
	ph = 0.0;
	for (int t_14 = times (2.0); t_14 > 0; --t_14) {
		s2r = (-square (((2.0 * 3.141592653589793) * f)));
		dr = ((((((s2r * Ll) * RL) * c) + Rser) + RL) / (Rser + RL));
		di = (((2.0 * 3.141592653589793) * f) * ((Ll + ((Rser * RL) * c)) / (Rser + RL)));
		Hsq = (1.0 / ((dr * dr) + (di * di)));
		if (same (ph, 0.0)) {
			HM = Hsq;
		} else {
			HN = Hsq;
		}
		f = (sr / 2.0);
		ph = 1.0;
	}
	a0 = square (((1.0 + TXH_A1) + TXH_A2));
	a1 = square (((1.0 - TXH_A1) + TXH_A2));
	a2 = ((-4.0) * TXH_A2);
	b0 = a0;
	b1 = (a1 * HN);
	b2 = (((HM * (((a0 * 0.5) + (a1 * 0.5)) + a2)) - (b0 * 0.5)) - (b1 * 0.5));
	w = (0.5 * (sqrt (b0) + sqrt (b1)));
	TXH_B0 = (0.5 * (w + sqrt (most (((w * w) + b2), 0.0))));
	TXH_B1 = (0.5 * (sqrt (b0) - sqrt (b1)));
	return TXH_B2 = ((-b2) / (4.0 * TXH_B0));
}

/*
  Neve LO1166 (Marinair; Carnhill VTB1148 is the drop-in equivalent), the output transformer of the
  1073/1084 era, driven by the BA283 output stage.

  The BA283 is single ended class A: a 2N3055 with the LO1166 primary as its collector load, so the
  standing current, about 60 mA, flows through the primary all the time. The core is gapped (0.003")
  so that the DC doesn't saturate it, but the operating point still sits off centre on the B-H curve:
  the flux swings further into the knee on one half cycle than on the other, which gives the even (2nd)
  harmonic the 1073 is known for, rising at low frequencies. Feedback is taken from the primary, so the
  stage looks like a source of roughly 90 ohm; it clips asymmetrically (the 3055 bottoms out harder than
  it goes over the top), at about +28 dBm.

  Referred to the primary: ratio 1:1.673 (200:600), 600 ohm load = 214 ohm, primary DCR 6+6 ohm,
  secondary 20+20 ohm (Carnhill VTB1148), primary inductance 1.22 H (CJ's measurement, quoted by PRR).
  Estimated: the steel's knee (3.5 x the bias flux, power 6, hard saturation at 1.5 x the knee), so the
  transformer gives about 0.2% (mostly 2nd) at +20 dBu, 50 Hz; leakage 1 mH and 2 nF; the stage's own
  curvature (0.05% 2nd at +20 dBu) and clipping knees.
*/
double ne_setup (double sr)
{
	double l = 0, k = 0;
	NE_N = 1.673;
	NE_L0 = 1.22;
	NE_IDC = 0.06;
	NE_R1 = (90.0 + 12.0);
	NE_R2 = ((40.0 + 600.0) / square (NE_N));
	NE_G = ((1.0 / NE_R1) + (1.0 / NE_R2));
	NE_LK = ((3.5 * NE_L0) * NE_IDC);
	NE_P = 6.0;
	NE_LS = (1.5 * NE_LK);
	NE_T = (1.0 / sr);
	NE_NORM = ((NE_R1 + NE_R2) / NE_R2);
	l = (NE_IDC * NE_L0);
	k = 0.0;
	for (int t_15 = times (60.0); t_15 > 0; --t_15) {
		l -= ((ne_i0 (l) - NE_IDC) / ne_di0 (l));
	}
	NE_L0B = l;
	NE_HP = exp ((((-2.0) * 3.141592653589793) * (3.0 / sr)));
	NE_MK = (1.0 - exp (((-1.0) / (0.3 * sr))));
	tx_hf (sr, 0.001, 2e-09, (NE_R1 + (40.0 / square (NE_N))), (600.0 / square (NE_N)));
	NE_A1 = TXH_A1;
	NE_A2 = TXH_A2;
	NE_B0 = TXH_B0;
	NE_B1 = TXH_B1;
	return NE_B2 = TXH_B2;
}

double ne_i0 (double l)
{
	double a = 0, s = 0;
	a = (fabs (l) / NE_LK);
	s = most ((1.0 - square ((l / NE_LS))), 0.02);
	return (l / NE_L0) * ((1.0 + power (a, NE_P)) / s);
}

double ne_di0 (double l)
{
	double a = 0, s = 0, ap = 0;
	a = (fabs (l) / NE_LK);
	ap = power (a, NE_P);
	s = (1.0 - square ((l / NE_LS)));
	if (s > 0.02) {
		return ((1.0 + ((1.0 + NE_P) * ap)) / (NE_L0 * s)) + ((l * ((1.0 + ap) / NE_L0)) * ((2.0 * (l / square (NE_LS))) / (s * s)));
	}
	return (1.0 + ((1.0 + NE_P) * ap)) / (NE_L0 * 0.02);
}

template <class S> double tx_reset (S& self)
{
	return self.lam = (self.vp = (self.x1 = (self.x2 = (self.y1_ = (self.y2 = 0.0)))));
}

template <class S> double ne_reset (S& self)
{
	self.lam = (self.vp = (self.x1 = (self.x2 = (self.y1_ = (self.y2 = (self.hx = (self.hy = (self.pu = (self.pc = 0.0)))))))));
	return self.aa.v1 = (self.aa.ax1 = (self.aa.ay1 = 0.0));
}

double flag_filter_update_all ()
{
	m (Band_Update + 0.0) = 1.0;
	m (Band_GfxUpdate + 0.0) = 1.0;
	m (Band_Update + 1.0) = 1.0;
	m (Band_GfxUpdate + 1.0) = 1.0;
	m (Band_Update + 2.0) = 1.0;
	m (Band_GfxUpdate + 2.0) = 1.0;
	m (Band_Update + 3.0) = 1.0;
	m (Band_GfxUpdate + 3.0) = 1.0;
	m (Band_Update + 4.0) = 1.0;
	m (Band_GfxUpdate + 4.0) = 1.0;
	m (Band_Update + 5.0) = 1.0;
	m (Band_GfxUpdate + 5.0) = 1.0;
	m (Band_Update + 6.0) = 1.0;
	m (Band_GfxUpdate + 6.0) = 1.0;
	m (Band_Update + 7.0) = 1.0;
	m (Band_GfxUpdate + 7.0) = 1.0;
	m (Band_Update + 8.0) = 1.0;
	m (Band_GfxUpdate + 8.0) = 1.0;
	m (Band_Update + 9.0) = 1.0;
	m (Band_GfxUpdate + 9.0) = 1.0;
	m (Band_Update + 10.0) = 1.0;
	m (Band_GfxUpdate + 10.0) = 1.0;
	m (Band_Update + 11.0) = 1.0;
	m (Band_GfxUpdate + 11.0) = 1.0;
	m (Band_Update + 12.0) = 1.0;
	m (Band_GfxUpdate + 12.0) = 1.0;
	m (Band_Update + 13.0) = 1.0;
	m (Band_GfxUpdate + 13.0) = 1.0;
	m (Band_Update + 14.0) = 1.0;
	m (Band_GfxUpdate + 14.0) = 1.0;
	m (Band_Update + 15.0) = 1.0;
	m (Band_GfxUpdate + 15.0) = 1.0;
	memset (Band_AgUpdate, 1.0, NUM_BANDS);
	return memset (LP_Dirty, 1.0, NUM_BANDS);
}

/*
 * Convert a frequency slider to frequency. The sliders keep their original
 * scale, where 100 is 22.05kHz, so saved projects load unchanged; the range
 * runs on past 100 up to MAX_FREQ.
 */
double slider_to_freq (double x)
{
	return least ((min_freq * exp ((SLIDER_FREQ_LOG_MAX * (x / 100.0)))), max_freq);
}

double per_to_q (double x, double range)
{
	return MIN_Q * exp ((Q_LOG_MAX * (x / range)));
}

/*
 * Flag filter to update for both audio and graphics
 */
double flag_filter_update (double band_)
{
	m (LP_Dirty + band_) = 1.0;
	m (Band_Update + band_) = 1.0;
	m (Band_GfxUpdate + band_) = 1.0;
	return m (Band_AgUpdate + band_) = 1.0;
}

/*
 * Update filter data with sliders
 */
double sliders_to_filters ()
{
	m (Band_Enabled + 0.0) = Node1_Enabled;
	m (Band_Group + 0.0) = Node1_Group;
	m (Band_Type + 0.0) = Node1_Type;
	m (Band_Frequency + 0.0) = slider_to_freq (Node1_Frequency);
	m (Band_Gain + 0.0) = Node1_Gain;
	m (Band_Q + 0.0) = per_to_q (Node1_Q, 100.0);
	m (Band_Slope + 0.0) = Node1_Slope;
	m (Band_Dyn_On + 0.0) = Node1_DynOn;
	m (Band_Dyn_Thresh + 0.0) = Node1_DynThresh;
	m (Band_Dyn_Ratio + 0.0) = Node1_DynRatio;
	m (Band_Dynamic_Range + 0.0) = Node1_DynRange;
	m (Band_Dyn_Attack + 0.0) = Node1_DynAttack;
	m (Band_Dyn_Release + 0.0) = Node1_DynRelease;
	m (Band_Enabled + 1.0) = Node2_Enabled;
	m (Band_Group + 1.0) = Node2_Group;
	m (Band_Type + 1.0) = Node2_Type;
	m (Band_Frequency + 1.0) = slider_to_freq (Node2_Frequency);
	m (Band_Gain + 1.0) = Node2_Gain;
	m (Band_Q + 1.0) = per_to_q (Node2_Q, 100.0);
	m (Band_Slope + 1.0) = Node2_Slope;
	m (Band_Dyn_On + 1.0) = Node2_DynOn;
	m (Band_Dyn_Thresh + 1.0) = Node2_DynThresh;
	m (Band_Dyn_Ratio + 1.0) = Node2_DynRatio;
	m (Band_Dynamic_Range + 1.0) = Node2_DynRange;
	m (Band_Dyn_Attack + 1.0) = Node2_DynAttack;
	m (Band_Dyn_Release + 1.0) = Node2_DynRelease;
	m (Band_Enabled + 2.0) = Node3_Enabled;
	m (Band_Group + 2.0) = Node3_Group;
	m (Band_Type + 2.0) = Node3_Type;
	m (Band_Frequency + 2.0) = slider_to_freq (Node3_Frequency);
	m (Band_Gain + 2.0) = Node3_Gain;
	m (Band_Q + 2.0) = per_to_q (Node3_Q, 100.0);
	m (Band_Slope + 2.0) = Node3_Slope;
	m (Band_Dyn_On + 2.0) = Node3_DynOn;
	m (Band_Dyn_Thresh + 2.0) = Node3_DynThresh;
	m (Band_Dyn_Ratio + 2.0) = Node3_DynRatio;
	m (Band_Dynamic_Range + 2.0) = Node3_DynRange;
	m (Band_Dyn_Attack + 2.0) = Node3_DynAttack;
	m (Band_Dyn_Release + 2.0) = Node3_DynRelease;
	m (Band_Enabled + 3.0) = Node4_Enabled;
	m (Band_Group + 3.0) = Node4_Group;
	m (Band_Type + 3.0) = Node4_Type;
	m (Band_Frequency + 3.0) = slider_to_freq (Node4_Frequency);
	m (Band_Gain + 3.0) = Node4_Gain;
	m (Band_Q + 3.0) = per_to_q (Node4_Q, 100.0);
	m (Band_Slope + 3.0) = Node4_Slope;
	m (Band_Dyn_On + 3.0) = Node4_DynOn;
	m (Band_Dyn_Thresh + 3.0) = Node4_DynThresh;
	m (Band_Dyn_Ratio + 3.0) = Node4_DynRatio;
	m (Band_Dynamic_Range + 3.0) = Node4_DynRange;
	m (Band_Dyn_Attack + 3.0) = Node4_DynAttack;
	m (Band_Dyn_Release + 3.0) = Node4_DynRelease;
	m (Band_Enabled + 4.0) = Node5_Enabled;
	m (Band_Group + 4.0) = Node5_Group;
	m (Band_Type + 4.0) = Node5_Type;
	m (Band_Frequency + 4.0) = slider_to_freq (Node5_Frequency);
	m (Band_Gain + 4.0) = Node5_Gain;
	m (Band_Q + 4.0) = per_to_q (Node5_Q, 100.0);
	m (Band_Slope + 4.0) = Node5_Slope;
	m (Band_Dyn_On + 4.0) = Node5_DynOn;
	m (Band_Dyn_Thresh + 4.0) = Node5_DynThresh;
	m (Band_Dyn_Ratio + 4.0) = Node5_DynRatio;
	m (Band_Dynamic_Range + 4.0) = Node5_DynRange;
	m (Band_Dyn_Attack + 4.0) = Node5_DynAttack;
	m (Band_Dyn_Release + 4.0) = Node5_DynRelease;
	m (Band_Enabled + 5.0) = Node6_Enabled;
	m (Band_Group + 5.0) = Node6_Group;
	m (Band_Type + 5.0) = Node6_Type;
	m (Band_Frequency + 5.0) = slider_to_freq (Node6_Frequency);
	m (Band_Gain + 5.0) = Node6_Gain;
	m (Band_Q + 5.0) = per_to_q (Node6_Q, 100.0);
	m (Band_Slope + 5.0) = Node6_Slope;
	m (Band_Dyn_On + 5.0) = Node6_DynOn;
	m (Band_Dyn_Thresh + 5.0) = Node6_DynThresh;
	m (Band_Dyn_Ratio + 5.0) = Node6_DynRatio;
	m (Band_Dynamic_Range + 5.0) = Node6_DynRange;
	m (Band_Dyn_Attack + 5.0) = Node6_DynAttack;
	m (Band_Dyn_Release + 5.0) = Node6_DynRelease;
	m (Band_Enabled + 6.0) = Node7_Enabled;
	m (Band_Group + 6.0) = Node7_Group;
	m (Band_Type + 6.0) = Node7_Type;
	m (Band_Frequency + 6.0) = slider_to_freq (Node7_Frequency);
	m (Band_Gain + 6.0) = Node7_Gain;
	m (Band_Q + 6.0) = per_to_q (Node7_Q, 100.0);
	m (Band_Slope + 6.0) = Node7_Slope;
	m (Band_Dyn_On + 6.0) = Node7_DynOn;
	m (Band_Dyn_Thresh + 6.0) = Node7_DynThresh;
	m (Band_Dyn_Ratio + 6.0) = Node7_DynRatio;
	m (Band_Dynamic_Range + 6.0) = Node7_DynRange;
	m (Band_Dyn_Attack + 6.0) = Node7_DynAttack;
	m (Band_Dyn_Release + 6.0) = Node7_DynRelease;
	m (Band_Enabled + 7.0) = Node8_Enabled;
	m (Band_Group + 7.0) = Node8_Group;
	m (Band_Type + 7.0) = Node8_Type;
	m (Band_Frequency + 7.0) = slider_to_freq (Node8_Frequency);
	m (Band_Gain + 7.0) = Node8_Gain;
	m (Band_Q + 7.0) = per_to_q (Node8_Q, 100.0);
	m (Band_Slope + 7.0) = Node8_Slope;
	m (Band_Dyn_On + 7.0) = Node8_DynOn;
	m (Band_Dyn_Thresh + 7.0) = Node8_DynThresh;
	m (Band_Dyn_Ratio + 7.0) = Node8_DynRatio;
	m (Band_Dynamic_Range + 7.0) = Node8_DynRange;
	m (Band_Dyn_Attack + 7.0) = Node8_DynAttack;
	m (Band_Dyn_Release + 7.0) = Node8_DynRelease;
	m (Band_Enabled + 8.0) = Node9_Enabled;
	m (Band_Group + 8.0) = Node9_Group;
	m (Band_Type + 8.0) = Node9_Type;
	m (Band_Frequency + 8.0) = slider_to_freq (Node9_Frequency);
	m (Band_Gain + 8.0) = Node9_Gain;
	m (Band_Q + 8.0) = per_to_q (Node9_Q, 100.0);
	m (Band_Slope + 8.0) = Node9_Slope;
	m (Band_Dyn_On + 8.0) = Node9_DynOn;
	m (Band_Dyn_Thresh + 8.0) = Node9_DynThresh;
	m (Band_Dyn_Ratio + 8.0) = Node9_DynRatio;
	m (Band_Dynamic_Range + 8.0) = Node9_DynRange;
	m (Band_Dyn_Attack + 8.0) = Node9_DynAttack;
	m (Band_Dyn_Release + 8.0) = Node9_DynRelease;
	m (Band_Enabled + 9.0) = Node10_Enabled;
	m (Band_Group + 9.0) = Node10_Group;
	m (Band_Type + 9.0) = Node10_Type;
	m (Band_Frequency + 9.0) = slider_to_freq (Node10_Frequency);
	m (Band_Gain + 9.0) = Node10_Gain;
	m (Band_Q + 9.0) = per_to_q (Node10_Q, 100.0);
	m (Band_Slope + 9.0) = Node10_Slope;
	m (Band_Dyn_On + 9.0) = Node10_DynOn;
	m (Band_Dyn_Thresh + 9.0) = Node10_DynThresh;
	m (Band_Dyn_Ratio + 9.0) = Node10_DynRatio;
	m (Band_Dynamic_Range + 9.0) = Node10_DynRange;
	m (Band_Dyn_Attack + 9.0) = Node10_DynAttack;
	m (Band_Dyn_Release + 9.0) = Node10_DynRelease;
	m (Band_Enabled + 10.0) = Node11_Enabled;
	m (Band_Group + 10.0) = Node11_Group;
	m (Band_Type + 10.0) = Node11_Type;
	m (Band_Frequency + 10.0) = slider_to_freq (Node11_Frequency);
	m (Band_Gain + 10.0) = Node11_Gain;
	m (Band_Q + 10.0) = per_to_q (Node11_Q, 100.0);
	m (Band_Slope + 10.0) = Node11_Slope;
	m (Band_Dyn_On + 10.0) = Node11_DynOn;
	m (Band_Dyn_Thresh + 10.0) = Node11_DynThresh;
	m (Band_Dyn_Ratio + 10.0) = Node11_DynRatio;
	m (Band_Dynamic_Range + 10.0) = Node11_DynRange;
	m (Band_Dyn_Attack + 10.0) = Node11_DynAttack;
	m (Band_Dyn_Release + 10.0) = Node11_DynRelease;
	m (Band_Enabled + 11.0) = Node12_Enabled;
	m (Band_Group + 11.0) = Node12_Group;
	m (Band_Type + 11.0) = Node12_Type;
	m (Band_Frequency + 11.0) = slider_to_freq (Node12_Frequency);
	m (Band_Gain + 11.0) = Node12_Gain;
	m (Band_Q + 11.0) = per_to_q (Node12_Q, 100.0);
	m (Band_Slope + 11.0) = Node12_Slope;
	m (Band_Dyn_On + 11.0) = Node12_DynOn;
	m (Band_Dyn_Thresh + 11.0) = Node12_DynThresh;
	m (Band_Dyn_Ratio + 11.0) = Node12_DynRatio;
	m (Band_Dynamic_Range + 11.0) = Node12_DynRange;
	m (Band_Dyn_Attack + 11.0) = Node12_DynAttack;
	m (Band_Dyn_Release + 11.0) = Node12_DynRelease;
	m (Band_Enabled + 12.0) = Node13_Enabled;
	m (Band_Group + 12.0) = Node13_Group;
	m (Band_Type + 12.0) = Node13_Type;
	m (Band_Frequency + 12.0) = slider_to_freq (Node13_Frequency);
	m (Band_Gain + 12.0) = Node13_Gain;
	m (Band_Q + 12.0) = per_to_q (Node13_Q, 100.0);
	m (Band_Slope + 12.0) = Node13_Slope;
	m (Band_Dyn_On + 12.0) = Node13_DynOn;
	m (Band_Dyn_Thresh + 12.0) = Node13_DynThresh;
	m (Band_Dyn_Ratio + 12.0) = Node13_DynRatio;
	m (Band_Dynamic_Range + 12.0) = Node13_DynRange;
	m (Band_Dyn_Attack + 12.0) = Node13_DynAttack;
	m (Band_Dyn_Release + 12.0) = Node13_DynRelease;
	m (Band_Enabled + 13.0) = Node14_Enabled;
	m (Band_Group + 13.0) = Node14_Group;
	m (Band_Type + 13.0) = Node14_Type;
	m (Band_Frequency + 13.0) = slider_to_freq (Node14_Frequency);
	m (Band_Gain + 13.0) = Node14_Gain;
	m (Band_Q + 13.0) = per_to_q (Node14_Q, 100.0);
	m (Band_Slope + 13.0) = Node14_Slope;
	m (Band_Dyn_On + 13.0) = Node14_DynOn;
	m (Band_Dyn_Thresh + 13.0) = Node14_DynThresh;
	m (Band_Dyn_Ratio + 13.0) = Node14_DynRatio;
	m (Band_Dynamic_Range + 13.0) = Node14_DynRange;
	m (Band_Dyn_Attack + 13.0) = Node14_DynAttack;
	m (Band_Dyn_Release + 13.0) = Node14_DynRelease;
	m (Band_Enabled + 14.0) = Node15_Enabled;
	m (Band_Group + 14.0) = Node15_Group;
	m (Band_Type + 14.0) = Node15_Type;
	m (Band_Frequency + 14.0) = slider_to_freq (Node15_Frequency);
	m (Band_Gain + 14.0) = Node15_Gain;
	m (Band_Q + 14.0) = per_to_q (Node15_Q, 100.0);
	m (Band_Slope + 14.0) = Node15_Slope;
	m (Band_Dyn_On + 14.0) = Node15_DynOn;
	m (Band_Dyn_Thresh + 14.0) = Node15_DynThresh;
	m (Band_Dyn_Ratio + 14.0) = Node15_DynRatio;
	m (Band_Dynamic_Range + 14.0) = Node15_DynRange;
	m (Band_Dyn_Attack + 14.0) = Node15_DynAttack;
	m (Band_Dyn_Release + 14.0) = Node15_DynRelease;
	m (Band_Enabled + 15.0) = Node16_Enabled;
	m (Band_Group + 15.0) = Node16_Group;
	m (Band_Type + 15.0) = Node16_Type;
	m (Band_Frequency + 15.0) = slider_to_freq (Node16_Frequency);
	m (Band_Gain + 15.0) = Node16_Gain;
	m (Band_Q + 15.0) = per_to_q (Node16_Q, 100.0);
	m (Band_Slope + 15.0) = Node16_Slope;
	m (Band_Dyn_On + 15.0) = Node16_DynOn;
	m (Band_Dyn_Thresh + 15.0) = Node16_DynThresh;
	m (Band_Dyn_Ratio + 15.0) = Node16_DynRatio;
	m (Band_Dynamic_Range + 15.0) = Node16_DynRange;
	m (Band_Dyn_Attack + 15.0) = Node16_DynAttack;
	return m (Band_Dyn_Release + 15.0) = Node16_DynRelease;
}

/*
 * Update the state of any changes
 */
double update_state ()
{
	double blocks = 0;
	spectrum.ceiling = (same (Ceiling_Value, 0.0) ? 0.0 : (same (Ceiling_Value, 1.0) ? 20.0 : (same (Ceiling_Value, 2.0) ? 40.0 : 0.0)));
	spectrum.noise_floor = (same (Floor_Value, 0.0) ? (-90.0) : (same (Floor_Value, 1.0) ? (-140.0) : (same (Floor_Value, 2.0) ? (-200.0) : 0.0)));
	spectrum.noise_floor = (same (Floor_Value, 0.0) ? (-90.0) : (same (Floor_Value, 1.0) ? (-140.0) : (same (Floor_Value, 2.0) ? (-200.0) : 0.0)));
	spectrum.tilt = (same (Tilt_Value, 0.0) ? 0.0 : (same (Tilt_Value, 1.0) ? 1.5 : (same (Tilt_Value, 2.0) ? 3.0 : (same (Tilt_Value, 3.0) ? 4.5 : (same (Tilt_Value, 4.0) ? 6.0 : 0.0)))));
	if (!same (spectrum.windowtype, (Type_Value + 1.0))) {
		spectrum_set_type ((Type_Value + 1.0));
	}
	blocks = (power (2.0, (Block_Value + 1.0)) * 1024.0);
	spectrum.smooth = (same (Smoothing_Value, 1.0) ? (1.0 / 48.0) : (same (Smoothing_Value, 2.0) ? (1.0 / 24.0) : (same (Smoothing_Value, 3.0) ? (1.0 / 12.0) : (same (Smoothing_Value, 4.0) ? (1.0 / 6.0) : 0.0))));
	if (!same (spectrum.windowsize, blocks)) {
		spectrum_set_block_size (blocks);
	}
	SPEC_MODE = Spectrum_Mode;
	spectrum_colours ();
	if (same (Db_Range, 0.0)) {
		DB_EQ_RANGE = 6.0;
		return DB_EQ_RANGE_STEPS = 1.0;
	}
	if (same (Db_Range, 1.0)) {
		DB_EQ_RANGE = 12.0;
		return DB_EQ_RANGE_STEPS = 3.0;
	}
	if (same (Db_Range, 2.0)) {
		DB_EQ_RANGE = 18.0;
		return DB_EQ_RANGE_STEPS = 6.0;
	}
	if (same (Db_Range, 3.0)) {
		DB_EQ_RANGE = 24.0;
		return DB_EQ_RANGE_STEPS = 8.0;
	}
	if (same (Db_Range, 4.0)) {
		DB_EQ_RANGE = 30.0;
		return DB_EQ_RANGE_STEPS = 10.0;
	}
	return 0;
}

/*
 * Set the windowing type for all buffers
 */
double spectrum_set_type (double t)
{
	spectrum.windowsize = 0.0;
	return spectrum.windowtype = t;
}

/*
 * Set the new fft block size for all buffers
 */
double spectrum_set_block_size (double size_)
{
	spectrum.fftsize = size_;
	return spectrum_reset_buffers ();
}

/*
 * Reset all spectrum buffers
 */
double spectrum_reset_buffers ()
{
	spectrum.windowsize = 0.0;
	memset (spectrum.samples0, 0.0, spectrum.histsize);
	memset (spectrum.samples1, 0.0, spectrum.histsize);
	memset (spectrum.samples2, 0.0, spectrum.histsize);
	memset (spectrum.samples3, 0.0, spectrum.histsize);
	memset (spectrum.bin_mag0, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_freq0, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_y0, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_peakmag0, spectrum.small_mag, spectrum.max_buffer);
	memset (spectrum.bin_peakfreq0, 0.0, spectrum.max_buffer);
	memset (spectrum.samples0, 0.0, spectrum.histsize);
	spectrum.pos0 = spectrum.samples0;
	spectrum.end0 = (spectrum.samples0 + spectrum.histsize);
	memset (spectrum.bin_mag1, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_freq1, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_y1, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_peakmag1, spectrum.small_mag, spectrum.max_buffer);
	memset (spectrum.bin_peakfreq1, 0.0, spectrum.max_buffer);
	memset (spectrum.samples1, 0.0, spectrum.histsize);
	spectrum.pos1 = spectrum.samples1;
	spectrum.end1 = (spectrum.samples1 + spectrum.histsize);
	memset (spectrum.bin_mag2, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_freq2, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_y2, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_peakmag2, spectrum.small_mag, spectrum.max_buffer);
	memset (spectrum.bin_peakfreq2, 0.0, spectrum.max_buffer);
	memset (spectrum.samples2, 0.0, spectrum.histsize);
	spectrum.pos2 = spectrum.samples2;
	spectrum.end2 = (spectrum.samples2 + spectrum.histsize);
	memset (spectrum.bin_mag3, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_freq3, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_y3, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_peakmag3, spectrum.small_mag, spectrum.max_buffer);
	memset (spectrum.bin_peakfreq3, 0.0, spectrum.max_buffer);
	memset (spectrum.samples3, 0.0, spectrum.histsize);
	spectrum.pos3 = spectrum.samples3;
	spectrum.end3 = (spectrum.samples3 + spectrum.histsize);
	memset (spectrum.bin_mag4, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_freq4, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_y4, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_peakmag4, spectrum.small_mag, spectrum.max_buffer);
	memset (spectrum.bin_peakfreq4, 0.0, spectrum.max_buffer);
	memset (spectrum.samples4, 0.0, spectrum.histsize);
	spectrum.pos4 = spectrum.samples4;
	spectrum.end4 = (spectrum.samples4 + spectrum.histsize);
	memset (spectrum.bin_mag5, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_freq5, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_y5, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_peakmag5, spectrum.small_mag, spectrum.max_buffer);
	memset (spectrum.bin_peakfreq5, 0.0, spectrum.max_buffer);
	memset (spectrum.samples5, 0.0, spectrum.histsize);
	spectrum.pos5 = spectrum.samples5;
	spectrum.end5 = (spectrum.samples5 + spectrum.histsize);
	memset (spectrum.bin_mag6, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_freq6, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_y6, 0.0, spectrum.max_buffer);
	memset (spectrum.bin_peakmag6, spectrum.small_mag, spectrum.max_buffer);
	memset (spectrum.bin_peakfreq6, 0.0, spectrum.max_buffer);
	memset (spectrum.samples6, 0.0, spectrum.histsize);
	spectrum.pos6 = spectrum.samples6;
	return spectrum.end6 = (spectrum.samples6 + spectrum.histsize);
}

double ui_size_valid (double v)
{
	return 0.0;
}

/*
 * ReEQ3 state with no slider, after the per-band arrays (write: 1 writes, 0 reads)
 */
double reeq3_serialize_extra (double write)
{
	file_var (Instance_Tag);
	file_var (Grab_On);
	file_var (Ext_Src);
	file_var (Ext_Tag);
	file_var (Collisions_On);
	file_var (EQM_HasCap);
	file_mem (EQM_CAP, PUB_PTS);
	return file_var (EQM_Bands);
}

// Cincel: ReEQ3 states (before 127) carry Tonal Balance (from 114) and Clarity (from 122) settings:
// read past them
double skip_tb_state ()
{
	double v = 0;
	v = 0.0;
	file_var (v);
	s_skip_s = "", 0.0;
	file_var (v);
	file_var (v);
	file_var (v);
	return file_mem (SKIP_MEM, 525.0);
}

// The external spectrum's slots after the first, from state version 115
double ext_serialize ()
{
	file_var (Ext_Tag2);
	file_var (Ext_Tag3);
	return file_var (Ext_Tag4);
}

double skip_cl_state ()
{
	double v = 0;
	v = 0.0;
	for (int t_16 = times (6.0); t_16 > 0; --t_16) {
		file_var (v);
	}
	return 0;
}

/*
 * Update sliders with filter data
 */
double filters_to_sliders ()
{
	Node1_Enabled = m (Band_Enabled + 0.0);
	Node1_Group = m (Band_Group + 0.0);
	Node1_Type = m (Band_Type + 0.0);
	Node1_Frequency = freq_to_slider (m (Band_Frequency + 0.0));
	Node1_Gain = m (Band_Gain + 0.0);
	Node1_Q = q_to_per (m (Band_Q + 0.0), 100.0);
	Node1_Slope = m (Band_Slope + 0.0);
	Node1_DynOn = m (Band_Dyn_On + 0.0);
	Node1_DynThresh = m (Band_Dyn_Thresh + 0.0);
	Node1_DynRatio = m (Band_Dyn_Ratio + 0.0);
	Node1_DynRange = m (Band_Dynamic_Range + 0.0);
	Node1_DynAttack = m (Band_Dyn_Attack + 0.0);
	Node1_DynRelease = m (Band_Dyn_Release + 0.0);
	Node2_Enabled = m (Band_Enabled + 1.0);
	Node2_Group = m (Band_Group + 1.0);
	Node2_Type = m (Band_Type + 1.0);
	Node2_Frequency = freq_to_slider (m (Band_Frequency + 1.0));
	Node2_Gain = m (Band_Gain + 1.0);
	Node2_Q = q_to_per (m (Band_Q + 1.0), 100.0);
	Node2_Slope = m (Band_Slope + 1.0);
	Node2_DynOn = m (Band_Dyn_On + 1.0);
	Node2_DynThresh = m (Band_Dyn_Thresh + 1.0);
	Node2_DynRatio = m (Band_Dyn_Ratio + 1.0);
	Node2_DynRange = m (Band_Dynamic_Range + 1.0);
	Node2_DynAttack = m (Band_Dyn_Attack + 1.0);
	Node2_DynRelease = m (Band_Dyn_Release + 1.0);
	Node3_Enabled = m (Band_Enabled + 2.0);
	Node3_Group = m (Band_Group + 2.0);
	Node3_Type = m (Band_Type + 2.0);
	Node3_Frequency = freq_to_slider (m (Band_Frequency + 2.0));
	Node3_Gain = m (Band_Gain + 2.0);
	Node3_Q = q_to_per (m (Band_Q + 2.0), 100.0);
	Node3_Slope = m (Band_Slope + 2.0);
	Node3_DynOn = m (Band_Dyn_On + 2.0);
	Node3_DynThresh = m (Band_Dyn_Thresh + 2.0);
	Node3_DynRatio = m (Band_Dyn_Ratio + 2.0);
	Node3_DynRange = m (Band_Dynamic_Range + 2.0);
	Node3_DynAttack = m (Band_Dyn_Attack + 2.0);
	Node3_DynRelease = m (Band_Dyn_Release + 2.0);
	Node4_Enabled = m (Band_Enabled + 3.0);
	Node4_Group = m (Band_Group + 3.0);
	Node4_Type = m (Band_Type + 3.0);
	Node4_Frequency = freq_to_slider (m (Band_Frequency + 3.0));
	Node4_Gain = m (Band_Gain + 3.0);
	Node4_Q = q_to_per (m (Band_Q + 3.0), 100.0);
	Node4_Slope = m (Band_Slope + 3.0);
	Node4_DynOn = m (Band_Dyn_On + 3.0);
	Node4_DynThresh = m (Band_Dyn_Thresh + 3.0);
	Node4_DynRatio = m (Band_Dyn_Ratio + 3.0);
	Node4_DynRange = m (Band_Dynamic_Range + 3.0);
	Node4_DynAttack = m (Band_Dyn_Attack + 3.0);
	Node4_DynRelease = m (Band_Dyn_Release + 3.0);
	Node5_Enabled = m (Band_Enabled + 4.0);
	Node5_Group = m (Band_Group + 4.0);
	Node5_Type = m (Band_Type + 4.0);
	Node5_Frequency = freq_to_slider (m (Band_Frequency + 4.0));
	Node5_Gain = m (Band_Gain + 4.0);
	Node5_Q = q_to_per (m (Band_Q + 4.0), 100.0);
	Node5_Slope = m (Band_Slope + 4.0);
	Node5_DynOn = m (Band_Dyn_On + 4.0);
	Node5_DynThresh = m (Band_Dyn_Thresh + 4.0);
	Node5_DynRatio = m (Band_Dyn_Ratio + 4.0);
	Node5_DynRange = m (Band_Dynamic_Range + 4.0);
	Node5_DynAttack = m (Band_Dyn_Attack + 4.0);
	Node5_DynRelease = m (Band_Dyn_Release + 4.0);
	Node6_Enabled = m (Band_Enabled + 5.0);
	Node6_Group = m (Band_Group + 5.0);
	Node6_Type = m (Band_Type + 5.0);
	Node6_Frequency = freq_to_slider (m (Band_Frequency + 5.0));
	Node6_Gain = m (Band_Gain + 5.0);
	Node6_Q = q_to_per (m (Band_Q + 5.0), 100.0);
	Node6_Slope = m (Band_Slope + 5.0);
	Node6_DynOn = m (Band_Dyn_On + 5.0);
	Node6_DynThresh = m (Band_Dyn_Thresh + 5.0);
	Node6_DynRatio = m (Band_Dyn_Ratio + 5.0);
	Node6_DynRange = m (Band_Dynamic_Range + 5.0);
	Node6_DynAttack = m (Band_Dyn_Attack + 5.0);
	Node6_DynRelease = m (Band_Dyn_Release + 5.0);
	Node7_Enabled = m (Band_Enabled + 6.0);
	Node7_Group = m (Band_Group + 6.0);
	Node7_Type = m (Band_Type + 6.0);
	Node7_Frequency = freq_to_slider (m (Band_Frequency + 6.0));
	Node7_Gain = m (Band_Gain + 6.0);
	Node7_Q = q_to_per (m (Band_Q + 6.0), 100.0);
	Node7_Slope = m (Band_Slope + 6.0);
	Node7_DynOn = m (Band_Dyn_On + 6.0);
	Node7_DynThresh = m (Band_Dyn_Thresh + 6.0);
	Node7_DynRatio = m (Band_Dyn_Ratio + 6.0);
	Node7_DynRange = m (Band_Dynamic_Range + 6.0);
	Node7_DynAttack = m (Band_Dyn_Attack + 6.0);
	Node7_DynRelease = m (Band_Dyn_Release + 6.0);
	Node8_Enabled = m (Band_Enabled + 7.0);
	Node8_Group = m (Band_Group + 7.0);
	Node8_Type = m (Band_Type + 7.0);
	Node8_Frequency = freq_to_slider (m (Band_Frequency + 7.0));
	Node8_Gain = m (Band_Gain + 7.0);
	Node8_Q = q_to_per (m (Band_Q + 7.0), 100.0);
	Node8_Slope = m (Band_Slope + 7.0);
	Node8_DynOn = m (Band_Dyn_On + 7.0);
	Node8_DynThresh = m (Band_Dyn_Thresh + 7.0);
	Node8_DynRatio = m (Band_Dyn_Ratio + 7.0);
	Node8_DynRange = m (Band_Dynamic_Range + 7.0);
	Node8_DynAttack = m (Band_Dyn_Attack + 7.0);
	Node8_DynRelease = m (Band_Dyn_Release + 7.0);
	Node9_Enabled = m (Band_Enabled + 8.0);
	Node9_Group = m (Band_Group + 8.0);
	Node9_Type = m (Band_Type + 8.0);
	Node9_Frequency = freq_to_slider (m (Band_Frequency + 8.0));
	Node9_Gain = m (Band_Gain + 8.0);
	Node9_Q = q_to_per (m (Band_Q + 8.0), 100.0);
	Node9_Slope = m (Band_Slope + 8.0);
	Node9_DynOn = m (Band_Dyn_On + 8.0);
	Node9_DynThresh = m (Band_Dyn_Thresh + 8.0);
	Node9_DynRatio = m (Band_Dyn_Ratio + 8.0);
	Node9_DynRange = m (Band_Dynamic_Range + 8.0);
	Node9_DynAttack = m (Band_Dyn_Attack + 8.0);
	Node9_DynRelease = m (Band_Dyn_Release + 8.0);
	Node10_Enabled = m (Band_Enabled + 9.0);
	Node10_Group = m (Band_Group + 9.0);
	Node10_Type = m (Band_Type + 9.0);
	Node10_Frequency = freq_to_slider (m (Band_Frequency + 9.0));
	Node10_Gain = m (Band_Gain + 9.0);
	Node10_Q = q_to_per (m (Band_Q + 9.0), 100.0);
	Node10_Slope = m (Band_Slope + 9.0);
	Node10_DynOn = m (Band_Dyn_On + 9.0);
	Node10_DynThresh = m (Band_Dyn_Thresh + 9.0);
	Node10_DynRatio = m (Band_Dyn_Ratio + 9.0);
	Node10_DynRange = m (Band_Dynamic_Range + 9.0);
	Node10_DynAttack = m (Band_Dyn_Attack + 9.0);
	Node10_DynRelease = m (Band_Dyn_Release + 9.0);
	Node11_Enabled = m (Band_Enabled + 10.0);
	Node11_Group = m (Band_Group + 10.0);
	Node11_Type = m (Band_Type + 10.0);
	Node11_Frequency = freq_to_slider (m (Band_Frequency + 10.0));
	Node11_Gain = m (Band_Gain + 10.0);
	Node11_Q = q_to_per (m (Band_Q + 10.0), 100.0);
	Node11_Slope = m (Band_Slope + 10.0);
	Node11_DynOn = m (Band_Dyn_On + 10.0);
	Node11_DynThresh = m (Band_Dyn_Thresh + 10.0);
	Node11_DynRatio = m (Band_Dyn_Ratio + 10.0);
	Node11_DynRange = m (Band_Dynamic_Range + 10.0);
	Node11_DynAttack = m (Band_Dyn_Attack + 10.0);
	Node11_DynRelease = m (Band_Dyn_Release + 10.0);
	Node12_Enabled = m (Band_Enabled + 11.0);
	Node12_Group = m (Band_Group + 11.0);
	Node12_Type = m (Band_Type + 11.0);
	Node12_Frequency = freq_to_slider (m (Band_Frequency + 11.0));
	Node12_Gain = m (Band_Gain + 11.0);
	Node12_Q = q_to_per (m (Band_Q + 11.0), 100.0);
	Node12_Slope = m (Band_Slope + 11.0);
	Node12_DynOn = m (Band_Dyn_On + 11.0);
	Node12_DynThresh = m (Band_Dyn_Thresh + 11.0);
	Node12_DynRatio = m (Band_Dyn_Ratio + 11.0);
	Node12_DynRange = m (Band_Dynamic_Range + 11.0);
	Node12_DynAttack = m (Band_Dyn_Attack + 11.0);
	Node12_DynRelease = m (Band_Dyn_Release + 11.0);
	Node13_Enabled = m (Band_Enabled + 12.0);
	Node13_Group = m (Band_Group + 12.0);
	Node13_Type = m (Band_Type + 12.0);
	Node13_Frequency = freq_to_slider (m (Band_Frequency + 12.0));
	Node13_Gain = m (Band_Gain + 12.0);
	Node13_Q = q_to_per (m (Band_Q + 12.0), 100.0);
	Node13_Slope = m (Band_Slope + 12.0);
	Node13_DynOn = m (Band_Dyn_On + 12.0);
	Node13_DynThresh = m (Band_Dyn_Thresh + 12.0);
	Node13_DynRatio = m (Band_Dyn_Ratio + 12.0);
	Node13_DynRange = m (Band_Dynamic_Range + 12.0);
	Node13_DynAttack = m (Band_Dyn_Attack + 12.0);
	Node13_DynRelease = m (Band_Dyn_Release + 12.0);
	Node14_Enabled = m (Band_Enabled + 13.0);
	Node14_Group = m (Band_Group + 13.0);
	Node14_Type = m (Band_Type + 13.0);
	Node14_Frequency = freq_to_slider (m (Band_Frequency + 13.0));
	Node14_Gain = m (Band_Gain + 13.0);
	Node14_Q = q_to_per (m (Band_Q + 13.0), 100.0);
	Node14_Slope = m (Band_Slope + 13.0);
	Node14_DynOn = m (Band_Dyn_On + 13.0);
	Node14_DynThresh = m (Band_Dyn_Thresh + 13.0);
	Node14_DynRatio = m (Band_Dyn_Ratio + 13.0);
	Node14_DynRange = m (Band_Dynamic_Range + 13.0);
	Node14_DynAttack = m (Band_Dyn_Attack + 13.0);
	Node14_DynRelease = m (Band_Dyn_Release + 13.0);
	Node15_Enabled = m (Band_Enabled + 14.0);
	Node15_Group = m (Band_Group + 14.0);
	Node15_Type = m (Band_Type + 14.0);
	Node15_Frequency = freq_to_slider (m (Band_Frequency + 14.0));
	Node15_Gain = m (Band_Gain + 14.0);
	Node15_Q = q_to_per (m (Band_Q + 14.0), 100.0);
	Node15_Slope = m (Band_Slope + 14.0);
	Node15_DynOn = m (Band_Dyn_On + 14.0);
	Node15_DynThresh = m (Band_Dyn_Thresh + 14.0);
	Node15_DynRatio = m (Band_Dyn_Ratio + 14.0);
	Node15_DynRange = m (Band_Dynamic_Range + 14.0);
	Node15_DynAttack = m (Band_Dyn_Attack + 14.0);
	Node15_DynRelease = m (Band_Dyn_Release + 14.0);
	Node16_Enabled = m (Band_Enabled + 15.0);
	Node16_Group = m (Band_Group + 15.0);
	Node16_Type = m (Band_Type + 15.0);
	Node16_Frequency = freq_to_slider (m (Band_Frequency + 15.0));
	Node16_Gain = m (Band_Gain + 15.0);
	Node16_Q = q_to_per (m (Band_Q + 15.0), 100.0);
	Node16_Slope = m (Band_Slope + 15.0);
	Node16_DynOn = m (Band_Dyn_On + 15.0);
	Node16_DynThresh = m (Band_Dyn_Thresh + 15.0);
	Node16_DynRatio = m (Band_Dyn_Ratio + 15.0);
	Node16_DynRange = m (Band_Dynamic_Range + 15.0);
	Node16_DynAttack = m (Band_Dyn_Attack + 15.0);
	return Node16_DynRelease = m (Band_Dyn_Release + 15.0);
}

/*
 * Convert frequency to a frequency slider value
 */
double freq_to_slider (double freq)
{
	return 100.0 * (log ((freq / min_freq)) / SLIDER_FREQ_LOG_MAX);
}

/*
 * Convert frequency to slider %
 */
double q_to_per (double Q, double range)
{
	return range * (log ((Q / MIN_Q)) / Q_LOG_MAX);
}

double update_audio_filters ()
{
	double band_scalar = 0;
	band_scalar = ((Scale / 100.0) * MixK);
	if (yes (m (Band_Update + 0.0)) && (yes (m (Band_Dyn_On + 0.0)) || (AF_Clock >= m (AF_Due + 0.0)))) {
		m (AF_Due + 0.0) = (AF_Clock + 32.0);
		m (Band_Update + 0.0) = 0.0;
		if (!same (m (Band_Enabled + 0.0), BAND_STATE_ENABLED)) {
			band_off (band1);
		} else if (yes (m (Band_Dyn_On + 0.0)) && yes (band_dyn_capable (m (Band_Type + 0.0)))) {
			band_dyn_set_filter (band1, 0.0, band_scalar);
		} else {
			band_dyn_reset (band1);
			band_set_filter (band1, m (Band_Type + 0.0), m (Band_Frequency + 0.0), (m (Band_Gain + 0.0) * band_scalar), band_q_eff (0.0, (m (Band_Gain + 0.0) * band_scalar)), band_slope_eff (0.0));
		}
	}
	if (yes (m (Band_Update + 1.0)) && (yes (m (Band_Dyn_On + 1.0)) || (AF_Clock >= m (AF_Due + 1.0)))) {
		m (AF_Due + 1.0) = (AF_Clock + 32.0);
		m (Band_Update + 1.0) = 0.0;
		if (!same (m (Band_Enabled + 1.0), BAND_STATE_ENABLED)) {
			band_off (band2);
		} else if (yes (m (Band_Dyn_On + 1.0)) && yes (band_dyn_capable (m (Band_Type + 1.0)))) {
			band_dyn_set_filter (band2, 1.0, band_scalar);
		} else {
			band_dyn_reset (band2);
			band_set_filter (band2, m (Band_Type + 1.0), m (Band_Frequency + 1.0), (m (Band_Gain + 1.0) * band_scalar), band_q_eff (1.0, (m (Band_Gain + 1.0) * band_scalar)), band_slope_eff (1.0));
		}
	}
	if (yes (m (Band_Update + 2.0)) && (yes (m (Band_Dyn_On + 2.0)) || (AF_Clock >= m (AF_Due + 2.0)))) {
		m (AF_Due + 2.0) = (AF_Clock + 32.0);
		m (Band_Update + 2.0) = 0.0;
		if (!same (m (Band_Enabled + 2.0), BAND_STATE_ENABLED)) {
			band_off (band3);
		} else if (yes (m (Band_Dyn_On + 2.0)) && yes (band_dyn_capable (m (Band_Type + 2.0)))) {
			band_dyn_set_filter (band3, 2.0, band_scalar);
		} else {
			band_dyn_reset (band3);
			band_set_filter (band3, m (Band_Type + 2.0), m (Band_Frequency + 2.0), (m (Band_Gain + 2.0) * band_scalar), band_q_eff (2.0, (m (Band_Gain + 2.0) * band_scalar)), band_slope_eff (2.0));
		}
	}
	if (yes (m (Band_Update + 3.0)) && (yes (m (Band_Dyn_On + 3.0)) || (AF_Clock >= m (AF_Due + 3.0)))) {
		m (AF_Due + 3.0) = (AF_Clock + 32.0);
		m (Band_Update + 3.0) = 0.0;
		if (!same (m (Band_Enabled + 3.0), BAND_STATE_ENABLED)) {
			band_off (band4);
		} else if (yes (m (Band_Dyn_On + 3.0)) && yes (band_dyn_capable (m (Band_Type + 3.0)))) {
			band_dyn_set_filter (band4, 3.0, band_scalar);
		} else {
			band_dyn_reset (band4);
			band_set_filter (band4, m (Band_Type + 3.0), m (Band_Frequency + 3.0), (m (Band_Gain + 3.0) * band_scalar), band_q_eff (3.0, (m (Band_Gain + 3.0) * band_scalar)), band_slope_eff (3.0));
		}
	}
	if (yes (m (Band_Update + 4.0)) && (yes (m (Band_Dyn_On + 4.0)) || (AF_Clock >= m (AF_Due + 4.0)))) {
		m (AF_Due + 4.0) = (AF_Clock + 32.0);
		m (Band_Update + 4.0) = 0.0;
		if (!same (m (Band_Enabled + 4.0), BAND_STATE_ENABLED)) {
			band_off (band5);
		} else if (yes (m (Band_Dyn_On + 4.0)) && yes (band_dyn_capable (m (Band_Type + 4.0)))) {
			band_dyn_set_filter (band5, 4.0, band_scalar);
		} else {
			band_dyn_reset (band5);
			band_set_filter (band5, m (Band_Type + 4.0), m (Band_Frequency + 4.0), (m (Band_Gain + 4.0) * band_scalar), band_q_eff (4.0, (m (Band_Gain + 4.0) * band_scalar)), band_slope_eff (4.0));
		}
	}
	if (yes (m (Band_Update + 5.0)) && (yes (m (Band_Dyn_On + 5.0)) || (AF_Clock >= m (AF_Due + 5.0)))) {
		m (AF_Due + 5.0) = (AF_Clock + 32.0);
		m (Band_Update + 5.0) = 0.0;
		if (!same (m (Band_Enabled + 5.0), BAND_STATE_ENABLED)) {
			band_off (band6);
		} else if (yes (m (Band_Dyn_On + 5.0)) && yes (band_dyn_capable (m (Band_Type + 5.0)))) {
			band_dyn_set_filter (band6, 5.0, band_scalar);
		} else {
			band_dyn_reset (band6);
			band_set_filter (band6, m (Band_Type + 5.0), m (Band_Frequency + 5.0), (m (Band_Gain + 5.0) * band_scalar), band_q_eff (5.0, (m (Band_Gain + 5.0) * band_scalar)), band_slope_eff (5.0));
		}
	}
	if (yes (m (Band_Update + 6.0)) && (yes (m (Band_Dyn_On + 6.0)) || (AF_Clock >= m (AF_Due + 6.0)))) {
		m (AF_Due + 6.0) = (AF_Clock + 32.0);
		m (Band_Update + 6.0) = 0.0;
		if (!same (m (Band_Enabled + 6.0), BAND_STATE_ENABLED)) {
			band_off (band7);
		} else if (yes (m (Band_Dyn_On + 6.0)) && yes (band_dyn_capable (m (Band_Type + 6.0)))) {
			band_dyn_set_filter (band7, 6.0, band_scalar);
		} else {
			band_dyn_reset (band7);
			band_set_filter (band7, m (Band_Type + 6.0), m (Band_Frequency + 6.0), (m (Band_Gain + 6.0) * band_scalar), band_q_eff (6.0, (m (Band_Gain + 6.0) * band_scalar)), band_slope_eff (6.0));
		}
	}
	if (yes (m (Band_Update + 7.0)) && (yes (m (Band_Dyn_On + 7.0)) || (AF_Clock >= m (AF_Due + 7.0)))) {
		m (AF_Due + 7.0) = (AF_Clock + 32.0);
		m (Band_Update + 7.0) = 0.0;
		if (!same (m (Band_Enabled + 7.0), BAND_STATE_ENABLED)) {
			band_off (band8);
		} else if (yes (m (Band_Dyn_On + 7.0)) && yes (band_dyn_capable (m (Band_Type + 7.0)))) {
			band_dyn_set_filter (band8, 7.0, band_scalar);
		} else {
			band_dyn_reset (band8);
			band_set_filter (band8, m (Band_Type + 7.0), m (Band_Frequency + 7.0), (m (Band_Gain + 7.0) * band_scalar), band_q_eff (7.0, (m (Band_Gain + 7.0) * band_scalar)), band_slope_eff (7.0));
		}
	}
	if (yes (m (Band_Update + 8.0)) && (yes (m (Band_Dyn_On + 8.0)) || (AF_Clock >= m (AF_Due + 8.0)))) {
		m (AF_Due + 8.0) = (AF_Clock + 32.0);
		m (Band_Update + 8.0) = 0.0;
		if (!same (m (Band_Enabled + 8.0), BAND_STATE_ENABLED)) {
			band_off (band9);
		} else if (yes (m (Band_Dyn_On + 8.0)) && yes (band_dyn_capable (m (Band_Type + 8.0)))) {
			band_dyn_set_filter (band9, 8.0, band_scalar);
		} else {
			band_dyn_reset (band9);
			band_set_filter (band9, m (Band_Type + 8.0), m (Band_Frequency + 8.0), (m (Band_Gain + 8.0) * band_scalar), band_q_eff (8.0, (m (Band_Gain + 8.0) * band_scalar)), band_slope_eff (8.0));
		}
	}
	if (yes (m (Band_Update + 9.0)) && (yes (m (Band_Dyn_On + 9.0)) || (AF_Clock >= m (AF_Due + 9.0)))) {
		m (AF_Due + 9.0) = (AF_Clock + 32.0);
		m (Band_Update + 9.0) = 0.0;
		if (!same (m (Band_Enabled + 9.0), BAND_STATE_ENABLED)) {
			band_off (band10);
		} else if (yes (m (Band_Dyn_On + 9.0)) && yes (band_dyn_capable (m (Band_Type + 9.0)))) {
			band_dyn_set_filter (band10, 9.0, band_scalar);
		} else {
			band_dyn_reset (band10);
			band_set_filter (band10, m (Band_Type + 9.0), m (Band_Frequency + 9.0), (m (Band_Gain + 9.0) * band_scalar), band_q_eff (9.0, (m (Band_Gain + 9.0) * band_scalar)), band_slope_eff (9.0));
		}
	}
	if (yes (m (Band_Update + 10.0)) && (yes (m (Band_Dyn_On + 10.0)) || (AF_Clock >= m (AF_Due + 10.0)))) {
		m (AF_Due + 10.0) = (AF_Clock + 32.0);
		m (Band_Update + 10.0) = 0.0;
		if (!same (m (Band_Enabled + 10.0), BAND_STATE_ENABLED)) {
			band_off (band11);
		} else if (yes (m (Band_Dyn_On + 10.0)) && yes (band_dyn_capable (m (Band_Type + 10.0)))) {
			band_dyn_set_filter (band11, 10.0, band_scalar);
		} else {
			band_dyn_reset (band11);
			band_set_filter (band11, m (Band_Type + 10.0), m (Band_Frequency + 10.0), (m (Band_Gain + 10.0) * band_scalar), band_q_eff (10.0, (m (Band_Gain + 10.0) * band_scalar)), band_slope_eff (10.0));
		}
	}
	if (yes (m (Band_Update + 11.0)) && (yes (m (Band_Dyn_On + 11.0)) || (AF_Clock >= m (AF_Due + 11.0)))) {
		m (AF_Due + 11.0) = (AF_Clock + 32.0);
		m (Band_Update + 11.0) = 0.0;
		if (!same (m (Band_Enabled + 11.0), BAND_STATE_ENABLED)) {
			band_off (band12);
		} else if (yes (m (Band_Dyn_On + 11.0)) && yes (band_dyn_capable (m (Band_Type + 11.0)))) {
			band_dyn_set_filter (band12, 11.0, band_scalar);
		} else {
			band_dyn_reset (band12);
			band_set_filter (band12, m (Band_Type + 11.0), m (Band_Frequency + 11.0), (m (Band_Gain + 11.0) * band_scalar), band_q_eff (11.0, (m (Band_Gain + 11.0) * band_scalar)), band_slope_eff (11.0));
		}
	}
	if (yes (m (Band_Update + 12.0)) && (yes (m (Band_Dyn_On + 12.0)) || (AF_Clock >= m (AF_Due + 12.0)))) {
		m (AF_Due + 12.0) = (AF_Clock + 32.0);
		m (Band_Update + 12.0) = 0.0;
		if (!same (m (Band_Enabled + 12.0), BAND_STATE_ENABLED)) {
			band_off (band13);
		} else if (yes (m (Band_Dyn_On + 12.0)) && yes (band_dyn_capable (m (Band_Type + 12.0)))) {
			band_dyn_set_filter (band13, 12.0, band_scalar);
		} else {
			band_dyn_reset (band13);
			band_set_filter (band13, m (Band_Type + 12.0), m (Band_Frequency + 12.0), (m (Band_Gain + 12.0) * band_scalar), band_q_eff (12.0, (m (Band_Gain + 12.0) * band_scalar)), band_slope_eff (12.0));
		}
	}
	if (yes (m (Band_Update + 13.0)) && (yes (m (Band_Dyn_On + 13.0)) || (AF_Clock >= m (AF_Due + 13.0)))) {
		m (AF_Due + 13.0) = (AF_Clock + 32.0);
		m (Band_Update + 13.0) = 0.0;
		if (!same (m (Band_Enabled + 13.0), BAND_STATE_ENABLED)) {
			band_off (band14);
		} else if (yes (m (Band_Dyn_On + 13.0)) && yes (band_dyn_capable (m (Band_Type + 13.0)))) {
			band_dyn_set_filter (band14, 13.0, band_scalar);
		} else {
			band_dyn_reset (band14);
			band_set_filter (band14, m (Band_Type + 13.0), m (Band_Frequency + 13.0), (m (Band_Gain + 13.0) * band_scalar), band_q_eff (13.0, (m (Band_Gain + 13.0) * band_scalar)), band_slope_eff (13.0));
		}
	}
	if (yes (m (Band_Update + 14.0)) && (yes (m (Band_Dyn_On + 14.0)) || (AF_Clock >= m (AF_Due + 14.0)))) {
		m (AF_Due + 14.0) = (AF_Clock + 32.0);
		m (Band_Update + 14.0) = 0.0;
		if (!same (m (Band_Enabled + 14.0), BAND_STATE_ENABLED)) {
			band_off (band15);
		} else if (yes (m (Band_Dyn_On + 14.0)) && yes (band_dyn_capable (m (Band_Type + 14.0)))) {
			band_dyn_set_filter (band15, 14.0, band_scalar);
		} else {
			band_dyn_reset (band15);
			band_set_filter (band15, m (Band_Type + 14.0), m (Band_Frequency + 14.0), (m (Band_Gain + 14.0) * band_scalar), band_q_eff (14.0, (m (Band_Gain + 14.0) * band_scalar)), band_slope_eff (14.0));
		}
	}
	if (yes (m (Band_Update + 15.0)) && (yes (m (Band_Dyn_On + 15.0)) || (AF_Clock >= m (AF_Due + 15.0)))) {
		m (AF_Due + 15.0) = (AF_Clock + 32.0);
		m (Band_Update + 15.0) = 0.0;
		if (!same (m (Band_Enabled + 15.0), BAND_STATE_ENABLED)) {
			return band_off (band16);
		}
		if (yes (m (Band_Dyn_On + 15.0)) && yes (band_dyn_capable (m (Band_Type + 15.0)))) {
			return band_dyn_set_filter (band16, 15.0, band_scalar);
		}
		band_dyn_reset (band16);
		return band_set_filter (band16, m (Band_Type + 15.0), m (Band_Frequency + 15.0), (m (Band_Gain + 15.0) * band_scalar), band_q_eff (15.0, (m (Band_Gain + 15.0) * band_scalar)), band_slope_eff (15.0));
	}
	return 0;
}

/*
 * The band is off or bypassed: forget its dynamics, and glide to nothing at the normal rate
 */
template <class S> double band_off (S& self)
{
	band_dyn_reset (self);
	return ri_off (self.filter);
}

/*
 * The band is no longer dynamic: forget its state
 */
template <class S> double band_dyn_reset (S& self)
{
	self.dms0 = (self.dms1 = (self.dg = (self.dg1 = (self.dg2 = (self.dgap = 0.0)))));
	self.dcnt = 0.0;
	self.dlive = (self.dpend = 0.0);
	if (yes (self.dpar)) {
		self.dpar = 0.0;
		ri_off (self.pfilt);
	}
	return self.pk = (self.pkstep = (self.pcnt = 0.0));
}

template <class S> double ri_off (S& self)
{
	if (self.domain == 1.0) {
		m (AF_Requests + (self.idx * 8.0)) = 0.0;
		AF_Pending = band (AF_Pending, (65535.0 - shl (1.0, self.idx)));
	}
	{ double& t_17 = m (self.plan + 0.0); t_17 = (m (self.plan + 1.0) = 0.0); };
	return ri_accept (self, 32.0);
}

template <class S> double ri_accept (S& self, double interval)
{
	self.steps = interval;
	if (self.domain == 1.0) {
		if (self.tag == m (self.plan + 1.0)) {
			ri_commit (self, 0.0);
			if (yes (self.nrun) && (self.goal == 0.0)) {
				return ri_fade (self, 1.0);
			}
			return 0;
		}
		if (self.wet <= 0.0) {
			ri_commit (self, 1.0);
			if (yes (self.nrun)) {
				return ri_fade (self, 1.0);
			}
			return 0;
		}
		return ri_fade (self, 0.0);
	}
	return 0;
}

template <class S> double ri_commit (S& self, double reset_state)
{
	self.nrun = m (self.plan + 0.0);
	self.tag = m (self.plan + 1.0);
	self.ramp_left = (yes (reset_state) ? 0.0 : self.steps);
	if (self.nrun > 0.0) {
		ri_load (self.s1, (self.plan + 4.0), self.steps, reset_state);
	}
	if (self.nrun > 1.0) {
		ri_load (self.s2, (self.plan + 28.0), self.steps, reset_state);
	}
	if (self.nrun > 2.0) {
		ri_load (self.s3, (self.plan + 52.0), self.steps, reset_state);
	}
	if (self.nrun > 3.0) {
		ri_load (self.s4, (self.plan + 76.0), self.steps, reset_state);
	}
	if (self.nrun > 4.0) {
		ri_load (self.s5, (self.plan + 100.0), self.steps, reset_state);
	}
	if (self.nrun > 5.0) {
		ri_load (self.s6, (self.plan + 124.0), self.steps, reset_state);
	}
	if (self.nrun > 6.0) {
		ri_load (self.s7, (self.plan + 148.0), self.steps, reset_state);
	}
	if (self.nrun > 7.0) {
		ri_load (self.s8, (self.plan + 172.0), self.steps, reset_state);
	}
	if (self.nrun > 8.0) {
		ri_load (self.s9, (self.plan + 196.0), self.steps, reset_state);
	}
	if (self.nrun > 9.0) {
		ri_load (self.s10, (self.plan + 220.0), self.steps, reset_state);
	}
	if (self.nrun > 10.0) {
		ri_load (self.s11, (self.plan + 244.0), self.steps, reset_state);
	}
	if (self.nrun > 11.0) {
		ri_load (self.s12, (self.plan + 268.0), self.steps, reset_state);
	}
	if (self.nrun > 12.0) {
		ri_load (self.s13, (self.plan + 292.0), self.steps, reset_state);
	}
	if (self.nrun > 13.0) {
		ri_load (self.s14, (self.plan + 316.0), self.steps, reset_state);
	}
	if (self.nrun > 14.0) {
		ri_load (self.s15, (self.plan + 340.0), self.steps, reset_state);
	}
	if (self.nrun > 15.0) {
		ri_load (self.s16, (self.plan + 364.0), self.steps, reset_state);
	}
	if (self.nrun > 16.0) {
		ri_load (self.s17, (self.plan + 388.0), self.steps, reset_state);
	}
	if (self.nrun > 17.0) {
		ri_load (self.s18, (self.plan + 412.0), self.steps, reset_state);
	}
	if (self.nrun > 18.0) {
		ri_load (self.s19, (self.plan + 436.0), self.steps, reset_state);
	}
	if (self.nrun > 19.0) {
		return ri_load (self.s20, (self.plan + 460.0), self.steps, reset_state);
	}
	return 0;
}

template <class S> double ri_load (S& self, double r, double steps, double reset_state)
{
	double inv = 0, pp = 0, qq = 0;
	self.kind = m (r + 0.0);
	self.first = ((m (r + 1.0) == 1.0) ? 1.0 : 0.0);
	inv = (1.0 / steps);
	if (self.kind == 6.0) {
		if (yes (reset_state)) {
			nv_reset (self);
		} else if (yes (self.packed)) {
			nt_restore (self);
		}
		self.target.md = m (r + 5.0);
		self.target.mp = m (r + 6.0);
		self.target.mr = m (r + 7.0);
		self.target.mq = m (r + 8.0);
		self.target.mo1 = m (r + 10.0);
		self.target.cp = m (r + 11.0);
		self.target.nv_k = m (r + 13.0);
		self.checked = 0.0;
		if (!yes (self.ready)) {
			self.ready = 1.0;
			self.left = 0.0;
			nv_land (self);
			nt_pack (self);
			return self.checked = 1.0;
		}
		self.left = steps;
		self.step_md = ((self.target.md - self.md) * inv);
		self.step_mp = ((self.target.mp - self.mp) * inv);
		self.step_mr = ((self.target.mr - self.mr) * inv);
		self.step_mq = ((self.target.mq - self.mq) * inv);
		self.step_mo1 = ((self.target.mo1 - self.mo1) * inv);
		self.step_cp = ((self.target.cp - self.cp) * inv);
		return self.step_nv_k = ((self.target.nv_k - self.nv_k) * inv);
	}
	if (yes (reset_state)) {
		bs_reset (self);
	} else if (yes (self.active)) {
		bs_restore (self);
	}
	self.cold.mfirst = self.first;
	self.used = ((self.kind == 2.0) ? 1.0 : 2.0);
	self.flat = (((((self.kind == 3.0) || (self.kind == 4.0)) || (self.kind == 7.0)) && (m (r + 4.0) == 0.0)) ? 1.0 : 0.0);
	self.cold.target.md = m (r + 5.0);
	self.cold.target.mp = m (r + 6.0);
	self.cold.target.mr = m (r + 7.0);
	self.cold.target.mq = m (r + 8.0);
	self.cold.target.mo0 = m (r + 9.0);
	self.cold.target.mo1 = m (r + 10.0);
	self.cold.target.cp = m (r + 11.0);
	self.cold.target.cd = m (r + 12.0);
	pp = (self.cold.target.jp = (self.cold.target.mp - self.cold.target.mr));
	qq = (self.cold.target.jq = (self.cold.target.mq - self.cold.target.mr));
	self.cold.target.mt = (yes (self.first) ? 1.0 : m (r + 14.0));
	self.cold.target.co = (1.0 - self.cold.target.cd);
	self.mt_dirty = 1.0;
	self.bg_slim = 0.0;
	self.checked = 0.0;
	if (!yes (self.cold.j9_ready)) {
		self.cold.j9_ready = 1.0;
		self.cold.j9_left = 0.0;
		j9_land (self.cold);
		return bs_prepare (self);
	}
	self.cold.j9_left = steps;
	self.cold.step_md = ((self.cold.target.md - self.cold.md) * inv);
	self.cold.step_mp = ((self.cold.target.mp - self.cold.mp) * inv);
	self.cold.step_mr = ((self.cold.target.mr - self.cold.mr) * inv);
	self.cold.step_mq = ((self.cold.target.mq - self.cold.mq) * inv);
	self.cold.step_mo0 = ((self.cold.target.mo0 - self.cold.mo0) * inv);
	self.cold.step_mo1 = ((self.cold.target.mo1 - self.cold.mo1) * inv);
	self.cold.step_cp = ((self.cold.target.cp - self.cold.cp) * inv);
	self.cold.step_cd = ((self.cold.target.cd - self.cold.cd) * inv);
	return self.cold.step_co = ((self.cold.target.co - self.cold.co) * inv);
}

template <class S> double nv_reset (S& self)
{
	return self.ready = (self.packed = (self.checked = (self.left = (self.mz0 = (self.mz1 = (self.r_mz0 = (self.r_mz1 = (self.z0 = (self.z1 = (self.r_z0 = (self.r_z1 = (self.xprev = (self.r_xprev = (self.nv_v = (self.nv_rv = 0.0)))))))))))))));
}

template <class S> double nt_restore (S& self)
{
	double t = 0;
	if (self.packed >= 2.0) {
		if (self.packed == 2.0) {
			t = self.mz0;
			self.mz0 = ((self.ni00 * self.nz0) + (self.ni01 * self.nz1));
			self.mz1 = ((self.ni10 * self.nz0) + (self.ni11 * self.nz1));
			self.r_mz0 = ((self.ni00 * self.rnz0) + (self.ni01 * self.rnz1));
			self.r_mz1 = ((self.ni10 * self.rnz0) + (self.ni11 * self.rnz1));
		} else {
			self.mz0 = (self.npP * (self.nz0 + self.nz1));
			self.mz1 = (self.npR * (self.nz1 - self.nz0));
			self.r_mz0 = (self.npP * (self.rnz0 + self.rnz1));
			self.r_mz1 = (self.npR * (self.rnz1 - self.rnz0));
		}
		self.nv_v = ((-(self.ns0 + (self.nv_k * self.xprev))) * self.npIcp);
		self.nv_rv = ((-(self.rns0 + (self.nv_k * self.r_xprev))) * self.npIcp);
		return self.packed = 0.0;
	}
	return nv_restore (self);
}

template <class S> double nv_restore (S& self)
{
	if (yes (self.packed)) {
		self.mz0 = ((self.xprev + (self.nt00 * self.z0)) + (self.nt01 * self.z1));
		self.mz1 = (self.nt10 * self.z0);
		self.r_mz0 = ((self.r_xprev + (self.nt00 * self.r_z0)) + (self.nt01 * self.r_z1));
		self.r_mz1 = (self.nt10 * self.r_z0);
		return self.packed = 0.0;
	}
	return 0;
}

template <class S> double nv_land (S& self)
{
	self.md = self.target.md;
	self.mp = self.target.mp;
	self.mr = self.target.mr;
	self.mq = self.target.mq;
	self.mo1 = self.target.mo1;
	self.cp = self.target.cp;
	return self.nv_k = self.target.nv_k;
}

template <class S> double nt_pack (S& self)
{
	double pp = 0, qq = 0, c = 0, D = 0, E = 0, f = 0, h0 = 0, h1 = 0, u = 0, v = 0, w = 0, z = 0, det = 0, iv = 0, cond = 0, t = 0;
	pp = (self.mp - self.mr);
	qq = (self.mq - self.mr);
	if (((pp > 0.0) && (self.mr > 0.0)) && (fabs (self.cp) > 1e-06)) {
		self.npP = pp;
		self.npR = self.mr;
		self.npIcp = (1.0 / self.cp);
		self.a1 = (pp - qq);
		self.a2 = (pp + (qq - 1.0));
		self.npB0 = (self.md + self.nv_k);
		c = (1.0 - self.md);
		D = self.mo1;
		E = ((c * (1.0 - qq)) + (D * self.mr));
		f = (((-c) * self.mr) + (D * (pp - 1.0)));
		self.npC0 = ((c * pp) - (D * self.mr));
		self.npC1 = ((c * pp) + (D * self.mr));
		self.npPv = ((-self.nv_k) * (1.0 + self.cp));
		self.ns0 = (((-self.cp) * self.nv_v) - (self.nv_k * self.xprev));
		self.rns0 = (((-self.cp) * self.nv_rv) - (self.nv_k * self.r_xprev));
		h0 = most (fabs (c), fabs (D));
		h1 = most (fabs (E), fabs (f));
		cond = 1e+20;
		if ((h0 > 0.0) && (h1 > 0.0)) {
			u = (c / h0);
			v = (D / h0);
			w = (E / h1);
			z = (f / h1);
			det = ((u * z) - (v * w));
			if (fabs (det) > 1e-14) {
				iv = (1.0 / det);
				self.ni00 = (z * (iv / h0));
				self.ni01 = ((-v) * (iv / h1));
				self.ni10 = ((-w) * (iv / h0));
				self.ni11 = (u * (iv / h1));
				cond = (most ((fabs (c) + fabs (D)), (fabs (E) + fabs (f))) * most ((fabs (self.ni00) + fabs (self.ni01)), (fabs (self.ni10) + fabs (self.ni11))));
			}
		}
		if (cond < 1000000.0) {
			self.nz0 = ((c * self.mz0) + (D * self.mz1));
			self.nz1 = ((E * self.mz0) + (f * self.mz1));
			self.rnz0 = ((c * self.r_mz0) + (D * self.r_mz1));
			self.rnz1 = ((E * self.r_mz0) + (f * self.r_mz1));
			return self.packed = 2.0;
		}
		t = (0.5 * (self.mz0 / pp));
		self.nz0 = (t - (0.5 * (self.mz1 / self.mr)));
		self.nz1 = (t + (0.5 * (self.mz1 / self.mr)));
		t = (0.5 * (self.r_mz0 / pp));
		self.rnz0 = (t - (0.5 * (self.r_mz1 / self.mr)));
		self.rnz1 = (t + (0.5 * (self.r_mz1 / self.mr)));
		return self.packed = 3.0;
	}
	return nu_pack (self);
}

template <class S> double nu_pack (S& self)
{
	double det = 0, norm = 0, iv0 = 0, iv1 = 0;
	self.a1 = (self.mp - self.mq);
	self.a2 = (self.mp + ((self.mq - (2.0 * self.mr)) - 1.0));
	self.nt00 = ((1.0 - self.mp) + self.mr);
	self.nt01 = self.a2;
	self.nt10 = self.mr;
	det = fabs ((self.a2 * self.mr));
	norm = (most ((fabs (self.nt00) + fabs (self.a2)), fabs (self.mr)) * most (fabs (self.a2), (fabs (self.nt00) + fabs (self.mr))));
	if ((det > 1e-20) && (norm < (1000000.0 * det))) {
		iv0 = (1.0 / self.mr);
		iv1 = (1.0 / self.a2);
		self.z0 = ((-self.mz1) * iv0);
		self.r_z0 = ((-self.r_mz1) * iv0);
		self.z1 = (((self.mz0 - self.xprev) + (self.nt00 * self.z0)) * iv1);
		self.r_z1 = (((self.r_mz0 - self.r_xprev) + (self.nt00 * self.r_z0)) * iv1);
		self.nt00 = (-self.nt00);
		self.nt10 = (-self.nt10);
		self.nc0 = (self.md - 1.0);
		self.nc1 = ((self.nc0 * ((1.0 - self.mq) + self.mr)) - (self.mr * self.mo1));
		return self.packed = 1.0;
	}
	return 0;
}

template <class S> double bs_reset (S& self)
{
	ux_reset (self);
	self.cold.r_mz0 = (self.cold.r_mz1 = (self.cold.r_cz0 = (self.hot.r_z0 = (self.hot.r_z1 = (self.hot.r_z2 = (self.mt_dirty = (self.bs_ready = 0.0)))))));
	return self.bg_slim = 0.0;
}

template <class S> double ux_reset (S& self)
{
	self.active = (self.degree = (self.checked = 0.0));
	jo_reset (self.cold);
	return self.hot.z0 = (self.hot.z1 = (self.hot.z2 = 0.0));
}

template <class S> double jo_reset (S& self)
{
	jx_reset (self);
	return self.jo_dfpacked = (self.jo_dfchecked = 0.0);
}

template <class S> double jx_reset (S& self)
{
	ss_reset (self);
	return j9_reset (self);
}

template <class S> double ss_reset (S& self)
{
	self.ss_packed = (self.ss_outstate = (self.sx_fastmode = 0.0));
	self.ss_used = 0.0;
	self.ss_zero = 0.0;
	return jg_reset (self);
}

template <class S> double jg_reset (S& self)
{
	return self.mz0 = (self.mz1 = (self.cz0 = (self.jg_ready = (self.jg_left = 0.0))));
}

template <class S> double j9_reset (S& self)
{
	return self.mz0 = (self.mz1 = (self.cz0 = (self.j9_ready = (self.j9_left = 0.0))));
}

template <class S> double bs_restore (S& self)
{
	double x = 0, y = 0, z = 0;
	if (yes (self.active)) {
		if (self.active == 4.0) {
			self.cold.mz0 = (self.hot.ep * (self.hot.z0 + self.hot.z1));
			self.cold.mz1 = ((self.hot.eq * (self.hot.z1 - self.hot.z0)) * self.edge_invt);
			self.cold.cz0 = (self.hot.z2 * self.edge_invg);
		} else if (self.active >= 3.0) {
			self.cold.mz0 = self.hot.z0;
			if (!yes (self.first)) {
				self.cold.mz1 = (self.hot.z1 * self.edge_invt);
			}
			self.cold.cz0 = (self.hot.z2 * self.edge_invg);
		} else {
			x = self.hot.z0;
			y = self.hot.z1;
			z = self.hot.z2;
			if (self.degree == 3.0) {
				self.cold.mz0 = (((self.i00 * x) + (self.i01 * y)) + (self.i02 * z));
				self.cold.mz1 = (((self.i10 * x) + (self.i11 * y)) + (self.i12 * z));
				self.cold.cz0 = (((self.i20 * x) + (self.i21 * y)) + (self.i22 * z));
			} else if (self.degree == 2.0) {
				self.cold.mz0 = ((self.i00 * x) + (self.i01 * y));
				if (yes (self.first)) {
					self.cold.cz0 = ((self.i10 * x) + (self.i11 * y));
				} else {
					self.cold.mz1 = ((self.i10 * x) + (self.i11 * y));
				}
			} else {
				self.cold.mz0 = (self.i00 * x);
			}
		}
	}
	if (yes (self.active)) {
		if (self.active == 4.0) {
			self.cold.r_mz0 = (self.hot.ep * (self.hot.r_z0 + self.hot.r_z1));
			self.cold.r_mz1 = ((self.hot.eq * (self.hot.r_z1 - self.hot.r_z0)) * self.edge_invt);
			self.cold.r_cz0 = (self.hot.r_z2 * self.edge_invg);
		} else if (self.active >= 3.0) {
			self.cold.r_mz0 = self.hot.r_z0;
			if (!yes (self.first)) {
				self.cold.r_mz1 = (self.hot.r_z1 * self.edge_invt);
			}
			self.cold.r_cz0 = (self.hot.r_z2 * self.edge_invg);
		} else {
			x = self.hot.r_z0;
			y = self.hot.r_z1;
			z = self.hot.r_z2;
			if (self.degree == 3.0) {
				self.cold.r_mz0 = (((self.i00 * x) + (self.i01 * y)) + (self.i02 * z));
				self.cold.r_mz1 = (((self.i10 * x) + (self.i11 * y)) + (self.i12 * z));
				self.cold.r_cz0 = (((self.i20 * x) + (self.i21 * y)) + (self.i22 * z));
			} else if (self.degree == 2.0) {
				self.cold.r_mz0 = ((self.i00 * x) + (self.i01 * y));
				if (yes (self.first)) {
					self.cold.r_cz0 = ((self.i10 * x) + (self.i11 * y));
				} else {
					self.cold.r_mz1 = ((self.i10 * x) + (self.i11 * y));
				}
			} else {
				self.cold.r_mz0 = (self.i00 * x);
			}
		}
	}
	return self.active = 0.0;
}

template <class S> double j9_land (S& self)
{
	self.mt = self.target.mt;
	self.md = self.target.md;
	self.mp = self.target.mp;
	self.mr = self.target.mr;
	self.mq = self.target.mq;
	self.mo0 = self.target.mo0;
	self.mo1 = self.target.mo1;
	self.cp = self.target.cp;
	self.cd = self.target.cd;
	return self.co = self.target.co;
}

template <class S> double bs_prepare (S& self)
{
	if (yes (self.bg_slim)) {
		self.cold.target.jp = (self.cold.target.mp - self.cold.target.mr);
		self.cold.target.jq = (self.cold.target.mq - self.cold.target.mr);
		self.cold.mt = (self.cold.target.mt = (yes (self.first) ? 1.0 : sqrt ((self.cold.target.jq / self.cold.target.jp))));
		self.cold.co = (self.cold.target.co = (1.0 - self.cold.target.cd));
		self.bg_slim = 0.0;
	}
	if (yes (self.mt_dirty)) {
		mt_expand (self);
	}
	if (!yes (self.checked)) {
		bs_pack (self);
		return self.checked = 1.0;
	}
	return 0;
}

template <class S> double mt_expand (S& self)
{
	double dc = 0, ny = 0, g = 0, bny = 0;
	if (yes (self.mt_dirty)) {
		self.rb0 = self.cold.target.md;
		g = (self.cold.target.md + self.cold.target.mo0);
		if (yes (self.first)) {
			self.ra1 = (self.cold.target.mp - 1.0);
			self.ra2 = (self.rb2 = 0.0);
			self.rb1 = ((self.cold.target.mp * g) - self.rb0);
		} else {
			dc = (2.0 * self.cold.target.jp);
			ny = (2.0 * self.cold.target.jq);
			self.ra1 = (self.cold.target.jp - self.cold.target.jq);
			self.ra2 = (self.cold.target.jp + (self.cold.target.jq - 1.0));
			bny = ((ny * self.rb0) + ((2.0 * self.cold.target.mr) * self.cold.target.mo1));
			self.rb1 = (0.5 * ((g * dc) - bny));
			self.rb2 = ((0.5 * ((g * dc) + bny)) - self.rb0);
		}
		self.rd0 = self.cold.target.cd;
		self.rh1 = (self.cold.target.cp - 1.0);
		self.rd1 = (self.cold.target.cp - self.rd0);
		return self.mt_dirty = 0.0;
	}
	return 0;
}

template <class S> double bs_pack (S& self)
{
	if (!yes (self.active) && (self.cold.j9_left <= 0.0)) {
		ux_coefficients (self);
		if (yes (self.flat)) {
			bs_edge_pack (self);
		} else if (self.used > 1.0) {
			if (yes (self.first)) {
				bs_pack_parallel_first (self);
				if (!yes (self.active)) {
					bs_pack_first (self);
				}
			} else {
				bs_pack_parallel (self);
				if (!yes (self.active)) {
					bs_edge_pack (self);
				}
			}
		} else if (yes (self.first)) {
			bs_pack_one (self);
		} else {
			bs_pack_main (self);
		}
		if ((!yes (self.active) && !yes (self.first)) && (self.used > 1.0)) {
			return bs_edge_pack (self);
		}
		return 0;
	}
	return 0;
}

template <class S> double ux_coefficients (S& self)
{
	self.hot.pa1 = self.ra1;
	self.hot.pa2 = self.ra2;
	self.hot.pp = self.rh1;
	if (self.used > 1.0) {
		self.hot.b0 = (self.rb0 * self.rd0);
		self.hot.b1 = ((self.rb1 * self.rd0) + (self.rb0 * self.rd1));
		self.hot.b2 = ((self.rb2 * self.rd0) + (self.rb1 * self.rd1));
		self.hot.b3 = (self.rb2 * self.rd1);
		self.hot.a1 = (self.ra1 + self.rh1);
		self.hot.a2 = (self.ra2 + (self.ra1 * self.rh1));
		return self.hot.a3 = (self.ra2 * self.rh1);
	}
	self.hot.b0 = self.rb0;
	self.hot.b1 = self.rb1;
	self.hot.b2 = self.rb2;
	self.hot.a1 = self.ra1;
	return self.hot.a2 = self.ra2;
}

template <class S> double bs_edge_pack (S& self)
{
	double t = 0, g = 0, iv = 0, P = 0, Q = 0, ratio = 0, v = 0, w = 0;
	t = (yes (self.first) ? 1.0 : self.cold.mt);
	g = (yes (self.flat) ? 1.0 : self.cold.cd);
	iv = (1.0 / (t * g));
	self.edge_invt = (g * iv);
	self.edge_invg = (t * iv);
	self.hot.ep = (yes (self.first) ? self.cold.mp : self.cold.target.jp);
	self.hot.eq = (yes (self.first) ? 0.0 : self.cold.target.jq);
	self.hot.ecp = self.cold.cp;
	self.hot.ed = (self.cold.md * g);
	self.hot.eo0 = (self.cold.mo0 * g);
	self.hot.eo1 = (yes (self.first) ? 0.0 : ((self.cold.mo1 * g) * self.edge_invt));
	self.hot.eco = (self.cold.co * self.edge_invg);
	self.hot.z0 = self.cold.mz0;
	self.hot.r_z0 = self.cold.r_mz0;
	self.hot.z1 = (yes (self.first) ? 0.0 : (self.cold.mz1 * t));
	self.hot.r_z1 = (yes (self.first) ? 0.0 : (self.cold.r_mz1 * t));
	self.hot.z2 = (self.cold.cz0 * g);
	self.hot.r_z2 = (self.cold.r_cz0 * g);
	self.active = (yes (self.flat) ? 3.0 : 4.0);
	self.degree = (yes (self.first) ? 2.0 : 3.0);
	if (!yes (self.flat) && (fabs (self.cold.co) > 1e-100)) {
		self.hot.eca = (1.0 - self.cold.cp);
		self.hot.ecb = (self.hot.eco * self.cold.cp);
		self.hot.z2 = (self.cold.cz0 * self.cold.co);
		self.hot.r_z2 = (self.cold.r_cz0 * self.cold.co);
		self.edge_invg = (1.0 / self.cold.co);
		self.active = 4.0;
	} else if (!yes (self.flat)) {
		self.active = 5.0;
	}
	if (!yes (self.flat) && (self.active == 4.0)) {
		P = self.hot.ep;
		Q = self.hot.eq;
		ratio = ((least (fabs (P), fabs (Q)) > 1e-20) ? (1.0 + (most (fabs (P), fabs (Q)) / least (fabs (P), fabs (Q)))) : 1e+20);
		if (ratio < 1000000.0) {
			v = (self.hot.z0 / P);
			w = (self.hot.z1 / Q);
			self.hot.z0 = (0.5 * (v - w));
			self.hot.z1 = (0.5 * (v + w));
			v = (self.hot.r_z0 / P);
			w = (self.hot.r_z1 / Q);
			self.hot.r_z0 = (0.5 * (v - w));
			self.hot.r_z1 = (0.5 * (v + w));
			self.hot.ea1 = (P - Q);
			self.hot.ea2 = (P + (Q - 1.0));
			self.hot.eb0 = ((self.hot.eo0 * P) - (self.hot.eo1 * Q));
			return self.hot.eb1 = ((self.hot.eo0 * P) + (self.hot.eo1 * Q));
		}
		self.active = 5.0;
		self.hot.z2 = (self.cold.cz0 * g);
		self.hot.r_z2 = (self.cold.r_cz0 * g);
		return self.edge_invg = (t * iv);
	}
	return 0;
}

template <class S> double bs_pack_parallel_first (S& self)
{
	double a00 = 0, a01 = 0, a10 = 0, a11 = 0, m00 = 0, m01 = 0, m10 = 0, m11 = 0, c0 = 0, c1 = 0, t0 = 0, t1 = 0, scale0 = 0, scale1 = 0, det = 0, norm = 0, invnorm = 0, r = 0, gap = 0;
	c0 = (self.cold.cd * self.cold.mo0);
	a00 = (1.0 - self.cold.mp);
	a01 = 0.0;
	c1 = self.cold.co;
	a10 = (self.cold.cp * self.cold.mo0);
	a11 = (1.0 - self.cold.cp);
	m00 = c0;
	m01 = c1;
	t0 = ((c0 * a00) + (c1 * a10));
	t1 = ((c0 * a01) + (c1 * a11));
	m10 = (t0 + (self.hot.a1 * c0));
	m11 = (t1 + (self.hot.a1 * c1));
	gap = (self.hot.pa1 - self.hot.pp);
	if (fabs (gap) > 1e-20) {
		m10 = ((t0 + (self.hot.pa1 * c0)) / gap);
		m00 = (c0 - m10);
		m11 = ((t1 + (self.hot.pa1 * c1)) / gap);
		m01 = (c1 - m11);
		scale0 = (fabs (m00) + fabs (m01));
		scale1 = (fabs (m10) + fabs (m11));
		if ((scale0 > 1e-100) && (scale1 > 1e-100)) {
			r = (1.0 / scale0);
			m00 *= r;
			m01 *= r;
			r = (1.0 / scale1);
			m10 *= r;
			m11 *= r;
			self.i00 = m11;
			self.i01 = (-m01);
			self.i10 = (-m10);
			self.i11 = m00;
			det = ((m00 * m11) - (m01 * m10));
			norm = most ((fabs (m00) + fabs (m01)), (fabs (m10) + fabs (m11)));
			invnorm = most ((fabs (self.i00) + fabs (self.i01)), (fabs (self.i10) + fabs (self.i11)));
			self.condition = ((fabs (det) > 0.0) ? (norm * (invnorm / fabs (det))) : 1e+20);
			if ((self.condition < 1000000.0) && (fabs (det) > 0.0)) {
				r = (1.0 / det);
				self.i00 *= (r / scale0);
				self.i01 *= (r / scale1);
				self.i10 *= (r / scale0);
				self.i11 *= (r / scale1);
				self.hot.z0 = (((m00 * self.cold.mz0) + (m01 * self.cold.cz0)) * scale0);
				self.hot.r_z0 = (((m00 * self.cold.r_mz0) + (m01 * self.cold.r_cz0)) * scale0);
				self.hot.z1 = (((m10 * self.cold.mz0) + (m11 * self.cold.cz0)) * scale1);
				self.hot.r_z1 = (((m10 * self.cold.r_mz0) + (m11 * self.cold.r_cz0)) * scale1);
				self.hot.pu0 = (((m00 * self.cold.mp) + ((m01 * self.cold.cp) * self.cold.md)) * scale0);
				self.hot.pv = (((m10 * self.cold.mp) + ((m11 * self.cold.cp) * self.cold.md)) * scale1);
				self.active = 2.0;
				return self.degree = 2.0;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

template <class S> double bs_pack_first (S& self)
{
	double a00 = 0, a01 = 0, a10 = 0, a11 = 0, m00 = 0, m01 = 0, m10 = 0, m11 = 0, c0 = 0, c1 = 0, t0 = 0, t1 = 0, scale0 = 0, scale1 = 0, det = 0, norm = 0, invnorm = 0, r = 0, gap = 0;
	c0 = (self.cold.cd * self.cold.mo0);
	a00 = (1.0 - self.cold.mp);
	a01 = 0.0;
	c1 = self.cold.co;
	a10 = (self.cold.cp * self.cold.mo0);
	a11 = (1.0 - self.cold.cp);
	m00 = c0;
	m01 = c1;
	t0 = ((c0 * a00) + (c1 * a10));
	t1 = ((c0 * a01) + (c1 * a11));
	m10 = (t0 + (self.hot.a1 * c0));
	m11 = (t1 + (self.hot.a1 * c1));
	scale0 = (fabs (m00) + fabs (m01));
	scale1 = (fabs (m10) + fabs (m11));
	if ((scale0 > 1e-100) && (scale1 > 1e-100)) {
		r = (1.0 / scale0);
		m00 *= r;
		m01 *= r;
		r = (1.0 / scale1);
		m10 *= r;
		m11 *= r;
		self.i00 = m11;
		self.i01 = (-m01);
		self.i10 = (-m10);
		self.i11 = m00;
		det = ((m00 * m11) - (m01 * m10));
		norm = most ((fabs (m00) + fabs (m01)), (fabs (m10) + fabs (m11)));
		invnorm = most ((fabs (self.i00) + fabs (self.i01)), (fabs (self.i10) + fabs (self.i11)));
		self.condition = ((fabs (det) > 0.0) ? (norm * (invnorm / fabs (det))) : 1e+20);
		if ((self.condition < 1000000.0) && (fabs (det) > 0.0)) {
			r = (1.0 / det);
			self.i00 *= (r / scale0);
			self.i01 *= (r / scale1);
			self.i10 *= (r / scale0);
			self.i11 *= (r / scale1);
			self.hot.z0 = (((m00 * self.cold.mz0) + (m01 * self.cold.cz0)) * scale0);
			self.hot.r_z0 = (((m00 * self.cold.r_mz0) + (m01 * self.cold.r_cz0)) * scale0);
			self.hot.z1 = (((m10 * self.cold.mz0) + (m11 * self.cold.cz0)) * scale1);
			self.hot.r_z1 = (((m10 * self.cold.r_mz0) + (m11 * self.cold.r_cz0)) * scale1);
			self.active = 1.0;
			return self.degree = 2.0;
		}
		return 0;
	}
	return 0;
}

template <class S> double bs_pack_parallel (S& self)
{
	double a00 = 0, a01 = 0, a02 = 0, a10 = 0, a11 = 0, a12 = 0, a20 = 0, a21 = 0, a22 = 0, m00 = 0, m01 = 0, m02 = 0, m10 = 0, m11 = 0, m12 = 0, m20 = 0, m21 = 0, m22 = 0, c0 = 0, c1 = 0, c2 = 0, t0 = 0, t1 = 0, t2 = 0, scale0 = 0, scale1 = 0, scale2 = 0, det = 0, norm = 0, invnorm = 0, r = 0, gap = 0;
	c0 = (self.cold.cd * self.cold.mo0);
	a00 = ((1.0 - self.cold.mp) + self.cold.mr);
	a01 = (-self.cold.mr);
	a02 = 0.0;
	c1 = (self.cold.cd * self.cold.mo1);
	a10 = self.cold.mr;
	a11 = ((self.cold.mq - 1.0) - self.cold.mr);
	a12 = 0.0;
	c2 = self.cold.co;
	a20 = (self.cold.cp * self.cold.mo0);
	a21 = (self.cold.cp * self.cold.mo1);
	a22 = (1.0 - self.cold.cp);
	m00 = c0;
	m01 = c1;
	m02 = c2;
	t0 = (((c0 * a00) + (c1 * a10)) + (c2 * a20));
	t1 = (((c0 * a01) + (c1 * a11)) + (c2 * a21));
	t2 = (((c0 * a02) + (c1 * a12)) + (c2 * a22));
	m10 = (t0 + (self.hot.a1 * c0));
	m11 = (t1 + (self.hot.a1 * c1));
	m12 = (t2 + (self.hot.a1 * c2));
	m20 = (((((t0 * a00) + (t1 * a10)) + (t2 * a20)) + (self.hot.a1 * t0)) + (self.hot.a2 * c0));
	m21 = (((((t0 * a01) + (t1 * a11)) + (t2 * a21)) + (self.hot.a1 * t1)) + (self.hot.a2 * c1));
	m22 = (((((t0 * a02) + (t1 * a12)) + (t2 * a22)) + (self.hot.a1 * t2)) + (self.hot.a2 * c2));
	gap = ((self.hot.pa2 - (self.hot.pp * self.hot.pa1)) + (self.hot.pp * self.hot.pp));
	if (fabs (gap) > 1e-20) {
		m20 = ((((((t0 * a00) + (t1 * a10)) + (t2 * a20)) + (self.hot.pa1 * t0)) + (self.hot.pa2 * c0)) / gap);
		m00 = (c0 - m20);
		m10 = ((t0 + (self.hot.pa1 * m00)) + (self.hot.pp * m20));
		m21 = ((((((t0 * a01) + (t1 * a11)) + (t2 * a21)) + (self.hot.pa1 * t1)) + (self.hot.pa2 * c1)) / gap);
		m01 = (c1 - m21);
		m11 = ((t1 + (self.hot.pa1 * m01)) + (self.hot.pp * m21));
		m22 = ((((((t0 * a02) + (t1 * a12)) + (t2 * a22)) + (self.hot.pa1 * t2)) + (self.hot.pa2 * c2)) / gap);
		m02 = (c2 - m22);
		m12 = ((t2 + (self.hot.pa1 * m02)) + (self.hot.pp * m22));
		scale0 = ((fabs (m00) + fabs (m01)) + fabs (m02));
		scale1 = ((fabs (m10) + fabs (m11)) + fabs (m12));
		scale2 = ((fabs (m20) + fabs (m21)) + fabs (m22));
		if (((scale0 > 1e-100) && (scale1 > 1e-100)) && (scale2 > 1e-100)) {
			r = (1.0 / scale0);
			m00 *= r;
			m01 *= r;
			m02 *= r;
			r = (1.0 / scale1);
			m10 *= r;
			m11 *= r;
			m12 *= r;
			r = (1.0 / scale2);
			m20 *= r;
			m21 *= r;
			m22 *= r;
			self.i00 = ((m11 * m22) - (m12 * m21));
			self.i01 = (-((m01 * m22) - (m02 * m21)));
			self.i02 = ((m01 * m12) - (m02 * m11));
			self.i10 = (-((m10 * m22) - (m12 * m20)));
			self.i11 = ((m00 * m22) - (m02 * m20));
			self.i12 = (-((m00 * m12) - (m02 * m10)));
			self.i20 = ((m10 * m21) - (m11 * m20));
			self.i21 = (-((m00 * m21) - (m01 * m20)));
			self.i22 = ((m00 * m11) - (m01 * m10));
			det = (((m00 * self.i00) + (m01 * self.i10)) + (m02 * self.i20));
			norm = most (most (((fabs (m00) + fabs (m01)) + fabs (m02)), ((fabs (m10) + fabs (m11)) + fabs (m12))), ((fabs (m20) + fabs (m21)) + fabs (m22)));
			invnorm = most (most (((fabs (self.i00) + fabs (self.i01)) + fabs (self.i02)), ((fabs (self.i10) + fabs (self.i11)) + fabs (self.i12))), ((fabs (self.i20) + fabs (self.i21)) + fabs (self.i22)));
			self.condition = ((fabs (det) > 0.0) ? (norm * (invnorm / fabs (det))) : 1e+20);
			if ((self.condition < 1000000.0) && (fabs (det) > 0.0)) {
				r = (1.0 / det);
				self.i00 *= (r / scale0);
				self.i01 *= (r / scale1);
				self.i02 *= (r / scale2);
				self.i10 *= (r / scale0);
				self.i11 *= (r / scale1);
				self.i12 *= (r / scale2);
				self.i20 *= (r / scale0);
				self.i21 *= (r / scale1);
				self.i22 *= (r / scale2);
				self.hot.z0 = ((((m00 * self.cold.mz0) + (m01 * self.cold.mz1)) + (m02 * self.cold.cz0)) * scale0);
				self.hot.r_z0 = ((((m00 * self.cold.r_mz0) + (m01 * self.cold.r_mz1)) + (m02 * self.cold.r_cz0)) * scale0);
				self.hot.z1 = ((((m10 * self.cold.mz0) + (m11 * self.cold.mz1)) + (m12 * self.cold.cz0)) * scale1);
				self.hot.r_z1 = ((((m10 * self.cold.r_mz0) + (m11 * self.cold.r_mz1)) + (m12 * self.cold.r_cz0)) * scale1);
				self.hot.z2 = ((((m20 * self.cold.mz0) + (m21 * self.cold.mz1)) + (m22 * self.cold.cz0)) * scale2);
				self.hot.r_z2 = ((((m20 * self.cold.r_mz0) + (m21 * self.cold.r_mz1)) + (m22 * self.cold.r_cz0)) * scale2);
				self.hot.pu0 = ((((m00 * (self.cold.mp - self.cold.mr)) - (m01 * self.cold.mr)) + ((m02 * self.cold.cp) * self.cold.md)) * scale0);
				self.hot.pu1 = ((((m10 * (self.cold.mp - self.cold.mr)) - (m11 * self.cold.mr)) + ((m12 * self.cold.cp) * self.cold.md)) * scale1);
				self.hot.pv = ((((m20 * (self.cold.mp - self.cold.mr)) - (m21 * self.cold.mr)) + ((m22 * self.cold.cp) * self.cold.md)) * scale2);
				self.active = 2.0;
				return self.degree = 3.0;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

template <class S> double bs_pack_one (S& self)
{
	double a00 = 0, m00 = 0, c0 = 0, t0 = 0, scale0 = 0, det = 0, norm = 0, invnorm = 0, r = 0, gap = 0;
	c0 = self.cold.mo0;
	a00 = (1.0 - self.cold.mp);
	m00 = c0;
	scale0 = fabs (m00);
	if (scale0 > 1e-100) {
		r = (1.0 / scale0);
		m00 *= r;
		self.i00 = 1.0;
		det = m00;
		norm = fabs (m00);
		invnorm = fabs (self.i00);
		self.condition = ((fabs (det) > 0.0) ? (norm * (invnorm / fabs (det))) : 1e+20);
		if ((self.condition < 1000000.0) && (fabs (det) > 0.0)) {
			r = (1.0 / det);
			self.i00 *= (r / scale0);
			self.hot.z0 = ((m00 * self.cold.mz0) * scale0);
			self.hot.r_z0 = ((m00 * self.cold.r_mz0) * scale0);
			self.active = 1.0;
			return self.degree = 1.0;
		}
		return 0;
	}
	return 0;
}

template <class S> double bs_pack_main (S& self)
{
	double a00 = 0, a01 = 0, a10 = 0, a11 = 0, m00 = 0, m01 = 0, m10 = 0, m11 = 0, c0 = 0, c1 = 0, t0 = 0, t1 = 0, scale0 = 0, scale1 = 0, det = 0, norm = 0, invnorm = 0, r = 0, gap = 0;
	c0 = self.cold.mo0;
	a00 = ((1.0 - self.cold.mp) + self.cold.mr);
	a01 = (-self.cold.mr);
	c1 = self.cold.mo1;
	a10 = self.cold.mr;
	a11 = ((self.cold.mq - 1.0) - self.cold.mr);
	m00 = c0;
	m01 = c1;
	t0 = ((c0 * a00) + (c1 * a10));
	t1 = ((c0 * a01) + (c1 * a11));
	m10 = (t0 + (self.hot.a1 * c0));
	m11 = (t1 + (self.hot.a1 * c1));
	scale0 = (fabs (m00) + fabs (m01));
	scale1 = (fabs (m10) + fabs (m11));
	if ((scale0 > 1e-100) && (scale1 > 1e-100)) {
		r = (1.0 / scale0);
		m00 *= r;
		m01 *= r;
		r = (1.0 / scale1);
		m10 *= r;
		m11 *= r;
		self.i00 = m11;
		self.i01 = (-m01);
		self.i10 = (-m10);
		self.i11 = m00;
		det = ((m00 * m11) - (m01 * m10));
		norm = most ((fabs (m00) + fabs (m01)), (fabs (m10) + fabs (m11)));
		invnorm = most ((fabs (self.i00) + fabs (self.i01)), (fabs (self.i10) + fabs (self.i11)));
		self.condition = ((fabs (det) > 0.0) ? (norm * (invnorm / fabs (det))) : 1e+20);
		if ((self.condition < 1000000.0) && (fabs (det) > 0.0)) {
			r = (1.0 / det);
			self.i00 *= (r / scale0);
			self.i01 *= (r / scale1);
			self.i10 *= (r / scale0);
			self.i11 *= (r / scale1);
			self.hot.z0 = (((m00 * self.cold.mz0) + (m01 * self.cold.mz1)) * scale0);
			self.hot.r_z0 = (((m00 * self.cold.r_mz0) + (m01 * self.cold.r_mz1)) * scale0);
			self.hot.z1 = (((m10 * self.cold.mz0) + (m11 * self.cold.mz1)) * scale1);
			self.hot.r_z1 = (((m10 * self.cold.r_mz0) + (m11 * self.cold.r_mz1)) * scale1);
			self.active = 1.0;
			return self.degree = 2.0;
		}
		return 0;
	}
	return 0;
}

template <class S> double ri_fade (S& self, double value)
{
	if ((self.goal != value) || (self.fade_left <= 0.0)) {
		self.goal = value;
		self.fade_left = most (16.0, ceil ((0.015 * srate)));
		return self.mix_step = ((self.goal - self.wet) / self.fade_left);
	}
	return 0;
}

/*
 * Dynamics are for bells and shelves only
 */
double band_dyn_capable (double t)
{
	return ((same (t, FILTER_PEAK) || same (t, FILTER_LOW_SHELF)) || same (t, FILTER_HIGH_SHELF)) ? 1.0 : 0.0;
}

/*
 * A dynamic band's settings changed (or it just became dynamic). New frequency, Q, gain and Scale become
 * targets that the tick glides to, so automating them never holds the dynamics up. Only when the band
 * has just become dynamic, or its shape changed, does the section glide in the normal way (30ms),
 * holding the dynamics for that long. The detector follows straight away.
 */
template <class S> double band_dyn_set_filter (S& self, double b, double scal)
{
	double t = 0, f = 0, r = 0;
	t = m (Band_Type + b);
	self.dtf = m (Band_Frequency + b);
	self.dtq = band_q_eff (b, (m (Band_Gain + b) * scal));
	self.dtg = m (Band_Gain + b);
	self.dts = scal;
	self.dslope = m (Band_Slope + b);
	if (yes (Dyn_Par) && !yes (m (LP_Band + b))) {
		if (!yes (self.dpar)) {
			self.dpar = 1.0;
			self.dlive = 0.0;
			ivf_reset (self.det);
		}
		band_set_filter (self, t, self.dtf, (self.dtg * scal), self.dtq, band_slope_eff (b));
		r = (m (Band_Dynamic_Range + b) * scal);
		if (fabs (r) > 0.01) {
			ri_config (self.pfilt, t, self.dtf, r, band_q_eff (b, r), band_slope_eff (b), 0.0);
		} else {
			ri_off (self.pfilt);
		}
		self.dpar_r = r;
		self.dtype = t;
		self.dsl_live = self.dslope;
	} else if (yes (self.dpar)) {
		self.dpar = 0.0;
		self.dlive = 0.0;
		ri_off (self.pfilt);
	}
	if (!yes (self.dpar) && ((!yes (self.dlive) || !same (t, self.dtype)) || !same (self.dslope, self.dsl_live))) {
		self.dtype = t;
		self.dsl_live = self.dslope;
		self.dsf = self.dtf;
		self.dsq = self.dtq;
		self.dsg = self.dtg;
		self.dss = self.dts;
		band_dyn_section (self, t, self.dsf, self.dsq, ((self.dsg + self.dgap) * self.dss));
		self.dstatic_glide = 1.0;
		self.dlive = 1.0;
		ivf_reset (self.det);
	}
	if (!same (self.dlink, m (Band_Dyn_Link + b))) {
		self.dlink = m (Band_Dyn_Link + b);
		ivf_reset (self.det);
	}
	self.dsmooth = (1.0 - exp (((-DYN_STEP) / (0.01 * srate))));
	self.dnorm = dyn_det_put (self.det, b);
	f = dyn_det_low (b);
	return self.dkrms = (1.0 - exp (((-1.0) / (most ((1.0 / f), 0.001) * srate))));
}

double band_q_eff (double b, double g)
{
	if (yes (m (Band_GainQ + b)) && same (m (Band_Type + b), FILTER_PEAK)) {
		return least ((m (Band_Q + b) * power (2.0, (fabs (g) / 15.0))), MAX_Q);
	}
	return m (Band_Q + b);
}

/*
 * Clear the filter state
 */
template <class S> double ivf_reset (S& self)
{
	self.s1.z0a = (self.s1.z1a = (self.s1.z0b = (self.s1.z1b = 0.0)));
	self.s2.z0a = (self.s2.z1a = (self.s2.z0b = (self.s2.z1b = 0.0)));
	self.s3.z0a = (self.s3.z1a = (self.s3.z0b = (self.s3.z1b = 0.0)));
	self.s4.z0a = (self.s4.z1a = (self.s4.z0b = (self.s4.z1b = 0.0)));
	self.s5.z0a = (self.s5.z1a = (self.s5.z0b = (self.s5.z1b = 0.0)));
	self.s6.z0a = (self.s6.z1a = (self.s6.z0b = (self.s6.z1b = 0.0)));
	self.s7.z0a = (self.s7.z1a = (self.s7.z0b = (self.s7.z1b = 0.0)));
	self.s8.z0a = (self.s8.z1a = (self.s8.z0b = (self.s8.z1b = 0.0)));
	self.s9.z0a = (self.s9.z1a = (self.s9.z0b = (self.s9.z1b = 0.0)));
	self.s10.z0a = (self.s10.z1a = (self.s10.z0b = (self.s10.z1b = 0.0)));
	return self.op.z0a = (self.op.z0b = 0.0);
}

template <class S> double band_set_filter (S& self, double t, double f, double g, double qval, double slope)
{
	self.type = t;
	self.frequency = f;
	self.Gain = g;
	self.Q = qval;
	mix_morph (t, g, qval, slope);
	return ri_config (self.filter, MM_T, f, MM_G, MM_Q, MM_S, 0.0);
}

/*
 * Set the filter
 */
/*
 * ReEQ3 Mix: below 100 % the bands that have no gain become what a dry/wet blend of them would sound
 * like without its phase trouble: a cut becomes a shelf of the cut's slope down to the blend's floor,
 * a notch a bell that deep. (Bands with gain are scaled with Scale, so they need nothing here.)
 */
double mix_morph (double t, double g, double qval, double slope)
{
	MM_T = t;
	MM_G = g;
	MM_Q = qval;
	MM_S = slope;
	if (MixK < 0.9995) {
		if ((same (t, FILTER_LOW_CUT) || same (t, FILTER_LOW_CUT_BUTTERWORTH)) || same (t, FILTER_LOW_CUT_ANALOG)) {
			MM_T = FILTER_LOW_SHELF;
			MM_G = (20.0 * log10 (most ((1.0 - MixK), 0.001)));
			MM_Q = 0.7071;
			return MM_S = least (slope, 15.0);
		}
		if ((same (t, FILTER_HIGH_CUT) || same (t, FILTER_HIGH_CUT_BUTTERWORTH)) || same (t, FILTER_HIGH_CUT_ANALOG)) {
			MM_T = FILTER_HIGH_SHELF;
			MM_G = (20.0 * log10 (most ((1.0 - MixK), 0.001)));
			MM_Q = 0.7071;
			return MM_S = least (slope, 15.0);
		}
		if (same (t, FILTER_NOTCH)) {
			MM_T = FILTER_PEAK;
			MM_G = (20.0 * log10 (most ((1.0 - MixK), 0.001)));
			return MM_S = 1.0;
		}
		return 0;
	}
	return 0;
}

template <class S> double ri_config (S& self, double type, double hz, double db, double Q, double slope, double dynamic)
{
	double req = 0, k = 0, lo = 0, hi = 0, g0 = 0, span = 0, f = 0, single = 0;
	if (yes (dynamic) && !yes (ri_single_section (type, slope))) {
		dynamic = 0.0;
	}
	single = ((((self.domain == 1.0) && yes (dynamic)) && (((type == 0.0) || (type == 3.0)) || (type == 4.0))) ? 1.0 : 0.0);
	if (yes (single)) {
		k = ((type == 0.0) ? 7.0 : ((type == 3.0) ? 4.0 : 3.0));
		f = (hz / srate);
		m (self.plan + 0.0) = 1.0;
		m (self.plan + 1.0) = ((((type + 1.0) * 1000000.0) + 10000.0) + ((k * 2.0) + 3.0));
		m (self.plan + 4.0) = k;
		m (self.plan + 5.0) = 2.0;
		m (self.plan + 6.0) = f;
		m (self.plan + 7.0) = Q;
		m (self.plan + 8.0) = db;
	} else {
		ri_recipe (self.plan, type, hz, Q, db, slope, dynamic);
	}
	if (self.domain == 1.0) {
		req = (AF_Requests + (self.idx * 8.0));
		if (yes (dynamic)) {
			k = ((type == 0.0) ? 7.0 : ((type == 3.0) ? 4.0 : 3.0));
			g0 = (m (Band_Gain + self.idx) * band_scalar);
			span = (m (Band_Dynamic_Range + self.idx) * band_scalar);
			f = m (self.plan + 6.0);
			if (((((!yes (m (req + 0.0)) || (k != m (req + 1.0))) || (f != m (req + 2.0))) || (Q != m (req + 3.0))) || (g0 != self.last_base)) || (span != self.last_span)) {
				self.last_base = g0;
				self.last_span = span;
				lo = most ((-108.0), least (107.0, floor ((g0 + least (0.0, span)))));
				hi = least (108.0, most ((lo + 1.0), ceil ((g0 + most (0.0, span)))));
				if (((((!yes (m (req + 0.0)) || (k != m (req + 1.0))) || (f != m (req + 2.0))) || (Q != m (req + 3.0))) || (lo != m (req + 4.0))) || (hi != m (req + 5.0))) {
					AF_Pending = bor (AF_Pending, shl (1.0, self.idx));
					m (req + 0.0) = 1.0;
					m (req + 1.0) = k;
					m (req + 2.0) = f;
					m (req + 3.0) = Q;
					m (req + 4.0) = lo;
					m (req + 5.0) = hi;
					m (req + 6.0) = 0.0;
					m (req + 7.0) += 1.0;
				}
			}
		} else {
			m (req + 0.0) = 0.0;
			AF_Pending = band (AF_Pending, (65535.0 - shl (1.0, self.idx)));
		}
		if (yes (single)) {
			ri_target (AF_audio, (self.plan + 4.0), self.curve, k, 2.0, f, Q, db, 0.0);
		} else {
			ri_compute (AF_audio, self.plan, (yes (dynamic) ? self.curve : (-1.0)), 0.0);
		}
		return ri_accept (self, (yes (dynamic) ? 16.0 : 32.0));
	}
	if (self.domain == 2.0) {
		return ri_prepare_visual (self);
	}
	return ri_compute (AF_meter, self.plan, (-1.0), 1.0);
}

double ri_single_section (double type, double slope)
{
	return (((type == 0.0) && (slope <= 1.0001)) || (((type == 3.0) || (type == 4.0)) && (fabs ((slope - 1.0)) < 0.0001))) ? 1.0 : 0.0;
}

double ri_recipe (double plan, double type, double hz, double Q, double db, double slope, double dynamic)
{
	double n = 0, i = 0, ord = 0, k = 0, qq = 0, cut = 0, t = 0, fr = 0, cs = 0, r = 0;
	n = 0.0;
	if (type == 0.0) {
		if (yes (dynamic) || (db != 0.0)) {
			if (slope <= 1.0001) {
				ri_record (plan, 0.0, 7.0, 2.0, hz, Q, db);
				n = 1.0;
			} else {
				n = ri_steep_bell (plan, 0.0, hz, Q, db, (6.0 * (slope + 1.0)));
			}
		}
	} else if ((type == 3.0) || (type == 4.0)) {
		if (yes (dynamic) || (db != 0.0)) {
			k = ((type == 3.0) ? 4.0 : 3.0);
			if (fabs ((slope - 1.0)) < 0.0001) {
				ri_record (plan, 0.0, k, 2.0, hz, Q, db);
				n = 1.0;
			} else {
				n = ri_hz_shelf (plan, 0.0, k, hz, (Q / 0.7071), db, (slope + 1.0));
			}
		}
	} else if (((((type == 1.0) || (type == 2.0)) || (type == 5.0)) || (type == 6.0)) && (slope >= 98.0)) {
		n = ri_elliptic (plan, 0.0, ((type <= 2.0) ? 1.0 : 0.0), hz);
	} else if ((((type == 1.0) || (type == 2.0)) || (type == 5.0)) || (type == 6.0)) {
		slope = least (most (slope, 0.0), 19.0);
		ord = least (20.0, most (1.0, (floor ((slope + 1e-06)) + 1.0)));
		fr = (slope + (1.0 - ord));
		k = ((type <= 2.0) ? 0.0 : 1.0);
		i = 0.0;
		for (int t_18 = times (floor ((ord / 2.0))); t_18 > 0; --t_18) {
			qq = (((type == 2.0) || (type == 6.0)) ? (0.5 / cos ((3.141592653589793 * ((((2.0 * i) + 1.0) + band (ord, 1.0)) / (2.0 * ord))))) : Q);
			ri_record (plan, i, k, 2.0, hz, qq, 0.0);
			i += 1.0;
		}
		n = i;
		if (yes (band (ord, 1.0))) {
			ri_record (plan, n, k, 1.0, hz, 1.0, 0.0);
			n += 1.0;
		}
		n = ri_cut_fraction (plan, n, ((type <= 2.0) ? 1.0 : 0.0), hz, fr);
	} else if (((type == 7.0) || (type == 8.0)) || (type == 11.0)) {
		ri_record (plan, 0.0, ((type == 7.0) ? 6.0 : ((type == 8.0) ? 5.0 : 2.0)), 2.0, hz, Q, 0.0);
		n = 1.0;
	} else if (type == 9.0) {
		if (db != 0.0) {
			if (fabs ((slope - 1.0)) < 0.0001) {
				ri_record (plan, 0.0, 3.0, 2.0, hz, Q, db);
				ri_record (plan, 1.0, 4.0, 2.0, hz, Q, (-db));
				n = 2.0;
			} else {
				n = ri_hz_shelf (plan, 0.0, 3.0, hz, (Q / 0.7071), db, (slope + 1.0));
				n = ri_hz_shelf (plan, n, 4.0, hz, (Q / 0.7071), (-db), (slope + 1.0));
			}
		}
	} else if (type == 10.0) {
		if (db != 0.0) {
			cut = ((Q / 40.0) * least (most (db, 0.0), 10.0));
			ri_record (plan, 0.0, 4.0, 2.0, (1.5 * hz), 0.701, db);
			ri_record (plan, 1.0, 7.0, 2.0, (1.5 * hz), 0.701, (-cut));
			n = 2.0;
		}
	} else if (type == 12.0) {
		ri_record (plan, 0.0, 4.0, 2.0, (1.25 * hz), 0.701, db);
		ri_record (plan, 1.0, 0.0, 1.0, hz, 1.0, 0.0);
		n = 2.0;
	} else if (type == 13.0) {
		t = (1.0 + (most (db, (-12.0)) / 12.0));
		cut = least (22040.0, ((db > 0.0) ? 22000.0 : (hz * (1.0 + (3.25 * t)))));
		ri_record (plan, 0.0, 3.0, 2.0, hz, 0.701, db);
		ri_record (plan, 1.0, 1.0, 2.0, cut, 0.701, 0.0);
		n = 2.0;
	} else if (type == 14.0) {
		n = ri_flat_tilt (plan, 0.0, hz, db);
	}
	cs = 0.0;
	i = 0.0;
	for (int t_19 = times (n); t_19 > 0; --t_19) {
		r = ((plan + 4.0) + (i * 24.0));
		cs += ((((m (r + 0.0) * 2.0) + m (r + 1.0)) + 1.0) * (i + 1.0));
		i += 1.0;
	}
	m (plan + 0.0) = n;
	return m (plan + 1.0) = (yes (n) ? ((((type + 1.0) * 1000000.0) + (n * 10000.0)) + mod (cs, 10000.0)) : 0.0);
}

double ri_record (double plan, double slot, double kind, double ord, double hz, double Q, double db)
{
	double r = 0;
	r = ((plan + 4.0) + (slot * 24.0));
	m (r + 0.0) = kind;
	m (r + 1.0) = ord;
	m (r + 2.0) = (hz / srate);
	m (r + 3.0) = Q;
	return m (r + 4.0) = db;
}

/*
 * A bell steeper than 12 dB/oct: the band-pass transform of a fractional-order shelf (order S / 12), so
 * the half-gain bandwidth stays the one Q gives and the skirts fall at S dB/oct. At 12 dB/oct it is
 * exactly the classic bell.
 */
double ri_steep_bell (double plan, double n, double hz, double qb, double db, double s)
{
	double ordn = 0, m_ = 0, r = 0, i = 0, qs = 0;
	ordn = most ((s / 12.0), 1.0);
	m_ = floor (((ordn / 2.0) + 1e-06));
	r = (ordn - (2.0 * m_));
	i = 0.0;
	for (int t_20 = times (m_); t_20 > 0; --t_20) {
		qs = (0.5 / sin ((((2.0 * i) + 1.0) * (3.141592653589793 / (2.0 * ordn)))));
		if ((n + 4.0) <= RI_MAX_SECTIONS) {
			n = ri_bp_section (plan, n, hz, qb, qs, (2.0 * (db / ordn)));
		}
		i += 1.0;
	}
	if (r > 1e-06) {
		if (r <= 1.0) {
			if (n < RI_MAX_SECTIONS) {
				ri_record (plan, n, 7.0, 2.0, hz, qb, (r * (db / ordn)));
				n += 1.0;
			}
		} else {
			if (n < RI_MAX_SECTIONS) {
				ri_record (plan, n, 7.0, 2.0, hz, qb, ((2.0 - r) * (db / ordn)));
				n += 1.0;
			}
			qs = (0.5 / sin ((((2.0 * m_) + 1.0) * (3.141592653589793 / (2.0 * ((2.0 * m_) + 2.0))))));
			if ((n + 4.0) <= RI_MAX_SECTIONS) {
				n = ri_bp_section (plan, n, hz, qb, qs, ((2.0 * (r - 1.0)) * (db / ordn)));
			}
		}
	}
	return n;
}

double ri_bp_section (double plan, double n, double hz, double qb, double qs, double g)
{
	double aG = 0, aZ = 0, b = 0, c = 0, D = 0, zr = 0, zi = 0, pr = 0, pi = 0, zur = 0, zui = 0, zlr = 0, zli = 0;
	aG = power (10.0, (g / 40.0));
	aZ = (0.5 / qs);
	b = ((2.0 * aZ) * sqrt (aG));
	c = aG;
	D = ((b * b) - (4.0 * c));
	zr = ((-b) * 0.5);
	zi = (sqrt (most ((-D), 0.0)) * 0.5);
	b = (2.0 * (aZ / sqrt (aG)));
	c = (1.0 / aG);
	D = ((b * b) - (4.0 * c));
	pr = ((-b) * 0.5);
	pi = (sqrt (most ((-D), 0.0)) * 0.5);
	ri_bp_roots ((zr / qb), (zi / qb));
	zur = ri_ua_re;
	zui = ri_ua_im;
	zlr = ri_ul_re;
	zli = ri_ul_im;
	ri_bp_roots ((pr / qb), (pi / qb));
	n = ri_bp_pair (plan, n, hz, zur, zui, ri_ua_re, ri_ua_im);
	return ri_bp_pair (plan, n, hz, zlr, zli, ri_ul_re, ri_ul_im);
}

// The two roots of s^2 - t s + 1 for the complex t = (tr, ti): (ri_ua_re, ri_ua_im) the one outside
// the unit circle, (ri_ul_re, ri_ul_im) the one inside
double ri_bp_roots (double tr, double ti)
{
	double ar = 0, ai = 0, br = 0, bi = 0;
	ri_csqrt ((((tr * tr) - (ti * ti)) - 4.0), ((2.0 * tr) * ti));
	ar = ((tr + ri_sq_re) * 0.5);
	ai = ((ti + ri_sq_im) * 0.5);
	br = ((tr - ri_sq_re) * 0.5);
	bi = ((ti - ri_sq_im) * 0.5);
	if (((ar * ar) + (ai * ai)) >= ((br * br) + (bi * bi))) {
		ri_ua_re = ar;
		ri_ua_im = ai;
		ri_ul_re = br;
		return ri_ul_im = bi;
	}
	ri_ua_re = br;
	ri_ua_im = bi;
	ri_ul_re = ar;
	return ri_ul_im = ai;
}

/*
 * One second-order low shelf of the normalised prototype (gain g dB, quality Q), taken through the
 * low-pass to band-pass transform p = qb (s + 1/s) around hz. Its fourth-order result factors exactly
 * into two biquads (one above hz, one below); each biquad is a bell at its zeros' frequency times a
 * shelf that moves the poles to theirs. So four records, from slot n; returns the next free slot.
 */
double ri_csqrt (double a, double b)
{
	double m_ = 0;
	m_ = sqrt (((a * a) + (b * b)));
	ri_sq_re = sqrt (most (((m_ + a) * 0.5), 0.0));
	return ri_sq_im = (((b < 0.0) ? (-1.0) : 1.0) * sqrt (most (((m_ - a) * 0.5), 0.0)));
}

double ri_bp_pair (double plan, double n, double hz, double zr, double zi, double pr, double pi)
{
	double wz = 0, zz = 0, wp = 0, zp = 0;
	wz = sqrt (((zr * zr) + (zi * zi)));
	zz = most (((-zr) / wz), 1e-05);
	wp = sqrt (((pr * pr) + (pi * pi)));
	zp = most (((-pr) / wp), 1e-05);
	if (n < RI_MAX_SECTIONS) {
		ri_record (plan, n, 7.0, 2.0, (hz * wz), (0.5 / sqrt ((zz * zp))), (20.0 * log10 ((zz / zp))));
		n += 1.0;
	}
	if (n < RI_MAX_SECTIONS) {
		ri_record (plan, n, 4.0, 2.0, (hz * sqrt ((wz * wp))), (0.5 / zp), (40.0 * log10 ((wz / wp))));
		n += 1.0;
	}
	return n;
}

/*
 * A fractional-order shelf (Holters and Zoelzer's high order shelving: second-order shelves with the
 * Butterworth pole Qs, each a share of the gain), from slot n. N is the order (N * 6 dB/oct); a
 * fractional order puts its remainder into a first-order shelf and a second-order one whose shares
 * cross over smoothly, so the response never jumps as N moves. qmul scales the most resonant section
 * (1 keeps the Butterworth shape; an order-2 shelf with qmul q/0.7071 is the classic shelf at Q q).
 * Returns the next free slot.
 */
double ri_hz_shelf (double plan, double n, double kind, double hz, double qmul, double db, double ordn)
{
	double m_ = 0, r = 0, i = 0, qs = 0, best = 0, bq = 0;
	ordn = most (ordn, 1.0);
	m_ = floor (((ordn / 2.0) + 1e-06));
	r = (ordn - (2.0 * m_));
	best = (-1.0);
	bq = 0.0;
	i = 0.0;
	for (int t_21 = times (m_); t_21 > 0; --t_21) {
		if (n < RI_MAX_SECTIONS) {
			qs = (0.5 / sin ((((2.0 * i) + 1.0) * (3.141592653589793 / (2.0 * ordn)))));
			ri_record (plan, n, kind, 2.0, hz, qs, (2.0 * (db / ordn)));
			if (qs > bq) {
				bq = qs;
				best = n;
			}
			n += 1.0;
		}
		i += 1.0;
	}
	if (r > 1e-06) {
		if (r <= 1.0) {
			if (n < RI_MAX_SECTIONS) {
				ri_record (plan, n, kind, 1.0, hz, 1.0, (r * (db / ordn)));
				n += 1.0;
			}
		} else {
			qs = (0.5 / sin ((((2.0 * m_) + 1.0) * (3.141592653589793 / (2.0 * ((2.0 * m_) + 2.0))))));
			if (n < RI_MAX_SECTIONS) {
				ri_record (plan, n, kind, 1.0, hz, 1.0, ((2.0 - r) * (db / ordn)));
				n += 1.0;
			}
			if (n < RI_MAX_SECTIONS) {
				ri_record (plan, n, kind, 2.0, hz, qs, ((2.0 * (r - 1.0)) * (db / ordn)));
				if (qs > bq) {
					bq = qs;
					best = n;
				}
				n += 1.0;
			}
		}
	}
	if ((best >= 0.0) && !same (qmul, 1.0)) {
		m (plan + ((4.0 + (best * 24.0)) + 3.0)) = most ((m (plan + ((4.0 + (best * 24.0)) + 3.0)) * qmul), 0.1);
	}
	return n;
}

// Whether a band's design is the one section the dynamic engine glides through its curve cache: a 12
// dB/oct bell or shelf
/*
 * ReEQ3 3.8 Brickwall cut: a 12th-order elliptic prototype (0.05 dB of pass-band ripple, 100 dB of stop
 * band; scipy's ellipap(12, 0.05, 100)), edge of the pass band at hz. Each pole pair and its zero pair
 * on the imaginary axis is a notch at the zeros' frequency (its poles as damped as the pair) and a
 * shelf that moves those poles to the pair's: a high shelf for the high cut (unity in the pass band,
 * the stop band at the shelf's top) or a low shelf for the low cut (s -> 1/s: the zeros and poles
 * mirrored about hz). Twelve records, highest-Q poles with the nearest zeros.
 */
double ri_elliptic (double plan, double n, double lowcut, double hz)
{
	double i = 0, wz = 0, wp = 0, zt = 0, z = 0, P = 0, Q = 0;
	i = 0.0;
	for (int t_22 = times (6.0); t_22 > 0; --t_22) {
		wz = (same (i, 0.0) ? 1.178226043 : (same (i, 1.0) ? 1.2228577201 : (same (i, 2.0) ? 1.339572307 : (same (i, 3.0) ? 1.6171813514 : (same (i, 4.0) ? 2.3933713492 : 6.7111081179)))));
		wp = (same (i, 0.0) ? 1.0108391369 : (same (i, 1.0) ? 0.9805341136 : (same (i, 2.0) ? 0.9104171646 : (same (i, 3.0) ? 0.7837274602 : (same (i, 4.0) ? 0.5901180044 : 0.3809733829)))));
		zt = (same (i, 0.0) ? 0.0151430487 : (same (i, 1.0) ? 0.0521403628 : (same (i, 2.0) ? 0.1124072932 : (same (i, 3.0) ? 0.2241505128 : (same (i, 4.0) ? 0.4460232651 : 0.8642544265)))));
		if (yes (lowcut)) {
			z = (hz / wz);
			P = (hz / wp);
		} else {
			z = (hz * wz);
			P = (hz * wp);
		}
		Q = (0.5 / zt);
		if (n < RI_MAX_SECTIONS) {
			ri_record (plan, n, 6.0, 2.0, z, Q, 0.0);
			n += 1.0;
		}
		if (n < RI_MAX_SECTIONS) {
			if (yes (lowcut)) {
				ri_record (plan, n, 4.0, 2.0, sqrt ((z * P)), Q, (40.0 * log10 ((z / P))));
			} else {
				ri_record (plan, n, 3.0, 2.0, sqrt ((z * P)), Q, (40.0 * log10 ((P / z))));
			}
			n += 1.0;
		}
		i += 1.0;
	}
	return n;
}

/*
 * The extra fraction a (0..1) of 6 dB/oct beyond a cut's whole order: a staircase of shelves an octave
 * and a half apart, each 9a dB, running from the cut frequency out to the edge of the audio range. Low
 * cuts (lo = 1) step down below hz, high cuts above it.
 */
double ri_cut_fraction (double plan, double n, double lo, double hz, double a)
{
	double j = 0, f = 0;
	if (a > 0.005) {
		j = 0.0;
		f = (yes (lo) ? (hz * power (2.0, (-0.75))) : (hz * power (2.0, 0.75)));
		for (int t_23 = LOOPS; t_23 > 0; --t_23) {
			if (!((n < RI_MAX_SECTIONS) && yes ((yes (lo) ? ((f >= 7.0) ? 1.0 : 0.0) : ((f <= 40000.0) ? 1.0 : 0.0))))) { break; }
			ri_record (plan, n, (yes (lo) ? 4.0 : 3.0), 2.0, f, 0.55, ((-9.0) * a));
			n += 1.0;
			j += 1.0;
			f = (yes (lo) ? (hz * power (2.0, ((-(j + 0.5)) * 1.5))) : (hz * power (2.0, ((j + 0.5) * 1.5))));
		}
	}
	return n;
}

/*
 * Flat Tilt: a constant slope through hz across the whole range, db at five octaves either side (so
 * db / 5 dB/oct). High shelves above the pivot and low shelves below it, an octave and a half apart.
 */
double ri_flat_tilt (double plan, double n, double hz, double db)
{
	double st = 0, j = 0, f = 0, done_hi = 0, done_lo = 0;
	if (!same (db, 0.0)) {
		st = ((db / 5.0) * 1.5);
		j = 0.0;
		done_hi = (done_lo = 0.0);
		for (int t_24 = LOOPS; t_24 > 0; --t_24) {
			if (!((n < RI_MAX_SECTIONS) && !(yes (done_hi) && yes (done_lo)))) { break; }
			f = (hz * power (2.0, ((j + 0.5) * 1.5)));
			if ((f <= 40000.0) && (n < RI_MAX_SECTIONS)) {
				ri_record (plan, n, 3.0, 2.0, f, 0.55, st);
				n += 1.0;
			} else {
				done_hi = 1.0;
			}
			f = (hz * power (2.0, ((-(j + 0.5)) * 1.5)));
			if ((f >= 7.0) && (n < RI_MAX_SECTIONS)) {
				ri_record (plan, n, 4.0, 2.0, f, 0.55, (-st));
				n += 1.0;
			} else {
				done_lo = 1.0;
			}
			j += 1.0;
		}
	}
	return n;
}

template <class S> double ri_target (S& self, double r, double curve, double k, double o, double f, double Q, double g, double graphics)
{
	double hit = 0;
	hit = (((((((((curve >= 0.0) && (m (curve + 0.0) > 0.0)) && (k == m (curve + 1.0))) && (o == m (curve + 2.0))) && (f == m (curve + 3.0))) && (Q == m (curve + 4.0))) && (g >= m (curve + 8.0))) && (g <= m (curve + ((8.0 + ((m (curve + 0.0) - 1.0) * 40.0)) + 1.0)))) ? 1.0 : 0.0);
	if (!(yes (hit) && yes (wf_curve_read (self.reader, self.v_ns, curve, g)))) {
		wf_design (self.designer, self.v_ns, AF_Bank, AF_Notch, AF_Wide, k, o, f, Q, g);
	}
	m (r + 5.0) = self.v_ns.md;
	m (r + 6.0) = self.v_ns.mp;
	m (r + 7.0) = self.v_ns.mr;
	m (r + 8.0) = self.v_ns.mq;
	m (r + 9.0) = self.v_ns.mo0;
	m (r + 10.0) = self.v_ns.mo1;
	m (r + 11.0) = self.v_ns.cp;
	m (r + 12.0) = self.v_ns.cd;
	m (r + 13.0) = self.v_ns.nv_k;
	m (r + 14.0) = self.v_ns.mt;
	if (yes (graphics)) {
		ef_plot_coefficients (self.plot, self.v_ns, k, ((o == 1.0) ? 1.0 : 0.0));
		m (r + 14.0) = self.plot.num_dc;
		m (r + 15.0) = self.plot.num_real_mix;
		m (r + 16.0) = self.plot.num_imag_mix;
		m (r + 17.0) = self.plot.num_ny;
		m (r + 18.0) = self.plot.den_dc;
		m (r + 19.0) = self.plot.den_real_mix;
		m (r + 20.0) = self.plot.den_imag_mix;
		return m (r + 21.0) = self.plot.den_ny;
	}
	return 0;
}

template <class S, class O0> double wf_curve_read (S& self, O0& out_o, double base, double Gain)
{
	double dir = 0, offset = 0, a = 0, b = 0, m_ = 0, P = 0, t = 0, vp = 0, vq = 0, Q = 0, r = 0, dc = 0;
	if ((((!yes (self.ready) || (self.revision != m (base + 6.0))) || (self.owner != base)) || (Gain < self.lo)) || (Gain > self.hi)) {
		self.ready = 1.0;
		self.owner = base;
		self.revision = m (base + 6.0);
		dir = m (base + 5.0);
		offset = floor ((16.0 * (Gain - m (base + 8.0))));
		a = m (dir + offset);
		b = ((Gain >= m (base + ((8.0 + ((m (base + 0.0) - 1.0) * 40.0)) + 1.0))) ? m (base + 0.0) : (m (dir + (offset + 1.0)) + 1.0));
		for (int t_25 = LOOPS; t_25 > 0; --t_25) {
			if (!((b - a) > 1.0)) { break; }
			m_ = floor (((a + b) * 0.5));
			if (Gain < m (base + (8.0 + (m_ * 40.0)))) {
				b = m_;
			} else {
				a = m_;
			}
		}
		self.index_ = a;
		P = ((base + 8.0) + (40.0 * a));
		self.lo = m (P + 0.0);
		self.hi = m (P + 1.0);
		self.iv = m (P + 2.0);
		self.good = m (P + 3.0);
		if (self.good == 3.0) {
			self.c00 = m (P + 4.0);
			self.c01 = m (P + 5.0);
			self.c02 = m (P + 6.0);
			self.c03 = m (P + 7.0);
			self.c10 = m (P + 10.0);
			self.c11 = m (P + 11.0);
			self.c12 = m (P + 12.0);
			self.c13 = m (P + 13.0);
			self.c20 = m (P + 16.0);
			self.c21 = m (P + 17.0);
			self.c22 = m (P + 18.0);
			self.c23 = m (P + 19.0);
			self.c30 = m (P + 22.0);
			self.c31 = m (P + 23.0);
			self.c32 = m (P + 24.0);
			self.c33 = m (P + 25.0);
			self.c40 = m (P + 28.0);
			self.c41 = m (P + 29.0);
			self.c42 = m (P + 30.0);
			self.c43 = m (P + 31.0);
			self.c50 = m (P + 34.0);
			self.c51 = m (P + 35.0);
			self.c52 = m (P + 36.0);
			self.c53 = m (P + 37.0);
		} else {
			self.c00 = m (P + 4.0);
			self.c01 = m (P + 5.0);
			self.c02 = m (P + 6.0);
			self.c03 = m (P + 7.0);
			self.c04 = m (P + 8.0);
			self.c05 = m (P + 9.0);
			self.c10 = m (P + 10.0);
			self.c11 = m (P + 11.0);
			self.c12 = m (P + 12.0);
			self.c13 = m (P + 13.0);
			self.c14 = m (P + 14.0);
			self.c15 = m (P + 15.0);
			self.c20 = m (P + 16.0);
			self.c21 = m (P + 17.0);
			self.c22 = m (P + 18.0);
			self.c23 = m (P + 19.0);
			self.c24 = m (P + 20.0);
			self.c25 = m (P + 21.0);
			self.c30 = m (P + 22.0);
			self.c31 = m (P + 23.0);
			self.c32 = m (P + 24.0);
			self.c33 = m (P + 25.0);
			self.c34 = m (P + 26.0);
			self.c35 = m (P + 27.0);
			self.c40 = m (P + 28.0);
			self.c41 = m (P + 29.0);
			self.c42 = m (P + 30.0);
			self.c43 = m (P + 31.0);
			self.c44 = m (P + 32.0);
			self.c45 = m (P + 33.0);
			self.c50 = m (P + 34.0);
			self.c51 = m (P + 35.0);
			self.c52 = m (P + 36.0);
			self.c53 = m (P + 37.0);
			self.c54 = m (P + 38.0);
			self.c55 = m (P + 39.0);
		}
	}
	if (yes (self.good)) {
		t = ((Gain - self.lo) * self.iv);
		if (self.good == 3.0) {
			vp = (self.c00 + (t * (self.c01 + (t * (self.c02 + (t * self.c03))))));
			vq = (self.c10 + (t * (self.c11 + (t * (self.c12 + (t * self.c13))))));
			out_o.md = (self.c20 + (t * (self.c21 + (t * (self.c22 + (t * self.c23))))));
			out_o.mo1 = (self.c30 + (t * (self.c31 + (t * (self.c32 + (t * self.c33))))));
			out_o.cp = (self.c40 + (t * (self.c41 + (t * (self.c42 + (t * self.c43))))));
			out_o.cd = (self.c50 + (t * (self.c51 + (t * (self.c52 + (t * self.c53))))));
		} else {
			vp = (self.c00 + (t * (self.c01 + (t * (self.c02 + (t * (self.c03 + (t * (self.c04 + (t * self.c05))))))))));
			vq = (self.c10 + (t * (self.c11 + (t * (self.c12 + (t * (self.c13 + (t * (self.c14 + (t * self.c15))))))))));
			out_o.md = (self.c20 + (t * (self.c21 + (t * (self.c22 + (t * (self.c23 + (t * (self.c24 + (t * self.c25))))))))));
			out_o.mo1 = (self.c30 + (t * (self.c31 + (t * (self.c32 + (t * (self.c33 + (t * (self.c34 + (t * self.c35))))))))));
			out_o.cp = (self.c40 + (t * (self.c41 + (t * (self.c42 + (t * (self.c43 + (t * (self.c44 + (t * self.c45))))))))));
			out_o.cd = (self.c50 + (t * (self.c51 + (t * (self.c52 + (t * (self.c53 + (t * (self.c54 + (t * self.c55))))))))));
		}
		P = (vp * vp);
		Q = (vq * vq);
		r = (vp * vq);
		out_o.mp = (P + r);
		out_o.mq = (Q + r);
		out_o.mr = r;
		out_o.jp = P;
		out_o.jq = Q;
		out_o.mt = ((m (base + 2.0) == 1.0) ? 1.0 : (vq / vp));
		out_o.co = (1.0 - out_o.cd);
		dc = ((m (base + 1.0) == 4.0) ? exp ((Gain * 0.11512925464970228)) : 1.0);
		out_o.mo0 = (dc - out_o.md);
	}
	return self.good;
}

template <class S, class O0> double wf_design (S& self, O0& out_o, double bank, double notch, double wide, double kind, double order, double fc, double Q, double db)
{
	double core_ok = 0;
	if (((kind != 3.0) && (kind != 4.0)) && (kind != 7.0)) {
		db = 0.0;
	}
	if (order == 1.0) {
		Q = 1.0;
	}
	core_ok = wf_in_core (kind, order, fc, Q, db);
	if ((((kind == 6.0) && (Q >= 0.25)) && (Q <= 30.0)) && (fc < 2.604166666666667e-05)) {
		return wf_notch_edge_lo (self.n_ns, out_o, bank, fc, Q);
	}
	if (kind == 6.0) {
		if (yes (core_ok)) {
			if (fc < 0.48) {
				return nl_calc (self.n_ns, out_o, bank, fc, Q);
			}
			return na_calc (self.n_ns, out_o, bank, notch, fc, Q);
		}
		return wf_notch (self, out_o, bank, notch, wide, fc, Q);
	}
	if (kind == 2.0) {
		return wf_allpass (self, out_o, order, fc, Q);
	}
	if (yes (core_ok)) {
		return cx_calc (self.normal, out_o, bank, kind, order, fc, Q, db);
	}
	return wf_design_normal (self, out_o, bank, wide, kind, order, fc, Q, db);
}

double wf_in_core (double kind, double order, double fc, double Q, double db)
{
	return (((((fc >= 2.604166666666667e-05) && (fc <= 3.75)) && (Q >= 0.25)) && (Q <= 30.0)) && (fabs (db) <= 24.0)) ? 1.0 : 0.0;
}

template <class S, class O0> double wf_notch_edge_lo (S& self, O0& out_o, double bank, double fc, double Q)
{
	double r = 0, v = 0, aa1 = 0, aa2 = 0, pd = 0, pny = 0, u = 0, D = 0, k = 0, rho = 0, shape = 0, nn = 0, nd = 0, iv = 0, irho = 0, invden = 0, offset = 0, root = 0, ir = 0, rny = 0;
	fc = least (most (fc, 1.3020833333333332e-05), 0.48);
	Q = least (most (Q, 0.25), 30.0);
	if (!yes (self.nl_ready) || (Q != self.nl_q)) {
		self.nl_q = Q;
		self.nl_iq = (1.0 / Q);
		self.nl_logq = (log (Q) * 1.4426950408889634);
		self.nl_z = (0.5 * self.nl_iq);
		self.nl_sp = sqrt (fabs (((self.nl_z * self.nl_z) - 1.0)));
	}
	if (!yes (self.nl_ready) || (fc != self.nl_f)) {
		self.nl_f = fc;
		self.nl_w = (6.283185307179586 * fc);
		self.nl_x = (2.0 * fc);
		self.nl_dr = (1.0 - (self.nl_x * self.nl_x));
		self.nl_t2 = tan ((3.141592653589793 * (0.5 - fc)));
		self.nl_t2 *= self.nl_t2;
	}
	self.nl_ready = 1.0;
	cl_6 (self.nl_lut, bank, most (fc, 0.0010000000474974513), self.nl_logq, 0.0);
	if (self.nl_z >= 1.0) {
		r = exp ((self.nl_w * ((-self.nl_z) + self.nl_sp)));
		v = exp ((self.nl_w * ((-self.nl_z) - self.nl_sp)));
		aa1 = ((-r) - v);
		aa2 = (r * v);
	} else {
		r = exp (((-self.nl_w) * self.nl_z));
		aa1 = (((-2.0) * r) * cos ((self.nl_w * self.nl_sp)));
		aa2 = (r * r);
	}
	pd = ((1.0 - aa2) / ((1.0 - aa1) + aa2));
	v = (self.nl_x * self.nl_iq);
	pny = (self.nl_dr / sqrt (((self.nl_dr * self.nl_dr) + (v * v))));
	k = ((1.0 - self.nl_lut.v5) / (1.0 + self.nl_lut.v5));
	rho = ((1.0 - self.nl_lut.v4) / (1.0 + self.nl_lut.v4));
	nn = (pny * (rho / k));
	u = (nn / self.nl_t2);
	D = (pd * self.nl_lut.v1);
	shape = 0.0;
	out_o.wu = u;
	out_o.wd = D;
	out_o.wk = k;
	out_o.wrho = rho;
	out_o.wnn = nn;
	out_o.wshape = shape;
	nd = (((0.5 * u) * rho) * shape);
	iv = (1.0 / ((u + 1.0) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - 1.0)) * iv);
	self.ma2 = ((u + (1.0 - (2.0 * D))) * iv);
	self.m0 = (((u + nn) + (2.0 * nd)) * iv);
	irho = (1.0 / (1.0 + rho));
	self.c0 = ((1.0 + k) * irho);
	self.ca1 = ((1.0 - rho) * irho);
	invden = (1.0 / (((u * rho) * rho) + (1.0 - ((2.0 * D) * rho))));
	offset = ((((rho - k) * irho) * ((((u * rho) * rho) * (1.0 - shape)) + nn)) * invden);
	out_o.md = ((self.m0 * self.c0) + offset);
	root = sqrt (u);
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * iv);
	out_o.mp = ((2.0 * (u + root)) * iv);
	out_o.mq = ((2.0 * (1.0 + root)) * iv);
	out_o.mo0 = (1.0 - out_o.md);
	rny = (((nn * ((1.0 - ((2.0 * k) * D)) + ((k * u) * rho))) + (((u * rho) * (rho - k)) * (1.0 - shape))) * invden);
	out_o.mo1 = ((rny - out_o.md) * ir);
	out_o.cp = self.ca1;
	return out_o.nv_k = (-offset);
}

template <class S> double cl_6 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 6.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 6.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 5256.0), (base + 5293.0), 24.0);
		ml_bind (self.qcoord, (base + 5280.0), (base + 5316.0), 12.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 5519.0) + (((((fi * 12.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 72.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 5.0);
			a += (tf * (m (p1 + 5.0) - a));
			b = m (p2 + 5.0);
			b += (tf * (m (p3 + 5.0) - b));
			self.qa5 = a;
			self.qb5 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v5 = (self.qa5 + (tQ * self.qb5));
		self.v3 = (self.qa3 + (tQ * self.qb3));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 5519.0) + (((((fi * 12.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 72.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			a = m (p0 + 5.0);
			b = m (p1 + 5.0);
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
			self.a5 = a;
			self.b5 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v4 = (self.a4 + (tf * self.b4));
		self.v5 = (self.a5 + (tf * self.b5));
		self.v3 = (self.a3 + (tf * self.b3));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double ml_bind (S& self, double ax, double iv, double ct)
{
	self.axis = ax;
	self.inverse = iv;
	self.n = ct;
	return self.valid = (self.cell = 0.0);
}

template <class S> double ml_coord (S& self, double x)
{
	if ((!yes (self.valid) || ((x < self.lo) && (self.cell > 0.0))) || ((x >= self.hi) && ((self.cell + 2.0) < self.n))) {
		for (int t_26 = LOOPS; t_26 > 0; --t_26) {
			if (!(((self.cell + 2.0) < self.n) && (x >= m (self.axis + (self.cell + 1.0))))) { break; }
			self.cell += 1.0;
		}
		for (int t_27 = LOOPS; t_27 > 0; --t_27) {
			if (!((self.cell > 0.0) && (x < m (self.axis + self.cell)))) { break; }
			self.cell -= 1.0;
		}
		self.lo = m (self.axis + self.cell);
		self.hi = m (self.axis + (self.cell + 1.0));
		self.inv = m (self.inverse + self.cell);
		self.valid = 1.0;
	}
	return self.mix = least (most (((x - self.lo) * self.inv), 0.0), 1.0);
}

template <class S, class O0> double nl_calc (S& self, O0& out_o, double bank, double fc, double Q)
{
	double r = 0, v = 0, aa1 = 0, aa2 = 0, pd = 0, pny = 0, u = 0, D = 0, k = 0, rho = 0, shape = 0, nn = 0, nd = 0, iv = 0, irho = 0, invden = 0, offset = 0, root = 0, ir = 0, rny = 0;
	fc = least (most (fc, 2.604166666666667e-05), 0.48);
	Q = least (most (Q, 0.25), 30.0);
	if (!yes (self.nl_ready) || (Q != self.nl_q)) {
		self.nl_q = Q;
		self.nl_iq = (1.0 / Q);
		self.nl_logq = (log (Q) * 1.4426950408889634);
		self.nl_z = (0.5 * self.nl_iq);
		self.nl_sp = sqrt (fabs (((self.nl_z * self.nl_z) - 1.0)));
	}
	if (!yes (self.nl_ready) || (fc != self.nl_f)) {
		self.nl_f = fc;
		self.nl_w = (6.283185307179586 * fc);
		self.nl_x = (2.0 * fc);
		self.nl_dr = (1.0 - (self.nl_x * self.nl_x));
		self.nl_t2 = tan ((3.141592653589793 * (0.5 - fc)));
		self.nl_t2 *= self.nl_t2;
	}
	self.nl_ready = 1.0;
	cl_6 (self.nl_lut, bank, most (fc, 0.0010000000474974513), self.nl_logq, 0.0);
	if (self.nl_z >= 1.0) {
		r = exp ((self.nl_w * ((-self.nl_z) + self.nl_sp)));
		v = exp ((self.nl_w * ((-self.nl_z) - self.nl_sp)));
		aa1 = ((-r) - v);
		aa2 = (r * v);
	} else {
		r = exp (((-self.nl_w) * self.nl_z));
		aa1 = (((-2.0) * r) * cos ((self.nl_w * self.nl_sp)));
		aa2 = (r * r);
	}
	pd = ((1.0 - aa2) / ((1.0 - aa1) + aa2));
	v = (self.nl_x * self.nl_iq);
	pny = (self.nl_dr / sqrt (((self.nl_dr * self.nl_dr) + (v * v))));
	k = ((1.0 - self.nl_lut.v5) / (1.0 + self.nl_lut.v5));
	rho = ((1.0 - self.nl_lut.v4) / (1.0 + self.nl_lut.v4));
	nn = (pny * (rho / k));
	u = (nn / self.nl_t2);
	D = (pd * self.nl_lut.v1);
	shape = 0.0;
	nd = (((0.5 * u) * rho) * shape);
	iv = (1.0 / ((u + 1.0) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - 1.0)) * iv);
	self.ma2 = ((u + (1.0 - (2.0 * D))) * iv);
	self.m0 = (((u + nn) + (2.0 * nd)) * iv);
	irho = (1.0 / (1.0 + rho));
	self.c0 = ((1.0 + k) * irho);
	self.ca1 = ((1.0 - rho) * irho);
	invden = (1.0 / (((u * rho) * rho) + (1.0 - ((2.0 * D) * rho))));
	offset = ((((rho - k) * irho) * ((((u * rho) * rho) * (1.0 - shape)) + nn)) * invden);
	out_o.md = ((self.m0 * self.c0) + offset);
	root = sqrt (u);
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * iv);
	out_o.mp = ((2.0 * (u + root)) * iv);
	out_o.mq = ((2.0 * (1.0 + root)) * iv);
	out_o.mo0 = (1.0 - out_o.md);
	rny = (((nn * ((1.0 - ((2.0 * k) * D)) + ((k * u) * rho))) + (((u * rho) * (rho - k)) * (1.0 - shape))) * invden);
	out_o.mo1 = ((rny - out_o.md) * ir);
	out_o.cp = self.ca1;
	return out_o.nv_k = (-offset);
}

template <class S, class O0> double na_calc (S& self, O0& out_o, double bank, double tablebase, double fc, double Q)
{
	double aZ = 0, asp = 0, aa1 = 0, aa2 = 0, ar = 0, as = 0, pd = 0, pk = 0, pr = 0, apny = 0, root = 0, ir = 0, invden = 0, irho = 0, offset = 0, rny = 0, bny = 0, delta = 0, r = 0, E = 0, u = 0, D = 0, k = 0, rho = 0, shape = 0, x = 0, dr = 0, ny = 0, nn = 0, nd = 0, phi = 0, iv = 0;
	if (!yes (self.en_iqready) || (self.en_iqvalue != Q)) {
		self.en_iqready = 1.0;
		self.en_iqvalue = Q;
		self.en_iq = (1.0 / Q);
		self.en_logq = (log (Q) * 1.4426950408889634);
	}
	if ((fc < 0.5) && (((!yes (self.en_nready) || (self.en_nq != Q)) || (self.en_nb != bank)) || (self.en_nt != tablebase))) {
		self.en_nready = 1.0;
		self.en_nq = Q;
		self.en_nb = bank;
		self.en_nt = tablebase;
		na_anchor (self, AF_Anchor, self.en_logq);
	}
	delta = (fc - 0.5);
	en_lookup (self.en_table, tablebase, fc, self.en_logq);
	r = (fabs (delta) * 50.0);
	if (delta < 0.0) {
		E = (r * r);
		E *= E;
		E *= E;
		u = exp ((self.en_table.v0 + (E * self.en_du)));
		D = exp ((self.en_table.v1 + (E * self.en_dd)));
		k = exp ((self.en_table.v2 + (E * self.en_dk)));
		x = (self.en_scale * delta);
	} else {
		u = exp (self.en_table.v0);
		D = exp (self.en_table.v1);
		k = exp (self.en_table.v2);
		x = (3.141592653589793 * delta);
	}
	rho = most (1e-10, ((sqrt (((x * x) + 1e-20)) / (1.0 + r)) * exp (self.en_table.v3)));
	if (delta < 0.0) {
		phi = most ((1.0 - ((delta * 1000000000.0) * (delta * 1000000000.0))), 0.0);
		shape = (phi * phi);
		x = tan ((3.141592653589793 * delta));
		nn = ((u * x) * x);
	} else {
		shape = exp (self.en_table.v4);
		dr = ((4.0 * delta) * (1.0 + delta));
		x = ((1.0 + (2.0 * delta)) * self.en_iq);
		ny = (fabs (dr) / sqrt (((dr * dr) + (x * x))));
		nn = (ny * (rho / k));
	}
	nd = (((0.5 * u) * rho) * shape);
	iv = (1.0 / ((u + 1.0) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - 1.0)) * iv);
	self.ma2 = ((u + (1.0 - (2.0 * D))) * iv);
	self.m0 = (((u + nn) + (2.0 * nd)) * iv);
	irho = (1.0 / (1.0 + rho));
	self.c0 = ((1.0 + k) * irho);
	self.ca1 = ((1.0 - rho) * irho);
	invden = (1.0 / (((u * rho) * rho) + (1.0 - ((2.0 * D) * rho))));
	offset = ((((rho - k) * irho) * ((((u * rho) * rho) * (1.0 - shape)) + nn)) * invden);
	out_o.md = ((self.m0 * self.c0) + offset);
	root = sqrt (u);
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * iv);
	out_o.mp = ((2.0 * (u + root)) * iv);
	out_o.mq = ((2.0 * (1.0 + root)) * iv);
	out_o.mo0 = (1.0 - out_o.md);
	rny = (((nn * ((1.0 - ((2.0 * k) * D)) + ((k * u) * rho))) + (((u * rho) * (rho - k)) * (1.0 - shape))) * invden);
	out_o.mo1 = ((rny - out_o.md) * ir);
	out_o.cp = self.ca1;
	return out_o.nv_k = (-offset);
}

template <class S> double na_anchor (S& self, double base, double x)
{
	double a = 0, b = 0, m_ = 0, P = 0, t = 0;
	if (((!yes (self.na_ready) || (self.na_owner != base)) || (x < self.na_lo)) || (x > self.na_hi)) {
		self.na_ready = 1.0;
		self.na_owner = base;
		a = 0.0;
		b = 75.0;
		for (int t_28 = LOOPS; t_28 > 0; --t_28) {
			if (!((b - a) > 1.0)) { break; }
			m_ = floor (((a + b) * 0.5));
			if (x < m (base + m_)) {
				b = m_;
			} else {
				a = m_;
			}
		}
		self.na_cell = a;
		self.na_lo = m (base + a);
		self.na_hi = m (base + (a + 1.0));
		self.na_inv = m (base + (76.0 + a));
	}
	t = ((x - self.na_lo) * self.na_inv);
	P = ((base + 151.0) + (self.na_cell * 24.0));
	self.en_du = (m (P + 0.0) + (t * (m (P + 1.0) + (t * (m (P + 2.0) + (t * (m (P + 3.0) + (t * (m (P + 4.0) + (t * m (P + 5.0)))))))))));
	self.en_dd = (m (P + 6.0) + (t * (m (P + 7.0) + (t * (m (P + 8.0) + (t * (m (P + 9.0) + (t * (m (P + 10.0) + (t * m (P + 11.0)))))))))));
	self.en_dk = (m (P + 12.0) + (t * (m (P + 13.0) + (t * (m (P + 14.0) + (t * (m (P + 15.0) + (t * (m (P + 16.0) + (t * m (P + 17.0)))))))))));
	return self.en_scale = (m (P + 18.0) + (t * (m (P + 19.0) + (t * (m (P + 20.0) + (t * (m (P + 21.0) + (t * (m (P + 22.0) + (t * m (P + 23.0)))))))))));
}

template <class S> double en_lookup (S& self, double base, double fc, double Q)
{
	double fi = 0, qi = 0, tf = 0, tQ = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0;
	if (!yes (self.ready) || (self.owner != base)) {
		self.owner = base;
		self.ready = 1.0;
		self.valid = (self.va = (self.fa = 0.0));
		ml_bind (self.ff, (base + 20.0), (base + 197.0), 143.0);
		ml_bind (self.fq, (base + 163.0), (base + 339.0), 33.0);
	}
	if (!yes (self.valid) || (Q != self.qprev)) {
		self.qprev = Q;
		self.ql = Q;
		ml_coord (self.fq, self.ql);
	}
	if (!yes (self.valid) || (fc != self.fprev)) {
		ml_coord (self.ff, fc);
	}
	fi = self.ff.cell;
	qi = self.fq.cell;
	tf = self.ff.mix;
	tQ = self.fq.mix;
	if ((!yes (self.valid) || (fi != self.cellf)) || (qi != self.cellq)) {
		self.valid = 1.0;
		self.cellf = fi;
		self.cellq = qi;
		self.va = (self.fa = 0.0);
		p0 = ((base + 371.0) + (((fi * 33.0) + qi) * 6.0));
		p1 = (p0 + 198.0);
		p2 = (p0 + 6.0);
		p3 = (p1 + 6.0);
		self.a0 = m (p0 + 0.0);
		self.b0 = (m (p1 + 0.0) - self.a0);
		self.c0 = (m (p2 + 0.0) - self.a0);
		self.d0 = ((m (p3 + 0.0) - m (p2 + 0.0)) - self.b0);
		self.a1 = m (p0 + 1.0);
		self.b1 = (m (p1 + 1.0) - self.a1);
		self.c1 = (m (p2 + 1.0) - self.a1);
		self.d1 = ((m (p3 + 1.0) - m (p2 + 1.0)) - self.b1);
		self.a2 = m (p0 + 2.0);
		self.b2 = (m (p1 + 2.0) - self.a2);
		self.c2 = (m (p2 + 2.0) - self.a2);
		self.d2 = ((m (p3 + 2.0) - m (p2 + 2.0)) - self.b2);
		self.a3 = m (p0 + 3.0);
		self.b3 = (m (p1 + 3.0) - self.a3);
		self.c3 = (m (p2 + 3.0) - self.a3);
		self.d3 = ((m (p3 + 3.0) - m (p2 + 3.0)) - self.b3);
		self.a4 = m (p0 + 4.0);
		self.b4 = (m (p1 + 4.0) - self.a4);
		self.c4 = (m (p2 + 4.0) - self.a4);
		self.d4 = ((m (p3 + 4.0) - m (p2 + 4.0)) - self.b4);
	}
	if (fc == self.fprev) {
		if (!yes (self.fa) || (self.qa != tf)) {
			self.fa = 1.0;
			self.qa = tf;
			self.qline.a0 = (self.a0 + (tf * self.b0));
			self.qline.b0 = (self.c0 + (tf * self.d0));
			self.qline.a1 = (self.a1 + (tf * self.b1));
			self.qline.b1 = (self.c1 + (tf * self.d1));
			self.qline.a2 = (self.a2 + (tf * self.b2));
			self.qline.b2 = (self.c2 + (tf * self.d2));
			self.qline.a3 = (self.a3 + (tf * self.b3));
			self.qline.b3 = (self.c3 + (tf * self.d3));
			self.qline.a4 = (self.a4 + (tf * self.b4));
			self.qline.b4 = (self.c4 + (tf * self.d4));
		}
		self.v0 = (self.qline.a0 + (tQ * self.qline.b0));
		self.v1 = (self.qline.a1 + (tQ * self.qline.b1));
		self.v2 = (self.qline.a2 + (tQ * self.qline.b2));
		self.v3 = (self.qline.a3 + (tQ * self.qline.b3));
		self.v4 = (self.qline.a4 + (tQ * self.qline.b4));
	} else {
		if (!yes (self.va) || (self.qb != tQ)) {
			self.va = 1.0;
			self.qb = tQ;
			self.fline.a0 = (self.a0 + (tQ * self.c0));
			self.fline.b0 = (self.b0 + (tQ * self.d0));
			self.fline.a1 = (self.a1 + (tQ * self.c1));
			self.fline.b1 = (self.b1 + (tQ * self.d1));
			self.fline.a2 = (self.a2 + (tQ * self.c2));
			self.fline.b2 = (self.b2 + (tQ * self.d2));
			self.fline.a3 = (self.a3 + (tQ * self.c3));
			self.fline.b3 = (self.b3 + (tQ * self.d3));
			self.fline.a4 = (self.a4 + (tQ * self.c4));
			self.fline.b4 = (self.b4 + (tQ * self.d4));
		}
		self.v0 = (self.fline.a0 + (tf * self.fline.b0));
		self.v1 = (self.fline.a1 + (tf * self.fline.b1));
		self.v2 = (self.fline.a2 + (tf * self.fline.b2));
		self.v3 = (self.fline.a3 + (tf * self.fline.b3));
		self.v4 = (self.fline.a4 + (tf * self.fline.b4));
	}
	return self.fprev = fc;
}

template <class S, class O0> double wf_notch (S& self, O0& out_o, double bank, double notch, double wide, double fc, double Q)
{
	double table = 0, nf = 0, nq = 0, fj = 0, qj = 0, i = 0, j = 0, df = 0, dq = 0, a = 0, b = 0, u = 0, D = 0, k = 0, rho = 0, shape = 0, nn = 0, delta = 0, ny = 0, ct = 0, rv = 0, fac = 0, t = 0, w = 0, weight = 0, inv = 0, iroot = 0, root = 0, offset = 0, ivrho = 0, nd = 0, nygain = 0;
	table = (wide + m (wide + 20.0));
	nf = m (table + 0.0);
	nq = m (table + 1.0);
	fj = wf_axis ((table + 2.0), nf, log (fc));
	qj = wf_axis (((table + 2.0) + nf), nq, log (Q));
	i = least (floor (fj), (nf - 2.0));
	j = least (floor (qj), (nq - 2.0));
	df = (fj - i);
	dq = (qj - j);
	a = ((((table + 2.0) + nf) + nq) + (5.0 * ((i * nq) + j)));
	u = (D = (k = (rho = (shape = 0.0))));
	i = 0.0;
	for (int t_29 = times (2.0); t_29 > 0; --t_29) {
		j = 0.0;
		for (int t_30 = times (2.0); t_30 > 0; --t_30) {
			b = (a + (5.0 * ((i * nq) + j)));
			weight = ((yes (i) ? df : (1.0 - df)) * (yes (j) ? dq : (1.0 - dq)));
			u += (weight * m (b + 0.0));
			D += (weight * m (b + 1.0));
			k += (weight * m (b + 2.0));
			rho += (weight * m (b + 3.0));
			shape += (weight * m (b + 4.0));
			j += 1.0;
		}
		i += 1.0;
	}
	wf_factor (self.nbase, fc, Q, 2.0);
	u = (exp (u) / self.nbase.h);
	D = (exp (D) * (self.nbase.c / (2.0 * self.nbase.h)));
	k = exp (k);
	delta = (fc - 0.5);
	rv = fabs (((4.0 * delta) * (1.0 + delta)));
	ny = (rv / sqrt (((rv * rv) + square ((2.0 * (fc / Q))))));
	ct = square (tan ((3.141592653589793 * (0.5 - fc))));
	if (delta < 0.0) {
		nn = (u * ct);
		rv = (nn * (k / ny));
		rho = sqrt (((rv * rv) + 1e-20));
		shape = square (most (0.0, (1.0 - square ((delta * 1000000000.0)))));
	} else {
		rho = most (1e-10, (sqrt ((square ((3.141592653589793 * delta)) + 1e-20)) * (exp (rho) / (1.0 + (50.0 * fabs (delta))))));
		shape = exp (shape);
		nn = (ny * (rho / k));
	}
	t = wf_weight (fc, Q, 0.0);
	if (t < 1.0) {
		if (fc < 0.48) {
			wf_notch_edge_lo (self.edge_ns, self.ne, bank, fc, least (most (Q, 0.25), 30.0));
		} else {
			wf_notch_edge_hi (self.edge_ns, self.ne, bank, notch, fc, least (most (Q, 0.25), 30.0));
		}
		wf_spectral_blend (self.sn, 1.0, (self.ne.wnn / self.ne.wu), (self.ne.wrho * self.ne.wshape), self.ne.wk, (nn / u), (rho * shape), k, t, exp ((((1.0 - t) * log (self.ne.wk)) + (t * log (k)))));
		wf_spectral_blend (self.sD_ns, 1.0, (1.0 / self.ne.wu), (2.0 * (self.ne.wd / self.ne.wu)), self.ne.wrho, (1.0 / u), (2.0 * (D / u)), rho, t, exp ((((1.0 - t) * log (self.ne.wrho)) + (t * log (rho)))));
		u = (1.0 / self.sD_ns.h);
		D = ((0.5 * u) * self.sD_ns.c);
		k = self.sn.z;
		rho = self.sD_ns.z;
		nn = (u * self.sn.h);
		shape = (((self.ne.wshape == 0.0) && (shape == 0.0)) ? 0.0 : (self.sn.c / rho));
	}
	nd = (((0.5 * u) * rho) * shape);
	inv = (1.0 / ((u + 1.0) + (2.0 * D)));
	ivrho = (1.0 / (1.0 + rho));
	fac = (1.0 / (((u * rho) * rho) + (1.0 - ((2.0 * D) * rho))));
	offset = ((((rho - k) * ivrho) * ((((u * rho) * rho) * (1.0 - shape)) + nn)) * fac);
	root = sqrt (u);
	iroot = (1.0 / root);
	out_o.md = ((((((u + nn) + (2.0 * nd)) * inv) * (1.0 + k)) * ivrho) + offset);
	out_o.mr = ((2.0 * root) * inv);
	out_o.mp = ((2.0 * (u + root)) * inv);
	out_o.mq = ((2.0 * (1.0 + root)) * inv);
	nygain = (((nn * ((1.0 - ((2.0 * k) * D)) + ((k * u) * rho))) + (((u * rho) * (rho - k)) * (1.0 - shape))) * fac);
	out_o.mo1 = ((nygain - out_o.md) * iroot);
	out_o.mo0 = (1.0 - out_o.md);
	out_o.cp = ((1.0 - rho) * ivrho);
	return out_o.nv_k = (-offset);
}

// Continuous cell coordinates. The single-node axes are constant.
double wf_axis (double ptr, double n, double x)
{
	double lo = 0, hi = 0, mid = 0;
	lo = 0.0;
	hi = (n - 1.0);
	for (int t_31 = LOOPS; t_31 > 0; --t_31) {
		if (!((hi - lo) > 1.0)) { break; }
		mid = floor ((0.5 * (lo + hi)));
		if (x < m (ptr + mid)) {
			hi = mid;
		} else {
			lo = mid;
		}
	}
	if (n == 1.0) {
		return 0.0;
	}
	return lo + least (1.0, most (0.0, ((x - m (ptr + lo)) / (m (ptr + hi) - m (ptr + lo)))));
}

// A physical quadratic factor, with pole damping measured from the Nyquist
// endpoint when its oscillation lies above the sampled band.
template <class S> double wf_factor (S& self, double f, double Q, double order)
{
	double w = 0, z = 0, v = 0, a = 0, b = 0, r = 0, t = 0, lo = 0, hi = 0, D = 0, x = 0;
	w = ((2.0 * 3.141592653589793) * f);
	x = (0.5 / f);
	if (order == 1.0) {
		r = exp ((-w));
		self.h = ((1.0 + r) / wf_one_minus_exp (w));
		self.c = 1.0;
		self.edge = sqrt ((1.0 + (x * x)));
	} else {
		z = (0.5 / Q);
		if (z >= 1.0) {
			v = (z + sqrt (((z * z) - 1.0)));
			a = (w / v);
			b = (w * v);
			lo = (wf_one_minus_exp (a) * wf_one_minus_exp (b));
			hi = ((1.0 + exp ((-a))) * (1.0 + exp ((-b))));
			D = wf_one_minus_exp ((a + b));
		} else {
			a = (w * z);
			t = (w * sqrt (((1.0 - z) * (1.0 + z))));
			if (t > 3.141592653589793) {
				a = sqrt (((a * a) + square ((t - 3.141592653589793))));
				t = 3.141592653589793;
			}
			r = exp ((-a));
			v = square (wf_one_minus_exp (a));
			lo = (v + ((4.0 * r) * square (sin ((0.5 * t)))));
			hi = (v + ((4.0 * r) * square (cos ((0.5 * t)))));
			D = wf_one_minus_exp ((2.0 * a));
		}
		self.h = (hi / lo);
		self.c = (2.0 * (D / lo));
		self.edge = sqrt ((square ((1.0 - (x * x))) + square ((x / Q))));
	}
	return self.real_scale = (self.h / self.edge);
}

double wf_one_minus_exp (double x)
{
	if (x < 0.001) {
		return x * (1.0 + (x * ((-0.5) + (x * (0.16666666666666666 - (x / 24.0))))));
	}
	return 1.0 - exp ((-x));
}

double wf_weight (double fc, double Q, double g)
{
	double t = 0;
	t = least (1.0, most (0.0, most (most (((fabs (g) - 24.0) / 6.0), ((Q - 30.0) / 5.0)), most (((0.25 - Q) / 0.05), most (((fc - 3.75) / 0.5), ((2.604166666666667e-05 - fc) / 6.510416666666667e-06))))));
	return (t * t) * (3.0 - (2.0 * t));
}

template <class S, class O0> double wf_notch_edge_hi (S& self, O0& out_o, double bank, double tablebase, double fc, double Q)
{
	double aZ = 0, asp = 0, aa1 = 0, aa2 = 0, ar = 0, as = 0, pd = 0, pk = 0, pr = 0, apny = 0, root = 0, ir = 0, invden = 0, irho = 0, offset = 0, rny = 0, bny = 0, delta = 0, r = 0, E = 0, u = 0, D = 0, k = 0, rho = 0, shape = 0, x = 0, dr = 0, ny = 0, nn = 0, nd = 0, phi = 0, iv = 0;
	if (!yes (self.en_iqready) || (self.en_iqvalue != Q)) {
		self.en_iqready = 1.0;
		self.en_iqvalue = Q;
		self.en_iq = (1.0 / Q);
		self.en_logq = (log (Q) * 1.4426950408889634);
	}
	if ((fc < 0.5) && (((!yes (self.en_nready) || (self.en_nq != Q)) || (self.en_nb != bank)) || (self.en_nt != tablebase))) {
		self.en_nready = 1.0;
		self.en_nq = Q;
		self.en_nb = bank;
		self.en_nt = tablebase;
		na_anchor (self, AF_Anchor, self.en_logq);
	}
	delta = (fc - 0.5);
	en_lookup (self.en_table, tablebase, fc, self.en_logq);
	r = (fabs (delta) * 50.0);
	if (delta < 0.0) {
		E = (r * r);
		E *= E;
		E *= E;
		u = exp ((self.en_table.v0 + (E * self.en_du)));
		D = exp ((self.en_table.v1 + (E * self.en_dd)));
		k = exp ((self.en_table.v2 + (E * self.en_dk)));
		x = (self.en_scale * delta);
	} else {
		u = exp (self.en_table.v0);
		D = exp (self.en_table.v1);
		k = exp (self.en_table.v2);
		x = (3.141592653589793 * delta);
	}
	rho = most (1e-10, ((sqrt (((x * x) + 1e-20)) / (1.0 + r)) * exp (self.en_table.v3)));
	if (delta < 0.0) {
		phi = most ((1.0 - ((delta * 1000000000.0) * (delta * 1000000000.0))), 0.0);
		shape = (phi * phi);
		x = tan ((3.141592653589793 * delta));
		nn = ((u * x) * x);
	} else {
		shape = exp (self.en_table.v4);
		dr = ((4.0 * delta) * (1.0 + delta));
		x = ((1.0 + (2.0 * delta)) * self.en_iq);
		ny = (fabs (dr) / sqrt (((dr * dr) + (x * x))));
		nn = (ny * (rho / k));
	}
	out_o.wu = u;
	out_o.wd = D;
	out_o.wk = k;
	out_o.wrho = rho;
	out_o.wnn = nn;
	out_o.wshape = shape;
	nd = (((0.5 * u) * rho) * shape);
	iv = (1.0 / ((u + 1.0) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - 1.0)) * iv);
	self.ma2 = ((u + (1.0 - (2.0 * D))) * iv);
	self.m0 = (((u + nn) + (2.0 * nd)) * iv);
	irho = (1.0 / (1.0 + rho));
	self.c0 = ((1.0 + k) * irho);
	self.ca1 = ((1.0 - rho) * irho);
	invden = (1.0 / (((u * rho) * rho) + (1.0 - ((2.0 * D) * rho))));
	offset = ((((rho - k) * irho) * ((((u * rho) * rho) * (1.0 - shape)) + nn)) * invden);
	out_o.md = ((self.m0 * self.c0) + offset);
	root = sqrt (u);
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * iv);
	out_o.mp = ((2.0 * (u + root)) * iv);
	out_o.mq = ((2.0 * (1.0 + root)) * iv);
	out_o.mo0 = (1.0 - out_o.md);
	rny = (((nn * ((1.0 - ((2.0 * k) * D)) + ((k * u) * rho))) + (((u * rho) * (rho - k)) * (1.0 - shape))) * invden);
	out_o.mo1 = ((rny - out_o.md) * ir);
	out_o.cp = self.ca1;
	return out_o.nv_k = (-offset);
}

template <class S> double wf_spectral_blend (S& self, double low, double h0, double c0, double z0, double h1, double c1, double z1, double t, double guide)
{
	double w = 0, a = 0, b = 0, cc = 0, D = 0, p0 = 0, p1 = 0, disc = 0, v = 0, lo = 0, hi = 0, mid = 0, r0 = 0, r1 = 0, temp = 0, ratio = 0, r = 0, s = 0, n0 = 0, n1 = 0;
	w = (1.0 - t);
	a = (low * low);
	b = ((w * (((c0 * c0) - ((2.0 * low) * h0)) + ((a * z0) * z0))) + (t * (((c1 * c1) - ((2.0 * low) * h1)) + ((a * z1) * z1))));
	cc = ((w * ((h0 * h0) + ((((c0 * c0) - ((2.0 * low) * h0)) * z0) * z0))) + (t * ((h1 * h1) + ((((c1 * c1) - ((2.0 * low) * h1)) * z1) * z1))));
	D = ((w * square ((h0 * z0))) + (t * square ((h1 * z1))));
	if (a == 0.0) {
		if (b == 0.0) {
			self.h = sqrt (cc);
			self.z = sqrt ((D / cc));
			return self.c = 0.0;
		}
		disc = ((cc * cc) - ((4.0 * b) * D));
		if (disc > 0.0) {
			r1 = ((cc + sqrt (disc)) / (2.0 * b));
			r0 = (D / (b * r1));
			v = (guide * guide);
			self.z = sqrt ((((v * v) < (r0 * r1)) ? r0 : r1));
		} else {
			self.z = sqrt (sqrt ((D / b)));
		}
		self.h = (sqrt (D) / self.z);
		return self.c = sqrt (b);
	}
	lo = 1e-35;
	hi = 1e+35;
	disc = ((b * b) - ((3.0 * a) * cc));
	if (((disc > 0.0) && (b > 0.0)) && (cc > 0.0)) {
		v = (b + sqrt (disc));
		p0 = (cc / v);
		p1 = (v / (3.0 * a));
		r0 = wf_signed_cubic (p0, a, b, cc, D);
		r1 = wf_signed_cubic (p1, a, b, cc, D);
		if ((r0 >= 0.0) && (r1 <= 0.0)) {
			if ((guide * guide) <= p0) {
				hi = p0;
			} else if ((guide * guide) >= p1) {
				lo = p1;
			} else {
				lo = p0;
				hi = p1;
			}
		} else if (r0 < 0.0) {
			lo = p1;
		} else {
			hi = p0;
		}
	}
	temp = ((wf_signed_cubic (lo, a, b, cc, D) <= 0.0) ? 1.0 : 0.0);
	for (int t_32 = times (49.0); t_32 > 0; --t_32) {
		mid = sqrt ((lo * hi));
		if (((wf_signed_cubic (mid, a, b, cc, D) <= 0.0) ? 1.0 : 0.0) == temp) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	self.z = sqrt (sqrt ((lo * hi)));
	self.h = (sqrt (D) / self.z);
	ratio = (low / self.h);
	n0 = ((square ((low - (h0 * ratio))) + ((c0 * c0) * ratio)) * (1.0 + ((z0 * z0) * ratio)));
	n1 = ((square ((low - (h1 * ratio))) + ((c1 * c1) * ratio)) * (1.0 + ((z1 * z1) * ratio)));
	return self.c = sqrt ((((w * n0) + (t * n1)) / (ratio * (1.0 + ((self.z * self.z) * ratio)))));
}

// Third-degree power polynomials use X=tan²(pi*f). A positive blend of
// numerator powers and denominator powers stays between the two responses at
// every frequency. Factor once at control rate into a quadratic and a real pole.
double wf_signed_cubic (double y, double a, double b, double c, double D)
{
	return ((((a * y) - b) * y) * y) + ((c * y) - D);
}

template <class S, class O0> double wf_allpass (S& self, O0& out_o, double order, double fc, double Q)
{
	double total = 0, r = 0, h = 0, D = 0;
	wf_factor (self.ap, fc, Q, order);
	h = self.ap.h;
	D = self.ap.c;
	if (order == 1.0) {
		total = (1.0 + h);
		out_o.mp = (2.0 / total);
		out_o.md = ((1.0 - h) / total);
		out_o.mr = (out_o.mq = (out_o.mo1 = 0.0));
		out_o.jp = out_o.mp;
		out_o.jq = 0.0;
		out_o.mt = 1.0;
	} else {
		total = ((1.0 + h) + D);
		r = sqrt (h);
		out_o.jp = (2.0 / total);
		out_o.jq = (2.0 * (h / total));
		out_o.mr = (2.0 * (r / total));
		out_o.mp = (out_o.jp + out_o.mr);
		out_o.mq = (out_o.jq + out_o.mr);
		out_o.md = ((1.0 + (h - D)) / total);
		out_o.mo1 = (h * ((1.0 - out_o.md) / r));
		out_o.mt = r;
	}
	out_o.mo0 = (1.0 - out_o.md);
	out_o.cp = (out_o.cd = 1.0);
	return out_o.co = 0.0;
}

template <class S, class O0> double cx_calc (S& self, O0& out_o, double base, double kind, double order, double fc, double Q, double db)
{
	double k = 0, g = 0, flip = 0, hs = 0, neg = 0;
	fc = least (most (fc, 2.604166666666667e-05), 4.0);
	Q = least (most (Q, 0.25), 30.0);
	db = least (most (db, (-24.0)), 24.0);
	if ((kind == 2.0) || (kind == 6.0)) {
		rc_calc (self, base, kind, order, fc, Q, db);
		self.mc_prepared = 0.0;
		return self.mc_gain = 1.0;
	}
	self.rc_ready = (self.pc_ready = 0.0);
	self.mc_arbitrary = ((kind == 4.0) ? 1.0 : 0.0);
	self.mc_flat = (((((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) && (db == 0.0)) ? 1.0 : 0.0);
	k = ((kind == 3.0) ? 4.0 : kind);
	g = (((k == 4.0) || (k == 7.0)) ? fabs (db) : 0.0);
	hs = ((kind == 3.0) ? 1.0 : 0.0);
	neg = ((db < 0.0) ? 1.0 : 0.0);
	flip = ((neg != hs) ? 1.0 : 0.0);
	if (self.cx_key != ((k * 2.0) + order)) {
		self.cx_key = ((k * 2.0) + order);
		self.cx_ready = 0.0;
	}
	if ((k == 0.0) && (order == 1.0)) {
		return cx_0_1 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	if ((k == 1.0) && (order == 1.0)) {
		return cx_1_1 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	if ((k == 4.0) && (order == 1.0)) {
		return cx_4_1 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	if ((k == 0.0) && (order == 2.0)) {
		return cx_0_2 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	if ((k == 1.0) && (order == 2.0)) {
		return cx_1_2 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	if ((k == 4.0) && (order == 2.0)) {
		return cx_4_2 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	if ((k == 5.0) && (order == 2.0)) {
		return cx_5_2 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	if ((k == 7.0) && (order == 2.0)) {
		return cx_7_2 (self, out_o, base, fc, Q, g, flip, hs, neg);
	}
	return 0.0;
}

template <class S> double rc_calc (S& self, double base, double kind, double order, double fc, double Q, double db)
{
	double canonical = 0, g = 0, iv = 0, im = 0, ic = 0, a1 = 0, a2 = 0;
	fc = least (most (fc, 2.604166666666667e-05), 4.0);
	Q = least (most (Q, 0.25), 30.0);
	db = least (most (db, (-24.0)), 24.0);
	if (((fc > 0.495) || (kind == 2.0)) || (kind == 6.0)) {
		if (yes (self.rc_ready)) {
			self.pc_ready = 0.0;
		}
		if (kind == 2.0) {
			fx_calc (self, base, kind, order, fc, Q, db);
		} else {
			rq_inner (self, base, kind, order, fc, Q, db);
		}
		return self.rc_ready = 0.0;
	}
	canonical = ((kind == 3.0) ? 4.0 : kind);
	g = ((((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) ? fabs (db) : 0.0);
	if (self.rc_key != ((canonical * 2.0) + order)) {
		self.rc_ready = 0.0;
		self.rc_key = ((canonical * 2.0) + order);
	}
	if ((canonical == 0.0) && (order == 1.0)) {
		rc_0_1 (self, base, fc, Q, g);
	} else if ((canonical == 1.0) && (order == 1.0)) {
		rc_1_1 (self, base, fc, Q, g);
	} else if ((canonical == 4.0) && (order == 1.0)) {
		rc_4_1 (self, base, fc, Q, g);
	} else if ((canonical == 0.0) && (order == 2.0)) {
		rc_0_2 (self, base, fc, Q, g);
	} else if ((canonical == 1.0) && (order == 2.0)) {
		rc_1_2 (self, base, fc, Q, g);
	} else if ((canonical == 4.0) && (order == 2.0)) {
		rc_4_2 (self, base, fc, Q, g);
	} else if ((canonical == 5.0) && (order == 2.0)) {
		rc_5_2 (self, base, fc, Q, g);
	} else if ((canonical == 7.0) && (order == 2.0)) {
		rc_7_2 (self, base, fc, Q, g);
	}
	if (((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) {
		if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
			iv = (1.0 / (self.m0 * self.c0));
			im = (self.c0 * iv);
			ic = (self.m0 * iv);
			a1 = (self.m1 * im);
			a2 = (self.m2 * im);
			self.m0 = im;
			self.m1 = (self.ma1 * im);
			self.m2 = (self.ma2 * im);
			self.ma1 = a1;
			self.ma2 = a2;
			a1 = (self.c1 * ic);
			self.c0 = ic;
			self.c1 = (self.ca1 * ic);
			self.ca1 = a1;
		}
		if (kind == 3.0) {
			iv = ((db < 0.0) ? (1.0 / self.pg) : self.pg);
			self.m0 *= iv;
			self.m1 *= iv;
			self.m2 *= iv;
		}
		if (db == 0.0) {
			self.m0 = 1.0;
			self.m1 = self.ma1;
			self.m2 = self.ma2;
			self.c0 = 1.0;
			return self.c1 = self.ca1;
		}
		return 0;
	}
	return 0;
}

template <class S> double fx_calc (S& self, double base, double kind, double order, double fc, double Q, double db)
{
	double canonical = 0, g = 0, iv = 0, im = 0, ic = 0, a1 = 0, a2 = 0, Gain = 0;
	fc = least (most (fc, 2.604166666666667e-05), 4.0);
	Q = least (most (Q, 0.25), 30.0);
	db = least (most (db, (-24.0)), 24.0);
	canonical = ((kind == 3.0) ? 4.0 : kind);
	g = ((((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) ? fabs (db) : db);
	if (fc <= 0.495) {
		fo_calc (self, base, canonical, order, fc, Q, g);
	} else if (kind == 2.0) {
		fu_allpass (self, order, fc, Q);
	} else if (fc < 0.499) {
		fx_bridge (self, base, canonical, order, fc, Q, g);
	} else if ((kind == 6.0) && (fabs ((fc - 0.5)) < 2e-06)) {
		fx_nyquist (self, base, fc, Q);
	} else {
		fu_calc (self, base, canonical, order, fc, Q, g);
	}
	fx_dc (self, canonical, order, g);
	if (((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) {
		if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
			iv = (1.0 / (self.m0 * self.c0));
			im = (self.c0 * iv);
			ic = (self.m0 * iv);
			a1 = (self.m1 * im);
			a2 = (self.m2 * im);
			self.m0 = im;
			self.m1 = (self.ma1 * im);
			self.m2 = (self.ma2 * im);
			self.ma1 = a1;
			self.ma2 = a2;
			a1 = (self.c1 * ic);
			self.c0 = ic;
			self.c1 = (self.ca1 * ic);
			self.ca1 = a1;
		}
		if (kind == 3.0) {
			Gain = ((db < 0.0) ? (1.0 / self.fx_dc_value) : self.fx_dc_value);
			self.m0 *= Gain;
			self.m1 *= Gain;
			self.m2 *= Gain;
		}
		if (db == 0.0) {
			self.m0 = 1.0;
			self.m1 = self.ma1;
			self.m2 = self.ma2;
			self.c0 = 1.0;
			return self.c1 = self.ca1;
		}
		return 0;
	}
	return 0;
}

template <class S> double fo_calc (S& self, double base, double kind, double order, double fc, double Q, double db)
{
	double g = 0;
	fc = least (most (fc, 2.604166666666667e-05), 4.0);
	Q = least (most (Q, 0.25), 30.0);
	db = least (most (db, (-24.0)), 24.0);
	g = fabs (db);
	if ((order == 2.0) && ((kind == 3.0) || (kind == 4.0))) {
		return fo_math_7 (self, base, fc, Q, g, kind, db);
	}
	if ((order == 2.0) && (kind == 7.0)) {
		return fo_math_8 (self, base, fc, Q, g, kind, db);
	}
	return fr_calc (self, base, kind, order, fc, Q, db);
}

template <class S> double fo_math_7 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	if (((!yes (self.fo_const_ready) || (self.fo_const_index != 7.0)) || (self.fo_const_fc != fc)) || (self.fo_const_q != Q)) {
		self.fo_const_ready = 1.0;
		self.fo_const_index = 7.0;
		self.fo_const_fc = fc;
		self.fo_const_q = Q;
		self.fo_w = (6.283185307179586 * fc);
		self.fo_x = (2.0 * fc);
		self.fo_xx = (self.fo_x * self.fo_x);
		self.fo_iq = (1.0 / Q);
		self.fo_z = (0.5 * self.fo_iq);
		self.fo_delta = ((self.fo_z * self.fo_z) - 1.0);
		self.fo_spread = sqrt (fabs (self.fo_delta));
		self.fo_wr = ((-self.fo_w) * self.fo_z);
		self.fo_wi = (self.fo_w * self.fo_spread);
		self.fo_wp = (self.fo_w * ((-self.fo_z) + self.fo_spread));
		self.fo_wm = (self.fo_w * ((-self.fo_z) - self.fo_spread));
	}
	w = self.fo_w;
	x = self.fo_x;
	xx = self.fo_xx;
	h = exp ((g * 0.02878231366242557));
	ih = (1.0 / h);
	iq = self.fo_iq;
	amp = (h * h);
	ia = (ih * ih);
	gain_factor = (amp * amp);
	inv_gain = (ia * ia);
	z = self.fo_z;
	delta = self.fo_delta;
	spread = self.fo_spread;
	if (delta >= 0.0) {
		r = exp ((self.fo_wp * ih));
		vd = exp ((self.fo_wm * ih));
		ap1 = ((-r) - vd);
		ap2 = (r * vd);
		r = exp ((self.fo_wp * h));
		vd = exp ((self.fo_wm * h));
		bp1 = ((-r) - vd);
		bp2 = (r * vd);
	} else {
		r = exp ((self.fo_wr * ih));
		ap1 = (((-2.0) * r) * cos (least ((self.fo_wi * ih), 3.141592653589793)));
		ap2 = (r * r);
		r = exp ((self.fo_wr * h));
		bp1 = (((-2.0) * r) * cos (least ((self.fo_wi * h), 3.141592653589793)));
		bp2 = (r * r);
	}
	v = (x * iq);
	dr = (xx - amp);
	nr = ((gain_factor * xx) - amp);
	den_base = ((dr * dr) + ((amp * v) * v));
	ny_num = sqrt ((((nr * nr) + (((amp * gain_factor) * v) * v)) * den_base));
	divisor = ((1.0 + bp1) + bp2);
	jo_lookup_7 (self, base, most ((fc * h), 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	it = (1.0 / total);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	Scale = (((4.0 * ((1.0 + ap1) + ap2)) * gain_factor) * it);
	ss = (Scale * self.v2);
	ny = (((4.0 * n) * it) * (ny_num / den_base));
	dd = ((Scale * (1.0 - bp2)) * (self.v3 / divisor));
	self.c0 = ((1.0 - self.v4) / gap);
	self.m0 = (0.25 * ((ss + ny) + (2.0 * dd)));
	self.m1 = (0.5 * (ss - ny));
	self.m2 = (0.25 * (ss + (ny - (2.0 * dd))));
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	self.used = 2.0;
	if (db == 0.0) {
		self.m0 = 1.0;
		self.m1 = self.ma1;
		self.m2 = self.ma2;
		self.c0 = 1.0;
		self.c1 = self.ca1;
	}
	if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
		r = (1.0 / (self.m0 * self.c0));
		im = (self.c0 * r);
		ic = (self.m0 * r);
		ap1 = (self.m1 * im);
		ap2 = (self.m2 * im);
		self.m0 = im;
		self.m1 = (self.ma1 * im);
		self.m2 = (self.ma2 * im);
		self.ma1 = ap1;
		self.ma2 = ap2;
		ap1 = (self.c1 * ic);
		self.c0 = ic;
		self.c1 = (self.ca1 * ic);
		self.ca1 = ap1;
	}
	if (kind == 3.0) {
		Scale = ((db < 0.0) ? inv_gain : gain_factor);
		self.m0 *= Scale;
		self.m1 *= Scale;
		return self.m2 *= Scale;
	}
	return 0;
}

template <class S> double jo_lookup_7 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.jo_owner != base) || (self.jo_cacheindex != 7.0)) || !yes (self.jo_valid)) {
		h = (base + 126.0);
		self.jo_owner = base;
		self.jo_cacheindex = 7.0;
		self.jo_valid = 0.0;
		self.jo_qready = 0.0;
		self.jo_slice = 0.0;
		self.jo_field_ready = 0.0;
		self.jo_pdata = (base + m (h + 16.0));
		je_bind (self.jo_f, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.jo_q, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
		je_bind (self.jo_g, (base + m (h + 6.0)), (base + m (h + 9.0)), (base + m (h + 12.0)), m (h + 15.0), m (h + 2.0));
	}
	if ((yes (self.jo_f.valid) && (field >= self.jo_f.lo)) && (field < self.jo_f.hi)) {
		fi = self.jo_f.cell;
		tf = least (most (((field - self.jo_f.lo) * self.jo_f.inv), 0.0), 1.0);
	} else {
		je_coordinate (self.jo_f, field);
		fi = self.jo_f.cell;
		tf = self.jo_f.mix;
	}
	if (!yes (self.jo_qready) || (self.jo_qvalue != Q)) {
		je_coordinate (self.jo_q, (log (Q) * 1.4426950408889634));
		self.jo_qready = 1.0;
		self.jo_qvalue = Q;
	}
	qi = self.jo_q.cell;
	tQ = self.jo_q.mix;
	if ((yes (self.jo_g.valid) && (g >= self.jo_g.lo)) && (g < self.jo_g.hi)) {
		gi = self.jo_g.cell;
		tg = least (most (((g - self.jo_g.lo) * self.jo_g.inv), 0.0), 1.0);
	} else {
		je_coordinate (self.jo_g, g);
		gi = self.jo_g.cell;
		tg = self.jo_g.mix;
	}
	if ((((fi != self.jo_cf) || (qi != self.jo_cq)) || (gi != self.jo_cg)) || !yes (self.jo_valid)) {
		self.jo_cf = fi;
		self.jo_cq = qi;
		self.jo_cg = gi;
		self.jo_valid = 1.0;
		self.jo_slice = 0.0;
		p000 = (((self.jo_pdata + (fi * 648.0)) + (qi * 54.0)) + (gi * 6.0));
		p100 = (p000 + 648.0);
		p010 = (p000 + 54.0);
		p110 = (p100 + 54.0);
		p001 = (p000 + 6.0);
		p101 = (p100 + 6.0);
		p011 = (p010 + 6.0);
		p111 = (p110 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		E = m (p001 + 0.0);
		f = m (p101 + 0.0);
		g0 = m (p011 + 0.0);
		h0 = m (p111 + 0.0);
		self.jo_k0000 = a;
		self.jo_k0100 = b;
		self.jo_k0010 = c;
		self.jo_k0110 = D;
		self.jo_k0001 = E;
		self.jo_k0101 = f;
		self.jo_k0011 = g0;
		self.jo_k0111 = h0;
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		E = m (p001 + 1.0);
		f = m (p101 + 1.0);
		g0 = m (p011 + 1.0);
		h0 = m (p111 + 1.0);
		self.jo_k1000 = a;
		self.jo_k1100 = b;
		self.jo_k1010 = c;
		self.jo_k1110 = D;
		self.jo_k1001 = E;
		self.jo_k1101 = f;
		self.jo_k1011 = g0;
		self.jo_k1111 = h0;
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		c = m (p010 + 2.0);
		D = m (p110 + 2.0);
		E = m (p001 + 2.0);
		f = m (p101 + 2.0);
		g0 = m (p011 + 2.0);
		h0 = m (p111 + 2.0);
		self.jo_k2000 = a;
		self.jo_k2100 = b;
		self.jo_k2010 = c;
		self.jo_k2110 = D;
		self.jo_k2001 = E;
		self.jo_k2101 = f;
		self.jo_k2011 = g0;
		self.jo_k2111 = h0;
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		E = m (p001 + 3.0);
		f = m (p101 + 3.0);
		g0 = m (p011 + 3.0);
		h0 = m (p111 + 3.0);
		self.jo_k3000 = a;
		self.jo_k3100 = b;
		self.jo_k3010 = c;
		self.jo_k3110 = D;
		self.jo_k3001 = E;
		self.jo_k3101 = f;
		self.jo_k3011 = g0;
		self.jo_k3111 = h0;
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		E = m (p001 + 4.0);
		f = m (p101 + 4.0);
		g0 = m (p011 + 4.0);
		h0 = m (p111 + 4.0);
		self.jo_k4000 = a;
		self.jo_k4100 = b;
		self.jo_k4010 = c;
		self.jo_k4110 = D;
		self.jo_k4001 = E;
		self.jo_k4101 = f;
		self.jo_k4011 = g0;
		self.jo_k4111 = h0;
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		E = m (p001 + 5.0);
		f = m (p101 + 5.0);
		g0 = m (p011 + 5.0);
		h0 = m (p111 + 5.0);
		self.jo_k5000 = a;
		self.jo_k5100 = b;
		self.jo_k5010 = c;
		self.jo_k5110 = D;
		self.jo_k5001 = E;
		self.jo_k5101 = f;
		self.jo_k5011 = g0;
		self.jo_k5111 = h0;
	}
	if (!yes (self.jo_slice) || (tQ != self.jo_tq)) {
		self.jo_tq = tQ;
		self.jo_tf = tf;
		self.jo_slice = 1.0;
		a = (self.jo_k0000 + (tQ * (self.jo_k0010 - self.jo_k0000)));
		b = (self.jo_k0100 + (tQ * (self.jo_k0110 - self.jo_k0100)));
		c = (self.jo_k0001 + (tQ * (self.jo_k0011 - self.jo_k0001)));
		D = (self.jo_k0101 + (tQ * (self.jo_k0111 - self.jo_k0101)));
		self.jo_a00 = a;
		self.jo_a01 = (b - a);
		self.jo_a02 = (c - a);
		self.jo_a03 = (((D - c) - b) + a);
		a = (self.jo_k1000 + (tQ * (self.jo_k1010 - self.jo_k1000)));
		b = (self.jo_k1100 + (tQ * (self.jo_k1110 - self.jo_k1100)));
		c = (self.jo_k1001 + (tQ * (self.jo_k1011 - self.jo_k1001)));
		D = (self.jo_k1101 + (tQ * (self.jo_k1111 - self.jo_k1101)));
		self.jo_a10 = a;
		self.jo_a11 = (b - a);
		self.jo_a12 = (c - a);
		self.jo_a13 = (((D - c) - b) + a);
		a = (self.jo_k2000 + (tQ * (self.jo_k2010 - self.jo_k2000)));
		b = (self.jo_k2100 + (tQ * (self.jo_k2110 - self.jo_k2100)));
		c = (self.jo_k2001 + (tQ * (self.jo_k2011 - self.jo_k2001)));
		D = (self.jo_k2101 + (tQ * (self.jo_k2111 - self.jo_k2101)));
		self.jo_a20 = a;
		self.jo_a21 = (b - a);
		self.jo_a22 = (c - a);
		self.jo_a23 = (((D - c) - b) + a);
		a = (self.jo_k3000 + (tQ * (self.jo_k3010 - self.jo_k3000)));
		b = (self.jo_k3100 + (tQ * (self.jo_k3110 - self.jo_k3100)));
		c = (self.jo_k3001 + (tQ * (self.jo_k3011 - self.jo_k3001)));
		D = (self.jo_k3101 + (tQ * (self.jo_k3111 - self.jo_k3101)));
		self.jo_a30 = a;
		self.jo_a31 = (b - a);
		self.jo_a32 = (c - a);
		self.jo_a33 = (((D - c) - b) + a);
		a = (self.jo_k4000 + (tQ * (self.jo_k4010 - self.jo_k4000)));
		b = (self.jo_k4100 + (tQ * (self.jo_k4110 - self.jo_k4100)));
		c = (self.jo_k4001 + (tQ * (self.jo_k4011 - self.jo_k4001)));
		D = (self.jo_k4101 + (tQ * (self.jo_k4111 - self.jo_k4101)));
		self.jo_a40 = a;
		self.jo_a41 = (b - a);
		self.jo_a42 = (c - a);
		self.jo_a43 = (((D - c) - b) + a);
		a = (self.jo_k5000 + (tQ * (self.jo_k5010 - self.jo_k5000)));
		b = (self.jo_k5100 + (tQ * (self.jo_k5110 - self.jo_k5100)));
		c = (self.jo_k5001 + (tQ * (self.jo_k5011 - self.jo_k5001)));
		D = (self.jo_k5101 + (tQ * (self.jo_k5111 - self.jo_k5101)));
		self.jo_a50 = a;
		self.jo_a51 = (b - a);
		self.jo_a52 = (c - a);
		self.jo_a53 = (((D - c) - b) + a);
	}
	self.v0 = ((self.jo_a00 + (tf * self.jo_a01)) + (tg * (self.jo_a02 + (tf * self.jo_a03))));
	self.v1 = ((self.jo_a10 + (tf * self.jo_a11)) + (tg * (self.jo_a12 + (tf * self.jo_a13))));
	self.v2 = ((self.jo_a20 + (tf * self.jo_a21)) + (tg * (self.jo_a22 + (tf * self.jo_a23))));
	self.v3 = ((self.jo_a30 + (tf * self.jo_a31)) + (tg * (self.jo_a32 + (tf * self.jo_a33))));
	self.v4 = ((self.jo_a40 + (tf * self.jo_a41)) + (tg * (self.jo_a42 + (tf * self.jo_a43))));
	return self.v5 = ((self.jo_a50 + (tf * self.jo_a51)) + (tg * (self.jo_a52 + (tf * self.jo_a53))));
}

template <class S> double je_bind (S& self, double ax, double iv, double bi, double sC, double count)
{
	self.axis = ax;
	self.inverse = iv;
	self.bins = bi;
	self.Scale = sC;
	self.n = count;
	return self.valid = 0.0;
}

template <class S> double je_coordinate (S& self, double x)
{
	double bin = 0;
	if ((!yes (self.valid) || (x < self.lo)) || (x >= self.hi)) {
		bin = bor (least (most (((x - m (self.axis + 0.0)) * self.Scale), 0.0), 63.0), 0.0);
		self.cell = m (self.bins + bin);
		for (int t_33 = LOOPS; t_33 > 0; --t_33) {
			if (!(((self.cell + 2.0) < self.n) && (x >= m (self.axis + (self.cell + 1.0))))) { break; }
			self.cell += 1.0;
		}
		for (int t_34 = LOOPS; t_34 > 0; --t_34) {
			if (!((self.cell > 0.0) && (x < m (self.axis + self.cell)))) { break; }
			self.cell -= 1.0;
		}
		self.lo = m (self.axis + self.cell);
		self.hi = m (self.axis + (self.cell + 1.0));
		self.inv = m (self.inverse + self.cell);
		self.valid = 1.0;
	}
	return self.mix = least (most (((x - self.lo) * self.inv), 0.0), 1.0);
}

template <class S> double fo_math_8 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double spread = 0, w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	if (((!yes (self.fo_const_ready) || (self.fo_const_index != 8.0)) || (self.fo_const_fc != fc)) || (self.fo_const_q != Q)) {
		self.fo_const_ready = 1.0;
		self.fo_const_index = 8.0;
		self.fo_const_fc = fc;
		self.fo_const_q = Q;
		self.fo_w = (6.283185307179586 * fc);
		self.fo_x = (2.0 * fc);
		self.fo_xx = (self.fo_x * self.fo_x);
		self.fo_iq = (1.0 / Q);
	}
	w = self.fo_w;
	x = self.fo_x;
	xx = self.fo_xx;
	amp = exp ((g * 0.05756462732485114));
	ia = (1.0 / amp);
	iq = self.fo_iq;
	gain_factor = (amp * amp);
	inv_gain = (ia * ia);
	z = ((0.5 * iq) * ia);
	delta = ((z * z) - 1.0);
	spread = sqrt (fabs (delta));
	if (delta >= 0.0) {
		r = exp ((w * ((-z) + spread)));
		vd = exp ((w * ((-z) - spread)));
		ap1 = ((-r) - vd);
		ap2 = (r * vd);
	} else {
		r = exp (((-w) * z));
		ap1 = (((-2.0) * r) * cos (least ((w * spread), 3.141592653589793)));
		ap2 = (r * r);
	}
	z = ((0.5 * iq) * amp);
	delta = ((z * z) - 1.0);
	spread = sqrt (fabs (delta));
	if (delta >= 0.0) {
		r = exp ((w * ((-z) + spread)));
		vd = exp ((w * ((-z) - spread)));
		bp1 = ((-r) - vd);
		bp2 = (r * vd);
	} else {
		r = exp (((-w) * z));
		bp1 = (((-2.0) * r) * cos (least ((w * spread), 3.141592653589793)));
		bp2 = (r * r);
	}
	dr = (xx - 1.0);
	v = (x * iq);
	vd = (v * ia);
	den_base = ((dr * dr) + (vd * vd));
	ny_num = sqrt ((((dr * dr) + ((gain_factor * v) * v)) * den_base));
	divisor = ((1.0 + bp1) + bp2);
	jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	it = (1.0 / total);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	Scale = ((4.0 * ((1.0 + ap1) + ap2)) * it);
	ss = (Scale * self.v2);
	ny = (((4.0 * n) * it) * (ny_num / den_base));
	dd = ((Scale * (1.0 - bp2)) * (self.v3 / divisor));
	self.c0 = ((1.0 - self.v4) / gap);
	self.m0 = (0.25 * ((ss + ny) + (2.0 * dd)));
	self.m1 = (0.5 * (ss - ny));
	self.m2 = (0.25 * (ss + (ny - (2.0 * dd))));
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	self.used = 2.0;
	if (db == 0.0) {
		self.m0 = 1.0;
		self.m1 = self.ma1;
		self.m2 = self.ma2;
		self.c0 = 1.0;
		self.c1 = self.ca1;
	}
	if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
		r = (1.0 / (self.m0 * self.c0));
		im = (self.c0 * r);
		ic = (self.m0 * r);
		ap1 = (self.m1 * im);
		ap2 = (self.m2 * im);
		self.m0 = im;
		self.m1 = (self.ma1 * im);
		self.m2 = (self.ma2 * im);
		self.ma1 = ap1;
		self.ma2 = ap2;
		ap1 = (self.c1 * ic);
		self.c0 = ic;
		self.c1 = (self.ca1 * ic);
		return self.ca1 = ap1;
	}
	return 0;
}

template <class S> double jo_lookup_8 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.jo_owner != base) || (self.jo_cacheindex != 8.0)) || !yes (self.jo_valid)) {
		h = (base + 144.0);
		self.jo_owner = base;
		self.jo_cacheindex = 8.0;
		self.jo_valid = 0.0;
		self.jo_qready = 0.0;
		self.jo_slice = 0.0;
		self.jo_field_ready = 0.0;
		self.jo_pdata = (base + m (h + 16.0));
		je_bind (self.jo_f, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.jo_q, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
		je_bind (self.jo_g, (base + m (h + 6.0)), (base + m (h + 9.0)), (base + m (h + 12.0)), m (h + 15.0), m (h + 2.0));
	}
	if (!yes (self.jo_field_ready) || (field != self.jo_field_value)) {
		je_coordinate (self.jo_f, field);
		self.jo_field_value = field;
		self.jo_field_cell = self.jo_f.cell;
		self.jo_field_mix = self.jo_f.mix;
		self.jo_field_ready = 1.0;
	}
	fi = self.jo_field_cell;
	tf = self.jo_field_mix;
	if (!yes (self.jo_qready) || (self.jo_qvalue != Q)) {
		je_coordinate (self.jo_q, (log (Q) * 1.4426950408889634));
		self.jo_qready = 1.0;
		self.jo_qvalue = Q;
	}
	qi = self.jo_q.cell;
	tQ = self.jo_q.mix;
	if ((yes (self.jo_g.valid) && (g >= self.jo_g.lo)) && (g < self.jo_g.hi)) {
		gi = self.jo_g.cell;
		tg = least (most (((g - self.jo_g.lo) * self.jo_g.inv), 0.0), 1.0);
	} else {
		je_coordinate (self.jo_g, g);
		gi = self.jo_g.cell;
		tg = self.jo_g.mix;
	}
	if ((((fi != self.jo_cf) || (qi != self.jo_cq)) || (gi != self.jo_cg)) || !yes (self.jo_valid)) {
		self.jo_cf = fi;
		self.jo_cq = qi;
		self.jo_cg = gi;
		self.jo_valid = 1.0;
		self.jo_slice = 0.0;
		p000 = (((self.jo_pdata + (fi * 210.0)) + (qi * 42.0)) + (gi * 6.0));
		p100 = (p000 + 210.0);
		p010 = (p000 + 42.0);
		p110 = (p100 + 42.0);
		p001 = (p000 + 6.0);
		p101 = (p100 + 6.0);
		p011 = (p010 + 6.0);
		p111 = (p110 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		E = m (p001 + 0.0);
		f = m (p101 + 0.0);
		g0 = m (p011 + 0.0);
		h0 = m (p111 + 0.0);
		self.jo_k0000 = a;
		self.jo_k0100 = b;
		self.jo_k0010 = c;
		self.jo_k0110 = D;
		self.jo_k0001 = E;
		self.jo_k0101 = f;
		self.jo_k0011 = g0;
		self.jo_k0111 = h0;
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		E = m (p001 + 1.0);
		f = m (p101 + 1.0);
		g0 = m (p011 + 1.0);
		h0 = m (p111 + 1.0);
		self.jo_k1000 = a;
		self.jo_k1100 = b;
		self.jo_k1010 = c;
		self.jo_k1110 = D;
		self.jo_k1001 = E;
		self.jo_k1101 = f;
		self.jo_k1011 = g0;
		self.jo_k1111 = h0;
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		c = m (p010 + 2.0);
		D = m (p110 + 2.0);
		E = m (p001 + 2.0);
		f = m (p101 + 2.0);
		g0 = m (p011 + 2.0);
		h0 = m (p111 + 2.0);
		self.jo_k2000 = a;
		self.jo_k2100 = b;
		self.jo_k2010 = c;
		self.jo_k2110 = D;
		self.jo_k2001 = E;
		self.jo_k2101 = f;
		self.jo_k2011 = g0;
		self.jo_k2111 = h0;
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		E = m (p001 + 3.0);
		f = m (p101 + 3.0);
		g0 = m (p011 + 3.0);
		h0 = m (p111 + 3.0);
		self.jo_k3000 = a;
		self.jo_k3100 = b;
		self.jo_k3010 = c;
		self.jo_k3110 = D;
		self.jo_k3001 = E;
		self.jo_k3101 = f;
		self.jo_k3011 = g0;
		self.jo_k3111 = h0;
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		E = m (p001 + 4.0);
		f = m (p101 + 4.0);
		g0 = m (p011 + 4.0);
		h0 = m (p111 + 4.0);
		self.jo_k4000 = a;
		self.jo_k4100 = b;
		self.jo_k4010 = c;
		self.jo_k4110 = D;
		self.jo_k4001 = E;
		self.jo_k4101 = f;
		self.jo_k4011 = g0;
		self.jo_k4111 = h0;
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		E = m (p001 + 5.0);
		f = m (p101 + 5.0);
		g0 = m (p011 + 5.0);
		h0 = m (p111 + 5.0);
		self.jo_k5000 = a;
		self.jo_k5100 = b;
		self.jo_k5010 = c;
		self.jo_k5110 = D;
		self.jo_k5001 = E;
		self.jo_k5101 = f;
		self.jo_k5011 = g0;
		self.jo_k5111 = h0;
	}
	if ((!yes (self.jo_slice) || (tQ != self.jo_tq)) || (tf != self.jo_tf)) {
		self.jo_tq = tQ;
		self.jo_tf = tf;
		self.jo_slice = 1.0;
		a = (self.jo_k0000 + (tQ * (self.jo_k0010 - self.jo_k0000)));
		b = (self.jo_k0100 + (tQ * (self.jo_k0110 - self.jo_k0100)));
		c = (self.jo_k0001 + (tQ * (self.jo_k0011 - self.jo_k0001)));
		D = (self.jo_k0101 + (tQ * (self.jo_k0111 - self.jo_k0101)));
		self.jo_a00 = (a + (tf * (b - a)));
		self.jo_a01 = (c + ((tf * (D - c)) - self.jo_a00));
		a = (self.jo_k1000 + (tQ * (self.jo_k1010 - self.jo_k1000)));
		b = (self.jo_k1100 + (tQ * (self.jo_k1110 - self.jo_k1100)));
		c = (self.jo_k1001 + (tQ * (self.jo_k1011 - self.jo_k1001)));
		D = (self.jo_k1101 + (tQ * (self.jo_k1111 - self.jo_k1101)));
		self.jo_a10 = (a + (tf * (b - a)));
		self.jo_a11 = (c + ((tf * (D - c)) - self.jo_a10));
		a = (self.jo_k2000 + (tQ * (self.jo_k2010 - self.jo_k2000)));
		b = (self.jo_k2100 + (tQ * (self.jo_k2110 - self.jo_k2100)));
		c = (self.jo_k2001 + (tQ * (self.jo_k2011 - self.jo_k2001)));
		D = (self.jo_k2101 + (tQ * (self.jo_k2111 - self.jo_k2101)));
		self.jo_a20 = (a + (tf * (b - a)));
		self.jo_a21 = (c + ((tf * (D - c)) - self.jo_a20));
		a = (self.jo_k3000 + (tQ * (self.jo_k3010 - self.jo_k3000)));
		b = (self.jo_k3100 + (tQ * (self.jo_k3110 - self.jo_k3100)));
		c = (self.jo_k3001 + (tQ * (self.jo_k3011 - self.jo_k3001)));
		D = (self.jo_k3101 + (tQ * (self.jo_k3111 - self.jo_k3101)));
		self.jo_a30 = (a + (tf * (b - a)));
		self.jo_a31 = (c + ((tf * (D - c)) - self.jo_a30));
		a = (self.jo_k4000 + (tQ * (self.jo_k4010 - self.jo_k4000)));
		b = (self.jo_k4100 + (tQ * (self.jo_k4110 - self.jo_k4100)));
		c = (self.jo_k4001 + (tQ * (self.jo_k4011 - self.jo_k4001)));
		D = (self.jo_k4101 + (tQ * (self.jo_k4111 - self.jo_k4101)));
		self.jo_a40 = (a + (tf * (b - a)));
		self.jo_a41 = (c + ((tf * (D - c)) - self.jo_a40));
		a = (self.jo_k5000 + (tQ * (self.jo_k5010 - self.jo_k5000)));
		b = (self.jo_k5100 + (tQ * (self.jo_k5110 - self.jo_k5100)));
		c = (self.jo_k5001 + (tQ * (self.jo_k5011 - self.jo_k5001)));
		D = (self.jo_k5101 + (tQ * (self.jo_k5111 - self.jo_k5101)));
		self.jo_a50 = (a + (tf * (b - a)));
		self.jo_a51 = (c + ((tf * (D - c)) - self.jo_a50));
	}
	self.v0 = (self.jo_a00 + (tg * self.jo_a01));
	self.v1 = (self.jo_a10 + (tg * self.jo_a11));
	self.v2 = (self.jo_a20 + (tg * self.jo_a21));
	self.v3 = (self.jo_a30 + (tg * self.jo_a31));
	self.v4 = (self.jo_a40 + (tg * self.jo_a41));
	return self.v5 = (self.jo_a50 + (tg * self.jo_a51));
}

template <class S> double fr_calc (S& self, double base, double kind, double order, double fc, double Q, double db)
{
	double g = 0;
	fc = least (most (fc, 2.604166666666667e-05), 4.0);
	Q = least (most (Q, 0.25), 30.0);
	db = least (most (db, (-24.0)), 24.0);
	g = fabs (db);
	if ((kind == 1.0) && (order == 1.0)) {
		return fr_math_0 (self, base, fc, Q, g, kind, db);
	}
	if ((kind == 0.0) && (order == 1.0)) {
		return fr_math_1 (self, base, fc, Q, g, kind, db);
	}
	if (((kind == 3.0) || (kind == 4.0)) && (order == 1.0)) {
		return fr_math_2 (self, base, fc, Q, g, kind, db);
	}
	if (kind == 1.0) {
		return fr_math_3 (self, base, fc, Q, g, kind, db);
	}
	if (kind == 0.0) {
		return fr_math_4 (self, base, fc, Q, g, kind, db);
	}
	if (kind == 5.0) {
		return fr_math_5 (self, base, fc, Q, g, kind, db);
	}
	if (kind == 6.0) {
		return fr_math_6 (self, base, fc, Q, g, kind, db);
	}
	if ((kind == 3.0) || (kind == 4.0)) {
		return fr_math_7 (self, base, fc, Q, g, kind, db);
	}
	if (kind == 7.0) {
		return fr_math_8 (self, base, fc, Q, g, kind, db);
	}
	return jc_allpass (self, order, fc, Q);
}

template <class S> double fr_math_0 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	ap1 = (-exp ((-w)));
	ap2 = 0.0;
	den_base = sqrt ((1.0 + xx));
	ny_num = x;
	divisor = 1.0;
	je_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	total = (u + n);
	gap = (1.0 - self.v5);
	inv = (1.0 / ((den_base * total) * gap));
	it = ((den_base * gap) * inv);
	self.ma1 = ((u - n) * it);
	self.ma2 = 0.0;
	common = (((2.0 * n) * gap) * inv);
	ny = (common * ny_num);
	ss = (ny * self.v2);
	self.m0 = (0.5 * (ss + ny));
	self.m1 = (0.5 * (ss - ny));
	self.m2 = 0.0;
	self.c0 = ((((1.0 - self.v4) * den_base) * total) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	return self.used = 2.0;
}

template <class S> double je_lookup_0 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 0.0)) || !yes (self.valid)) {
		h = (base + 0.0);
		self.owner = base;
		self.cacheindex = 0.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if ((fi != self.cf) || !yes (self.valid)) {
		self.cf = fi;
		self.valid = 1.0;
		p000 = (self.pdata + (fi * 6.0));
		p100 = (p000 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
	}
	self.v0 = (self.k0000 + (self.k0100 * tf));
	self.v2 = (self.k2000 + (self.k2100 * tf));
	self.v4 = (self.k4000 + (self.k4100 * tf));
	return self.v5 = (self.k5000 + (self.k5100 * tf));
}

template <class S> double fr_math_1 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	ap1 = (-exp ((-w)));
	ap2 = 0.0;
	den_base = sqrt ((1.0 + xx));
	ny_num = 1.0;
	divisor = 1.0;
	je_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	total = (u + n);
	gap = (1.0 - self.v5);
	inv = (1.0 / ((den_base * total) * gap));
	it = ((den_base * gap) * inv);
	self.ma1 = ((u - n) * it);
	self.ma2 = 0.0;
	common = (((2.0 * n) * gap) * inv);
	ny = (common * ny_num);
	self.m0 = (0.5 * ny);
	self.m1 = (-self.m0);
	self.m2 = 0.0;
	self.c0 = ((((1.0 - self.v4) * den_base) * total) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	return self.used = 2.0;
}

template <class S> double je_lookup_1 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 1.0)) || !yes (self.valid)) {
		h = (base + 18.0);
		self.owner = base;
		self.cacheindex = 1.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if ((fi != self.cf) || !yes (self.valid)) {
		self.cf = fi;
		self.valid = 1.0;
		p000 = (self.pdata + (fi * 6.0));
		p100 = (p000 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
	}
	self.v0 = (self.k0000 + (self.k0100 * tf));
	self.v4 = (self.k4000 + (self.k4100 * tf));
	return self.v5 = (self.k5000 + (self.k5100 * tf));
}

template <class S> double fr_math_2 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	amp = exp ((g * 0.05756462732485114));
	ia = (1.0 / amp);
	gain_factor = (amp * amp);
	inv_gain = (ia * ia);
	ap1 = (-exp (((-w) * ia)));
	ap2 = 0.0;
	den_base = (xx + gain_factor);
	ny_num = sqrt (((((gain_factor * gain_factor) * xx) + gain_factor) * den_base));
	divisor = 1.0;
	je_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	total = (u + n);
	gap = (1.0 - self.v5);
	inv = (1.0 / ((den_base * total) * gap));
	it = ((den_base * gap) * inv);
	self.ma1 = ((u - n) * it);
	self.ma2 = 0.0;
	common = (((2.0 * n) * gap) * inv);
	ny = (common * ny_num);
	Scale = (((((2.0 * ((1.0 + ap1) + ap2)) * gain_factor) * den_base) * gap) * inv);
	ss = (Scale * self.v2);
	self.m0 = (0.5 * (ss + ny));
	self.m1 = (0.5 * (ss - ny));
	self.m2 = 0.0;
	self.c0 = ((((1.0 - self.v4) * den_base) * total) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	self.used = 2.0;
	if (db == 0.0) {
		self.m0 = 1.0;
		self.m1 = self.ma1;
		self.m2 = self.ma2;
		self.c0 = 1.0;
		self.c1 = self.ca1;
	}
	if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
		r = (1.0 / (self.m0 * self.c0));
		im = (self.c0 * r);
		ic = (self.m0 * r);
		ap1 = (self.m1 * im);
		ap2 = (self.m2 * im);
		self.m0 = im;
		self.m1 = (self.ma1 * im);
		self.m2 = (self.ma2 * im);
		self.ma1 = ap1;
		self.ma2 = ap2;
		ap1 = (self.c1 * ic);
		self.c0 = ic;
		self.c1 = (self.ca1 * ic);
		self.ca1 = ap1;
	}
	if (kind == 3.0) {
		Scale = ((db < 0.0) ? inv_gain : gain_factor);
		self.m0 *= Scale;
		self.m1 *= Scale;
		return self.m2 *= Scale;
	}
	return 0;
}

template <class S> double je_lookup_2 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 2.0)) || !yes (self.valid)) {
		h = (base + 36.0);
		self.owner = base;
		self.cacheindex = 2.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.g, (base + m (h + 6.0)), (base + m (h + 9.0)), (base + m (h + 12.0)), m (h + 15.0), m (h + 2.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.g, g);
	gi = self.g.cell;
	tg = self.g.mix;
	if (((fi != self.cf) || (gi != self.cg)) || !yes (self.valid)) {
		self.cf = fi;
		self.cg = gi;
		self.valid = 1.0;
		p000 = ((self.pdata + (fi * 42.0)) + (gi * 6.0));
		p100 = (p000 + 42.0);
		p001 = (p000 + 6.0);
		p101 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		E = m (p001 + 0.0);
		f = m (p101 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0001 = (E - a);
		self.k0101 = (((f - E) - b) + a);
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		E = m (p001 + 2.0);
		f = m (p101 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		self.k2001 = (E - a);
		self.k2101 = (((f - E) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		E = m (p001 + 4.0);
		f = m (p101 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4001 = (E - a);
		self.k4101 = (((f - E) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		E = m (p001 + 5.0);
		f = m (p101 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5001 = (E - a);
		self.k5101 = (((f - E) - b) + a);
	}
	fg = (tf * tg);
	self.v0 = (((self.k0000 + (self.k0100 * tf)) + (self.k0001 * tg)) + (self.k0101 * fg));
	self.v2 = (((self.k2000 + (self.k2100 * tf)) + (self.k2001 * tg)) + (self.k2101 * fg));
	self.v4 = (((self.k4000 + (self.k4100 * tf)) + (self.k4001 * tg)) + (self.k4101 * fg));
	return self.v5 = (((self.k5000 + (self.k5100 * tf)) + (self.k5001 * tg)) + (self.k5101 * fg));
}

template <class S> double fr_math_3 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	iq = (1.0 / Q);
	z = (0.5 * iq);
	delta = ((z * z) - 1.0);
	fr_shape (self.pa_ns, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
	ap1 = self.pa_ns.p1;
	ap2 = self.pa_ns.p2;
	dr = (xx - 1.0);
	v = (x * iq);
	den_base = sqrt (((dr * dr) + (v * v)));
	ny_num = xx;
	divisor = 1.0;
	je_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	inv = (1.0 / ((den_base * total) * gap));
	it = ((den_base * gap) * inv);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	common = (((4.0 * n) * gap) * inv);
	ny = (common * ny_num);
	ss = (ny * self.v2);
	dd = (ny * self.v3);
	self.m0 = (0.25 * ((ss + ny) + (2.0 * dd)));
	self.m1 = (0.5 * (ss - ny));
	self.m2 = (0.25 * (ss + (ny - (2.0 * dd))));
	self.c0 = ((((1.0 - self.v4) * den_base) * total) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	return self.used = 2.0;
}

template <class S> double fr_shape (S& self, double w, double z, double spread, double is_real)
{
	double r = 0, s = 0;
	if (yes (is_real)) {
		r = exp ((w * ((-z) + spread)));
		s = exp ((w * ((-z) - spread)));
		self.p1 = ((-r) - s);
		return self.p2 = (r * s);
	}
	r = exp (((-w) * z));
	self.p1 = (((-2.0) * r) * cos (least ((w * spread), 3.141592653589793)));
	return self.p2 = (r * r);
}

template <class S> double je_lookup_3 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 3.0)) || !yes (self.valid)) {
		h = (base + 54.0);
		self.owner = base;
		self.cacheindex = 3.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		p000 = ((self.pdata + (fi * 54.0)) + (qi * 6.0));
		p100 = (p000 + 54.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		c = m (p010 + 2.0);
		D = m (p110 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		self.k2010 = (c - a);
		self.k2110 = (((D - c) - b) + a);
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		self.k3000 = a;
		self.k3100 = (b - a);
		self.k3010 = (c - a);
		self.k3110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	fq = (tf * tQ);
	self.v0 = (((self.k0000 + (self.k0100 * tf)) + (self.k0010 * tQ)) + (self.k0110 * fq));
	self.v1 = (((self.k1000 + (self.k1100 * tf)) + (self.k1010 * tQ)) + (self.k1110 * fq));
	self.v2 = (((self.k2000 + (self.k2100 * tf)) + (self.k2010 * tQ)) + (self.k2110 * fq));
	self.v3 = (((self.k3000 + (self.k3100 * tf)) + (self.k3010 * tQ)) + (self.k3110 * fq));
	self.v4 = (((self.k4000 + (self.k4100 * tf)) + (self.k4010 * tQ)) + (self.k4110 * fq));
	return self.v5 = (((self.k5000 + (self.k5100 * tf)) + (self.k5010 * tQ)) + (self.k5110 * fq));
}

template <class S> double fr_math_4 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	iq = (1.0 / Q);
	z = (0.5 * iq);
	delta = ((z * z) - 1.0);
	fr_shape (self.pa_ns, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
	ap1 = self.pa_ns.p1;
	ap2 = self.pa_ns.p2;
	dr = (xx - 1.0);
	v = (x * iq);
	den_base = sqrt (((dr * dr) + (v * v)));
	ny_num = 1.0;
	divisor = 1.0;
	je_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	inv = (1.0 / ((den_base * total) * gap));
	it = ((den_base * gap) * inv);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	common = (((4.0 * n) * gap) * inv);
	ny = (common * ny_num);
	self.m0 = (0.25 * ny);
	self.m1 = ((-2.0) * self.m0);
	self.m2 = self.m0;
	self.c0 = ((((1.0 - self.v4) * den_base) * total) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	return self.used = 2.0;
}

template <class S> double je_lookup_4 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 4.0)) || !yes (self.valid)) {
		h = (base + 72.0);
		self.owner = base;
		self.cacheindex = 4.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		p000 = ((self.pdata + (fi * 54.0)) + (qi * 6.0));
		p100 = (p000 + 54.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	fq = (tf * tQ);
	self.v0 = (((self.k0000 + (self.k0100 * tf)) + (self.k0010 * tQ)) + (self.k0110 * fq));
	self.v1 = (((self.k1000 + (self.k1100 * tf)) + (self.k1010 * tQ)) + (self.k1110 * fq));
	self.v4 = (((self.k4000 + (self.k4100 * tf)) + (self.k4010 * tQ)) + (self.k4110 * fq));
	return self.v5 = (((self.k5000 + (self.k5100 * tf)) + (self.k5010 * tQ)) + (self.k5110 * fq));
}

template <class S> double fr_math_5 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	iq = (1.0 / Q);
	z = (0.5 * iq);
	delta = ((z * z) - 1.0);
	fr_shape (self.pa_ns, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
	ap1 = self.pa_ns.p1;
	ap2 = self.pa_ns.p2;
	dr = (xx - 1.0);
	v = (x * iq);
	den_base = sqrt (((dr * dr) + (v * v)));
	ny_num = v;
	divisor = 1.0;
	je_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	inv = (1.0 / ((den_base * total) * gap));
	it = ((den_base * gap) * inv);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	common = (((4.0 * n) * gap) * inv);
	ny = (common * ny_num);
	dd = (ny * self.v3);
	self.m0 = (0.25 * (ny + dd));
	self.m1 = ((-0.5) * ny);
	self.m2 = (0.25 * (ny - dd));
	self.c0 = ((((1.0 - self.v4) * den_base) * total) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	return self.used = 2.0;
}

template <class S> double je_lookup_5 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 5.0)) || !yes (self.valid)) {
		h = (base + 90.0);
		self.owner = base;
		self.cacheindex = 5.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		p000 = ((self.pdata + (fi * 54.0)) + (qi * 6.0));
		p100 = (p000 + 54.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		self.k3000 = a;
		self.k3100 = (b - a);
		self.k3010 = (c - a);
		self.k3110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	fq = (tf * tQ);
	self.v0 = (((self.k0000 + (self.k0100 * tf)) + (self.k0010 * tQ)) + (self.k0110 * fq));
	self.v1 = (((self.k1000 + (self.k1100 * tf)) + (self.k1010 * tQ)) + (self.k1110 * fq));
	self.v3 = (((self.k3000 + (self.k3100 * tf)) + (self.k3010 * tQ)) + (self.k3110 * fq));
	self.v4 = (((self.k4000 + (self.k4100 * tf)) + (self.k4010 * tQ)) + (self.k4110 * fq));
	return self.v5 = (((self.k5000 + (self.k5100 * tf)) + (self.k5010 * tQ)) + (self.k5110 * fq));
}

template <class S> double fr_math_6 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	iq = (1.0 / Q);
	z = (0.5 * iq);
	delta = ((z * z) - 1.0);
	fr_shape (self.pa_ns, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
	ap1 = self.pa_ns.p1;
	ap2 = self.pa_ns.p2;
	dr = (xx - 1.0);
	v = (x * iq);
	den_base = sqrt (((dr * dr) + (v * v)));
	ny_num = (1.0 - xx);
	cs = cos (w);
	divisor = (2.0 + (2.0 * cs));
	je_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	inv = (1.0 / (((den_base * total) * gap) * divisor));
	it = (((den_base * gap) * divisor) * inv);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	common = (((4.0 * n) * gap) * inv);
	ny = ((common * ny_num) * divisor);
	self.m0 = (self.m2 = (common * ny_num));
	self.m1 = (((-2.0) * cs) * self.m0);
	self.c0 = (((((1.0 - self.v4) * den_base) * total) * divisor) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	return self.used = 2.0;
}

template <class S> double je_lookup_6 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 6.0)) || !yes (self.valid)) {
		h = (base + 108.0);
		self.owner = base;
		self.cacheindex = 6.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		p000 = ((self.pdata + (fi * 72.0)) + (qi * 6.0));
		p100 = (p000 + 72.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	fq = (tf * tQ);
	self.v0 = (((self.k0000 + (self.k0100 * tf)) + (self.k0010 * tQ)) + (self.k0110 * fq));
	self.v1 = (((self.k1000 + (self.k1100 * tf)) + (self.k1010 * tQ)) + (self.k1110 * fq));
	self.v4 = (((self.k4000 + (self.k4100 * tf)) + (self.k4010 * tQ)) + (self.k4110 * fq));
	return self.v5 = (((self.k5000 + (self.k5100 * tf)) + (self.k5010 * tQ)) + (self.k5110 * fq));
}

template <class S> double fr_math_7 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	h = exp ((g * 0.02878231366242557));
	r = (1.0 / (Q * h));
	ih = (Q * r);
	iq = (h * r);
	amp = (h * h);
	ia = (ih * ih);
	gain_factor = (amp * amp);
	inv_gain = (ia * ia);
	z = (0.5 * iq);
	delta = ((z * z) - 1.0);
	spread = sqrt (fabs (delta));
	fr_shape (self.pa_ns, (w * ih), z, spread, ((delta >= 0.0) ? 1.0 : 0.0));
	fr_shape (self.pb, (w * h), z, spread, ((delta >= 0.0) ? 1.0 : 0.0));
	ap1 = self.pa_ns.p1;
	ap2 = self.pa_ns.p2;
	bp1 = self.pb.p1;
	bp2 = self.pb.p2;
	v = (x * iq);
	dr = (xx - amp);
	nr = ((gain_factor * xx) - amp);
	den_base = ((dr * dr) + ((amp * v) * v));
	ny_num = sqrt ((((nr * nr) + (((amp * gain_factor) * v) * v)) * den_base));
	divisor = ((1.0 + bp1) + bp2);
	je_lookup_7 (self, base, most ((fc * h), 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	inv = (1.0 / (((den_base * total) * gap) * divisor));
	it = (((den_base * gap) * divisor) * inv);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	common = (((4.0 * n) * gap) * inv);
	ny = ((common * ny_num) * divisor);
	Scale = (((((4.0 * ((1.0 + ap1) + ap2)) * gain_factor) * den_base) * gap) * inv);
	ss = ((Scale * divisor) * self.v2);
	dd = ((Scale * (1.0 - bp2)) * self.v3);
	self.m0 = (0.25 * ((ss + ny) + (2.0 * dd)));
	self.m1 = (0.5 * (ss - ny));
	self.m2 = (0.25 * (ss + (ny - (2.0 * dd))));
	self.c0 = (((((1.0 - self.v4) * den_base) * total) * divisor) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	self.used = 2.0;
	if (db == 0.0) {
		self.m0 = 1.0;
		self.m1 = self.ma1;
		self.m2 = self.ma2;
		self.c0 = 1.0;
		self.c1 = self.ca1;
	}
	if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
		r = (1.0 / (self.m0 * self.c0));
		im = (self.c0 * r);
		ic = (self.m0 * r);
		ap1 = (self.m1 * im);
		ap2 = (self.m2 * im);
		self.m0 = im;
		self.m1 = (self.ma1 * im);
		self.m2 = (self.ma2 * im);
		self.ma1 = ap1;
		self.ma2 = ap2;
		ap1 = (self.c1 * ic);
		self.c0 = ic;
		self.c1 = (self.ca1 * ic);
		self.ca1 = ap1;
	}
	if (kind == 3.0) {
		Scale = ((db < 0.0) ? inv_gain : gain_factor);
		self.m0 *= Scale;
		self.m1 *= Scale;
		return self.m2 *= Scale;
	}
	return 0;
}

template <class S> double je_lookup_7 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 7.0)) || !yes (self.valid)) {
		h = (base + 126.0);
		self.owner = base;
		self.cacheindex = 7.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
		je_bind (self.g, (base + m (h + 6.0)), (base + m (h + 9.0)), (base + m (h + 12.0)), m (h + 15.0), m (h + 2.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	je_coordinate (self.g, g);
	gi = self.g.cell;
	tg = self.g.mix;
	if ((((fi != self.cf) || (qi != self.cq)) || (gi != self.cg)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.valid = 1.0;
		p000 = (((self.pdata + (fi * 648.0)) + (qi * 54.0)) + (gi * 6.0));
		p100 = (p000 + 648.0);
		p010 = (p000 + 54.0);
		p110 = (p100 + 54.0);
		p001 = (p000 + 6.0);
		p101 = (p100 + 6.0);
		p011 = (p010 + 6.0);
		p111 = (p110 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		E = m (p001 + 0.0);
		f = m (p101 + 0.0);
		g0 = m (p011 + 0.0);
		h0 = m (p111 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		self.k0001 = (E - a);
		self.k0101 = (((f - E) - b) + a);
		self.k0011 = (((g0 - E) - c) + a);
		self.k0111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		E = m (p001 + 1.0);
		f = m (p101 + 1.0);
		g0 = m (p011 + 1.0);
		h0 = m (p111 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		self.k1001 = (E - a);
		self.k1101 = (((f - E) - b) + a);
		self.k1011 = (((g0 - E) - c) + a);
		self.k1111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		c = m (p010 + 2.0);
		D = m (p110 + 2.0);
		E = m (p001 + 2.0);
		f = m (p101 + 2.0);
		g0 = m (p011 + 2.0);
		h0 = m (p111 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		self.k2010 = (c - a);
		self.k2110 = (((D - c) - b) + a);
		self.k2001 = (E - a);
		self.k2101 = (((f - E) - b) + a);
		self.k2011 = (((g0 - E) - c) + a);
		self.k2111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		E = m (p001 + 3.0);
		f = m (p101 + 3.0);
		g0 = m (p011 + 3.0);
		h0 = m (p111 + 3.0);
		self.k3000 = a;
		self.k3100 = (b - a);
		self.k3010 = (c - a);
		self.k3110 = (((D - c) - b) + a);
		self.k3001 = (E - a);
		self.k3101 = (((f - E) - b) + a);
		self.k3011 = (((g0 - E) - c) + a);
		self.k3111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		E = m (p001 + 4.0);
		f = m (p101 + 4.0);
		g0 = m (p011 + 4.0);
		h0 = m (p111 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		self.k4001 = (E - a);
		self.k4101 = (((f - E) - b) + a);
		self.k4011 = (((g0 - E) - c) + a);
		self.k4111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		E = m (p001 + 5.0);
		f = m (p101 + 5.0);
		g0 = m (p011 + 5.0);
		h0 = m (p111 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
		self.k5001 = (E - a);
		self.k5101 = (((f - E) - b) + a);
		self.k5011 = (((g0 - E) - c) + a);
		self.k5111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
	}
	fq = (tf * tQ);
	fg = (tf * tg);
	qg = (tQ * tg);
	fqg = (fq * tg);
	self.v0 = (((((((self.k0000 + (self.k0100 * tf)) + (self.k0010 * tQ)) + (self.k0110 * fq)) + (self.k0001 * tg)) + (self.k0101 * fg)) + (self.k0011 * qg)) + (self.k0111 * fqg));
	self.v1 = (((((((self.k1000 + (self.k1100 * tf)) + (self.k1010 * tQ)) + (self.k1110 * fq)) + (self.k1001 * tg)) + (self.k1101 * fg)) + (self.k1011 * qg)) + (self.k1111 * fqg));
	self.v2 = (((((((self.k2000 + (self.k2100 * tf)) + (self.k2010 * tQ)) + (self.k2110 * fq)) + (self.k2001 * tg)) + (self.k2101 * fg)) + (self.k2011 * qg)) + (self.k2111 * fqg));
	self.v3 = (((((((self.k3000 + (self.k3100 * tf)) + (self.k3010 * tQ)) + (self.k3110 * fq)) + (self.k3001 * tg)) + (self.k3101 * fg)) + (self.k3011 * qg)) + (self.k3111 * fqg));
	self.v4 = (((((((self.k4000 + (self.k4100 * tf)) + (self.k4010 * tQ)) + (self.k4110 * fq)) + (self.k4001 * tg)) + (self.k4101 * fg)) + (self.k4011 * qg)) + (self.k4111 * fqg));
	return self.v5 = (((((((self.k5000 + (self.k5100 * tf)) + (self.k5010 * tQ)) + (self.k5110 * fq)) + (self.k5001 * tg)) + (self.k5101 * fg)) + (self.k5011 * qg)) + (self.k5111 * fqg));
}

template <class S> double fr_math_8 (S& self, double base, double fc, double Q, double g, double kind, double db)
{
	double w = 0, x = 0, xx = 0, iq = 0, gain_factor = 0, inv_gain = 0, h = 0, ih = 0, amp = 0, ia = 0, r = 0, z = 0, spread = 0, delta = 0, ap1 = 0, ap2 = 0, bp1 = 0, bp2 = 0, ny_num = 0, den_base = 0, divisor = 0, cs = 0, dr = 0, nr = 0, vd = 0, v = 0, u = 0, n = 0, D = 0, total = 0, gap = 0, factor = 0, inv = 0, it = 0, common = 0, ny = 0, ss = 0, dd = 0, Scale = 0, im = 0, ic = 0;
	w = (6.283185307179586 * fc);
	x = (2.0 * fc);
	xx = (x * x);
	amp = exp ((g * 0.05756462732485114));
	r = (1.0 / (Q * amp));
	ia = (Q * r);
	iq = (amp * r);
	gain_factor = (amp * amp);
	inv_gain = (ia * ia);
	z = ((0.5 * iq) * ia);
	delta = ((z * z) - 1.0);
	fr_shape (self.pa_ns, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
	z = ((0.5 * iq) * amp);
	delta = ((z * z) - 1.0);
	fr_shape (self.pb, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
	ap1 = self.pa_ns.p1;
	ap2 = self.pa_ns.p2;
	bp1 = self.pb.p1;
	bp2 = self.pb.p2;
	dr = (xx - 1.0);
	v = (x * iq);
	vd = (v * ia);
	den_base = ((dr * dr) + (vd * vd));
	ny_num = sqrt ((((dr * dr) + ((gain_factor * v) * v)) * den_base));
	divisor = ((1.0 + bp1) + bp2);
	je_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (((1.0 + ap1) + ap2) * self.v0);
	n = ((1.0 - ap1) + ap2);
	D = ((1.0 - ap2) * self.v1);
	total = ((u + n) + (2.0 * D));
	gap = (1.0 - self.v5);
	inv = (1.0 / (((den_base * total) * gap) * divisor));
	it = (((den_base * gap) * divisor) * inv);
	self.ma1 = ((2.0 * (u - n)) * it);
	self.ma2 = ((u + (n - (2.0 * D))) * it);
	common = (((4.0 * n) * gap) * inv);
	ny = ((common * ny_num) * divisor);
	Scale = ((((4.0 * ((1.0 + ap1) + ap2)) * den_base) * gap) * inv);
	ss = ((Scale * divisor) * self.v2);
	dd = ((Scale * (1.0 - bp2)) * self.v3);
	self.m0 = (0.25 * ((ss + ny) + (2.0 * dd)));
	self.m1 = (0.5 * (ss - ny));
	self.m2 = (0.25 * (ss + (ny - (2.0 * dd))));
	self.c0 = (((((1.0 - self.v4) * den_base) * total) * divisor) * inv);
	self.c1 = (self.c0 * self.v5);
	self.c2 = 0.0;
	self.ca1 = self.v4;
	self.ca2 = 0.0;
	self.used = 2.0;
	if (db == 0.0) {
		self.m0 = 1.0;
		self.m1 = self.ma1;
		self.m2 = self.ma2;
		self.c0 = 1.0;
		self.c1 = self.ca1;
	}
	if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
		r = (1.0 / (self.m0 * self.c0));
		im = (self.c0 * r);
		ic = (self.m0 * r);
		ap1 = (self.m1 * im);
		ap2 = (self.m2 * im);
		self.m0 = im;
		self.m1 = (self.ma1 * im);
		self.m2 = (self.ma2 * im);
		self.ma1 = ap1;
		self.ma2 = ap2;
		ap1 = (self.c1 * ic);
		self.c0 = ic;
		self.c1 = (self.ca1 * ic);
		return self.ca1 = ap1;
	}
	return 0;
}

template <class S> double je_lookup_8 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 8.0)) || !yes (self.valid)) {
		h = (base + 144.0);
		self.owner = base;
		self.cacheindex = 8.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
		je_bind (self.g, (base + m (h + 6.0)), (base + m (h + 9.0)), (base + m (h + 12.0)), m (h + 15.0), m (h + 2.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	je_coordinate (self.g, g);
	gi = self.g.cell;
	tg = self.g.mix;
	if ((((fi != self.cf) || (qi != self.cq)) || (gi != self.cg)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.valid = 1.0;
		p000 = (((self.pdata + (fi * 210.0)) + (qi * 42.0)) + (gi * 6.0));
		p100 = (p000 + 210.0);
		p010 = (p000 + 42.0);
		p110 = (p100 + 42.0);
		p001 = (p000 + 6.0);
		p101 = (p100 + 6.0);
		p011 = (p010 + 6.0);
		p111 = (p110 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		E = m (p001 + 0.0);
		f = m (p101 + 0.0);
		g0 = m (p011 + 0.0);
		h0 = m (p111 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		self.k0001 = (E - a);
		self.k0101 = (((f - E) - b) + a);
		self.k0011 = (((g0 - E) - c) + a);
		self.k0111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		E = m (p001 + 1.0);
		f = m (p101 + 1.0);
		g0 = m (p011 + 1.0);
		h0 = m (p111 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		self.k1001 = (E - a);
		self.k1101 = (((f - E) - b) + a);
		self.k1011 = (((g0 - E) - c) + a);
		self.k1111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		c = m (p010 + 2.0);
		D = m (p110 + 2.0);
		E = m (p001 + 2.0);
		f = m (p101 + 2.0);
		g0 = m (p011 + 2.0);
		h0 = m (p111 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		self.k2010 = (c - a);
		self.k2110 = (((D - c) - b) + a);
		self.k2001 = (E - a);
		self.k2101 = (((f - E) - b) + a);
		self.k2011 = (((g0 - E) - c) + a);
		self.k2111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		E = m (p001 + 3.0);
		f = m (p101 + 3.0);
		g0 = m (p011 + 3.0);
		h0 = m (p111 + 3.0);
		self.k3000 = a;
		self.k3100 = (b - a);
		self.k3010 = (c - a);
		self.k3110 = (((D - c) - b) + a);
		self.k3001 = (E - a);
		self.k3101 = (((f - E) - b) + a);
		self.k3011 = (((g0 - E) - c) + a);
		self.k3111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		E = m (p001 + 4.0);
		f = m (p101 + 4.0);
		g0 = m (p011 + 4.0);
		h0 = m (p111 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		self.k4001 = (E - a);
		self.k4101 = (((f - E) - b) + a);
		self.k4011 = (((g0 - E) - c) + a);
		self.k4111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		E = m (p001 + 5.0);
		f = m (p101 + 5.0);
		g0 = m (p011 + 5.0);
		h0 = m (p111 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
		self.k5001 = (E - a);
		self.k5101 = (((f - E) - b) + a);
		self.k5011 = (((g0 - E) - c) + a);
		self.k5111 = ((((((h0 - g0) - f) - D) + E) + c) + (b - a));
	}
	fq = (tf * tQ);
	fg = (tf * tg);
	qg = (tQ * tg);
	fqg = (fq * tg);
	self.v0 = (((((((self.k0000 + (self.k0100 * tf)) + (self.k0010 * tQ)) + (self.k0110 * fq)) + (self.k0001 * tg)) + (self.k0101 * fg)) + (self.k0011 * qg)) + (self.k0111 * fqg));
	self.v1 = (((((((self.k1000 + (self.k1100 * tf)) + (self.k1010 * tQ)) + (self.k1110 * fq)) + (self.k1001 * tg)) + (self.k1101 * fg)) + (self.k1011 * qg)) + (self.k1111 * fqg));
	self.v2 = (((((((self.k2000 + (self.k2100 * tf)) + (self.k2010 * tQ)) + (self.k2110 * fq)) + (self.k2001 * tg)) + (self.k2101 * fg)) + (self.k2011 * qg)) + (self.k2111 * fqg));
	self.v3 = (((((((self.k3000 + (self.k3100 * tf)) + (self.k3010 * tQ)) + (self.k3110 * fq)) + (self.k3001 * tg)) + (self.k3101 * fg)) + (self.k3011 * qg)) + (self.k3111 * fqg));
	self.v4 = (((((((self.k4000 + (self.k4100 * tf)) + (self.k4010 * tQ)) + (self.k4110 * fq)) + (self.k4001 * tg)) + (self.k4101 * fg)) + (self.k4011 * qg)) + (self.k4111 * fqg));
	return self.v5 = (((((((self.k5000 + (self.k5100 * tf)) + (self.k5010 * tQ)) + (self.k5110 * fq)) + (self.k5001 * tg)) + (self.k5101 * fg)) + (self.k5011 * qg)) + (self.k5111 * fqg));
}

template <class S> double jc_allpass (S& self, double order, double fc, double Q)
{
	double w = 0, cot = 0, sig2 = 0, val = 0, z = 0, w2 = 0, k = 0, coef = 0;
	w = (1.0 / (3.141592653589793 * fc));
	cot = (1.0 / tan ((3.141592653589793 * fc)));
	sig2 = ((w * w) - (cot * cot));
	if (order == 1.0) {
		val = sqrt (((w * w) + sig2));
		self.ma1 = ((1.0 - val) / (1.0 + val));
		self.ma2 = 0.0;
		self.m0 = self.ma1;
		self.m1 = 1.0;
		self.m2 = 0.0;
	} else {
		z = (0.5 / Q);
		w2 = (w * w);
		k = ((w2 * (((2.0 * z) * z) - 1.0)) + sig2);
		val = sqrt ((((w2 - sig2) * (w2 - sig2)) + ((((4.0 * w2) * sig2) * z) * z)));
		coef = (2.0 / ((1.0 + sqrt (most (0.0, (2.0 * (k + val))))) + val));
		self.ma1 = (coef * (1.0 - val));
		self.ma2 = ((-1.0) + (coef * (1.0 + val)));
		self.m0 = self.ma2;
		self.m1 = self.ma1;
		self.m2 = 1.0;
	}
	self.c0 = 1.0;
	self.c1 = (self.c2 = (self.ca1 = (self.ca2 = 0.0)));
	return self.used = 1.0;
}

template <class S> double fu_allpass (S& self, double order, double fc, double Q)
{
	double w = 0, cot = 0, sig2 = 0, val = 0, z = 0, w2 = 0, k = 0, coef = 0;
	w = (1.0 / (3.141592653589793 * fc));
	if (fc < 0.5) {
		cot = (1.0 / tan ((3.141592653589793 * fc)));
		sig2 = most (0.0, ((w * w) - (cot * cot)));
	} else {
		sig2 = 0.4052847345693511;
	}
	if (order == 1.0) {
		val = sqrt (((w * w) + sig2));
		self.ma1 = ((1.0 - val) / (1.0 + val));
		self.ma2 = 0.0;
		self.m0 = self.ma1;
		self.m1 = 1.0;
		self.m2 = 0.0;
	} else {
		z = (0.5 / Q);
		w2 = (w * w);
		k = ((w2 * (((2.0 * z) * z) - 1.0)) + sig2);
		val = sqrt ((((w2 - sig2) * (w2 - sig2)) + ((((4.0 * w2) * sig2) * z) * z)));
		coef = (2.0 / ((1.0 + sqrt (most (0.0, (2.0 * (k + val))))) + val));
		self.ma1 = (coef * (1.0 - val));
		self.ma2 = ((-1.0) + (coef * (1.0 + val)));
		self.m0 = self.ma2;
		self.m1 = self.ma1;
		self.m2 = 1.0;
	}
	self.c0 = 1.0;
	self.c1 = (self.c2 = (self.ca1 = (self.ca2 = 0.0)));
	return self.used = 1.0;
}

template <class S> double fx_bridge (S& self, double base, double kind, double order, double fc, double Q, double db)
{
	double g = 0, canonical = 0, adc = 0, r = 0, t = 0, E = 0, index_ = 0, field = 0, u = 0, D = 0, nr = 0, cp = 0, cz = 0, ratio = 0, Scale = 0;
	g = fabs (db);
	canonical = ((kind == 3.0) ? 4.0 : kind);
	adc = (((kind == 3.0) || (kind == 4.0)) ? exp ((g * 0.11512925464970228)) : (((kind == 0.0) || (kind == 5.0)) ? 0.0 : 1.0));
	fo_calc (self.left_ns, base, canonical, order, fc, Q, g);
	fx_encode (self.left_ns, order, adc);
	fu_calc (self.right, base, canonical, order, fc, Q, g);
	fx_encode (self.right, order, adc);
	r = ((fc - 0.495) * 250.0);
	t = ((r * r) * (3.0 - (2.0 * r)));
	E = ((4.0 * t) * (1.0 - t));
	index_ = ((order == 1.0) ? ((kind == 1.0) ? 0.0 : ((kind == 0.0) ? 1.0 : 2.0)) : ((kind == 1.0) ? 3.0 : ((kind == 0.0) ? 4.0 : ((kind == 5.0) ? 5.0 : ((kind == 6.0) ? 6.0 : (((kind == 3.0) || (kind == 4.0)) ? 7.0 : 8.0))))));
	field = ((kind == 6.0) ? log ((0.5 - fc)) : fc);
	fb_lookup (self, (base + 65536.0), index_, field, Q, g);
	u = exp (((log (self.left_ns.eu) + (t * log ((self.right.eu / self.left_ns.eu)))) + (E * self.v0)));
	D = ((order == 1.0) ? 1.0 : exp (((log (self.left_ns.ed) + (t * log ((self.right.ed / self.left_ns.ed)))) + (E * self.v1))));
	nr = (((kind == 0.0) || (kind == 6.0)) ? 0.0 : ((order == 1.0) ? 1.0 : exp (((log (most (self.left_ns.en, 1e-30)) + (t * log ((most (self.right.en, 1e-30) / most (self.left_ns.en, 1e-30))))) + (E * self.v2)))));
	cp = (1.0 - exp ((log ((1.0 - self.left_ns.ep)) + (t * log (((1.0 - self.right.ep) / (1.0 - self.left_ns.ep)))))));
	cz = (1.0 - exp (((log ((1.0 - self.left_ns.ez)) + (t * log (((1.0 - self.right.ez) / (1.0 - self.left_ns.ez))))) + (E * self.v3))));
	ratio = exp ((log (self.left_ns.er) + (t * log ((self.right.er / self.left_ns.er)))));
	Scale = (self.left_ns.es + (t * (self.right.es - self.left_ns.es)));
	return fx_decode (self, kind, order, fc, Q, db, u, D, nr, cp, cz, ratio, Scale, ((kind == 6.0) ? 1.0 : 0.0));
}

template <class S> double fx_encode (S& self, double order, double adc)
{
	double ny = 0, dc = 0, g = 0;
	self.ep = self.ca1;
	self.ez = (self.c1 / self.c0);
	g = ((1.0 - self.ep) / (1.0 - self.ez));
	ny = ((1.0 - self.ma1) + self.ma2);
	dc = ((1.0 + self.ma1) + self.ma2);
	self.eu = (dc / ny);
	self.ed = ((order == 1.0) ? 1.0 : ((1.0 - self.ma2) / ny));
	self.en = ((order == 1.0) ? 1.0 : ((self.m0 - self.m2) * (self.c0 / (g * (1.0 - self.ma2)))));
	self.er = ((adc > 0.0) ? (((self.m0 + self.m1) + self.m2) * ((self.c0 + self.c1) / ((dc * (1.0 + self.ep)) * adc))) : 1.0);
	return self.es = self.c0;
}

template <class S> double fu_calc (S& self, double base, double kind, double order, double fc, double Q, double db)
{
	double g = 0, h = 0, amp = 0, Gain = 0, fa = 0, qa = 0, w = 0, z = 0, delta = 0, ap1 = 0, ap2 = 0, index_ = 0, field = 0, ad = 0, an = 0, diff = 0, total = 0, it = 0, cp = 0, cz = 0, D = 0, x = 0, xx = 0, v = 0, dr = 0, den = 0, nr = 0, ny = 0, dc = 0, ns = 0, nn = 0, nd = 0, k = 0, t = 0, iv = 0, im = 0, ic = 0, tmp = 0;
	g = fabs (db);
	h = (amp = (Gain = 1.0));
	if (((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) {
		h = exp ((g * 0.02878231366242557));
		amp = (h * h);
		Gain = (amp * amp);
	}
	fa = (((kind == 3.0) || (kind == 4.0)) ? (fc / ((order == 1.0) ? amp : h)) : fc);
	qa = ((kind == 7.0) ? (Q * amp) : Q);
	w = (6.283185307179586 * fa);
	if (order == 1.0) {
		ap1 = (-exp ((-w)));
		ap2 = 0.0;
	} else {
		z = (0.5 / qa);
		delta = ((z * z) - 1.0);
		fr_shape (self.up, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
		ap1 = self.up.p1;
		ap2 = self.up.p2;
	}
	index_ = ((order == 1.0) ? ((kind == 1.0) ? 0.0 : ((kind == 0.0) ? 1.0 : 2.0)) : ((kind == 1.0) ? 3.0 : ((kind == 0.0) ? 4.0 : ((kind == 5.0) ? 5.0 : ((kind == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : (((kind == 3.0) || (kind == 4.0)) ? 9.0 : 10.0))))));
	field = (((kind == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((index_ == 9.0) ? fa : fc));
	fu_lookup (self, (base + 32768.0), index_, field, Q, g);
	cp = self.v3;
	if ((kind == 6.0) && (fc != 0.5)) {
		cp = least (most ((1.0 - (cp * fabs ((fc - 0.5)))), 0.0), 0.99999999);
	}
	cz = self.v4;
	g = ((1.0 - cp) / (1.0 - cz));
	D = ((1.0 + cp) / (1.0 + cz));
	ad = (((1.0 + ap1) + ap2) * self.v0);
	an = ((1.0 - ap1) + ap2);
	diff = ((order == 1.0) ? 0.0 : ((1.0 - ap2) * self.v1));
	total = ((ad + an) + (2.0 * diff));
	it = (1.0 / total);
	x = (2.0 * fc);
	xx = (x * x);
	dc = (((kind == 3.0) || (kind == 4.0)) ? Gain : (((kind == 0.0) || (kind == 5.0)) ? 0.0 : 1.0));
	if (order == 1.0) {
		if ((kind == 3.0) || (kind == 4.0)) {
			ny = sqrt (((((Gain * Gain) * xx) + Gain) / (xx + Gain)));
		} else {
			ny = (((kind == 1.0) ? x : 1.0) / sqrt ((1.0 + xx)));
		}
	} else {
		v = (x / Q);
		dr = (xx - 1.0);
		if ((kind == 3.0) || (kind == 4.0)) {
			den = (((xx - amp) * (xx - amp)) + ((amp * v) * v));
			nr = ((Gain * xx) - amp);
			ny = sqrt ((((nr * nr) + (((amp * Gain) * v) * v)) / den));
		} else if (kind == 7.0) {
			den = ((dr * dr) + (v * (v / Gain)));
			ny = sqrt ((((dr * dr) + ((Gain * v) * v)) / den));
		} else {
			den = sqrt (((dr * dr) + (v * v)));
			ny = (((kind == 1.0) ? xx : ((kind == 0.0) ? 1.0 : ((kind == 5.0) ? v : fabs (dr)))) / den);
		}
	}
	ns = (((dc * ad) * self.v5) * D);
	nn = ((ny * an) * g);
	nd = ((diff * self.v2) * g);
	if (kind == 0.0) {
		nd = 0.0;
	}
	if ((kind == 6.0) && (fc < 0.5)) {
		t = tan ((3.141592653589793 * (0.5 - fc)));
		nn = ((ns * t) * t);
		nd = 0.0;
	}
	if (order == 1.0) {
		self.ma1 = ((ad - an) * it);
		self.ma2 = 0.0;
		self.m0 = ((ns + nn) * it);
		self.m1 = ((ns - nn) * it);
		self.m2 = 0.0;
	} else {
		self.ma1 = ((2.0 * (ad - an)) * it);
		self.ma2 = ((ad + (an - (2.0 * diff))) * it);
		self.m0 = (((ns + nn) + (2.0 * nd)) * it);
		self.m1 = ((2.0 * (ns - nn)) * it);
		self.m2 = ((ns + (nn - (2.0 * nd))) * it);
	}
	self.c0 = 1.0;
	self.c1 = cz;
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	if (fc < 0.4975) {
		t = ((fc - 0.495) * 400.0);
		k = (1.0 + (t * (g - 1.0)));
		iv = (1.0 / (g * k));
		im = ((k * k) * iv);
		self.c0 = ((g * g) * iv);
		self.c1 = (self.c0 * cz);
		self.m0 *= im;
		self.m1 *= im;
		self.m2 *= im;
	}
	if (((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) {
		if (db == 0.0) {
			self.m0 = 1.0;
			self.m1 = self.ma1;
			self.m2 = self.ma2;
			self.c0 = 1.0;
			self.c1 = self.ca1;
		}
		if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
			iv = (1.0 / (self.m0 * self.c0));
			im = (self.c0 * iv);
			ic = (self.m0 * iv);
			ap1 = (self.m1 * im);
			ap2 = (self.m2 * im);
			self.m0 = im;
			self.m1 = (self.ma1 * im);
			self.m2 = (self.ma2 * im);
			self.ma1 = ap1;
			self.ma2 = ap2;
			ap1 = (self.c1 * ic);
			self.c0 = ic;
			self.c1 = (self.ca1 * ic);
			self.ca1 = ap1;
		}
		if (kind == 3.0) {
			iv = ((db < 0.0) ? (1.0 / Gain) : Gain);
			self.m0 *= iv;
			self.m1 *= iv;
			return self.m2 *= iv;
		}
		return 0;
	}
	return 0;
}

template <class S> double fu_lookup (S& self, double base, double index_, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, df = 0, dq = 0, dg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0, lower = 0, upper = 0;
	if ((!yes (self.fu_ready) || (self.fu_owner != base)) || (self.fu_index != index_)) {
		h = (base + (index_ * 10.0));
		self.fu_owner = base;
		self.fu_index = index_;
		self.fu_ready = 1.0;
		self.fu_slice = (self.fu_qready = 0.0);
		self.fu_nf = m (h + 0.0);
		self.fu_nq = m (h + 1.0);
		self.fu_ng = m (h + 2.0);
		self.fu_data = (base + m (h + 9.0));
		fu_bind (self.fu_f, (base + m (h + 3.0)), (base + m (h + 6.0)), m (h + 0.0));
		fu_bind (self.fu_q, (base + m (h + 4.0)), (base + m (h + 7.0)), m (h + 1.0));
		fu_bind (self.fu_g, (base + m (h + 5.0)), (base + m (h + 8.0)), m (h + 2.0));
	}
	fu_coordinate (self.fu_f, field);
	fi = self.fu_f.cell;
	tf = self.fu_f.mix;
	if (!yes (self.fu_qready) || (self.fu_qvalue != Q)) {
		fu_coordinate (self.fu_q, (log (Q) * 1.4426950408889634));
		self.fu_qready = 1.0;
		self.fu_qvalue = Q;
	}
	qi = self.fu_q.cell;
	tQ = self.fu_q.mix;
	fu_coordinate (self.fu_g, g);
	gi = self.fu_g.cell;
	tg = self.fu_g.mix;
	if (((((!yes (self.fu_slice) || (fi != self.fu_cf)) || (qi != self.fu_cq)) || (gi != self.fu_cg)) || (tf != self.fu_tf)) || (tQ != self.fu_tq)) {
		self.fu_slice = 1.0;
		self.fu_cf = fi;
		self.fu_cq = qi;
		self.fu_cg = gi;
		self.fu_tf = tf;
		self.fu_tq = tQ;
		df = ((self.fu_nf > 1.0) ? ((self.fu_nq * self.fu_ng) * 6.0) : 0.0);
		dq = ((self.fu_nq > 1.0) ? (self.fu_ng * 6.0) : 0.0);
		dg = ((self.fu_ng > 1.0) ? 6.0 : 0.0);
		p0 = (self.fu_data + (((((fi * self.fu_nq) + qi) * self.fu_ng) + gi) * 6.0));
		p1 = (p0 + df);
		p2 = (p0 + dq);
		p3 = (p1 + dq);
		p4 = (p0 + dg);
		p5 = (p1 + dg);
		p6 = (p2 + dg);
		p7 = (p3 + dg);
		a = (m (p0 + 0.0) + (tf * (m (p1 + 0.0) - m (p0 + 0.0))));
		if (self.fu_nq > 1.0) {
			b = (m (p2 + 0.0) + (tf * (m (p3 + 0.0) - m (p2 + 0.0))));
			a += (tQ * (b - a));
		}
		self.fu_a0 = a;
		if (self.fu_ng > 1.0) {
			c = (m (p4 + 0.0) + (tf * (m (p5 + 0.0) - m (p4 + 0.0))));
			if (self.fu_nq > 1.0) {
				D = (m (p6 + 0.0) + (tf * (m (p7 + 0.0) - m (p6 + 0.0))));
				c += (tQ * (D - c));
			}
			self.fu_d0 = (c - a);
		} else {
			self.fu_d0 = 0.0;
		}
		a = (m (p0 + 1.0) + (tf * (m (p1 + 1.0) - m (p0 + 1.0))));
		if (self.fu_nq > 1.0) {
			b = (m (p2 + 1.0) + (tf * (m (p3 + 1.0) - m (p2 + 1.0))));
			a += (tQ * (b - a));
		}
		self.fu_a1 = a;
		if (self.fu_ng > 1.0) {
			c = (m (p4 + 1.0) + (tf * (m (p5 + 1.0) - m (p4 + 1.0))));
			if (self.fu_nq > 1.0) {
				D = (m (p6 + 1.0) + (tf * (m (p7 + 1.0) - m (p6 + 1.0))));
				c += (tQ * (D - c));
			}
			self.fu_d1 = (c - a);
		} else {
			self.fu_d1 = 0.0;
		}
		a = (m (p0 + 2.0) + (tf * (m (p1 + 2.0) - m (p0 + 2.0))));
		if (self.fu_nq > 1.0) {
			b = (m (p2 + 2.0) + (tf * (m (p3 + 2.0) - m (p2 + 2.0))));
			a += (tQ * (b - a));
		}
		self.fu_a2 = a;
		if (self.fu_ng > 1.0) {
			c = (m (p4 + 2.0) + (tf * (m (p5 + 2.0) - m (p4 + 2.0))));
			if (self.fu_nq > 1.0) {
				D = (m (p6 + 2.0) + (tf * (m (p7 + 2.0) - m (p6 + 2.0))));
				c += (tQ * (D - c));
			}
			self.fu_d2 = (c - a);
		} else {
			self.fu_d2 = 0.0;
		}
		a = (m (p0 + 3.0) + (tf * (m (p1 + 3.0) - m (p0 + 3.0))));
		if (self.fu_nq > 1.0) {
			b = (m (p2 + 3.0) + (tf * (m (p3 + 3.0) - m (p2 + 3.0))));
			a += (tQ * (b - a));
		}
		self.fu_a3 = a;
		if (self.fu_ng > 1.0) {
			c = (m (p4 + 3.0) + (tf * (m (p5 + 3.0) - m (p4 + 3.0))));
			if (self.fu_nq > 1.0) {
				D = (m (p6 + 3.0) + (tf * (m (p7 + 3.0) - m (p6 + 3.0))));
				c += (tQ * (D - c));
			}
			self.fu_d3 = (c - a);
		} else {
			self.fu_d3 = 0.0;
		}
		a = (m (p0 + 4.0) + (tf * (m (p1 + 4.0) - m (p0 + 4.0))));
		if (self.fu_nq > 1.0) {
			b = (m (p2 + 4.0) + (tf * (m (p3 + 4.0) - m (p2 + 4.0))));
			a += (tQ * (b - a));
		}
		self.fu_a4 = a;
		if (self.fu_ng > 1.0) {
			c = (m (p4 + 4.0) + (tf * (m (p5 + 4.0) - m (p4 + 4.0))));
			if (self.fu_nq > 1.0) {
				D = (m (p6 + 4.0) + (tf * (m (p7 + 4.0) - m (p6 + 4.0))));
				c += (tQ * (D - c));
			}
			self.fu_d4 = (c - a);
		} else {
			self.fu_d4 = 0.0;
		}
		a = (m (p0 + 5.0) + (tf * (m (p1 + 5.0) - m (p0 + 5.0))));
		if (self.fu_nq > 1.0) {
			b = (m (p2 + 5.0) + (tf * (m (p3 + 5.0) - m (p2 + 5.0))));
			a += (tQ * (b - a));
		}
		self.fu_a5 = a;
		if (self.fu_ng > 1.0) {
			c = (m (p4 + 5.0) + (tf * (m (p5 + 5.0) - m (p4 + 5.0))));
			if (self.fu_nq > 1.0) {
				D = (m (p6 + 5.0) + (tf * (m (p7 + 5.0) - m (p6 + 5.0))));
				c += (tQ * (D - c));
			}
			self.fu_d5 = (c - a);
		} else {
			self.fu_d5 = 0.0;
		}
	}
	self.v0 = (self.fu_a0 + (self.fu_d0 * tg));
	self.v1 = (self.fu_a1 + (self.fu_d1 * tg));
	self.v2 = (self.fu_a2 + (self.fu_d2 * tg));
	self.v3 = (self.fu_a3 + (self.fu_d3 * tg));
	self.v4 = (self.fu_a4 + (self.fu_d4 * tg));
	self.v5 = (self.fu_a5 + (self.fu_d5 * tg));
	self.v0 = exp (self.v0);
	self.v1 = exp (self.v1);
	self.v2 = exp (self.v2);
	self.v4 = (1.0 - exp (self.v4));
	if ((index_ != 6.0) && (index_ != 7.0)) {
		return self.v3 = (1.0 - exp (self.v3));
	}
	return 0;
}

template <class S> double fu_bind (S& self, double ax, double iv, double count)
{
	self.axis = ax;
	self.inverse = iv;
	self.n = count;
	self.valid = 0.0;
	return self.cell = 0.0;
}

template <class S> double fu_coordinate (S& self, double x)
{
	if (self.n < 2.0) {
		return self.cell = (self.mix = 0.0);
	}
	if ((!yes (self.valid) || ((x < self.lo) && (self.cell > 0.0))) || ((x >= self.hi) && ((self.cell + 2.0) < self.n))) {
		for (int t_35 = LOOPS; t_35 > 0; --t_35) {
			if (!(((self.cell + 2.0) < self.n) && (x >= m (self.axis + (self.cell + 1.0))))) { break; }
			self.cell += 1.0;
		}
		for (int t_36 = LOOPS; t_36 > 0; --t_36) {
			if (!((self.cell > 0.0) && (x < m (self.axis + self.cell)))) { break; }
			self.cell -= 1.0;
		}
		self.lo = m (self.axis + self.cell);
		self.hi = m (self.axis + (self.cell + 1.0));
		self.inv = m (self.inverse + self.cell);
		self.valid = 1.0;
	}
	return self.mix = least (most (((x - self.lo) * self.inv), 0.0), 1.0);
}

template <class S> double fb_lookup (S& self, double base, double index_, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, df = 0, dq = 0, dg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0, lower = 0, upper = 0;
	if ((!yes (self.fb_ready) || (self.fb_owner != base)) || (self.fb_index != index_)) {
		h = (base + (index_ * 10.0));
		self.fb_owner = base;
		self.fb_index = index_;
		self.fb_ready = 1.0;
		self.fb_slice = (self.fb_qready = 0.0);
		self.fb_nf = m (h + 0.0);
		self.fb_nq = m (h + 1.0);
		self.fb_ng = m (h + 2.0);
		self.fb_data = (base + m (h + 9.0));
		fb_bind (self.fb_f, (base + m (h + 3.0)), (base + m (h + 6.0)), m (h + 0.0));
		fb_bind (self.fb_q, (base + m (h + 4.0)), (base + m (h + 7.0)), m (h + 1.0));
		fb_bind (self.fb_g, (base + m (h + 5.0)), (base + m (h + 8.0)), m (h + 2.0));
	}
	fb_coordinate (self.fb_f, field);
	fi = self.fb_f.cell;
	tf = self.fb_f.mix;
	if (!yes (self.fb_qready) || (self.fb_qvalue != Q)) {
		fb_coordinate (self.fb_q, (log (Q) * 1.4426950408889634));
		self.fb_qready = 1.0;
		self.fb_qvalue = Q;
	}
	qi = self.fb_q.cell;
	tQ = self.fb_q.mix;
	fb_coordinate (self.fb_g, g);
	gi = self.fb_g.cell;
	tg = self.fb_g.mix;
	if (((((!yes (self.fb_slice) || (fi != self.fb_cf)) || (qi != self.fb_cq)) || (gi != self.fb_cg)) || (tf != self.fb_tf)) || (tQ != self.fb_tq)) {
		self.fb_slice = 1.0;
		self.fb_cf = fi;
		self.fb_cq = qi;
		self.fb_cg = gi;
		self.fb_tf = tf;
		self.fb_tq = tQ;
		df = ((self.fb_nf > 1.0) ? ((self.fb_nq * self.fb_ng) * 6.0) : 0.0);
		dq = ((self.fb_nq > 1.0) ? (self.fb_ng * 6.0) : 0.0);
		dg = ((self.fb_ng > 1.0) ? 6.0 : 0.0);
		p0 = (self.fb_data + (((((fi * self.fb_nq) + qi) * self.fb_ng) + gi) * 6.0));
		p1 = (p0 + df);
		p2 = (p0 + dq);
		p3 = (p1 + dq);
		p4 = (p0 + dg);
		p5 = (p1 + dg);
		p6 = (p2 + dg);
		p7 = (p3 + dg);
		a = (m (p0 + 0.0) + (tf * (m (p1 + 0.0) - m (p0 + 0.0))));
		if (self.fb_nq > 1.0) {
			b = (m (p2 + 0.0) + (tf * (m (p3 + 0.0) - m (p2 + 0.0))));
			a += (tQ * (b - a));
		}
		self.fb_a0 = a;
		if (self.fb_ng > 1.0) {
			c = (m (p4 + 0.0) + (tf * (m (p5 + 0.0) - m (p4 + 0.0))));
			if (self.fb_nq > 1.0) {
				D = (m (p6 + 0.0) + (tf * (m (p7 + 0.0) - m (p6 + 0.0))));
				c += (tQ * (D - c));
			}
			self.fb_d0 = (c - a);
		} else {
			self.fb_d0 = 0.0;
		}
		a = (m (p0 + 1.0) + (tf * (m (p1 + 1.0) - m (p0 + 1.0))));
		if (self.fb_nq > 1.0) {
			b = (m (p2 + 1.0) + (tf * (m (p3 + 1.0) - m (p2 + 1.0))));
			a += (tQ * (b - a));
		}
		self.fb_a1 = a;
		if (self.fb_ng > 1.0) {
			c = (m (p4 + 1.0) + (tf * (m (p5 + 1.0) - m (p4 + 1.0))));
			if (self.fb_nq > 1.0) {
				D = (m (p6 + 1.0) + (tf * (m (p7 + 1.0) - m (p6 + 1.0))));
				c += (tQ * (D - c));
			}
			self.fb_d1 = (c - a);
		} else {
			self.fb_d1 = 0.0;
		}
		a = (m (p0 + 2.0) + (tf * (m (p1 + 2.0) - m (p0 + 2.0))));
		if (self.fb_nq > 1.0) {
			b = (m (p2 + 2.0) + (tf * (m (p3 + 2.0) - m (p2 + 2.0))));
			a += (tQ * (b - a));
		}
		self.fb_a2 = a;
		if (self.fb_ng > 1.0) {
			c = (m (p4 + 2.0) + (tf * (m (p5 + 2.0) - m (p4 + 2.0))));
			if (self.fb_nq > 1.0) {
				D = (m (p6 + 2.0) + (tf * (m (p7 + 2.0) - m (p6 + 2.0))));
				c += (tQ * (D - c));
			}
			self.fb_d2 = (c - a);
		} else {
			self.fb_d2 = 0.0;
		}
		a = (m (p0 + 3.0) + (tf * (m (p1 + 3.0) - m (p0 + 3.0))));
		if (self.fb_nq > 1.0) {
			b = (m (p2 + 3.0) + (tf * (m (p3 + 3.0) - m (p2 + 3.0))));
			a += (tQ * (b - a));
		}
		self.fb_a3 = a;
		if (self.fb_ng > 1.0) {
			c = (m (p4 + 3.0) + (tf * (m (p5 + 3.0) - m (p4 + 3.0))));
			if (self.fb_nq > 1.0) {
				D = (m (p6 + 3.0) + (tf * (m (p7 + 3.0) - m (p6 + 3.0))));
				c += (tQ * (D - c));
			}
			self.fb_d3 = (c - a);
		} else {
			self.fb_d3 = 0.0;
		}
		a = (m (p0 + 4.0) + (tf * (m (p1 + 4.0) - m (p0 + 4.0))));
		if (self.fb_nq > 1.0) {
			b = (m (p2 + 4.0) + (tf * (m (p3 + 4.0) - m (p2 + 4.0))));
			a += (tQ * (b - a));
		}
		self.fb_a4 = a;
		if (self.fb_ng > 1.0) {
			c = (m (p4 + 4.0) + (tf * (m (p5 + 4.0) - m (p4 + 4.0))));
			if (self.fb_nq > 1.0) {
				D = (m (p6 + 4.0) + (tf * (m (p7 + 4.0) - m (p6 + 4.0))));
				c += (tQ * (D - c));
			}
			self.fb_d4 = (c - a);
		} else {
			self.fb_d4 = 0.0;
		}
		a = (m (p0 + 5.0) + (tf * (m (p1 + 5.0) - m (p0 + 5.0))));
		if (self.fb_nq > 1.0) {
			b = (m (p2 + 5.0) + (tf * (m (p3 + 5.0) - m (p2 + 5.0))));
			a += (tQ * (b - a));
		}
		self.fb_a5 = a;
		if (self.fb_ng > 1.0) {
			c = (m (p4 + 5.0) + (tf * (m (p5 + 5.0) - m (p4 + 5.0))));
			if (self.fb_nq > 1.0) {
				D = (m (p6 + 5.0) + (tf * (m (p7 + 5.0) - m (p6 + 5.0))));
				c += (tQ * (D - c));
			}
			self.fb_d5 = (c - a);
		} else {
			self.fb_d5 = 0.0;
		}
	}
	self.v0 = (self.fb_a0 + (self.fb_d0 * tg));
	self.v1 = (self.fb_a1 + (self.fb_d1 * tg));
	self.v2 = (self.fb_a2 + (self.fb_d2 * tg));
	self.v3 = (self.fb_a3 + (self.fb_d3 * tg));
	self.v4 = (self.fb_a4 + (self.fb_d4 * tg));
	return self.v5 = (self.fb_a5 + (self.fb_d5 * tg));
}

template <class S> double fb_bind (S& self, double ax, double iv, double count)
{
	self.axis = ax;
	self.inverse = iv;
	self.n = count;
	self.valid = 0.0;
	return self.cell = 0.0;
}

template <class S> double fb_coordinate (S& self, double x)
{
	if (self.n < 2.0) {
		return self.cell = (self.mix = 0.0);
	}
	if ((!yes (self.valid) || ((x < self.lo) && (self.cell > 0.0))) || ((x >= self.hi) && ((self.cell + 2.0) < self.n))) {
		for (int t_37 = LOOPS; t_37 > 0; --t_37) {
			if (!(((self.cell + 2.0) < self.n) && (x >= m (self.axis + (self.cell + 1.0))))) { break; }
			self.cell += 1.0;
		}
		for (int t_38 = LOOPS; t_38 > 0; --t_38) {
			if (!((self.cell > 0.0) && (x < m (self.axis + self.cell)))) { break; }
			self.cell -= 1.0;
		}
		self.lo = m (self.axis + self.cell);
		self.hi = m (self.axis + (self.cell + 1.0));
		self.inv = m (self.inverse + self.cell);
		self.valid = 1.0;
	}
	return self.mix = least (most (((x - self.lo) * self.inv), 0.0), 1.0);
}

template <class S> double fx_decode (S& self, double kind, double order, double fc, double Q, double db, double u, double D, double nr, double cp, double cz, double ratio, double Scale, double nullness)
{
	double g = 0, h = 0, amp = 0, Gain = 0, x = 0, xx = 0, v = 0, dr = 0, den = 0, n = 0, ny = 0, dc = 0, ns = 0, nn = 0, nd = 0, iv = 0, im = 0, ic = 0, p1 = 0, p2 = 0;
	g = fabs (db);
	h = (amp = (Gain = 1.0));
	if (((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) {
		h = exp ((g * 0.02878231366242557));
		amp = (h * h);
		Gain = (amp * amp);
	}
	x = (2.0 * fc);
	xx = (x * x);
	dc = (((kind == 3.0) || (kind == 4.0)) ? Gain : (((kind == 0.0) || (kind == 5.0)) ? 0.0 : 1.0));
	if (order == 1.0) {
		if ((kind == 3.0) || (kind == 4.0)) {
			ny = sqrt (((((Gain * Gain) * xx) + Gain) / (xx + Gain)));
		} else {
			ny = (((kind == 1.0) ? x : 1.0) / sqrt ((1.0 + xx)));
		}
	} else {
		v = (x / Q);
		dr = (xx - 1.0);
		if ((kind == 3.0) || (kind == 4.0)) {
			den = (((xx - amp) * (xx - amp)) + ((amp * v) * v));
			n = ((Gain * xx) - amp);
			ny = sqrt ((((n * n) + (((amp * Gain) * v) * v)) / den));
		} else if (kind == 7.0) {
			den = ((dr * dr) + (v * (v / Gain)));
			ny = sqrt ((((dr * dr) + ((Gain * v) * v)) / den));
		} else {
			den = sqrt (((dr * dr) + (v * v)));
			ny = (((kind == 1.0) ? xx : ((kind == 0.0) ? 1.0 : ((kind == 5.0) ? v : fabs (dr)))) / den);
		}
	}
	g = ((1.0 - cp) / (1.0 - cz));
	ns = (((dc * u) * ratio) * ((1.0 + cp) / (1.0 + cz)));
	nn = (ny * g);
	nd = ((D * nr) * g);
	if (kind == 0.0) {
		nd = 0.0;
	}
	if (nullness > 0.0) {
		v = tan ((3.141592653589793 * (0.5 - fc)));
		nn += (nullness * (((ns * v) * v) - nn));
	}
	if (order == 1.0) {
		iv = (1.0 / (u + 1.0));
		self.ma1 = ((u - 1.0) * iv);
		self.ma2 = 0.0;
		self.m0 = ((ns + nn) * iv);
		self.m1 = ((ns - nn) * iv);
		self.m2 = 0.0;
	} else {
		iv = (1.0 / ((u + 1.0) + (2.0 * D)));
		self.ma1 = ((2.0 * (u - 1.0)) * iv);
		self.ma2 = ((u + (1.0 - (2.0 * D))) * iv);
		self.m0 = (((ns + nn) + (2.0 * nd)) * iv);
		self.m1 = ((2.0 * (ns - nn)) * iv);
		self.m2 = ((ns + (nn - (2.0 * nd))) * iv);
	}
	iv = (1.0 / Scale);
	self.m0 *= iv;
	self.m1 *= iv;
	self.m2 *= iv;
	self.c0 = Scale;
	self.c1 = (Scale * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	if (((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) {
		if (db == 0.0) {
			self.m0 = 1.0;
			self.m1 = self.ma1;
			self.m2 = self.ma2;
			self.c0 = 1.0;
			self.c1 = self.ca1;
		}
		if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
			iv = (1.0 / (self.m0 * self.c0));
			im = (self.c0 * iv);
			ic = (self.m0 * iv);
			p1 = (self.m1 * im);
			p2 = (self.m2 * im);
			self.m0 = im;
			self.m1 = (self.ma1 * im);
			self.m2 = (self.ma2 * im);
			self.ma1 = p1;
			self.ma2 = p2;
			p1 = (self.c1 * ic);
			self.c0 = ic;
			self.c1 = (self.ca1 * ic);
			self.ca1 = p1;
		}
		if (kind == 3.0) {
			iv = ((db < 0.0) ? (1.0 / Gain) : Gain);
			self.m0 *= iv;
			self.m1 *= iv;
			return self.m2 *= iv;
		}
		return 0;
	}
	return 0;
}

template <class S> double fx_nyquist (S& self, double base, double fc, double Q)
{
	double r = 0, t = 0, E = 0, u = 0, D = 0, nr = 0, cp = 0, cz = 0;
	fu_calc (self.nl, base, 6.0, 2.0, fc, Q, 0.0);
	fx_encode (self.nl, 2.0, 1.0);
	fu_calc (self.nc, base, 6.0, 2.0, 0.5, Q, 0.0);
	fx_encode (self.nc, 2.0, 1.0);
	r = least ((fabs ((fc - 0.5)) * 500000.0), 1.0);
	t = (1.0 - ((r * r) * (3.0 - (2.0 * r))));
	E = ((4.0 * t) * (1.0 - t));
	fb_lookup (self, (base + 65536.0), 9.0, fc, Q, 0.0);
	u = exp (((log (self.nl.eu) + (t * log ((self.nc.eu / self.nl.eu)))) + (E * self.v0)));
	D = exp (((log (self.nl.ed) + (t * log ((self.nc.ed / self.nl.ed)))) + (E * self.v1)));
	nr = (most ((((1.0 - t) * self.nl.en) + (t * self.nc.en)), 1e-30) * exp ((E * self.v2)));
	cp = (1.0 - exp ((log ((1.0 - self.nl.ep)) + (t * log (((1.0 - self.nc.ep) / (1.0 - self.nl.ep)))))));
	cp = (1.0 / (1.0 + exp ((log (((1.0 - cp) / cp)) + (E * self.v4)))));
	cz = (1.0 - exp (((log ((1.0 - self.nl.ez)) + (t * log (((1.0 - self.nc.ez) / (1.0 - self.nl.ez))))) + (E * self.v3))));
	return fx_decode (self, 6.0, 2.0, fc, Q, 0.0, u, D, nr, cp, cz, 1.0, 1.0, ((fc < 0.5) ? (1.0 - t) : 0.0));
}

template <class S> double fx_dc (S& self, double kind, double order, double db)
{
	double a = 0, b = 0, iv = 0, r = 0, ir = 0, target = 0, D = 0, n = 0, ss = 0;
	if (self.used > 1.0) {
		a = (self.c0 + self.c1);
		b = (1.0 + self.ca1);
		iv = (1.0 / (a * b));
		r = ((a * a) * iv);
		ir = ((b * b) * iv);
		self.m0 *= r;
		self.m1 *= r;
		self.m2 *= r;
		self.c0 *= ir;
		self.c1 *= ir;
		if (kind == 4.0) {
			if (!yes (self.fx_dc_ready) || (self.fx_dc_gain != db)) {
				self.fx_dc_ready = 1.0;
				self.fx_dc_gain = db;
				self.fx_dc_value = exp ((db * 0.11512925464970228));
			}
			target = self.fx_dc_value;
		} else {
			target = (((kind == 0.0) || (kind == 5.0)) ? 0.0 : 1.0);
		}
		if (kind == 6.0) {
			ss = ((self.m0 + self.m1) + self.m2);
			n = ((1.0 - self.ma1) + self.ma2);
			D = (1.0 - self.ma2);
			iv = (4.0 / ((ss + n) + (2.0 * D)));
			self.ma1 = ((0.5 * (ss - n)) * iv);
			self.ma2 = ((0.25 * (ss + (n - (2.0 * D)))) * iv);
			self.m0 *= iv;
			self.m1 *= iv;
			return self.m2 *= iv;
		}
		r = (((((target * ((1.0 + self.ma1) + self.ma2)) - self.m0) - self.m1) - self.m2) * ((order == 1.0) ? 0.5 : 0.25));
		self.m0 += r;
		self.m1 += ((order == 1.0) ? r : (2.0 * r));
		if (order == 2.0) {
			return self.m2 += r;
		}
		return 0;
	}
	return 0;
}

template <class S> double rq_inner (S& self, double base, double kind, double order, double fc, double Q, double db)
{
	double canonical = 0, g = 0, iv = 0, im = 0, ic = 0, a1 = 0, a2 = 0, u = 0, D = 0, nr = 0, cp = 0, cz = 0;
	if (kind == 2.0) {
		return fx_calc (self, base, kind, order, fc, Q, db);
	}
	canonical = ((kind == 3.0) ? 4.0 : kind);
	g = ((((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) ? fabs (db) : 0.0);
	if ((canonical == 0.0) && (order == 1.0)) {
		rq_0_1 (self, base, fc, Q, g);
	} else if ((canonical == 1.0) && (order == 1.0)) {
		rq_1_1 (self, base, fc, Q, g);
	} else if ((canonical == 4.0) && (order == 1.0)) {
		rq_4_1 (self, base, fc, Q, g);
	} else if ((canonical == 0.0) && (order == 2.0)) {
		rq_0_2 (self, base, fc, Q, g);
	} else if ((canonical == 1.0) && (order == 2.0)) {
		rq_1_2 (self, base, fc, Q, g);
	} else if ((canonical == 4.0) && (order == 2.0)) {
		rq_4_2 (self, base, fc, Q, g);
	} else if ((canonical == 5.0) && (order == 2.0)) {
		rq_5_2 (self, base, fc, Q, g);
	} else if ((canonical == 6.0) && (order == 2.0)) {
		rq_6_2 (self, base, fc, Q, g);
	} else {
		rq_7_2 (self, base, fc, Q, g);
	}
	if (((kind == 3.0) || (kind == 4.0)) || (kind == 7.0)) {
		if (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0)) {
			iv = (1.0 / (self.m0 * self.c0));
			im = (self.c0 * iv);
			ic = (self.m0 * iv);
			a1 = (self.m1 * im);
			a2 = (self.m2 * im);
			self.m0 = im;
			self.m1 = (self.ma1 * im);
			self.m2 = (self.ma2 * im);
			self.ma1 = a1;
			self.ma2 = a2;
			a1 = (self.c1 * ic);
			self.c0 = ic;
			self.c1 = (self.ca1 * ic);
			self.ca1 = a1;
		}
		if (kind == 3.0) {
			iv = ((db < 0.0) ? (1.0 / self.pg) : self.pg);
			self.m0 *= iv;
			self.m1 *= iv;
			self.m2 *= iv;
		}
		if (db == 0.0) {
			self.m0 = 1.0;
			self.m1 = self.ma1;
			self.m2 = self.ma2;
			self.c0 = 1.0;
			return self.c1 = self.ca1;
		}
		return 0;
	}
	return 0;
}

template <class S> double rq_0_1 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 0.0)) {
		self.pc_g = g;
		self.pc_kind = 0.0;
		self.pc_h = (((0.0 == 4.0) || (0.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((0.0 == 4.0) ? (fc / ((1.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (1.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((0.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((1.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((0.0 == 4.0) ? self.pg : (((0.0 == 0.0) || (0.0 == 5.0)) ? 0.0 : 1.0));
	if (1.0 == 1.0) {
		self.pny = ((0.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((0.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (0.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (0.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((0.0 == 1.0) ? pr_xx : ((0.0 == 0.0) ? 1.0 : ((0.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (1.0 == 1.0) {
			if (0.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (0.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (0.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((1.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((1.0 == 1.0) ? 1.0 : (((0.0 == 0.0) || (0.0 == 6.0)) ? 0.0 : (((0.0 == 1.0) || (0.0 == 5.0)) ? ((((0.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((1.0 == 2.0) && ((0.0 == 4.0) || (0.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((0.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((0.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((0.0 == 4.0) || (0.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (0.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (1.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (1.0 == 1.0) {
			if (0.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (0.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (0.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((1.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((1.0 == 1.0) ? 1.0 : (((0.0 == 0.0) || (0.0 == 6.0)) ? 0.0 : (((0.0 == 1.0) || (0.0 == 5.0)) ? ((((0.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((1.0 == 2.0) && ((0.0 == 4.0) || (0.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((0.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((0.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((0.0 == 4.0) || (0.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (0.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((1.0 == 1.0) ? ((0.0 == 1.0) ? 0.0 : ((0.0 == 0.0) ? 1.0 : 2.0)) : ((0.0 == 1.0) ? 3.0 : ((0.0 == 0.0) ? 4.0 : ((0.0 == 5.0) ? 5.0 : ((0.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((0.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((0.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((0.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (0.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((1.0 == 1.0) ? ((0.0 == 1.0) ? 0.0 : ((0.0 == 0.0) ? 1.0 : 2.0)) : ((0.0 == 1.0) ? 3.0 : ((0.0 == 0.0) ? 4.0 : ((0.0 == 5.0) ? 5.0 : ((0.0 == 6.0) ? 6.0 : ((0.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((0.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((1.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((0.0 == 0.0) || (0.0 == 6.0)) ? 0.0 : ((1.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (1.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((1.0 == 1.0) ? ((0.0 == 1.0) ? 0.0 : ((0.0 == 0.0) ? 1.0 : 2.0)) : ((0.0 == 1.0) ? 3.0 : ((0.0 == 0.0) ? 4.0 : ((0.0 == 5.0) ? 5.0 : ((0.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((0.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((0.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((0.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (0.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = 1.0;
	onr = 0.0;
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (1.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double fl_lookup_0 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 0.0)) || !yes (self.valid)) {
		h = (base + 0.0);
		self.owner = base;
		self.cacheindex = 0.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if ((fi != self.cf) || !yes (self.valid)) {
		self.cf = fi;
		self.valid = 1.0;
		p000 = (self.pdata + (fi * 6.0));
		p100 = (p000 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
	}
	self.v0 = (self.k0000 + (self.k0100 * tf));
	self.v2 = (self.k2000 + (self.k2100 * tf));
	self.v4 = (self.k4000 + (self.k4100 * tf));
	return self.v5 = (self.k5000 + (self.k5100 * tf));
}

template <class S> double fl_lookup_1 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 1.0)) || !yes (self.valid)) {
		h = (base + 18.0);
		self.owner = base;
		self.cacheindex = 1.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if ((fi != self.cf) || !yes (self.valid)) {
		self.cf = fi;
		self.valid = 1.0;
		p000 = (self.pdata + (fi * 6.0));
		p100 = (p000 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
	}
	self.v0 = (self.k0000 + (self.k0100 * tf));
	self.v4 = (self.k4000 + (self.k4100 * tf));
	return self.v5 = (self.k5000 + (self.k5100 * tf));
}

template <class S> double fl_lookup_2 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 2.0)) || !yes (self.valid)) {
		h = (base + 36.0);
		self.owner = base;
		self.cacheindex = 2.0;
		self.valid = 0.0;
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.g, (base + m (h + 6.0)), (base + m (h + 9.0)), (base + m (h + 12.0)), m (h + 15.0), m (h + 2.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	je_coordinate (self.g, g);
	gi = self.g.cell;
	tg = self.g.mix;
	if (((fi != self.cf) || (gi != self.cg)) || !yes (self.valid)) {
		self.cf = fi;
		self.cg = gi;
		self.valid = 1.0;
		p000 = ((self.pdata + (fi * 42.0)) + (gi * 6.0));
		p100 = (p000 + 42.0);
		p001 = (p000 + 6.0);
		p101 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		E = m (p001 + 0.0);
		f = m (p101 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0001 = (E - a);
		self.k0101 = (((f - E) - b) + a);
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		E = m (p001 + 2.0);
		f = m (p101 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		self.k2001 = (E - a);
		self.k2101 = (((f - E) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		E = m (p001 + 4.0);
		f = m (p101 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4001 = (E - a);
		self.k4101 = (((f - E) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		E = m (p001 + 5.0);
		f = m (p101 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5001 = (E - a);
		self.k5101 = (((f - E) - b) + a);
	}
	fg = (tf * tg);
	self.v0 = (((self.k0000 + (self.k0100 * tf)) + (self.k0001 * tg)) + (self.k0101 * fg));
	self.v2 = (((self.k2000 + (self.k2100 * tf)) + (self.k2001 * tg)) + (self.k2101 * fg));
	self.v4 = (((self.k4000 + (self.k4100 * tf)) + (self.k4001 * tg)) + (self.k4101 * fg));
	return self.v5 = (((self.k5000 + (self.k5100 * tf)) + (self.k5001 * tg)) + (self.k5101 * fg));
}

template <class S> double fl_lookup_3 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 3.0)) || !yes (self.valid)) {
		h = (base + 54.0);
		self.owner = base;
		self.cacheindex = 3.0;
		self.valid = 0.0;
		self.jfl_qready = (self.jfl_slice = 0.0);
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.jfl_qready) || (self.jfl_qvalue != Q)) {
		je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
		self.jfl_qready = 1.0;
		self.jfl_qvalue = Q;
	}
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		self.jfl_slice = 0.0;
		p000 = ((self.pdata + (fi * 54.0)) + (qi * 6.0));
		p100 = (p000 + 54.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 2.0);
		b = m (p100 + 2.0);
		c = m (p010 + 2.0);
		D = m (p110 + 2.0);
		self.k2000 = a;
		self.k2100 = (b - a);
		self.k2010 = (c - a);
		self.k2110 = (((D - c) - b) + a);
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		self.k3000 = a;
		self.k3100 = (b - a);
		self.k3010 = (c - a);
		self.k3110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	if (!yes (self.jfl_slice) || (self.jfl_tq != tQ)) {
		self.jfl_slice = 1.0;
		self.jfl_tq = tQ;
		self.jfl_a0 = (self.k0000 + (self.k0010 * tQ));
		self.jfl_b0 = (self.k0100 + (self.k0110 * tQ));
		self.jfl_a1 = (self.k1000 + (self.k1010 * tQ));
		self.jfl_b1 = (self.k1100 + (self.k1110 * tQ));
		self.jfl_a2 = (self.k2000 + (self.k2010 * tQ));
		self.jfl_b2 = (self.k2100 + (self.k2110 * tQ));
		self.jfl_a3 = (self.k3000 + (self.k3010 * tQ));
		self.jfl_b3 = (self.k3100 + (self.k3110 * tQ));
		self.jfl_a4 = (self.k4000 + (self.k4010 * tQ));
		self.jfl_b4 = (self.k4100 + (self.k4110 * tQ));
		self.jfl_a5 = (self.k5000 + (self.k5010 * tQ));
		self.jfl_b5 = (self.k5100 + (self.k5110 * tQ));
	}
	self.v0 = (self.jfl_a0 + (self.jfl_b0 * tf));
	self.v1 = (self.jfl_a1 + (self.jfl_b1 * tf));
	self.v2 = (self.jfl_a2 + (self.jfl_b2 * tf));
	self.v3 = (self.jfl_a3 + (self.jfl_b3 * tf));
	self.v4 = (self.jfl_a4 + (self.jfl_b4 * tf));
	return self.v5 = (self.jfl_a5 + (self.jfl_b5 * tf));
}

template <class S> double fl_lookup_4 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 4.0)) || !yes (self.valid)) {
		h = (base + 72.0);
		self.owner = base;
		self.cacheindex = 4.0;
		self.valid = 0.0;
		self.jfl_qready = (self.jfl_slice = 0.0);
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.jfl_qready) || (self.jfl_qvalue != Q)) {
		je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
		self.jfl_qready = 1.0;
		self.jfl_qvalue = Q;
	}
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		self.jfl_slice = 0.0;
		p000 = ((self.pdata + (fi * 54.0)) + (qi * 6.0));
		p100 = (p000 + 54.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	if (!yes (self.jfl_slice) || (self.jfl_tq != tQ)) {
		self.jfl_slice = 1.0;
		self.jfl_tq = tQ;
		self.jfl_a0 = (self.k0000 + (self.k0010 * tQ));
		self.jfl_b0 = (self.k0100 + (self.k0110 * tQ));
		self.jfl_a1 = (self.k1000 + (self.k1010 * tQ));
		self.jfl_b1 = (self.k1100 + (self.k1110 * tQ));
		self.jfl_a4 = (self.k4000 + (self.k4010 * tQ));
		self.jfl_b4 = (self.k4100 + (self.k4110 * tQ));
		self.jfl_a5 = (self.k5000 + (self.k5010 * tQ));
		self.jfl_b5 = (self.k5100 + (self.k5110 * tQ));
	}
	self.v0 = (self.jfl_a0 + (self.jfl_b0 * tf));
	self.v1 = (self.jfl_a1 + (self.jfl_b1 * tf));
	self.v4 = (self.jfl_a4 + (self.jfl_b4 * tf));
	return self.v5 = (self.jfl_a5 + (self.jfl_b5 * tf));
}

template <class S> double fl_lookup_5 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 5.0)) || !yes (self.valid)) {
		h = (base + 90.0);
		self.owner = base;
		self.cacheindex = 5.0;
		self.valid = 0.0;
		self.jfl_qready = (self.jfl_slice = 0.0);
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.jfl_qready) || (self.jfl_qvalue != Q)) {
		je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
		self.jfl_qready = 1.0;
		self.jfl_qvalue = Q;
	}
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		self.jfl_slice = 0.0;
		p000 = ((self.pdata + (fi * 54.0)) + (qi * 6.0));
		p100 = (p000 + 54.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 3.0);
		b = m (p100 + 3.0);
		c = m (p010 + 3.0);
		D = m (p110 + 3.0);
		self.k3000 = a;
		self.k3100 = (b - a);
		self.k3010 = (c - a);
		self.k3110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	if (!yes (self.jfl_slice) || (self.jfl_tq != tQ)) {
		self.jfl_slice = 1.0;
		self.jfl_tq = tQ;
		self.jfl_a0 = (self.k0000 + (self.k0010 * tQ));
		self.jfl_b0 = (self.k0100 + (self.k0110 * tQ));
		self.jfl_a1 = (self.k1000 + (self.k1010 * tQ));
		self.jfl_b1 = (self.k1100 + (self.k1110 * tQ));
		self.jfl_a3 = (self.k3000 + (self.k3010 * tQ));
		self.jfl_b3 = (self.k3100 + (self.k3110 * tQ));
		self.jfl_a4 = (self.k4000 + (self.k4010 * tQ));
		self.jfl_b4 = (self.k4100 + (self.k4110 * tQ));
		self.jfl_a5 = (self.k5000 + (self.k5010 * tQ));
		self.jfl_b5 = (self.k5100 + (self.k5110 * tQ));
	}
	self.v0 = (self.jfl_a0 + (self.jfl_b0 * tf));
	self.v1 = (self.jfl_a1 + (self.jfl_b1 * tf));
	self.v3 = (self.jfl_a3 + (self.jfl_b3 * tf));
	self.v4 = (self.jfl_a4 + (self.jfl_b4 * tf));
	return self.v5 = (self.jfl_a5 + (self.jfl_b5 * tf));
}

template <class S> double fl_lookup_6 (S& self, double base, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p000 = 0, p100 = 0, p010 = 0, p110 = 0, p001 = 0, p101 = 0, p011 = 0, p111 = 0, a = 0, b = 0, c = 0, D = 0, E = 0, f = 0, g0 = 0, h0 = 0, fq = 0, fg = 0, qg = 0, fqg = 0;
	if (((self.owner != base) || (self.cacheindex != 6.0)) || !yes (self.valid)) {
		h = (base + 108.0);
		self.owner = base;
		self.cacheindex = 6.0;
		self.valid = 0.0;
		self.jfl_qready = (self.jfl_slice = 0.0);
		self.pdata = (base + m (h + 16.0));
		je_bind (self.f_ns, (base + m (h + 4.0)), (base + m (h + 7.0)), (base + m (h + 10.0)), m (h + 13.0), m (h + 0.0));
		je_bind (self.Q_ns, (base + m (h + 5.0)), (base + m (h + 8.0)), (base + m (h + 11.0)), m (h + 14.0), m (h + 1.0));
	}
	je_coordinate (self.f_ns, field);
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.jfl_qready) || (self.jfl_qvalue != Q)) {
		je_coordinate (self.Q_ns, (log (Q) * 1.4426950408889634));
		self.jfl_qready = 1.0;
		self.jfl_qvalue = Q;
	}
	qi = self.Q_ns.cell;
	tQ = self.Q_ns.mix;
	if (((fi != self.cf) || (qi != self.cq)) || !yes (self.valid)) {
		self.cf = fi;
		self.cq = qi;
		self.valid = 1.0;
		self.jfl_slice = 0.0;
		p000 = ((self.pdata + (fi * 72.0)) + (qi * 6.0));
		p100 = (p000 + 72.0);
		p010 = (p000 + 6.0);
		p110 = (p100 + 6.0);
		a = m (p000 + 0.0);
		b = m (p100 + 0.0);
		c = m (p010 + 0.0);
		D = m (p110 + 0.0);
		self.k0000 = a;
		self.k0100 = (b - a);
		self.k0010 = (c - a);
		self.k0110 = (((D - c) - b) + a);
		a = m (p000 + 1.0);
		b = m (p100 + 1.0);
		c = m (p010 + 1.0);
		D = m (p110 + 1.0);
		self.k1000 = a;
		self.k1100 = (b - a);
		self.k1010 = (c - a);
		self.k1110 = (((D - c) - b) + a);
		a = m (p000 + 4.0);
		b = m (p100 + 4.0);
		c = m (p010 + 4.0);
		D = m (p110 + 4.0);
		self.k4000 = a;
		self.k4100 = (b - a);
		self.k4010 = (c - a);
		self.k4110 = (((D - c) - b) + a);
		a = m (p000 + 5.0);
		b = m (p100 + 5.0);
		c = m (p010 + 5.0);
		D = m (p110 + 5.0);
		self.k5000 = a;
		self.k5100 = (b - a);
		self.k5010 = (c - a);
		self.k5110 = (((D - c) - b) + a);
	}
	if (!yes (self.jfl_slice) || (self.jfl_tq != tQ)) {
		self.jfl_slice = 1.0;
		self.jfl_tq = tQ;
		self.jfl_a0 = (self.k0000 + (self.k0010 * tQ));
		self.jfl_b0 = (self.k0100 + (self.k0110 * tQ));
		self.jfl_a1 = (self.k1000 + (self.k1010 * tQ));
		self.jfl_b1 = (self.k1100 + (self.k1110 * tQ));
		self.jfl_a4 = (self.k4000 + (self.k4010 * tQ));
		self.jfl_b4 = (self.k4100 + (self.k4110 * tQ));
		self.jfl_a5 = (self.k5000 + (self.k5010 * tQ));
		self.jfl_b5 = (self.k5100 + (self.k5110 * tQ));
	}
	self.v0 = (self.jfl_a0 + (self.jfl_b0 * tf));
	self.v1 = (self.jfl_a1 + (self.jfl_b1 * tf));
	self.v4 = (self.jfl_a4 + (self.jfl_b4 * tf));
	return self.v5 = (self.jfl_a5 + (self.jfl_b5 * tf));
}

template <class S> double rr_lookup (S& self, double base, double index_, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, df = 0, dq = 0, dg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.rr_ready) || (self.rr_owner != base)) || (self.rr_index != index_)) {
		h = (base + (index_ * 10.0));
		self.rr_owner = base;
		self.rr_index = index_;
		self.rr_ready = 1.0;
		self.rr_slice = (self.rr_qready = (self.rr_fvalid = (self.rr_gvalid = 0.0)));
		self.rr_nf = m (h + 0.0);
		self.rr_nq = m (h + 1.0);
		self.rr_ng = m (h + 2.0);
		self.rr_data = (base + m (h + 9.0));
		rr_bind (self.rr_f, (base + m (h + 3.0)), (base + m (h + 6.0)), m (h + 0.0));
		rr_bind (self.rr_q, (base + m (h + 4.0)), (base + m (h + 7.0)), m (h + 1.0));
		rr_bind (self.rr_g, (base + m (h + 5.0)), (base + m (h + 8.0)), m (h + 2.0));
	}
	if (self.rr_nf > 1.0) {
		if (!yes (self.rr_fvalid) || (self.rr_fvalue != field)) {
			rr_coordinate (self.rr_f, field);
			self.rr_fvalid = 1.0;
			self.rr_fvalue = field;
		}
		fi = self.rr_f.cell;
		tf = self.rr_f.mix;
	} else {
		fi = (tf = 0.0);
	}
	if (self.rr_nq > 1.0) {
		if (!yes (self.rr_qready) || (self.rr_qvalue != Q)) {
			rr_coordinate (self.rr_q, (log (Q) * 1.4426950408889634));
			self.rr_qready = 1.0;
			self.rr_qvalue = Q;
		}
		qi = self.rr_q.cell;
		tQ = self.rr_q.mix;
	} else {
		qi = (tQ = 0.0);
	}
	if (self.rr_ng > 1.0) {
		if (!yes (self.rr_gvalid) || (self.rr_gvalue != g)) {
			rr_coordinate (self.rr_g, g);
			self.rr_gvalid = 1.0;
			self.rr_gvalue = g;
		}
		gi = self.rr_g.cell;
		tg = self.rr_g.mix;
	} else {
		gi = (tg = 0.0);
	}
	if ((((!yes (self.rr_slice) || (fi != self.rr_cf)) || (qi != self.rr_cq)) || (gi != self.rr_cg)) || (tQ != self.rr_tq)) {
		self.rr_slice = 1.0;
		self.rr_cf = fi;
		self.rr_cq = qi;
		self.rr_cg = gi;
		self.rr_tq = tQ;
		df = ((self.rr_nf > 1.0) ? ((self.rr_nq * self.rr_ng) * 6.0) : 0.0);
		dq = ((self.rr_nq > 1.0) ? (self.rr_ng * 6.0) : 0.0);
		dg = ((self.rr_ng > 1.0) ? 6.0 : 0.0);
		p0 = (self.rr_data + (((((fi * self.rr_nq) + qi) * self.rr_ng) + gi) * 6.0));
		p1 = (p0 + df);
		p2 = (p0 + dq);
		p3 = (p1 + dq);
		p4 = (p0 + dg);
		p5 = (p1 + dg);
		p6 = (p2 + dg);
		p7 = (p3 + dg);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		if (self.rr_nq > 1.0) {
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
		}
		self.rr_a0 = a;
		self.rr_b0 = (b - a);
		if (self.rr_ng > 1.0) {
			c = m (p4 + 0.0);
			D = m (p5 + 0.0);
			if (self.rr_nq > 1.0) {
				c += (tQ * (m (p6 + 0.0) - c));
				D += (tQ * (m (p7 + 0.0) - D));
			}
			self.rr_c0 = (c - a);
			self.rr_d0 = (((D - c) - b) + a);
		}
		a = m (p0 + 1.0);
		b = m (p1 + 1.0);
		if (self.rr_nq > 1.0) {
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
		}
		self.rr_a1 = a;
		self.rr_b1 = (b - a);
		if (self.rr_ng > 1.0) {
			c = m (p4 + 1.0);
			D = m (p5 + 1.0);
			if (self.rr_nq > 1.0) {
				c += (tQ * (m (p6 + 1.0) - c));
				D += (tQ * (m (p7 + 1.0) - D));
			}
			self.rr_c1 = (c - a);
			self.rr_d1 = (((D - c) - b) + a);
		}
		a = m (p0 + 2.0);
		b = m (p1 + 2.0);
		if (self.rr_nq > 1.0) {
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
		}
		self.rr_a2 = a;
		self.rr_b2 = (b - a);
		if (self.rr_ng > 1.0) {
			c = m (p4 + 2.0);
			D = m (p5 + 2.0);
			if (self.rr_nq > 1.0) {
				c += (tQ * (m (p6 + 2.0) - c));
				D += (tQ * (m (p7 + 2.0) - D));
			}
			self.rr_c2 = (c - a);
			self.rr_d2 = (((D - c) - b) + a);
		}
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		if (self.rr_nq > 1.0) {
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
		}
		self.rr_a3 = a;
		self.rr_b3 = (b - a);
		if (self.rr_ng > 1.0) {
			c = m (p4 + 3.0);
			D = m (p5 + 3.0);
			if (self.rr_nq > 1.0) {
				c += (tQ * (m (p6 + 3.0) - c));
				D += (tQ * (m (p7 + 3.0) - D));
			}
			self.rr_c3 = (c - a);
			self.rr_d3 = (((D - c) - b) + a);
		}
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		if (self.rr_nq > 1.0) {
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
		}
		self.rr_a4 = a;
		self.rr_b4 = (b - a);
		if (self.rr_ng > 1.0) {
			c = m (p4 + 4.0);
			D = m (p5 + 4.0);
			if (self.rr_nq > 1.0) {
				c += (tQ * (m (p6 + 4.0) - c));
				D += (tQ * (m (p7 + 4.0) - D));
			}
			self.rr_c4 = (c - a);
			self.rr_d4 = (((D - c) - b) + a);
		}
		a = m (p0 + 5.0);
		b = m (p1 + 5.0);
		if (self.rr_nq > 1.0) {
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
		}
		self.rr_a5 = a;
		self.rr_b5 = (b - a);
		if (self.rr_ng > 1.0) {
			c = m (p4 + 5.0);
			D = m (p5 + 5.0);
			if (self.rr_nq > 1.0) {
				c += (tQ * (m (p6 + 5.0) - c));
				D += (tQ * (m (p7 + 5.0) - D));
			}
			self.rr_c5 = (c - a);
			self.rr_d5 = (((D - c) - b) + a);
		}
	}
	if (self.rr_ng > 1.0) {
		self.v0 = ((self.rr_a0 + (tf * self.rr_b0)) + (tg * (self.rr_c0 + (tf * self.rr_d0))));
		self.v1 = ((self.rr_a1 + (tf * self.rr_b1)) + (tg * (self.rr_c1 + (tf * self.rr_d1))));
		self.v2 = ((self.rr_a2 + (tf * self.rr_b2)) + (tg * (self.rr_c2 + (tf * self.rr_d2))));
		self.v3 = ((self.rr_a3 + (tf * self.rr_b3)) + (tg * (self.rr_c3 + (tf * self.rr_d3))));
		self.v4 = ((self.rr_a4 + (tf * self.rr_b4)) + (tg * (self.rr_c4 + (tf * self.rr_d4))));
		return self.v5 = ((self.rr_a5 + (tf * self.rr_b5)) + (tg * (self.rr_c5 + (tf * self.rr_d5))));
	}
	self.v0 = (self.rr_a0 + (tf * self.rr_b0));
	self.v1 = (self.rr_a1 + (tf * self.rr_b1));
	self.v2 = (self.rr_a2 + (tf * self.rr_b2));
	self.v3 = (self.rr_a3 + (tf * self.rr_b3));
	self.v4 = (self.rr_a4 + (tf * self.rr_b4));
	return self.v5 = (self.rr_a5 + (tf * self.rr_b5));
}

template <class S> double rr_bind (S& self, double ax, double iv, double count)
{
	self.axis = ax;
	self.inverse = iv;
	self.n = count;
	self.valid = 0.0;
	return self.cell = 0.0;
}

template <class S> double rr_coordinate (S& self, double x)
{
	if (self.n < 2.0) {
		return self.cell = (self.mix = 0.0);
	}
	if ((!yes (self.valid) || ((x < self.lo) && (self.cell > 0.0))) || ((x >= self.hi) && ((self.cell + 2.0) < self.n))) {
		for (int t_39 = LOOPS; t_39 > 0; --t_39) {
			if (!(((self.cell + 2.0) < self.n) && (x >= m (self.axis + (self.cell + 1.0))))) { break; }
			self.cell += 1.0;
		}
		for (int t_40 = LOOPS; t_40 > 0; --t_40) {
			if (!((self.cell > 0.0) && (x < m (self.axis + self.cell)))) { break; }
			self.cell -= 1.0;
		}
		self.lo = m (self.axis + self.cell);
		self.hi = m (self.axis + (self.cell + 1.0));
		self.inv = m (self.inverse + self.cell);
		self.valid = 1.0;
	}
	return self.mix = least (most (((x - self.lo) * self.inv), 0.0), 1.0);
}

template <class S> double rrb_lookup (S& self, double base, double index_, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, df = 0, dq = 0, dg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.rrb_ready) || (self.rrb_owner != base)) || (self.rrb_index != index_)) {
		h = (base + (index_ * 10.0));
		self.rrb_owner = base;
		self.rrb_index = index_;
		self.rrb_ready = 1.0;
		self.rrb_slice = (self.rrb_qready = (self.rrb_fvalid = (self.rrb_gvalid = 0.0)));
		self.rrb_nf = m (h + 0.0);
		self.rrb_nq = m (h + 1.0);
		self.rrb_ng = m (h + 2.0);
		self.rrb_data = (base + m (h + 9.0));
		rrb_bind (self.rrb_f, (base + m (h + 3.0)), (base + m (h + 6.0)), m (h + 0.0));
		rrb_bind (self.rrb_q, (base + m (h + 4.0)), (base + m (h + 7.0)), m (h + 1.0));
		rrb_bind (self.rrb_g, (base + m (h + 5.0)), (base + m (h + 8.0)), m (h + 2.0));
	}
	if (self.rrb_nf > 1.0) {
		if (!yes (self.rrb_fvalid) || (self.rrb_fvalue != field)) {
			rrb_coordinate (self.rrb_f, field);
			self.rrb_fvalid = 1.0;
			self.rrb_fvalue = field;
		}
		fi = self.rrb_f.cell;
		tf = self.rrb_f.mix;
	} else {
		fi = (tf = 0.0);
	}
	if (self.rrb_nq > 1.0) {
		if (!yes (self.rrb_qready) || (self.rrb_qvalue != Q)) {
			rrb_coordinate (self.rrb_q, (log (Q) * 1.4426950408889634));
			self.rrb_qready = 1.0;
			self.rrb_qvalue = Q;
		}
		qi = self.rrb_q.cell;
		tQ = self.rrb_q.mix;
	} else {
		qi = (tQ = 0.0);
	}
	if (self.rrb_ng > 1.0) {
		if (!yes (self.rrb_gvalid) || (self.rrb_gvalue != g)) {
			rrb_coordinate (self.rrb_g, g);
			self.rrb_gvalid = 1.0;
			self.rrb_gvalue = g;
		}
		gi = self.rrb_g.cell;
		tg = self.rrb_g.mix;
	} else {
		gi = (tg = 0.0);
	}
	if ((((!yes (self.rrb_slice) || (fi != self.rrb_cf)) || (qi != self.rrb_cq)) || (gi != self.rrb_cg)) || (tQ != self.rrb_tq)) {
		self.rrb_slice = 1.0;
		self.rrb_cf = fi;
		self.rrb_cq = qi;
		self.rrb_cg = gi;
		self.rrb_tq = tQ;
		df = ((self.rrb_nf > 1.0) ? ((self.rrb_nq * self.rrb_ng) * 6.0) : 0.0);
		dq = ((self.rrb_nq > 1.0) ? (self.rrb_ng * 6.0) : 0.0);
		dg = ((self.rrb_ng > 1.0) ? 6.0 : 0.0);
		p0 = (self.rrb_data + (((((fi * self.rrb_nq) + qi) * self.rrb_ng) + gi) * 6.0));
		p1 = (p0 + df);
		p2 = (p0 + dq);
		p3 = (p1 + dq);
		p4 = (p0 + dg);
		p5 = (p1 + dg);
		p6 = (p2 + dg);
		p7 = (p3 + dg);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		if (self.rrb_nq > 1.0) {
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
		}
		self.rrb_a0 = a;
		self.rrb_b0 = (b - a);
		if (self.rrb_ng > 1.0) {
			c = m (p4 + 0.0);
			D = m (p5 + 0.0);
			if (self.rrb_nq > 1.0) {
				c += (tQ * (m (p6 + 0.0) - c));
				D += (tQ * (m (p7 + 0.0) - D));
			}
			self.rrb_c0 = (c - a);
			self.rrb_d0 = (((D - c) - b) + a);
		}
		a = m (p0 + 1.0);
		b = m (p1 + 1.0);
		if (self.rrb_nq > 1.0) {
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
		}
		self.rrb_a1 = a;
		self.rrb_b1 = (b - a);
		if (self.rrb_ng > 1.0) {
			c = m (p4 + 1.0);
			D = m (p5 + 1.0);
			if (self.rrb_nq > 1.0) {
				c += (tQ * (m (p6 + 1.0) - c));
				D += (tQ * (m (p7 + 1.0) - D));
			}
			self.rrb_c1 = (c - a);
			self.rrb_d1 = (((D - c) - b) + a);
		}
		a = m (p0 + 2.0);
		b = m (p1 + 2.0);
		if (self.rrb_nq > 1.0) {
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
		}
		self.rrb_a2 = a;
		self.rrb_b2 = (b - a);
		if (self.rrb_ng > 1.0) {
			c = m (p4 + 2.0);
			D = m (p5 + 2.0);
			if (self.rrb_nq > 1.0) {
				c += (tQ * (m (p6 + 2.0) - c));
				D += (tQ * (m (p7 + 2.0) - D));
			}
			self.rrb_c2 = (c - a);
			self.rrb_d2 = (((D - c) - b) + a);
		}
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		if (self.rrb_nq > 1.0) {
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
		}
		self.rrb_a3 = a;
		self.rrb_b3 = (b - a);
		if (self.rrb_ng > 1.0) {
			c = m (p4 + 3.0);
			D = m (p5 + 3.0);
			if (self.rrb_nq > 1.0) {
				c += (tQ * (m (p6 + 3.0) - c));
				D += (tQ * (m (p7 + 3.0) - D));
			}
			self.rrb_c3 = (c - a);
			self.rrb_d3 = (((D - c) - b) + a);
		}
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		if (self.rrb_nq > 1.0) {
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
		}
		self.rrb_a4 = a;
		self.rrb_b4 = (b - a);
		if (self.rrb_ng > 1.0) {
			c = m (p4 + 4.0);
			D = m (p5 + 4.0);
			if (self.rrb_nq > 1.0) {
				c += (tQ * (m (p6 + 4.0) - c));
				D += (tQ * (m (p7 + 4.0) - D));
			}
			self.rrb_c4 = (c - a);
			self.rrb_d4 = (((D - c) - b) + a);
		}
		a = m (p0 + 5.0);
		b = m (p1 + 5.0);
		if (self.rrb_nq > 1.0) {
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
		}
		self.rrb_a5 = a;
		self.rrb_b5 = (b - a);
		if (self.rrb_ng > 1.0) {
			c = m (p4 + 5.0);
			D = m (p5 + 5.0);
			if (self.rrb_nq > 1.0) {
				c += (tQ * (m (p6 + 5.0) - c));
				D += (tQ * (m (p7 + 5.0) - D));
			}
			self.rrb_c5 = (c - a);
			self.rrb_d5 = (((D - c) - b) + a);
		}
	}
	if (self.rrb_ng > 1.0) {
		self.v0 = ((self.rrb_a0 + (tf * self.rrb_b0)) + (tg * (self.rrb_c0 + (tf * self.rrb_d0))));
		self.v1 = ((self.rrb_a1 + (tf * self.rrb_b1)) + (tg * (self.rrb_c1 + (tf * self.rrb_d1))));
		self.v2 = ((self.rrb_a2 + (tf * self.rrb_b2)) + (tg * (self.rrb_c2 + (tf * self.rrb_d2))));
		self.v3 = ((self.rrb_a3 + (tf * self.rrb_b3)) + (tg * (self.rrb_c3 + (tf * self.rrb_d3))));
		self.v4 = ((self.rrb_a4 + (tf * self.rrb_b4)) + (tg * (self.rrb_c4 + (tf * self.rrb_d4))));
		return self.v5 = ((self.rrb_a5 + (tf * self.rrb_b5)) + (tg * (self.rrb_c5 + (tf * self.rrb_d5))));
	}
	self.v0 = (self.rrb_a0 + (tf * self.rrb_b0));
	self.v1 = (self.rrb_a1 + (tf * self.rrb_b1));
	self.v2 = (self.rrb_a2 + (tf * self.rrb_b2));
	self.v3 = (self.rrb_a3 + (tf * self.rrb_b3));
	self.v4 = (self.rrb_a4 + (tf * self.rrb_b4));
	return self.v5 = (self.rrb_a5 + (tf * self.rrb_b5));
}

template <class S> double rrb_bind (S& self, double ax, double iv, double count)
{
	self.axis = ax;
	self.inverse = iv;
	self.n = count;
	self.valid = 0.0;
	return self.cell = 0.0;
}

template <class S> double rrb_coordinate (S& self, double x)
{
	if (self.n < 2.0) {
		return self.cell = (self.mix = 0.0);
	}
	if ((!yes (self.valid) || ((x < self.lo) && (self.cell > 0.0))) || ((x >= self.hi) && ((self.cell + 2.0) < self.n))) {
		for (int t_41 = LOOPS; t_41 > 0; --t_41) {
			if (!(((self.cell + 2.0) < self.n) && (x >= m (self.axis + (self.cell + 1.0))))) { break; }
			self.cell += 1.0;
		}
		for (int t_42 = LOOPS; t_42 > 0; --t_42) {
			if (!((self.cell > 0.0) && (x < m (self.axis + self.cell)))) { break; }
			self.cell -= 1.0;
		}
		self.lo = m (self.axis + self.cell);
		self.hi = m (self.axis + (self.cell + 1.0));
		self.inv = m (self.inverse + self.cell);
		self.valid = 1.0;
	}
	return self.mix = least (most (((x - self.lo) * self.inv), 0.0), 1.0);
}

template <class S> double rq_1_1 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 1.0)) {
		self.pc_g = g;
		self.pc_kind = 1.0;
		self.pc_h = (((1.0 == 4.0) || (1.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((1.0 == 4.0) ? (fc / ((1.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (1.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((1.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((1.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((1.0 == 4.0) ? self.pg : (((1.0 == 0.0) || (1.0 == 5.0)) ? 0.0 : 1.0));
	if (1.0 == 1.0) {
		self.pny = ((1.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((1.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (1.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (1.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((1.0 == 1.0) ? pr_xx : ((1.0 == 0.0) ? 1.0 : ((1.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (1.0 == 1.0) {
			if (1.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (1.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (1.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((1.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((1.0 == 1.0) ? 1.0 : (((1.0 == 0.0) || (1.0 == 6.0)) ? 0.0 : (((1.0 == 1.0) || (1.0 == 5.0)) ? ((((1.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((1.0 == 2.0) && ((1.0 == 4.0) || (1.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((1.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((1.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((1.0 == 4.0) || (1.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (1.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (1.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (1.0 == 1.0) {
			if (1.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (1.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (1.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((1.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((1.0 == 1.0) ? 1.0 : (((1.0 == 0.0) || (1.0 == 6.0)) ? 0.0 : (((1.0 == 1.0) || (1.0 == 5.0)) ? ((((1.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((1.0 == 2.0) && ((1.0 == 4.0) || (1.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((1.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((1.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((1.0 == 4.0) || (1.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (1.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((1.0 == 1.0) ? ((1.0 == 1.0) ? 0.0 : ((1.0 == 0.0) ? 1.0 : 2.0)) : ((1.0 == 1.0) ? 3.0 : ((1.0 == 0.0) ? 4.0 : ((1.0 == 5.0) ? 5.0 : ((1.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((1.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((1.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((1.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (1.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((1.0 == 1.0) ? ((1.0 == 1.0) ? 0.0 : ((1.0 == 0.0) ? 1.0 : 2.0)) : ((1.0 == 1.0) ? 3.0 : ((1.0 == 0.0) ? 4.0 : ((1.0 == 5.0) ? 5.0 : ((1.0 == 6.0) ? 6.0 : ((1.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((1.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((1.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((1.0 == 0.0) || (1.0 == 6.0)) ? 0.0 : ((1.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (1.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((1.0 == 1.0) ? ((1.0 == 1.0) ? 0.0 : ((1.0 == 0.0) ? 1.0 : 2.0)) : ((1.0 == 1.0) ? 3.0 : ((1.0 == 0.0) ? 4.0 : ((1.0 == 5.0) ? 5.0 : ((1.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((1.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((1.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((1.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (1.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = 1.0;
	onr = 1.0;
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (1.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double rq_4_1 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 4.0)) {
		self.pc_g = g;
		self.pc_kind = 4.0;
		self.pc_h = (((4.0 == 4.0) || (4.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((4.0 == 4.0) ? (fc / ((1.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (1.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((4.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((1.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((4.0 == 4.0) ? self.pg : (((4.0 == 0.0) || (4.0 == 5.0)) ? 0.0 : 1.0));
	if (1.0 == 1.0) {
		self.pny = ((4.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((4.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (4.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (4.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((4.0 == 1.0) ? pr_xx : ((4.0 == 0.0) ? 1.0 : ((4.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (1.0 == 1.0) {
			if (4.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (4.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (4.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((1.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((1.0 == 1.0) ? 1.0 : (((4.0 == 0.0) || (4.0 == 6.0)) ? 0.0 : (((4.0 == 1.0) || (4.0 == 5.0)) ? ((((4.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((1.0 == 2.0) && ((4.0 == 4.0) || (4.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((4.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((4.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((4.0 == 4.0) || (4.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (4.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (1.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (1.0 == 1.0) {
			if (4.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (4.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (4.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((1.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((1.0 == 1.0) ? 1.0 : (((4.0 == 0.0) || (4.0 == 6.0)) ? 0.0 : (((4.0 == 1.0) || (4.0 == 5.0)) ? ((((4.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((1.0 == 2.0) && ((4.0 == 4.0) || (4.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((4.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((4.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((4.0 == 4.0) || (4.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (4.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((1.0 == 1.0) ? ((4.0 == 1.0) ? 0.0 : ((4.0 == 0.0) ? 1.0 : 2.0)) : ((4.0 == 1.0) ? 3.0 : ((4.0 == 0.0) ? 4.0 : ((4.0 == 5.0) ? 5.0 : ((4.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((4.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((4.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((4.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (4.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((1.0 == 1.0) ? ((4.0 == 1.0) ? 0.0 : ((4.0 == 0.0) ? 1.0 : 2.0)) : ((4.0 == 1.0) ? 3.0 : ((4.0 == 0.0) ? 4.0 : ((4.0 == 5.0) ? 5.0 : ((4.0 == 6.0) ? 6.0 : ((4.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((4.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((1.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((4.0 == 0.0) || (4.0 == 6.0)) ? 0.0 : ((1.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (1.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((1.0 == 1.0) ? ((4.0 == 1.0) ? 0.0 : ((4.0 == 0.0) ? 1.0 : 2.0)) : ((4.0 == 1.0) ? 3.0 : ((4.0 == 0.0) ? 4.0 : ((4.0 == 5.0) ? 5.0 : ((4.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((4.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((4.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((4.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (4.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = 1.0;
	onr = 1.0;
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (1.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double rq_0_2 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 0.0)) {
		self.pc_g = g;
		self.pc_kind = 0.0;
		self.pc_h = (((0.0 == 4.0) || (0.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((0.0 == 4.0) ? (fc / ((2.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (2.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((0.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((2.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((0.0 == 4.0) ? self.pg : (((0.0 == 0.0) || (0.0 == 5.0)) ? 0.0 : 1.0));
	if (2.0 == 1.0) {
		self.pny = ((0.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((0.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (0.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (0.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((0.0 == 1.0) ? pr_xx : ((0.0 == 0.0) ? 1.0 : ((0.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (2.0 == 1.0) {
			if (0.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (0.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (0.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((0.0 == 0.0) || (0.0 == 6.0)) ? 0.0 : (((0.0 == 1.0) || (0.0 == 5.0)) ? ((((0.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((0.0 == 4.0) || (0.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((0.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((0.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((0.0 == 4.0) || (0.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (0.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (2.0 == 1.0) {
			if (0.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (0.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (0.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (0.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((0.0 == 0.0) || (0.0 == 6.0)) ? 0.0 : (((0.0 == 1.0) || (0.0 == 5.0)) ? ((((0.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((0.0 == 4.0) || (0.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((0.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((0.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((0.0 == 4.0) || (0.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (0.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((2.0 == 1.0) ? ((0.0 == 1.0) ? 0.0 : ((0.0 == 0.0) ? 1.0 : 2.0)) : ((0.0 == 1.0) ? 3.0 : ((0.0 == 0.0) ? 4.0 : ((0.0 == 5.0) ? 5.0 : ((0.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((0.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((0.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((0.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (0.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((2.0 == 1.0) ? ((0.0 == 1.0) ? 0.0 : ((0.0 == 0.0) ? 1.0 : 2.0)) : ((0.0 == 1.0) ? 3.0 : ((0.0 == 0.0) ? 4.0 : ((0.0 == 5.0) ? 5.0 : ((0.0 == 6.0) ? 6.0 : ((0.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((0.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((2.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((0.0 == 0.0) || (0.0 == 6.0)) ? 0.0 : ((2.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((2.0 == 1.0) ? ((0.0 == 1.0) ? 0.0 : ((0.0 == 0.0) ? 1.0 : 2.0)) : ((0.0 == 1.0) ? 3.0 : ((0.0 == 0.0) ? 4.0 : ((0.0 == 5.0) ? 5.0 : ((0.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((0.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((0.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((0.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (0.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = (self.pd * exp (self.rd));
	onr = 0.0;
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (2.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double rq_1_2 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 1.0)) {
		self.pc_g = g;
		self.pc_kind = 1.0;
		self.pc_h = (((1.0 == 4.0) || (1.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((1.0 == 4.0) ? (fc / ((2.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (2.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((1.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((2.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((1.0 == 4.0) ? self.pg : (((1.0 == 0.0) || (1.0 == 5.0)) ? 0.0 : 1.0));
	if (2.0 == 1.0) {
		self.pny = ((1.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((1.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (1.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (1.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((1.0 == 1.0) ? pr_xx : ((1.0 == 0.0) ? 1.0 : ((1.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (2.0 == 1.0) {
			if (1.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (1.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (1.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((1.0 == 0.0) || (1.0 == 6.0)) ? 0.0 : (((1.0 == 1.0) || (1.0 == 5.0)) ? ((((1.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((1.0 == 4.0) || (1.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((1.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((1.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((1.0 == 4.0) || (1.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (1.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (2.0 == 1.0) {
			if (1.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (1.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (1.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (1.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((1.0 == 0.0) || (1.0 == 6.0)) ? 0.0 : (((1.0 == 1.0) || (1.0 == 5.0)) ? ((((1.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((1.0 == 4.0) || (1.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((1.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((1.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((1.0 == 4.0) || (1.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (1.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((2.0 == 1.0) ? ((1.0 == 1.0) ? 0.0 : ((1.0 == 0.0) ? 1.0 : 2.0)) : ((1.0 == 1.0) ? 3.0 : ((1.0 == 0.0) ? 4.0 : ((1.0 == 5.0) ? 5.0 : ((1.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((1.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((1.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((1.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (1.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((2.0 == 1.0) ? ((1.0 == 1.0) ? 0.0 : ((1.0 == 0.0) ? 1.0 : 2.0)) : ((1.0 == 1.0) ? 3.0 : ((1.0 == 0.0) ? 4.0 : ((1.0 == 5.0) ? 5.0 : ((1.0 == 6.0) ? 6.0 : ((1.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((1.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((2.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((1.0 == 0.0) || (1.0 == 6.0)) ? 0.0 : ((2.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((2.0 == 1.0) ? ((1.0 == 1.0) ? 0.0 : ((1.0 == 0.0) ? 1.0 : 2.0)) : ((1.0 == 1.0) ? 3.0 : ((1.0 == 0.0) ? 4.0 : ((1.0 == 5.0) ? 5.0 : ((1.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((1.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((1.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((1.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (1.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = (self.pd * exp (self.rd));
	onr = exp (self.rn);
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (2.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double rq_4_2 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 4.0)) {
		self.pc_g = g;
		self.pc_kind = 4.0;
		self.pc_h = (((4.0 == 4.0) || (4.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((4.0 == 4.0) ? (fc / ((2.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (2.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((4.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((2.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((4.0 == 4.0) ? self.pg : (((4.0 == 0.0) || (4.0 == 5.0)) ? 0.0 : 1.0));
	if (2.0 == 1.0) {
		self.pny = ((4.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((4.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (4.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (4.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((4.0 == 1.0) ? pr_xx : ((4.0 == 0.0) ? 1.0 : ((4.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (2.0 == 1.0) {
			if (4.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (4.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (4.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((4.0 == 0.0) || (4.0 == 6.0)) ? 0.0 : (((4.0 == 1.0) || (4.0 == 5.0)) ? ((((4.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((4.0 == 4.0) || (4.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((4.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((4.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((4.0 == 4.0) || (4.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (4.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (2.0 == 1.0) {
			if (4.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (4.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (4.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (4.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((4.0 == 0.0) || (4.0 == 6.0)) ? 0.0 : (((4.0 == 1.0) || (4.0 == 5.0)) ? ((((4.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((4.0 == 4.0) || (4.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((4.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((4.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((4.0 == 4.0) || (4.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (4.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((2.0 == 1.0) ? ((4.0 == 1.0) ? 0.0 : ((4.0 == 0.0) ? 1.0 : 2.0)) : ((4.0 == 1.0) ? 3.0 : ((4.0 == 0.0) ? 4.0 : ((4.0 == 5.0) ? 5.0 : ((4.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((4.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((4.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((4.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (4.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((2.0 == 1.0) ? ((4.0 == 1.0) ? 0.0 : ((4.0 == 0.0) ? 1.0 : 2.0)) : ((4.0 == 1.0) ? 3.0 : ((4.0 == 0.0) ? 4.0 : ((4.0 == 5.0) ? 5.0 : ((4.0 == 6.0) ? 6.0 : ((4.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((4.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((2.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((4.0 == 0.0) || (4.0 == 6.0)) ? 0.0 : ((2.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((2.0 == 1.0) ? ((4.0 == 1.0) ? 0.0 : ((4.0 == 0.0) ? 1.0 : 2.0)) : ((4.0 == 1.0) ? 3.0 : ((4.0 == 0.0) ? 4.0 : ((4.0 == 5.0) ? 5.0 : ((4.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((4.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((4.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((4.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (4.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = (self.pd * exp (self.rd));
	onr = exp (self.rn);
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (2.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double rq_5_2 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 5.0)) {
		self.pc_g = g;
		self.pc_kind = 5.0;
		self.pc_h = (((5.0 == 4.0) || (5.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((5.0 == 4.0) ? (fc / ((2.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (2.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((5.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((2.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((5.0 == 4.0) ? self.pg : (((5.0 == 0.0) || (5.0 == 5.0)) ? 0.0 : 1.0));
	if (2.0 == 1.0) {
		self.pny = ((5.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((5.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (5.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (5.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((5.0 == 1.0) ? pr_xx : ((5.0 == 0.0) ? 1.0 : ((5.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (2.0 == 1.0) {
			if (5.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (5.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (5.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((5.0 == 0.0) || (5.0 == 6.0)) ? 0.0 : (((5.0 == 1.0) || (5.0 == 5.0)) ? ((((5.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((5.0 == 4.0) || (5.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((5.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((5.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((5.0 == 4.0) || (5.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (5.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (2.0 == 1.0) {
			if (5.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (5.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (5.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (5.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((5.0 == 0.0) || (5.0 == 6.0)) ? 0.0 : (((5.0 == 1.0) || (5.0 == 5.0)) ? ((((5.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((5.0 == 4.0) || (5.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((5.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((5.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((5.0 == 4.0) || (5.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (5.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((2.0 == 1.0) ? ((5.0 == 1.0) ? 0.0 : ((5.0 == 0.0) ? 1.0 : 2.0)) : ((5.0 == 1.0) ? 3.0 : ((5.0 == 0.0) ? 4.0 : ((5.0 == 5.0) ? 5.0 : ((5.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((5.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((5.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((5.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (5.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((2.0 == 1.0) ? ((5.0 == 1.0) ? 0.0 : ((5.0 == 0.0) ? 1.0 : 2.0)) : ((5.0 == 1.0) ? 3.0 : ((5.0 == 0.0) ? 4.0 : ((5.0 == 5.0) ? 5.0 : ((5.0 == 6.0) ? 6.0 : ((5.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((5.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((2.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((5.0 == 0.0) || (5.0 == 6.0)) ? 0.0 : ((2.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((2.0 == 1.0) ? ((5.0 == 1.0) ? 0.0 : ((5.0 == 0.0) ? 1.0 : 2.0)) : ((5.0 == 1.0) ? 3.0 : ((5.0 == 0.0) ? 4.0 : ((5.0 == 5.0) ? 5.0 : ((5.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((5.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((5.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((5.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (5.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = (self.pd * exp (self.rd));
	onr = exp (self.rn);
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (2.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double rq_6_2 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ny_cd = 0, ny_cn = 0, ny_cp = 0, ny_cp0 = 0, ny_cu = 0, ny_cz = 0, ny_cz0 = 0, ny_d = 0, ny_e = 0, ny_gap = 0, ny_nr = 0, ny_r = 0, ny_t = 0, ny_u = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 6.0)) {
		self.pc_g = g;
		self.pc_kind = 6.0;
		self.pc_h = (((6.0 == 4.0) || (6.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((6.0 == 4.0) ? (fc / ((2.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (2.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((6.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((2.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((6.0 == 4.0) ? self.pg : (((6.0 == 0.0) || (6.0 == 5.0)) ? 0.0 : 1.0));
	if (2.0 == 1.0) {
		self.pny = ((6.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((6.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (6.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (6.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((6.0 == 1.0) ? pr_xx : ((6.0 == 0.0) ? 1.0 : ((6.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (2.0 == 1.0) {
			if (6.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (6.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (6.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((6.0 == 0.0) || (6.0 == 6.0)) ? 0.0 : (((6.0 == 1.0) || (6.0 == 5.0)) ? ((((6.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((6.0 == 4.0) || (6.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((6.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((6.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((6.0 == 4.0) || (6.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (6.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (1.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (1.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (2.0 == 1.0) {
			if (6.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (6.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (6.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (6.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((6.0 == 0.0) || (6.0 == 6.0)) ? 0.0 : (((6.0 == 1.0) || (6.0 == 5.0)) ? ((((6.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((6.0 == 4.0) || (6.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((6.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((6.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((6.0 == 4.0) || (6.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (6.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((2.0 == 1.0) ? ((6.0 == 1.0) ? 0.0 : ((6.0 == 0.0) ? 1.0 : 2.0)) : ((6.0 == 1.0) ? 3.0 : ((6.0 == 0.0) ? 4.0 : ((6.0 == 5.0) ? 5.0 : ((6.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((6.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((6.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((6.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (6.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((2.0 == 1.0) ? ((6.0 == 1.0) ? 0.0 : ((6.0 == 0.0) ? 1.0 : 2.0)) : ((6.0 == 1.0) ? 3.0 : ((6.0 == 0.0) ? 4.0 : ((6.0 == 5.0) ? 5.0 : ((6.0 == 6.0) ? 6.0 : ((6.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((6.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((2.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((6.0 == 0.0) || (6.0 == 6.0)) ? 0.0 : ((2.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (1.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (1.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fabs ((fc - 0.5)) < 2e-06) {
		if ((!yes (self.nready) || (self.nq != Q)) || (self.nb != base)) {
			self.nready = 1.0;
			self.nq = Q;
			self.nb = base;
			fp_prepare (self.center, 6.0, 2.0, 0.5, Q, 0.0);
			fp_upper (self.center, base, 6.0, 2.0, 0.5, Q, 0.0);
			self.nu = (log (self.center.pu) + self.center.ru);
			self.nd = (log (self.center.pd) + self.center.rd);
			self.nn = exp (self.center.rn);
			self.np = self.center.rp;
			self.nz = self.center.rz;
		}
		up_index = ((2.0 == 1.0) ? ((6.0 == 1.0) ? 0.0 : ((6.0 == 0.0) ? 1.0 : 2.0)) : ((6.0 == 1.0) ? 3.0 : ((6.0 == 0.0) ? 4.0 : ((6.0 == 5.0) ? 5.0 : ((6.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((6.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((6.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((6.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (6.0 == 6.0) {
			self.ru += log (self.v5);
		}
		ny_cu = (log (self.pu) + self.ru);
		ny_cd = (log (self.pd) + self.rd);
		ny_cn = ((fc < 0.5) ? 0.0 : exp (self.rn));
		ny_cp0 = self.rp;
		ny_cz0 = self.rz;
		ny_r = least ((fabs ((fc - 0.5)) * 500000.0), 1.0);
		ny_t = (1.0 - ((ny_r * ny_r) * (3.0 - (2.0 * ny_r))));
		ny_e = ((4.0 * ny_t) * (1.0 - ny_t));
		rrb_lookup (self, (base + 65536.0), 9.0, fc, Q, 0.0);
		ny_u = exp (((ny_cu + (ny_t * (self.nu - ny_cu))) + (ny_e * self.v0)));
		ny_d = exp (((ny_cd + (ny_t * (self.nd - ny_cd))) + (ny_e * self.v1)));
		ny_nr = (most ((((1.0 - ny_t) * ny_cn) + (ny_t * self.nn)), 1e-30) * exp ((ny_e * self.v2)));
		ny_gap = exp ((ny_cp0 + (ny_t * (self.np - ny_cp0))));
		ny_cp = ((1.0 - ny_gap) / ((1.0 - ny_gap) + (ny_gap * exp ((ny_e * self.v4)))));
		ny_cz = (1.0 - exp (((ny_cz0 + (ny_t * (self.nz - ny_cz0))) + (ny_e * self.v3))));
		de_S = ((1.0 + ny_cp) / (1.0 + ny_cz));
		de_R = ((1.0 - ny_cp) / ((1.0 - ny_cz) * de_S));
		de_ns = (self.pdc * ny_u);
		de_nn = (self.pny * de_R);
		de_nd = ((ny_d * ny_nr) * de_R);
		if (((fc < 0.5) ? (1.0 - ny_t) : 0.0) > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (((fc < 0.5) ? (1.0 - ny_t) : 0.0) * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (ny_u + 1.0));
			self.ma1 = ((ny_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((ny_u + 1.0) + (2.0 * ny_d)));
			self.ma1 = ((2.0 * (ny_u - 1.0)) * de_iv);
			self.ma2 = ((ny_u + (1.0 - (2.0 * ny_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * ny_cz);
		self.ca1 = ny_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((2.0 == 1.0) ? ((6.0 == 1.0) ? 0.0 : ((6.0 == 0.0) ? 1.0 : 2.0)) : ((6.0 == 1.0) ? 3.0 : ((6.0 == 0.0) ? 4.0 : ((6.0 == 5.0) ? 5.0 : ((6.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((6.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((6.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((6.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (6.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = (self.pd * exp (self.rd));
	onr = ((fc < 0.5) ? 0.0 : exp (self.rn));
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (((fc < 0.5) ? 1.0 : 0.0) > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (((fc < 0.5) ? 1.0 : 0.0) * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (2.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double fp_prepare (S& self, double kind, double order, double fc, double Q, double g)
{
	double w = 0, z = 0, delta = 0, fa = 0, qa = 0, a1 = 0, a2 = 0, an = 0, iv = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != kind)) {
		self.pc_g = g;
		self.pc_kind = kind;
		self.pc_h = (((kind == 4.0) || (kind == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	fa = ((kind == 4.0) ? (fc / ((order == 1.0) ? self.pa : self.ph)) : fc);
	w = (6.283185307179586 * fa);
	if (order == 1.0) {
		a1 = (-exp ((-w)));
		a2 = 0.0;
	} else {
		z = (0.5 * (self.piq / ((kind == 7.0) ? self.pa : 1.0)));
		delta = ((z * z) - 1.0);
		fr_shape (self.pole, w, z, sqrt (fabs (delta)), ((delta >= 0.0) ? 1.0 : 0.0));
		a1 = self.pole.p1;
		a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + a1) + a2);
	self.papd = (1.0 - a2);
	an = ((1.0 - a1) + a2);
	iv = (1.0 / an);
	self.pu = (self.papdc * iv);
	self.pd = ((order == 1.0) ? 1.0 : (self.papd * iv));
	x = (2.0 * fc);
	xx = (x * x);
	self.pdc = ((kind == 4.0) ? self.pg : (((kind == 0.0) || (kind == 5.0)) ? 0.0 : 1.0));
	if (order == 1.0) {
		return self.pny = ((kind == 4.0) ? sqrt (((((self.pg * self.pg) * xx) + self.pg) / (xx + self.pg))) : (((kind == 1.0) ? x : 1.0) / sqrt ((1.0 + xx))));
	}
	v = (x * self.piq);
	dr = (xx - 1.0);
	if (kind == 4.0) {
		n = ((self.pg * xx) - self.pa);
		dr = (xx - self.pa);
		return self.pny = sqrt ((((n * n) + (((self.pa * self.pg) * v) * v)) / ((dr * dr) + ((self.pa * v) * v))));
	}
	if (kind == 7.0) {
		return self.pny = sqrt ((((dr * dr) + ((self.pg * v) * v)) / ((dr * dr) + (v * (v / self.pg)))));
	}
	return self.pny = (((kind == 1.0) ? xx : ((kind == 0.0) ? 1.0 : ((kind == 5.0) ? v : fabs (dr)))) / sqrt (((dr * dr) + (v * v))));
}

template <class S> double fp_upper (S& self, double base, double kind, double order, double fc, double Q, double g)
{
	double index_ = 0, field = 0, gap = 0;
	index_ = ((order == 1.0) ? ((kind == 1.0) ? 0.0 : ((kind == 0.0) ? 1.0 : 2.0)) : ((kind == 1.0) ? 3.0 : ((kind == 0.0) ? 4.0 : ((kind == 5.0) ? 5.0 : ((kind == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((kind == 4.0) ? 9.0 : 10.0))))));
	field = (((kind == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((index_ == 9.0) ? (fc / self.pc_h) : fc));
	fp_lookup (self, (base + 32768.0), index_, field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((kind == 6.0) && (fc != 0.5)) {
		gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (gap);
	}
	if (kind == 6.0) {
		return self.ru += log (self.v5);
	}
	return 0;
}

template <class S> double fp_lookup (S& self, double base, double index_, double field, double Q, double g)
{
	double h = 0, fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, df = 0, dq = 0, dg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.fp_ready) || (self.fp_owner != base)) || (self.fp_index != index_)) {
		h = (base + (index_ * 10.0));
		self.fp_owner = base;
		self.fp_index = index_;
		self.fp_ready = 1.0;
		self.fp_slice = (self.fp_qready = 0.0);
		self.fp_nf = m (h + 0.0);
		self.fp_nq = m (h + 1.0);
		self.fp_ng = m (h + 2.0);
		self.fp_data = (base + m (h + 9.0));
		fp_bind (self.fp_f, (base + m (h + 3.0)), (base + m (h + 6.0)), m (h + 0.0));
		fp_bind (self.fp_q, (base + m (h + 4.0)), (base + m (h + 7.0)), m (h + 1.0));
		fp_bind (self.fp_g, (base + m (h + 5.0)), (base + m (h + 8.0)), m (h + 2.0));
	}
	if (self.fp_nf > 1.0) {
		fp_coordinate (self.fp_f, field);
		fi = self.fp_f.cell;
		tf = self.fp_f.mix;
	} else {
		fi = (tf = 0.0);
	}
	if (self.fp_nq > 1.0) {
		if (!yes (self.fp_qready) || (self.fp_qvalue != Q)) {
			fp_coordinate (self.fp_q, (log (Q) * 1.4426950408889634));
			self.fp_qready = 1.0;
			self.fp_qvalue = Q;
		}
		qi = self.fp_q.cell;
		tQ = self.fp_q.mix;
	} else {
		qi = (tQ = 0.0);
	}
	if (self.fp_ng > 1.0) {
		fp_coordinate (self.fp_g, g);
		gi = self.fp_g.cell;
		tg = self.fp_g.mix;
	} else {
		gi = (tg = 0.0);
	}
	if ((((!yes (self.fp_slice) || (fi != self.fp_cf)) || (qi != self.fp_cq)) || (gi != self.fp_cg)) || (tQ != self.fp_tq)) {
		self.fp_slice = 1.0;
		self.fp_cf = fi;
		self.fp_cq = qi;
		self.fp_cg = gi;
		self.fp_tq = tQ;
		df = ((self.fp_nf > 1.0) ? ((self.fp_nq * self.fp_ng) * 6.0) : 0.0);
		dq = ((self.fp_nq > 1.0) ? (self.fp_ng * 6.0) : 0.0);
		dg = ((self.fp_ng > 1.0) ? 6.0 : 0.0);
		p0 = (self.fp_data + (((((fi * self.fp_nq) + qi) * self.fp_ng) + gi) * 6.0));
		p1 = (p0 + df);
		p2 = (p0 + dq);
		p3 = (p1 + dq);
		p4 = (p0 + dg);
		p5 = (p1 + dg);
		p6 = (p2 + dg);
		p7 = (p3 + dg);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		if (self.fp_nq > 1.0) {
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
		}
		self.fp_a0 = a;
		self.fp_b0 = (b - a);
		if (self.fp_ng > 1.0) {
			c = m (p4 + 0.0);
			D = m (p5 + 0.0);
			if (self.fp_nq > 1.0) {
				c += (tQ * (m (p6 + 0.0) - c));
				D += (tQ * (m (p7 + 0.0) - D));
			}
			self.fp_c0 = (c - a);
			self.fp_d0 = (((D - c) - b) + a);
		}
		a = m (p0 + 1.0);
		b = m (p1 + 1.0);
		if (self.fp_nq > 1.0) {
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
		}
		self.fp_a1 = a;
		self.fp_b1 = (b - a);
		if (self.fp_ng > 1.0) {
			c = m (p4 + 1.0);
			D = m (p5 + 1.0);
			if (self.fp_nq > 1.0) {
				c += (tQ * (m (p6 + 1.0) - c));
				D += (tQ * (m (p7 + 1.0) - D));
			}
			self.fp_c1 = (c - a);
			self.fp_d1 = (((D - c) - b) + a);
		}
		a = m (p0 + 2.0);
		b = m (p1 + 2.0);
		if (self.fp_nq > 1.0) {
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
		}
		self.fp_a2 = a;
		self.fp_b2 = (b - a);
		if (self.fp_ng > 1.0) {
			c = m (p4 + 2.0);
			D = m (p5 + 2.0);
			if (self.fp_nq > 1.0) {
				c += (tQ * (m (p6 + 2.0) - c));
				D += (tQ * (m (p7 + 2.0) - D));
			}
			self.fp_c2 = (c - a);
			self.fp_d2 = (((D - c) - b) + a);
		}
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		if (self.fp_nq > 1.0) {
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
		}
		self.fp_a3 = a;
		self.fp_b3 = (b - a);
		if (self.fp_ng > 1.0) {
			c = m (p4 + 3.0);
			D = m (p5 + 3.0);
			if (self.fp_nq > 1.0) {
				c += (tQ * (m (p6 + 3.0) - c));
				D += (tQ * (m (p7 + 3.0) - D));
			}
			self.fp_c3 = (c - a);
			self.fp_d3 = (((D - c) - b) + a);
		}
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		if (self.fp_nq > 1.0) {
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
		}
		self.fp_a4 = a;
		self.fp_b4 = (b - a);
		if (self.fp_ng > 1.0) {
			c = m (p4 + 4.0);
			D = m (p5 + 4.0);
			if (self.fp_nq > 1.0) {
				c += (tQ * (m (p6 + 4.0) - c));
				D += (tQ * (m (p7 + 4.0) - D));
			}
			self.fp_c4 = (c - a);
			self.fp_d4 = (((D - c) - b) + a);
		}
		a = m (p0 + 5.0);
		b = m (p1 + 5.0);
		if (self.fp_nq > 1.0) {
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
		}
		self.fp_a5 = a;
		self.fp_b5 = (b - a);
		if (self.fp_ng > 1.0) {
			c = m (p4 + 5.0);
			D = m (p5 + 5.0);
			if (self.fp_nq > 1.0) {
				c += (tQ * (m (p6 + 5.0) - c));
				D += (tQ * (m (p7 + 5.0) - D));
			}
			self.fp_c5 = (c - a);
			self.fp_d5 = (((D - c) - b) + a);
		}
	}
	if (self.fp_ng > 1.0) {
		self.v0 = ((self.fp_a0 + (tf * self.fp_b0)) + (tg * (self.fp_c0 + (tf * self.fp_d0))));
		self.v1 = ((self.fp_a1 + (tf * self.fp_b1)) + (tg * (self.fp_c1 + (tf * self.fp_d1))));
		self.v2 = ((self.fp_a2 + (tf * self.fp_b2)) + (tg * (self.fp_c2 + (tf * self.fp_d2))));
		self.v3 = ((self.fp_a3 + (tf * self.fp_b3)) + (tg * (self.fp_c3 + (tf * self.fp_d3))));
		self.v4 = ((self.fp_a4 + (tf * self.fp_b4)) + (tg * (self.fp_c4 + (tf * self.fp_d4))));
		return self.v5 = ((self.fp_a5 + (tf * self.fp_b5)) + (tg * (self.fp_c5 + (tf * self.fp_d5))));
	}
	self.v0 = (self.fp_a0 + (tf * self.fp_b0));
	self.v1 = (self.fp_a1 + (tf * self.fp_b1));
	self.v2 = (self.fp_a2 + (tf * self.fp_b2));
	self.v3 = (self.fp_a3 + (tf * self.fp_b3));
	self.v4 = (self.fp_a4 + (tf * self.fp_b4));
	return self.v5 = (self.fp_a5 + (tf * self.fp_b5));
}

template <class S> double fp_bind (S& self, double ax, double iv, double count)
{
	self.axis = ax;
	self.inverse = iv;
	self.n = count;
	self.valid = 0.0;
	return self.cell = 0.0;
}

template <class S> double fp_coordinate (S& self, double x)
{
	if (self.n < 2.0) {
		return self.cell = (self.mix = 0.0);
	}
	if ((!yes (self.valid) || ((x < self.lo) && (self.cell > 0.0))) || ((x >= self.hi) && ((self.cell + 2.0) < self.n))) {
		for (int t_43 = LOOPS; t_43 > 0; --t_43) {
			if (!(((self.cell + 2.0) < self.n) && (x >= m (self.axis + (self.cell + 1.0))))) { break; }
			self.cell += 1.0;
		}
		for (int t_44 = LOOPS; t_44 > 0; --t_44) {
			if (!((self.cell > 0.0) && (x < m (self.axis + self.cell)))) { break; }
			self.cell -= 1.0;
		}
		self.lo = m (self.axis + self.cell);
		self.hi = m (self.axis + (self.cell + 1.0));
		self.inv = m (self.inverse + self.cell);
		self.valid = 1.0;
	}
	return self.mix = least (most (((x - self.lo) * self.inv), 0.0), 1.0);
}

template <class S> double rq_7_2 (S& self, double base, double fc, double Q, double g)
{
	double br_cp = 0, br_cz = 0, br_d = 0, br_e = 0, br_field = 0, br_index = 0, br_nr = 0, br_r = 0, br_t = 0, br_u = 0, de_R = 0, de_S = 0, de_iv = 0, de_nd = 0, de_nn = 0, de_ns = 0, de_t = 0, le_R = 0, le_b1 = 0, le_b2 = 0, le_delta = 0, le_ratio = 0, le_t = 0, le_w = 0, le_z = 0, ocp = 0, ocz = 0, od = 0, onr = 0, ou = 0, pr_a1 = 0, pr_a2 = 0, pr_an = 0, pr_delta = 0, pr_dr = 0, pr_fa = 0, pr_iv = 0, pr_n = 0, pr_qa = 0, pr_v = 0, pr_w = 0, pr_x = 0, pr_xx = 0, pr_z = 0, up_field = 0, up_gap = 0, up_index = 0;
	if ((!yes (self.pc_ready) || (self.pc_g != g)) || (self.pc_kind != 7.0)) {
		self.pc_g = g;
		self.pc_kind = 7.0;
		self.pc_h = (((7.0 == 4.0) || (7.0 == 7.0)) ? exp ((g * 0.02878231366242557)) : 1.0);
		self.pc_a = (self.pc_h * self.pc_h);
		self.pc_gain = (self.pc_a * self.pc_a);
	}
	if (!yes (self.pc_ready) || (self.pc_q != Q)) {
		self.pc_q = Q;
		self.piq = (1.0 / Q);
	}
	self.pc_ready = 1.0;
	self.ph = self.pc_h;
	self.pa = self.pc_a;
	self.pg = self.pc_gain;
	pr_fa = ((7.0 == 4.0) ? (fc / ((2.0 == 1.0) ? self.pa : self.ph)) : fc);
	pr_w = (6.283185307179586 * pr_fa);
	if (2.0 == 1.0) {
		pr_a1 = (-exp ((-pr_w)));
		pr_a2 = 0.0;
	} else {
		pr_z = (0.5 * (self.piq / ((7.0 == 7.0) ? self.pa : 1.0)));
		pr_delta = ((pr_z * pr_z) - 1.0);
		fr_shape (self.pole, pr_w, pr_z, sqrt (fabs (pr_delta)), ((pr_delta >= 0.0) ? 1.0 : 0.0));
		pr_a1 = self.pole.p1;
		pr_a2 = self.pole.p2;
	}
	self.papdc = ((1.0 + pr_a1) + pr_a2);
	self.papd = (1.0 - pr_a2);
	pr_an = ((1.0 - pr_a1) + pr_a2);
	pr_iv = (1.0 / pr_an);
	self.pu = (self.papdc * pr_iv);
	self.pd = ((2.0 == 1.0) ? 1.0 : (self.papd * pr_iv));
	pr_x = (2.0 * fc);
	pr_xx = (pr_x * pr_x);
	self.pdc = ((7.0 == 4.0) ? self.pg : (((7.0 == 0.0) || (7.0 == 5.0)) ? 0.0 : 1.0));
	if (2.0 == 1.0) {
		self.pny = ((7.0 == 4.0) ? sqrt (((((self.pg * self.pg) * pr_xx) + self.pg) / (pr_xx + self.pg))) : (((7.0 == 1.0) ? pr_x : 1.0) / sqrt ((1.0 + pr_xx))));
	} else {
		pr_v = (pr_x * self.piq);
		pr_dr = (pr_xx - 1.0);
		if (7.0 == 4.0) {
			pr_n = ((self.pg * pr_xx) - self.pa);
			pr_dr = (pr_xx - self.pa);
			self.pny = sqrt ((((pr_n * pr_n) + (((self.pa * self.pg) * pr_v) * pr_v)) / ((pr_dr * pr_dr) + ((self.pa * pr_v) * pr_v))));
		} else if (7.0 == 7.0) {
			self.pny = sqrt ((((pr_dr * pr_dr) + ((self.pg * pr_v) * pr_v)) / ((pr_dr * pr_dr) + (pr_v * (pr_v / self.pg)))));
		} else {
			self.pny = (((7.0 == 1.0) ? pr_xx : ((7.0 == 0.0) ? 1.0 : ((7.0 == 5.0) ? pr_v : fabs (pr_dr)))) / sqrt (((pr_dr * pr_dr) + (pr_v * pr_v))));
		}
	}
	if (fc <= 0.495) {
		if (2.0 == 1.0) {
			if (7.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (7.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (7.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((7.0 == 0.0) || (7.0 == 6.0)) ? 0.0 : (((7.0 == 1.0) || (7.0 == 5.0)) ? ((((7.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((7.0 == 4.0) || (7.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((7.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((7.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((7.0 == 4.0) || (7.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (7.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		de_S = ((1.0 + self.lp) / (1.0 + self.lz));
		de_R = ((1.0 - self.lp) / ((1.0 - self.lz) * de_S));
		de_ns = (self.pdc * self.lu);
		de_nn = (self.pny * de_R);
		de_nd = ((self.ld * self.ln) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (self.lu + 1.0));
			self.ma1 = ((self.lu - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((self.lu + 1.0) + (2.0 * self.ld)));
			self.ma1 = ((2.0 * (self.lu - 1.0)) * de_iv);
			self.ma2 = ((self.lu + (1.0 - (2.0 * self.ld))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * self.lz);
		self.ca1 = self.lp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	if (fc < 0.499) {
		if (2.0 == 1.0) {
			if (7.0 == 1.0) {
				fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else if (7.0 == 0.0) {
				fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
			} else {
				fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
			}
		} else if (7.0 == 1.0) {
			fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 0.0) {
			fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 5.0) {
			fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 6.0) {
			fl_lookup_6 (self, base, most (fc, 0.0010000000474974513), Q, g);
		} else if (7.0 == 4.0) {
			jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
		} else {
			jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
		}
		self.lu = (self.pu * self.v0);
		self.ld = ((2.0 == 1.0) ? 1.0 : (self.pd * self.v1));
		self.lp = self.v4;
		self.lz = self.v5;
		self.ln = ((2.0 == 1.0) ? 1.0 : (((7.0 == 0.0) || (7.0 == 6.0)) ? 0.0 : (((7.0 == 1.0) || (7.0 == 5.0)) ? ((((7.0 == 5.0) ? 0.5 : 1.0) * self.pny) * (self.v3 / self.ld)) : 0.0)));
		if ((2.0 == 2.0) && ((7.0 == 4.0) || (7.0 == 7.0))) {
			le_w = ((6.283185307179586 * fc) * ((7.0 == 4.0) ? self.ph : 1.0));
			le_z = ((0.5 * self.piq) * ((7.0 == 7.0) ? self.pa : 1.0));
			le_delta = ((le_z * le_z) - 1.0);
			fr_shape (self.zero, le_w, le_z, sqrt (fabs (le_delta)), ((le_delta >= 0.0) ? 1.0 : 0.0));
			le_b1 = self.zero.p1;
			le_b2 = self.zero.p2;
			self.ln = (((self.papdc * self.pdc) * (1.0 - le_b2)) * (self.v3 / ((((1.0 + le_b1) + le_b2) * self.papd) * self.v1)));
		}
		if (((7.0 == 4.0) || (7.0 == 7.0)) && (g == 0.0)) {
			self.lz = self.lp;
			self.ln = 1.0;
		}
		if (7.0 == 6.0) {
			le_R = ((1.0 - self.lp) * ((1.0 + self.lz) / ((1.0 - self.lz) * (1.0 + self.lp))));
			le_t = tan ((3.141592653589793 * (0.5 - fc)));
			self.lu = (self.pny * (le_R / (le_t * le_t)));
		}
		up_index = ((2.0 == 1.0) ? ((7.0 == 1.0) ? 0.0 : ((7.0 == 0.0) ? 1.0 : 2.0)) : ((7.0 == 1.0) ? 3.0 : ((7.0 == 0.0) ? 4.0 : ((7.0 == 5.0) ? 5.0 : ((7.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((7.0 == 4.0) ? 9.0 : 10.0))))));
		up_field = (((7.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
		rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
		self.ru = self.v0;
		self.rd = self.v1;
		self.rn = self.v2;
		self.rp = self.v3;
		self.rz = self.v4;
		if ((7.0 == 6.0) && (fc != 0.5)) {
			up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
			self.rp = log (up_gap);
		}
		if (7.0 == 6.0) {
			self.ru += log (self.v5);
		}
		br_r = ((fc - 0.495) * 250.0);
		br_t = ((br_r * br_r) * (3.0 - (2.0 * br_r)));
		br_e = ((4.0 * br_t) * (1.0 - br_t));
		br_index = ((2.0 == 1.0) ? ((7.0 == 1.0) ? 0.0 : ((7.0 == 0.0) ? 1.0 : 2.0)) : ((7.0 == 1.0) ? 3.0 : ((7.0 == 0.0) ? 4.0 : ((7.0 == 5.0) ? 5.0 : ((7.0 == 6.0) ? 6.0 : ((7.0 == 4.0) ? 7.0 : 8.0))))));
		br_field = ((7.0 == 6.0) ? log ((0.5 - fc)) : fc);
		rrb_lookup (self, (base + 65536.0), br_index, br_field, Q, g);
		br_u = (self.pu * exp (((((1.0 - br_t) * log ((self.lu / self.pu))) + (br_t * self.ru)) + (br_e * self.v0))));
		br_d = ((2.0 == 1.0) ? 1.0 : (self.pd * exp (((((1.0 - br_t) * log ((self.ld / self.pd))) + (br_t * self.rd)) + (br_e * self.v1)))));
		br_nr = (((7.0 == 0.0) || (7.0 == 6.0)) ? 0.0 : ((2.0 == 1.0) ? 1.0 : exp (((((1.0 - br_t) * log (most (self.ln, 1e-30))) + (br_t * self.rn)) + (br_e * self.v2)))));
		br_cp = (1.0 - exp ((((1.0 - br_t) * log ((1.0 - self.lp))) + (br_t * self.rp))));
		br_cz = (1.0 - exp (((((1.0 - br_t) * log ((1.0 - self.lz))) + (br_t * self.rz)) + (br_e * self.v3))));
		de_S = ((1.0 + br_cp) / (1.0 + br_cz));
		de_R = ((1.0 - br_cp) / ((1.0 - br_cz) * de_S));
		de_ns = (self.pdc * br_u);
		de_nn = (self.pny * de_R);
		de_nd = ((br_d * br_nr) * de_R);
		if (0.0 > 0.0) {
			de_t = tan ((3.141592653589793 * (0.5 - fc)));
			de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
		}
		if (2.0 == 1.0) {
			de_iv = (1.0 / (br_u + 1.0));
			self.ma1 = ((br_u - 1.0) * de_iv);
			self.ma2 = 0.0;
			self.m0 = ((de_ns + de_nn) * de_iv);
			self.m1 = ((de_ns - de_nn) * de_iv);
			self.m2 = 0.0;
		} else {
			de_iv = (1.0 / ((br_u + 1.0) + (2.0 * br_d)));
			self.ma1 = ((2.0 * (br_u - 1.0)) * de_iv);
			self.ma2 = ((br_u + (1.0 - (2.0 * br_d))) * de_iv);
			self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
			self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
			self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
		}
		self.c0 = de_S;
		self.c1 = (de_S * br_cz);
		self.ca1 = br_cp;
		self.c2 = (self.ca2 = 0.0);
		return self.used = 2.0;
	}
	up_index = ((2.0 == 1.0) ? ((7.0 == 1.0) ? 0.0 : ((7.0 == 0.0) ? 1.0 : 2.0)) : ((7.0 == 1.0) ? 3.0 : ((7.0 == 0.0) ? 4.0 : ((7.0 == 5.0) ? 5.0 : ((7.0 == 6.0) ? ((fc < 0.5) ? 6.0 : ((fc > 0.5) ? 7.0 : 8.0)) : ((7.0 == 4.0) ? 9.0 : 10.0))))));
	up_field = (((7.0 == 6.0) && (fc != 0.5)) ? log (fabs ((fc - 0.5))) : ((up_index == 9.0) ? (fc / self.pc_h) : fc));
	rr_lookup (self, (base + 32768.0), up_index, up_field, Q, g);
	self.ru = self.v0;
	self.rd = self.v1;
	self.rn = self.v2;
	self.rp = self.v3;
	self.rz = self.v4;
	if ((7.0 == 6.0) && (fc != 0.5)) {
		up_gap = least (most ((self.v3 * fabs ((fc - 0.5))), 1e-08), 1.0);
		self.rp = log (up_gap);
	}
	if (7.0 == 6.0) {
		self.ru += log (self.v5);
	}
	ou = (self.pu * exp (self.ru));
	od = (self.pd * exp (self.rd));
	onr = exp (self.rn);
	ocp = (1.0 - exp (self.rp));
	ocz = (1.0 - exp (self.rz));
	de_S = ((1.0 + ocp) / (1.0 + ocz));
	de_R = ((1.0 - ocp) / ((1.0 - ocz) * de_S));
	de_ns = (self.pdc * ou);
	de_nn = (self.pny * de_R);
	de_nd = ((od * onr) * de_R);
	if (0.0 > 0.0) {
		de_t = tan ((3.141592653589793 * (0.5 - fc)));
		de_nn += (0.0 * (((de_ns * de_t) * de_t) - de_nn));
	}
	if (2.0 == 1.0) {
		de_iv = (1.0 / (ou + 1.0));
		self.ma1 = ((ou - 1.0) * de_iv);
		self.ma2 = 0.0;
		self.m0 = ((de_ns + de_nn) * de_iv);
		self.m1 = ((de_ns - de_nn) * de_iv);
		self.m2 = 0.0;
	} else {
		de_iv = (1.0 / ((ou + 1.0) + (2.0 * od)));
		self.ma1 = ((2.0 * (ou - 1.0)) * de_iv);
		self.ma2 = ((ou + (1.0 - (2.0 * od))) * de_iv);
		self.m0 = (((de_ns + de_nn) + (2.0 * de_nd)) * de_iv);
		self.m1 = ((2.0 * (de_ns - de_nn)) * de_iv);
		self.m2 = ((de_ns + (de_nn - (2.0 * de_nd))) * de_iv);
	}
	self.c0 = de_S;
	self.c1 = (de_S * ocz);
	self.ca1 = ocp;
	self.c2 = (self.ca2 = 0.0);
	return self.used = 2.0;
}

template <class S> double rc_0_1 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 0.0)) {
		self.rc_g = g;
		self.rc_k = 0.0;
		self.ph = 1.0;
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / 1.0);
	a1 = (-exp ((-wp)));
	a2 = 0.0;
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	self.pny = (1.0 / sqrt ((1.0 + xx)));
	fl_lookup_1 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = 0.0;
	cp = self.v4;
	cz = self.v5;
	ns = 0.0;
	nd = 0.0;
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((u - ny) * t);
	self.ma2 = 0.0;
	self.m0 = ((ns + nn) * t);
	self.m1 = ((ns - nn) * t);
	return self.m2 = 0.0;
}

template <class S> double rc_1_1 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 1.0)) {
		self.rc_g = g;
		self.rc_k = 1.0;
		self.ph = 1.0;
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / 1.0);
	a1 = (-exp ((-wp)));
	a2 = 0.0;
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	self.pny = (x / sqrt ((1.0 + xx)));
	fl_lookup_0 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = 0.0;
	cp = self.v4;
	cz = self.v5;
	ns = u;
	nd = 0.0;
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((u - ny) * t);
	self.ma2 = 0.0;
	self.m0 = ((ns + nn) * t);
	self.m1 = ((ns - nn) * t);
	return self.m2 = 0.0;
}

template <class S> double rc_4_1 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 4.0)) {
		self.rc_g = g;
		self.rc_k = 4.0;
		self.ph = exp ((g * 0.02878231366242557));
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / self.pa);
	a1 = (-exp ((-wp)));
	a2 = 0.0;
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	self.pny = sqrt (((((self.pg * self.pg) * xx) + self.pg) / (xx + self.pg)));
	fl_lookup_2 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = 0.0;
	cp = self.v4;
	cz = self.v5;
	ns = (self.pg * u);
	nd = 0.0;
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((u - ny) * t);
	self.ma2 = 0.0;
	self.m0 = ((ns + nn) * t);
	self.m1 = ((ns - nn) * t);
	return self.m2 = 0.0;
}

template <class S> double rc_0_2 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 0.0)) {
		self.rc_g = g;
		self.rc_k = 0.0;
		self.ph = 1.0;
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	if (!yes (self.rc_ready) || (self.rc_q != Q)) {
		self.rc_q = Q;
		self.piq = (1.0 / Q);
	}
	if ((!yes (self.rc_ready) || (self.rc_zq != Q)) || (self.rc_zg != 0.0)) {
		self.rc_zq = Q;
		self.rc_zg = 0.0;
		self.zs = (0.5 * (self.piq / 1.0));
		zz = ((self.zs * self.zs) - 1.0);
		self.zr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zt = sqrt (fabs (zz));
		self.zb = ((0.5 * self.piq) * 1.0);
		zz = ((self.zb * self.zb) - 1.0);
		self.zbr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zbt = sqrt (fabs (zz));
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / 1.0);
	if (yes (self.zr)) {
		r = exp ((wp * ((-self.zs) + self.zt)));
		t = exp ((wp * ((-self.zs) - self.zt)));
		a1 = ((-r) - t);
		a2 = (r * t);
	} else {
		r = exp (((-wp) * self.zs));
		a1 = (((-2.0) * r) * cos (least ((wp * self.zt), 3.141592653589793)));
		a2 = (r * r);
	}
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	v = (x * self.piq);
	dr = (xx - 1.0);
	self.pny = (1.0 / sqrt (((dr * dr) + (v * v))));
	fl_lookup_4 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = (dm * self.v1);
	cp = self.v4;
	cz = self.v5;
	ns = 0.0;
	nd = 0.0;
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - ny)) * t);
	self.ma2 = ((u + (ny - (2.0 * D))) * t);
	self.m0 = (((ns + nn) + (2.0 * nd)) * t);
	self.m1 = ((2.0 * (ns - nn)) * t);
	return self.m2 = ((ns + (nn - (2.0 * nd))) * t);
}

template <class S> double rc_1_2 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 1.0)) {
		self.rc_g = g;
		self.rc_k = 1.0;
		self.ph = 1.0;
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	if (!yes (self.rc_ready) || (self.rc_q != Q)) {
		self.rc_q = Q;
		self.piq = (1.0 / Q);
	}
	if ((!yes (self.rc_ready) || (self.rc_zq != Q)) || (self.rc_zg != 0.0)) {
		self.rc_zq = Q;
		self.rc_zg = 0.0;
		self.zs = (0.5 * (self.piq / 1.0));
		zz = ((self.zs * self.zs) - 1.0);
		self.zr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zt = sqrt (fabs (zz));
		self.zb = ((0.5 * self.piq) * 1.0);
		zz = ((self.zb * self.zb) - 1.0);
		self.zbr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zbt = sqrt (fabs (zz));
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / 1.0);
	if (yes (self.zr)) {
		r = exp ((wp * ((-self.zs) + self.zt)));
		t = exp ((wp * ((-self.zs) - self.zt)));
		a1 = ((-r) - t);
		a2 = (r * t);
	} else {
		r = exp (((-wp) * self.zs));
		a1 = (((-2.0) * r) * cos (least ((wp * self.zt), 3.141592653589793)));
		a2 = (r * r);
	}
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	v = (x * self.piq);
	dr = (xx - 1.0);
	self.pny = (xx / sqrt (((dr * dr) + (v * v))));
	fl_lookup_3 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = (dm * self.v1);
	cp = self.v4;
	cz = self.v5;
	ns = u;
	nd = ((self.pny * self.v3) * ny);
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - ny)) * t);
	self.ma2 = ((u + (ny - (2.0 * D))) * t);
	self.m0 = (((ns + nn) + (2.0 * nd)) * t);
	self.m1 = ((2.0 * (ns - nn)) * t);
	return self.m2 = ((ns + (nn - (2.0 * nd))) * t);
}

template <class S> double rc_4_2 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 4.0)) {
		self.rc_g = g;
		self.rc_k = 4.0;
		self.ph = exp ((g * 0.02878231366242557));
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	if (!yes (self.rc_ready) || (self.rc_q != Q)) {
		self.rc_q = Q;
		self.piq = (1.0 / Q);
	}
	if ((!yes (self.rc_ready) || (self.rc_zq != Q)) || (self.rc_zg != 0.0)) {
		self.rc_zq = Q;
		self.rc_zg = 0.0;
		self.zs = (0.5 * (self.piq / 1.0));
		zz = ((self.zs * self.zs) - 1.0);
		self.zr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zt = sqrt (fabs (zz));
		self.zb = ((0.5 * self.piq) * 1.0);
		zz = ((self.zb * self.zb) - 1.0);
		self.zbr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zbt = sqrt (fabs (zz));
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / self.ph);
	if (yes (self.zr)) {
		r = exp ((wp * ((-self.zs) + self.zt)));
		t = exp ((wp * ((-self.zs) - self.zt)));
		a1 = ((-r) - t);
		a2 = (r * t);
	} else {
		r = exp (((-wp) * self.zs));
		a1 = (((-2.0) * r) * cos (least ((wp * self.zt), 3.141592653589793)));
		a2 = (r * r);
	}
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	v = (x * self.piq);
	dr = (xx - 1.0);
	n = ((self.pg * xx) - self.pa);
	dr = (xx - self.pa);
	self.pny = sqrt ((((n * n) + (((self.pa * self.pg) * v) * v)) / ((dr * dr) + ((self.pa * v) * v))));
	jo_lookup_7 (self, base, most ((fc * self.ph), 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = (dm * self.v1);
	cp = self.v4;
	cz = self.v5;
	ns = (self.pg * u);
	wp = (w * self.ph);
	if (yes (self.zbr)) {
		r = exp ((wp * ((-self.zb) + self.zbt)));
		t = exp ((wp * ((-self.zb) - self.zbt)));
		b1 = ((-r) - t);
		b2 = (r * t);
	} else {
		r = exp (((-wp) * self.zb));
		b1 = (((-2.0) * r) * cos (least ((wp * self.zbt), 3.141592653589793)));
		b2 = (r * r);
	}
	nd = (((dc * self.pg) * (1.0 - b2)) * (self.v3 / ((1.0 + b1) + b2)));
	if (g == 0.0) {
		cz = cp;
		nd = D;
	}
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - ny)) * t);
	self.ma2 = ((u + (ny - (2.0 * D))) * t);
	self.m0 = (((ns + nn) + (2.0 * nd)) * t);
	self.m1 = ((2.0 * (ns - nn)) * t);
	return self.m2 = ((ns + (nn - (2.0 * nd))) * t);
}

template <class S> double rc_5_2 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 5.0)) {
		self.rc_g = g;
		self.rc_k = 5.0;
		self.ph = 1.0;
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	if (!yes (self.rc_ready) || (self.rc_q != Q)) {
		self.rc_q = Q;
		self.piq = (1.0 / Q);
	}
	if ((!yes (self.rc_ready) || (self.rc_zq != Q)) || (self.rc_zg != 0.0)) {
		self.rc_zq = Q;
		self.rc_zg = 0.0;
		self.zs = (0.5 * (self.piq / 1.0));
		zz = ((self.zs * self.zs) - 1.0);
		self.zr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zt = sqrt (fabs (zz));
		self.zb = ((0.5 * self.piq) * 1.0);
		zz = ((self.zb * self.zb) - 1.0);
		self.zbr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zbt = sqrt (fabs (zz));
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / 1.0);
	if (yes (self.zr)) {
		r = exp ((wp * ((-self.zs) + self.zt)));
		t = exp ((wp * ((-self.zs) - self.zt)));
		a1 = ((-r) - t);
		a2 = (r * t);
	} else {
		r = exp (((-wp) * self.zs));
		a1 = (((-2.0) * r) * cos (least ((wp * self.zt), 3.141592653589793)));
		a2 = (r * r);
	}
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	v = (x * self.piq);
	dr = (xx - 1.0);
	self.pny = (v / sqrt (((dr * dr) + (v * v))));
	fl_lookup_5 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = (dm * self.v1);
	cp = self.v4;
	cz = self.v5;
	ns = 0.0;
	nd = (((0.5 * self.pny) * self.v3) * ny);
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - ny)) * t);
	self.ma2 = ((u + (ny - (2.0 * D))) * t);
	self.m0 = (((ns + nn) + (2.0 * nd)) * t);
	self.m1 = ((2.0 * (ns - nn)) * t);
	return self.m2 = ((ns + (nn - (2.0 * nd))) * t);
}

template <class S> double rc_7_2 (S& self, double base, double fc, double Q, double g)
{
	double w = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, t = 0, dc = 0, ny = 0, dm = 0, x = 0, xx = 0, v = 0, dr = 0, n = 0, u = 0, D = 0, ns = 0, nn = 0, nd = 0, cp = 0, cz = 0, zz = 0;
	if ((!yes (self.rc_ready) || (self.rc_g != g)) || (self.rc_k != 7.0)) {
		self.rc_g = g;
		self.rc_k = 7.0;
		self.ph = exp ((g * 0.02878231366242557));
		self.pa = (self.ph * self.ph);
		self.pg = (self.pa * self.pa);
	}
	if (!yes (self.rc_ready) || (self.rc_q != Q)) {
		self.rc_q = Q;
		self.piq = (1.0 / Q);
	}
	if ((!yes (self.rc_ready) || (self.rc_zq != Q)) || (self.rc_zg != g)) {
		self.rc_zq = Q;
		self.rc_zg = g;
		self.zs = (0.5 * (self.piq / self.pa));
		zz = ((self.zs * self.zs) - 1.0);
		self.zr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zt = sqrt (fabs (zz));
		self.zb = ((0.5 * self.piq) * self.pa);
		zz = ((self.zb * self.zb) - 1.0);
		self.zbr = ((zz >= 0.0) ? 1.0 : 0.0);
		self.zbt = sqrt (fabs (zz));
	}
	self.rc_ready = 1.0;
	w = (6.283185307179586 * fc);
	wp = (w / 1.0);
	if (yes (self.zr)) {
		r = exp ((wp * ((-self.zs) + self.zt)));
		t = exp ((wp * ((-self.zs) - self.zt)));
		a1 = ((-r) - t);
		a2 = (r * t);
	} else {
		r = exp (((-wp) * self.zs));
		a1 = (((-2.0) * r) * cos (least ((wp * self.zt), 3.141592653589793)));
		a2 = (r * r);
	}
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	x = (2.0 * fc);
	xx = (x * x);
	v = (x * self.piq);
	dr = (xx - 1.0);
	self.pny = sqrt ((((dr * dr) + ((self.pg * v) * v)) / ((dr * dr) + (v * (v / self.pg)))));
	jo_lookup_8 (self, base, most (fc, 0.0010000000474974513), Q, g);
	u = (dc * self.v0);
	D = (dm * self.v1);
	cp = self.v4;
	cz = self.v5;
	ns = u;
	wp = (w * 1.0);
	if (yes (self.zbr)) {
		r = exp ((wp * ((-self.zb) + self.zbt)));
		t = exp ((wp * ((-self.zb) - self.zbt)));
		b1 = ((-r) - t);
		b2 = (r * t);
	} else {
		r = exp (((-wp) * self.zb));
		b1 = (((-2.0) * r) * cos (least ((wp * self.zbt), 3.141592653589793)));
		b2 = (r * r);
	}
	nd = (((dc * 1.0) * (1.0 - b2)) * (self.v3 / ((1.0 + b1) + b2)));
	if (g == 0.0) {
		cz = cp;
		nd = D;
	}
	self.c0 = ((1.0 + cp) / (1.0 + cz));
	self.c1 = (self.c0 * cz);
	self.ca1 = cp;
	self.c2 = (self.ca2 = 0.0);
	self.used = 2.0;
	r = ((1.0 - cp) / ((1.0 - cz) * self.c0));
	nn = ((self.pny * ny) * r);
	nd *= r;
	t = (1.0 / ((u + ny) + (2.0 * D)));
	self.ma1 = ((2.0 * (u - ny)) * t);
	self.ma2 = ((u + (ny - (2.0 * D))) * t);
	self.m0 = (((ns + nn) + (2.0 * nd)) * t);
	self.m1 = ((2.0 * (ns - nn)) * t);
	return self.m2 = ((ns + (nn - (2.0 * nd))) * t);
}

template <class S, class O0> double cx_0_1 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double nf = 0, nq = 0, ng = 0, z = 0, v = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, lv0 = 0, lv1 = 0, lp = 0, lz = 0, nl = 0, u = 0, D = 0, nd = 0, nr = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = 1.0;
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
		if ((fc > 0.495) && (fc < 0.499)) {
			z = ((fc - 0.495) * 250.0);
			self.cx_t = ((z * z) * (3.0 - (2.0 * z)));
			self.cx_e = ((4.0 * self.cx_t) * (1.0 - self.cx_t));
		}
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
		self.cx_dr = (self.cx_xx - 1.0);
		self.cx_drr = (self.cx_dr * self.cx_dr);
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w / 1.0);
	a1 = (-exp ((-wp)));
	a2 = 0.0;
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	pny = (1.0 / sqrt ((1.0 + self.cx_xx)));
	if (fc < 0.499) {
		cl_1 (self.cx_lut_left, base, most (fc, 0.0010000000474974513), self.cx_logq, g);
		lv0 = self.cx_lut_left.v0;
		lp = self.cx_lut_left.v4;
		lz = self.cx_lut_left.v5;
		lv1 = 0.0;
		nl = 0.0;
		if (fc <= 0.495) {
			u = (dc * lv0);
			D = 0.0;
			nd = 0.0;
			cp = lp;
			cz = lz;
		} else {
			cu_1 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
			cb_1 (self.cx_lut_bridge, (base + 65536.0), fc, self.cx_logq, g);
			u = (dc * exp (((((1.0 - self.cx_t) * log (lv0)) + (self.cx_t * self.cx_lut_upper.v0)) + (self.cx_e * self.cx_lut_bridge.v0))));
			D = (nd = 0.0);
			cp = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lp))) + (self.cx_t * self.cx_lut_upper.v3))));
			cz = (1.0 - exp (((((1.0 - self.cx_t) * log ((1.0 - lz))) + (self.cx_t * self.cx_lut_upper.v4)) + (self.cx_e * self.cx_lut_bridge.v3))));
		}
	} else {
		cu_1 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
		u = (dc * exp (self.cx_lut_upper.v0));
		D = (nd = 0.0);
		cp = (1.0 - exp (self.cx_lut_upper.v3));
		cz = (1.0 - exp (self.cx_lut_upper.v4));
	}
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = 0.0;
	nn = ((pny * ny) * r);
	nd *= r;
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = ((ns + nn) * inv);
	self.mc_gain = 0.0;
	self.mc_first = 1.0;
	self.mc_prepared = 1.0;
	out_o.mp = ((2.0 * u) * inv);
	out_o.mr = (out_o.mq = (out_o.mo1 = 0.0));
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cl_1 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 1.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 1.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 491.0), (base + 510.0), 17.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	gi = (tg = 0.0);
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 718.0) + (((((fi * 1.0) + qi) * 1.0) + gi) * 6.0));
		p1 = (p0 + 6.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		self.a4 = a;
		self.b4 = (b - a);
		a = m (p0 + 5.0);
		b = m (p1 + 5.0);
		self.a5 = a;
		self.b5 = (b - a);
	}
	self.v0 = (self.a0 + (tf * self.b0));
	self.v4 = (self.a4 + (tf * self.b4));
	return self.v5 = (self.a5 + (tf * self.b5));
}

template <class S> double cu_1 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 1.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 1.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 239.0), (base + 257.0), 16.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	gi = (tg = 0.0);
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 272.0) + (((((fi * 1.0) + qi) * 1.0) + gi) * 6.0));
		p1 = (p0 + 6.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		self.a3 = a;
		self.b3 = (b - a);
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		self.a4 = a;
		self.b4 = (b - a);
	}
	self.v0 = (self.a0 + (tf * self.b0));
	self.v3 = (self.a3 + (tf * self.b3));
	return self.v4 = (self.a4 + (tf * self.b4));
}

template <class S> double cb_1 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 1.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 1.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 181.0), (base + 193.0), 10.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	gi = (tg = 0.0);
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 202.0) + (((((fi * 1.0) + qi) * 1.0) + gi) * 6.0));
		p1 = (p0 + 6.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		self.a3 = a;
		self.b3 = (b - a);
	}
	self.v0 = (self.a0 + (tf * self.b0));
	return self.v3 = (self.a3 + (tf * self.b3));
}

template <class S, class O0> double cx_1_1 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double nf = 0, nq = 0, ng = 0, z = 0, v = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, lv0 = 0, lv1 = 0, lp = 0, lz = 0, nl = 0, u = 0, D = 0, nd = 0, nr = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = 1.0;
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
		if ((fc > 0.495) && (fc < 0.499)) {
			z = ((fc - 0.495) * 250.0);
			self.cx_t = ((z * z) * (3.0 - (2.0 * z)));
			self.cx_e = ((4.0 * self.cx_t) * (1.0 - self.cx_t));
		}
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
		self.cx_dr = (self.cx_xx - 1.0);
		self.cx_drr = (self.cx_dr * self.cx_dr);
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w / 1.0);
	a1 = (-exp ((-wp)));
	a2 = 0.0;
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	pny = (self.cx_x / sqrt ((1.0 + self.cx_xx)));
	if (fc < 0.499) {
		cl_0 (self.cx_lut_left, base, most (fc, 0.0010000000474974513), self.cx_logq, g);
		lv0 = self.cx_lut_left.v0;
		lp = self.cx_lut_left.v4;
		lz = self.cx_lut_left.v5;
		lv1 = 0.0;
		nl = 0.0;
		if (fc <= 0.495) {
			u = (dc * lv0);
			D = 0.0;
			nd = 0.0;
			cp = lp;
			cz = lz;
		} else {
			cu_0 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
			cb_0 (self.cx_lut_bridge, (base + 65536.0), fc, self.cx_logq, g);
			u = (dc * exp (((((1.0 - self.cx_t) * log (lv0)) + (self.cx_t * self.cx_lut_upper.v0)) + (self.cx_e * self.cx_lut_bridge.v0))));
			D = (nd = 0.0);
			cp = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lp))) + (self.cx_t * self.cx_lut_upper.v3))));
			cz = (1.0 - exp (((((1.0 - self.cx_t) * log ((1.0 - lz))) + (self.cx_t * self.cx_lut_upper.v4)) + (self.cx_e * self.cx_lut_bridge.v3))));
		}
	} else {
		cu_0 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
		u = (dc * exp (self.cx_lut_upper.v0));
		D = (nd = 0.0);
		cp = (1.0 - exp (self.cx_lut_upper.v3));
		cz = (1.0 - exp (self.cx_lut_upper.v4));
	}
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = u;
	nn = ((pny * ny) * r);
	nd *= r;
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = ((ns + nn) * inv);
	self.mc_gain = 1.0;
	self.mc_first = 1.0;
	self.mc_prepared = 1.0;
	out_o.mp = ((2.0 * u) * inv);
	out_o.mr = (out_o.mq = (out_o.mo1 = 0.0));
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cl_0 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 0.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 0.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 162.0), (base + 181.0), 17.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	gi = (tg = 0.0);
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 389.0) + (((((fi * 1.0) + qi) * 1.0) + gi) * 6.0));
		p1 = (p0 + 6.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		self.a4 = a;
		self.b4 = (b - a);
		a = m (p0 + 5.0);
		b = m (p1 + 5.0);
		self.a5 = a;
		self.b5 = (b - a);
	}
	self.v0 = (self.a0 + (tf * self.b0));
	self.v4 = (self.a4 + (tf * self.b4));
	return self.v5 = (self.a5 + (tf * self.b5));
}

template <class S> double cu_0 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 0.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 0.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 110.0), (base + 128.0), 16.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	gi = (tg = 0.0);
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 143.0) + (((((fi * 1.0) + qi) * 1.0) + gi) * 6.0));
		p1 = (p0 + 6.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		self.a3 = a;
		self.b3 = (b - a);
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		self.a4 = a;
		self.b4 = (b - a);
	}
	self.v0 = (self.a0 + (tf * self.b0));
	self.v3 = (self.a3 + (tf * self.b3));
	return self.v4 = (self.a4 + (tf * self.b4));
}

template <class S> double cb_0 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 0.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 0.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 100.0), (base + 112.0), 10.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	gi = (tg = 0.0);
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 121.0) + (((((fi * 1.0) + qi) * 1.0) + gi) * 6.0));
		p1 = (p0 + 6.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		self.a3 = a;
		self.b3 = (b - a);
	}
	self.v0 = (self.a0 + (tf * self.b0));
	return self.v3 = (self.a3 + (tf * self.b3));
}

template <class S, class O0> double cx_4_1 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double jfast = 0, jbuild = 0, jx = 0, jy = 0, jz = 0, jw = 0, jgh = 0, jgi = 0, jfa = 0, jfb = 0, jfc = 0, jfd = 0, jv0 = 0, jv3 = 0, jv4 = 0, nf = 0, nq = 0, ng = 0, z = 0, v = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, lv0 = 0, lv1 = 0, lp = 0, lz = 0, nl = 0, u = 0, D = 0, nd = 0, nr = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = exp ((g * 0.02878231366242557));
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
		self.cx_ih = 1.0;
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
		if ((fc > 0.495) && (fc < 0.499)) {
			z = ((fc - 0.495) * 250.0);
			self.cx_t = ((z * z) * (3.0 - (2.0 * z)));
			self.cx_e = ((4.0 * self.cx_t) * (1.0 - self.cx_t));
		}
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
		self.cx_dr = (self.cx_xx - 1.0);
		self.cx_drr = (self.cx_dr * self.cx_dr);
	}
	if (yes (nf) || yes (nq)) {
		self.cx_jvalid = 0.0;
		self.cx_epoch += 1.0;
		jfast = (jbuild = 0.0);
	} else {
		jfast = (((((yes (self.cx_jvalid) && (g >= self.cx_glo)) && (g <= self.cx_ghi)) && (self.cx_h >= self.cx_hlo)) && (self.cx_h <= self.cx_hhi)) ? 1.0 : 0.0);
		if ((((!yes (jfast) && !yes (nf)) && !yes (nq)) && (fc > 0.495)) && (fc < 0.499)) {
			if ((((((self.cx_slot0.epoch == self.cx_epoch) && yes (self.cx_slot0.valid)) && (g >= self.cx_slot0.glo)) && (g <= self.cx_slot0.ghi)) && (self.cx_h >= self.cx_slot0.hlo)) && (self.cx_h <= self.cx_slot0.hhi)) {
				cx_load_4_1_0 (self);
				jfast = 1.0;
			} else if ((((((self.cx_slot1.epoch == self.cx_epoch) && yes (self.cx_slot1.valid)) && (g >= self.cx_slot1.glo)) && (g <= self.cx_slot1.ghi)) && (self.cx_h >= self.cx_slot1.hlo)) && (self.cx_h <= self.cx_slot1.hhi)) {
				cx_load_4_1_1 (self);
				jfast = 1.0;
			} else if ((((((self.cx_slot2.epoch == self.cx_epoch) && yes (self.cx_slot2.valid)) && (g >= self.cx_slot2.glo)) && (g <= self.cx_slot2.ghi)) && (self.cx_h >= self.cx_slot2.hlo)) && (self.cx_h <= self.cx_slot2.hhi)) {
				cx_load_4_1_2 (self);
				jfast = 1.0;
			} else if ((((((self.cx_slot3.epoch == self.cx_epoch) && yes (self.cx_slot3.valid)) && (g >= self.cx_slot3.glo)) && (g <= self.cx_slot3.ghi)) && (self.cx_h >= self.cx_slot3.hlo)) && (self.cx_h <= self.cx_slot3.hhi)) {
				cx_load_4_1_3 (self);
				jfast = 1.0;
			}
		}
		jbuild = ((((((!yes (jfast) && !yes (nf)) && !yes (nq)) && yes (ng)) && (fc > 0.495)) && (fc < 0.499)) ? 1.0 : 0.0);
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w / self.cx_a);
	a1 = (-exp ((-wp)));
	a2 = 0.0;
	dc = ((1.0 + a1) + a2);
	ny = ((1.0 - a1) + a2);
	dm = (1.0 - a2);
	pny = sqrt (((((self.cx_linear * self.cx_linear) * self.cx_xx) + self.cx_linear) / (self.cx_xx + self.cx_linear)));
	if (fc < 0.499) {
		if (yes (jfast)) {
			self.cx_lut_left.v0 = (self.cx_jl0a + (self.cx_jl0c * g));
			self.cx_lut_left.v4 = (self.cx_jl4a + (self.cx_jl4c * g));
			self.cx_lut_left.v5 = (self.cx_jl5a + (self.cx_jl5c * g));
		} else {
			cl_2 (self.cx_lut_left, base, most (fc, 0.0010000000474974513), self.cx_logq, g);
		}
		lv0 = self.cx_lut_left.v0;
		lp = self.cx_lut_left.v4;
		lz = self.cx_lut_left.v5;
		lv1 = 0.0;
		nl = 0.0;
		if (g == 0.0) {
			lz = lp;
		}
		if (fc <= 0.495) {
			u = (dc * lv0);
			D = 0.0;
			nd = 0.0;
			cp = lp;
			cz = lz;
		} else {
			if (yes (jfast)) {
				jv0 = (self.cx_ju0a + (self.cx_ju0c * g));
				jv3 = (self.cx_ju3a + (self.cx_ju3c * g));
				jv4 = (self.cx_ju4a + (self.cx_ju4c * g));
			} else {
				cu_2 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
				cb_2 (self.cx_lut_bridge, (base + 65536.0), fc, self.cx_logq, g);
				jv0 = ((self.cx_t * self.cx_lut_upper.v0) + (self.cx_e * self.cx_lut_bridge.v0));
				jv3 = (self.cx_t * self.cx_lut_upper.v3);
				jv4 = ((self.cx_t * self.cx_lut_upper.v4) + (self.cx_e * self.cx_lut_bridge.v3));
				if (yes (jbuild)) {
					self.cx_glo = most (self.cx_lut_left.gc.lo, most (self.cx_lut_upper.gc.lo, self.cx_lut_bridge.gc.lo));
					self.cx_ghi = least (self.cx_lut_left.gc.hi, least (self.cx_lut_upper.gc.hi, self.cx_lut_bridge.gc.hi));
					self.cx_hlo = 0.0;
					self.cx_hhi = 1000000000.0;
					jy = 0.0;
					jz = self.cx_lut_left.f_ns.mix;
					jx = self.cx_lut_left.gc.inv;
					jw = ((-self.cx_lut_left.gc.lo) * jx);
					jfa = (self.cx_lut_left.a0 + (jz * self.cx_lut_left.b0));
					jfb = (jy * self.cx_lut_left.b0);
					jfc = (self.cx_lut_left.c0 + (jz * self.cx_lut_left.d0));
					jfd = (jy * self.cx_lut_left.d0);
					self.cx_jl0a = (jfa + (jw * jfc));
					self.cx_jl0b = (jfb + (jw * jfd));
					self.cx_jl0c = (jx * jfc);
					self.cx_jl0d = (jx * jfd);
					jfa = (self.cx_lut_left.a4 + (jz * self.cx_lut_left.b4));
					jfb = (jy * self.cx_lut_left.b4);
					jfc = (self.cx_lut_left.c4 + (jz * self.cx_lut_left.d4));
					jfd = (jy * self.cx_lut_left.d4);
					self.cx_jl4a = (jfa + (jw * jfc));
					self.cx_jl4b = (jfb + (jw * jfd));
					self.cx_jl4c = (jx * jfc);
					self.cx_jl4d = (jx * jfd);
					jfa = (self.cx_lut_left.a5 + (jz * self.cx_lut_left.b5));
					jfb = (jy * self.cx_lut_left.b5);
					jfc = (self.cx_lut_left.c5 + (jz * self.cx_lut_left.d5));
					jfd = (jy * self.cx_lut_left.d5);
					self.cx_jl5a = (jfa + (jw * jfc));
					self.cx_jl5b = (jfb + (jw * jfd));
					self.cx_jl5c = (jx * jfc);
					self.cx_jl5d = (jx * jfd);
					jy = 0.0;
					jz = self.cx_lut_upper.f_ns.mix;
					jx = self.cx_lut_upper.gc.inv;
					jw = ((-self.cx_lut_upper.gc.lo) * jx);
					jfa = (self.cx_lut_upper.a0 + (jz * self.cx_lut_upper.b0));
					jfb = (jy * self.cx_lut_upper.b0);
					jfc = (self.cx_lut_upper.c0 + (jz * self.cx_lut_upper.d0));
					jfd = (jy * self.cx_lut_upper.d0);
					self.cx_ju0a = (jfa + (jw * jfc));
					self.cx_ju0b = (jfb + (jw * jfd));
					self.cx_ju0c = (jx * jfc);
					self.cx_ju0d = (jx * jfd);
					jfa = (self.cx_lut_upper.a3 + (jz * self.cx_lut_upper.b3));
					jfb = (jy * self.cx_lut_upper.b3);
					jfc = (self.cx_lut_upper.c3 + (jz * self.cx_lut_upper.d3));
					jfd = (jy * self.cx_lut_upper.d3);
					self.cx_ju3a = (jfa + (jw * jfc));
					self.cx_ju3b = (jfb + (jw * jfd));
					self.cx_ju3c = (jx * jfc);
					self.cx_ju3d = (jx * jfd);
					jfa = (self.cx_lut_upper.a4 + (jz * self.cx_lut_upper.b4));
					jfb = (jy * self.cx_lut_upper.b4);
					jfc = (self.cx_lut_upper.c4 + (jz * self.cx_lut_upper.d4));
					jfd = (jy * self.cx_lut_upper.d4);
					self.cx_ju4a = (jfa + (jw * jfc));
					self.cx_ju4b = (jfb + (jw * jfd));
					self.cx_ju4c = (jx * jfc);
					self.cx_ju4d = (jx * jfd);
					jx = self.cx_lut_bridge.f_ns.mix;
					jy = self.cx_lut_bridge.gc.inv;
					jz = ((-self.cx_lut_bridge.gc.lo) * jy);
					self.cx_ju0a *= self.cx_t;
					self.cx_ju0b *= self.cx_t;
					self.cx_ju0c *= self.cx_t;
					self.cx_ju0d *= self.cx_t;
					jfa = (self.cx_lut_bridge.a0 + (jx * self.cx_lut_bridge.b0));
					jfb = (self.cx_lut_bridge.c0 + (jx * self.cx_lut_bridge.d0));
					self.cx_ju0a += (self.cx_e * (jfa + (jz * jfb)));
					self.cx_ju0c += ((self.cx_e * jy) * jfb);
					self.cx_ju3a *= self.cx_t;
					self.cx_ju3b *= self.cx_t;
					self.cx_ju3c *= self.cx_t;
					self.cx_ju3d *= self.cx_t;
					self.cx_ju4a *= self.cx_t;
					self.cx_ju4b *= self.cx_t;
					self.cx_ju4c *= self.cx_t;
					self.cx_ju4d *= self.cx_t;
					jfa = (self.cx_lut_bridge.a3 + (jx * self.cx_lut_bridge.b3));
					jfb = (self.cx_lut_bridge.c3 + (jx * self.cx_lut_bridge.d3));
					self.cx_ju4a += (self.cx_e * (jfa + (jz * jfb)));
					self.cx_ju4c += ((self.cx_e * jy) * jfb);
					self.cx_glo += 1e-06;
					self.cx_ghi -= 1e-06;
					self.cx_hlo *= 1.0000002;
					self.cx_hhi *= 0.9999998;
					self.cx_jvalid = 1.0;
					if (self.cx_slot_next == 0.0) {
						cx_save_4_1_0 (self);
					} else if (self.cx_slot_next == 1.0) {
						cx_save_4_1_1 (self);
					} else if (self.cx_slot_next == 2.0) {
						cx_save_4_1_2 (self);
					} else {
						cx_save_4_1_3 (self);
					}
					self.cx_slot_next = band ((self.cx_slot_next + 1.0), 3.0);
				}
			}
			u = (dc * exp ((((1.0 - self.cx_t) * log (lv0)) + jv0)));
			D = (nd = 0.0);
			cp = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lp))) + jv3)));
			cz = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lz))) + jv4)));
		}
	} else {
		cu_2 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
		u = (dc * exp (self.cx_lut_upper.v0));
		D = (nd = 0.0);
		cp = (1.0 - exp (self.cx_lut_upper.v3));
		cz = (1.0 - exp (self.cx_lut_upper.v4));
	}
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = (self.cx_linear * u);
	nn = ((pny * ny) * r);
	nd *= r;
	if (yes (flip)) {
		z = u;
		u = ns;
		ns = z;
		z = ny;
		ny = nn;
		nn = z;
		z = D;
		D = nd;
		nd = z;
		z = cp;
		cp = cz;
		cz = z;
		s = (1.0 / s);
	}
	if (yes (hs)) {
		z = (yes (negative) ? (1.0 / self.cx_linear) : self.cx_linear);
		ns *= z;
		nn *= z;
		nd *= z;
	}
	if (g == 0.0) {
		ns = u;
		nn = ny;
		nd = D;
		cz = cp;
		s = 1.0;
	}
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = ((ns + nn) * inv);
	self.mc_gain = (yes (hs) ? 1.0 : (yes (negative) ? (1.0 / self.cx_linear) : self.cx_linear));
	self.mc_first = 1.0;
	self.mc_prepared = 1.0;
	out_o.mp = ((2.0 * u) * inv);
	out_o.mr = (out_o.mq = (out_o.mo1 = 0.0));
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cx_load_4_1_0 (S& self)
{
	self.cx_jvalid = self.cx_slot0.valid;
	self.cx_glo = self.cx_slot0.glo;
	self.cx_ghi = self.cx_slot0.ghi;
	self.cx_hlo = self.cx_slot0.hlo;
	self.cx_hhi = self.cx_slot0.hhi;
	self.cx_jl0a = self.cx_slot0.l0a;
	self.cx_jl0b = self.cx_slot0.l0b;
	self.cx_jl0c = self.cx_slot0.l0c;
	self.cx_jl0d = self.cx_slot0.l0d;
	self.cx_jl4a = self.cx_slot0.l4a;
	self.cx_jl4b = self.cx_slot0.l4b;
	self.cx_jl4c = self.cx_slot0.l4c;
	self.cx_jl4d = self.cx_slot0.l4d;
	self.cx_jl5a = self.cx_slot0.l5a;
	self.cx_jl5b = self.cx_slot0.l5b;
	self.cx_jl5c = self.cx_slot0.l5c;
	self.cx_jl5d = self.cx_slot0.l5d;
	self.cx_ju0a = self.cx_slot0.u0a;
	self.cx_ju0b = self.cx_slot0.u0b;
	self.cx_ju0c = self.cx_slot0.u0c;
	self.cx_ju0d = self.cx_slot0.u0d;
	self.cx_ju3a = self.cx_slot0.u3a;
	self.cx_ju3b = self.cx_slot0.u3b;
	self.cx_ju3c = self.cx_slot0.u3c;
	self.cx_ju3d = self.cx_slot0.u3d;
	self.cx_ju4a = self.cx_slot0.u4a;
	self.cx_ju4b = self.cx_slot0.u4b;
	self.cx_ju4c = self.cx_slot0.u4c;
	return self.cx_ju4d = self.cx_slot0.u4d;
}

template <class S> double cx_load_4_1_1 (S& self)
{
	self.cx_jvalid = self.cx_slot1.valid;
	self.cx_glo = self.cx_slot1.glo;
	self.cx_ghi = self.cx_slot1.ghi;
	self.cx_hlo = self.cx_slot1.hlo;
	self.cx_hhi = self.cx_slot1.hhi;
	self.cx_jl0a = self.cx_slot1.l0a;
	self.cx_jl0b = self.cx_slot1.l0b;
	self.cx_jl0c = self.cx_slot1.l0c;
	self.cx_jl0d = self.cx_slot1.l0d;
	self.cx_jl4a = self.cx_slot1.l4a;
	self.cx_jl4b = self.cx_slot1.l4b;
	self.cx_jl4c = self.cx_slot1.l4c;
	self.cx_jl4d = self.cx_slot1.l4d;
	self.cx_jl5a = self.cx_slot1.l5a;
	self.cx_jl5b = self.cx_slot1.l5b;
	self.cx_jl5c = self.cx_slot1.l5c;
	self.cx_jl5d = self.cx_slot1.l5d;
	self.cx_ju0a = self.cx_slot1.u0a;
	self.cx_ju0b = self.cx_slot1.u0b;
	self.cx_ju0c = self.cx_slot1.u0c;
	self.cx_ju0d = self.cx_slot1.u0d;
	self.cx_ju3a = self.cx_slot1.u3a;
	self.cx_ju3b = self.cx_slot1.u3b;
	self.cx_ju3c = self.cx_slot1.u3c;
	self.cx_ju3d = self.cx_slot1.u3d;
	self.cx_ju4a = self.cx_slot1.u4a;
	self.cx_ju4b = self.cx_slot1.u4b;
	self.cx_ju4c = self.cx_slot1.u4c;
	return self.cx_ju4d = self.cx_slot1.u4d;
}

template <class S> double cx_load_4_1_2 (S& self)
{
	self.cx_jvalid = self.cx_slot2.valid;
	self.cx_glo = self.cx_slot2.glo;
	self.cx_ghi = self.cx_slot2.ghi;
	self.cx_hlo = self.cx_slot2.hlo;
	self.cx_hhi = self.cx_slot2.hhi;
	self.cx_jl0a = self.cx_slot2.l0a;
	self.cx_jl0b = self.cx_slot2.l0b;
	self.cx_jl0c = self.cx_slot2.l0c;
	self.cx_jl0d = self.cx_slot2.l0d;
	self.cx_jl4a = self.cx_slot2.l4a;
	self.cx_jl4b = self.cx_slot2.l4b;
	self.cx_jl4c = self.cx_slot2.l4c;
	self.cx_jl4d = self.cx_slot2.l4d;
	self.cx_jl5a = self.cx_slot2.l5a;
	self.cx_jl5b = self.cx_slot2.l5b;
	self.cx_jl5c = self.cx_slot2.l5c;
	self.cx_jl5d = self.cx_slot2.l5d;
	self.cx_ju0a = self.cx_slot2.u0a;
	self.cx_ju0b = self.cx_slot2.u0b;
	self.cx_ju0c = self.cx_slot2.u0c;
	self.cx_ju0d = self.cx_slot2.u0d;
	self.cx_ju3a = self.cx_slot2.u3a;
	self.cx_ju3b = self.cx_slot2.u3b;
	self.cx_ju3c = self.cx_slot2.u3c;
	self.cx_ju3d = self.cx_slot2.u3d;
	self.cx_ju4a = self.cx_slot2.u4a;
	self.cx_ju4b = self.cx_slot2.u4b;
	self.cx_ju4c = self.cx_slot2.u4c;
	return self.cx_ju4d = self.cx_slot2.u4d;
}

template <class S> double cx_load_4_1_3 (S& self)
{
	self.cx_jvalid = self.cx_slot3.valid;
	self.cx_glo = self.cx_slot3.glo;
	self.cx_ghi = self.cx_slot3.ghi;
	self.cx_hlo = self.cx_slot3.hlo;
	self.cx_hhi = self.cx_slot3.hhi;
	self.cx_jl0a = self.cx_slot3.l0a;
	self.cx_jl0b = self.cx_slot3.l0b;
	self.cx_jl0c = self.cx_slot3.l0c;
	self.cx_jl0d = self.cx_slot3.l0d;
	self.cx_jl4a = self.cx_slot3.l4a;
	self.cx_jl4b = self.cx_slot3.l4b;
	self.cx_jl4c = self.cx_slot3.l4c;
	self.cx_jl4d = self.cx_slot3.l4d;
	self.cx_jl5a = self.cx_slot3.l5a;
	self.cx_jl5b = self.cx_slot3.l5b;
	self.cx_jl5c = self.cx_slot3.l5c;
	self.cx_jl5d = self.cx_slot3.l5d;
	self.cx_ju0a = self.cx_slot3.u0a;
	self.cx_ju0b = self.cx_slot3.u0b;
	self.cx_ju0c = self.cx_slot3.u0c;
	self.cx_ju0d = self.cx_slot3.u0d;
	self.cx_ju3a = self.cx_slot3.u3a;
	self.cx_ju3b = self.cx_slot3.u3b;
	self.cx_ju3c = self.cx_slot3.u3c;
	self.cx_ju3d = self.cx_slot3.u3d;
	self.cx_ju4a = self.cx_slot3.u4a;
	self.cx_ju4b = self.cx_slot3.u4b;
	self.cx_ju4c = self.cx_slot3.u4c;
	return self.cx_ju4d = self.cx_slot3.u4d;
}

template <class S> double cl_2 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 2.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 2.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 820.0), (base + 845.0), 17.0);
		ml_bind (self.gc, (base + 838.0), (base + 861.0), 7.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	if (!yes (self.vg) || (self.gval != Gain)) {
		ml_coord (self.gc, Gain);
		self.vg = 1.0;
		self.gval = Gain;
	}
	gi = self.gc.cell;
	tg = self.gc.mix;
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 1059.0) + (((((fi * 1.0) + qi) * 7.0) + gi) * 6.0));
		p1 = (p0 + 42.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		p4 = (p0 + 6.0);
		p5 = (p1 + 6.0);
		p6 = (p2 + 6.0);
		p7 = (p3 + 6.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		c = m (p4 + 0.0);
		D = m (p5 + 0.0);
		self.c0 = (c - a);
		self.d0 = (((D - c) - b) + a);
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		self.a4 = a;
		self.b4 = (b - a);
		c = m (p4 + 4.0);
		D = m (p5 + 4.0);
		self.c4 = (c - a);
		self.d4 = (((D - c) - b) + a);
		a = m (p0 + 5.0);
		b = m (p1 + 5.0);
		self.a5 = a;
		self.b5 = (b - a);
		c = m (p4 + 5.0);
		D = m (p5 + 5.0);
		self.c5 = (c - a);
		self.d5 = (((D - c) - b) + a);
	}
	if (Gain == self.lg) {
		if (!yes (self.pgready) || (self.ptg != tg)) {
			self.pgready = 1.0;
			self.ptg = tg;
			self.ga0 = (self.a0 + (tg * self.c0));
			self.gb0 = (self.b0 + (tg * self.d0));
			self.ga4 = (self.a4 + (tg * self.c4));
			self.gb4 = (self.b4 + (tg * self.d4));
			self.ga5 = (self.a5 + (tg * self.c5));
			self.gb5 = (self.b5 + (tg * self.d5));
		}
		self.v0 = (self.ga0 + (tf * self.gb0));
		self.v4 = (self.ga4 + (tf * self.gb4));
		self.v5 = (self.ga5 + (tf * self.gb5));
	} else if (field == self.lf) {
		if (!yes (self.pfready) || (self.ptf != tf)) {
			self.pfready = 1.0;
			self.ptf = tf;
			self.fa0 = (self.a0 + (tf * self.b0));
			self.fb0 = (self.c0 + (tf * self.d0));
			self.fa4 = (self.a4 + (tf * self.b4));
			self.fb4 = (self.c4 + (tf * self.d4));
			self.fa5 = (self.a5 + (tf * self.b5));
			self.fb5 = (self.c5 + (tf * self.d5));
		}
		self.v0 = (self.fa0 + (tg * self.fb0));
		self.v4 = (self.fa4 + (tg * self.fb4));
		self.v5 = (self.fa5 + (tg * self.fb5));
	} else {
		self.v0 = ((self.a0 + (tf * self.b0)) + (tg * (self.c0 + (tf * self.d0))));
		self.v4 = ((self.a4 + (tf * self.b4)) + (tg * (self.c4 + (tf * self.d4))));
		self.v5 = ((self.a5 + (tf * self.b5)) + (tg * (self.c5 + (tf * self.d5))));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cu_2 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 2.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 2.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 368.0), (base + 393.0), 16.0);
		ml_bind (self.gc, (base + 385.0), (base + 408.0), 8.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	if (!yes (self.vg) || (self.gval != Gain)) {
		ml_coord (self.gc, Gain);
		self.vg = 1.0;
		self.gval = Gain;
	}
	gi = self.gc.cell;
	tg = self.gc.mix;
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 415.0) + (((((fi * 1.0) + qi) * 8.0) + gi) * 6.0));
		p1 = (p0 + 48.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		p4 = (p0 + 6.0);
		p5 = (p1 + 6.0);
		p6 = (p2 + 6.0);
		p7 = (p3 + 6.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		c = m (p4 + 0.0);
		D = m (p5 + 0.0);
		self.c0 = (c - a);
		self.d0 = (((D - c) - b) + a);
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		self.a3 = a;
		self.b3 = (b - a);
		c = m (p4 + 3.0);
		D = m (p5 + 3.0);
		self.c3 = (c - a);
		self.d3 = (((D - c) - b) + a);
		a = m (p0 + 4.0);
		b = m (p1 + 4.0);
		self.a4 = a;
		self.b4 = (b - a);
		c = m (p4 + 4.0);
		D = m (p5 + 4.0);
		self.c4 = (c - a);
		self.d4 = (((D - c) - b) + a);
	}
	if (Gain == self.lg) {
		if (!yes (self.pgready) || (self.ptg != tg)) {
			self.pgready = 1.0;
			self.ptg = tg;
			self.ga0 = (self.a0 + (tg * self.c0));
			self.gb0 = (self.b0 + (tg * self.d0));
			self.ga3 = (self.a3 + (tg * self.c3));
			self.gb3 = (self.b3 + (tg * self.d3));
			self.ga4 = (self.a4 + (tg * self.c4));
			self.gb4 = (self.b4 + (tg * self.d4));
		}
		self.v0 = (self.ga0 + (tf * self.gb0));
		self.v3 = (self.ga3 + (tf * self.gb3));
		self.v4 = (self.ga4 + (tf * self.gb4));
	} else if (field == self.lf) {
		if (!yes (self.pfready) || (self.ptf != tf)) {
			self.pfready = 1.0;
			self.ptf = tf;
			self.fa0 = (self.a0 + (tf * self.b0));
			self.fb0 = (self.c0 + (tf * self.d0));
			self.fa3 = (self.a3 + (tf * self.b3));
			self.fb3 = (self.c3 + (tf * self.d3));
			self.fa4 = (self.a4 + (tf * self.b4));
			self.fb4 = (self.c4 + (tf * self.d4));
		}
		self.v0 = (self.fa0 + (tg * self.fb0));
		self.v3 = (self.fa3 + (tg * self.fb3));
		self.v4 = (self.fa4 + (tg * self.fb4));
	} else {
		self.v0 = ((self.a0 + (tf * self.b0)) + (tg * (self.c0 + (tf * self.d0))));
		self.v3 = ((self.a3 + (tf * self.b3)) + (tg * (self.c3 + (tf * self.d3))));
		self.v4 = ((self.a4 + (tf * self.b4)) + (tg * (self.c4 + (tf * self.d4))));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cb_2 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 2.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 2.0;
		self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0)))));
		ml_bind (self.f_ns, (base + 262.0), (base + 283.0), 10.0);
		ml_bind (self.gc, (base + 273.0), (base + 292.0), 10.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	qi = (tQ = 0.0);
	if (!yes (self.vg) || (self.gval != Gain)) {
		ml_coord (self.gc, Gain);
		self.vg = 1.0;
		self.gval = Gain;
	}
	gi = self.gc.cell;
	tg = self.gc.mix;
	if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
		self.plane = 1.0;
		self.cf = fi;
		self.cq = qi;
		self.cg = gi;
		self.ftq = tQ;
		self.pgready = (self.pfready = 0.0);
		p0 = ((base + 301.0) + (((((fi * 1.0) + qi) * 10.0) + gi) * 6.0));
		p1 = (p0 + 60.0);
		p2 = (p0 + 0.0);
		p3 = (p1 + 0.0);
		p4 = (p0 + 6.0);
		p5 = (p1 + 6.0);
		p6 = (p2 + 6.0);
		p7 = (p3 + 6.0);
		a = m (p0 + 0.0);
		b = m (p1 + 0.0);
		self.a0 = a;
		self.b0 = (b - a);
		c = m (p4 + 0.0);
		D = m (p5 + 0.0);
		self.c0 = (c - a);
		self.d0 = (((D - c) - b) + a);
		a = m (p0 + 3.0);
		b = m (p1 + 3.0);
		self.a3 = a;
		self.b3 = (b - a);
		c = m (p4 + 3.0);
		D = m (p5 + 3.0);
		self.c3 = (c - a);
		self.d3 = (((D - c) - b) + a);
	}
	if (Gain == self.lg) {
		if (!yes (self.pgready) || (self.ptg != tg)) {
			self.pgready = 1.0;
			self.ptg = tg;
			self.ga0 = (self.a0 + (tg * self.c0));
			self.gb0 = (self.b0 + (tg * self.d0));
			self.ga3 = (self.a3 + (tg * self.c3));
			self.gb3 = (self.b3 + (tg * self.d3));
		}
		self.v0 = (self.ga0 + (tf * self.gb0));
		self.v3 = (self.ga3 + (tf * self.gb3));
	} else if (field == self.lf) {
		if (!yes (self.pfready) || (self.ptf != tf)) {
			self.pfready = 1.0;
			self.ptf = tf;
			self.fa0 = (self.a0 + (tf * self.b0));
			self.fb0 = (self.c0 + (tf * self.d0));
			self.fa3 = (self.a3 + (tf * self.b3));
			self.fb3 = (self.c3 + (tf * self.d3));
		}
		self.v0 = (self.fa0 + (tg * self.fb0));
		self.v3 = (self.fa3 + (tg * self.fb3));
	} else {
		self.v0 = ((self.a0 + (tf * self.b0)) + (tg * (self.c0 + (tf * self.d0))));
		self.v3 = ((self.a3 + (tf * self.b3)) + (tg * (self.c3 + (tf * self.d3))));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cx_save_4_1_0 (S& self)
{
	self.cx_slot0.epoch = self.cx_epoch;
	self.cx_slot0.valid = self.cx_jvalid;
	self.cx_slot0.glo = self.cx_glo;
	self.cx_slot0.ghi = self.cx_ghi;
	self.cx_slot0.hlo = self.cx_hlo;
	self.cx_slot0.hhi = self.cx_hhi;
	self.cx_slot0.l0a = self.cx_jl0a;
	self.cx_slot0.l0b = self.cx_jl0b;
	self.cx_slot0.l0c = self.cx_jl0c;
	self.cx_slot0.l0d = self.cx_jl0d;
	self.cx_slot0.l4a = self.cx_jl4a;
	self.cx_slot0.l4b = self.cx_jl4b;
	self.cx_slot0.l4c = self.cx_jl4c;
	self.cx_slot0.l4d = self.cx_jl4d;
	self.cx_slot0.l5a = self.cx_jl5a;
	self.cx_slot0.l5b = self.cx_jl5b;
	self.cx_slot0.l5c = self.cx_jl5c;
	self.cx_slot0.l5d = self.cx_jl5d;
	self.cx_slot0.u0a = self.cx_ju0a;
	self.cx_slot0.u0b = self.cx_ju0b;
	self.cx_slot0.u0c = self.cx_ju0c;
	self.cx_slot0.u0d = self.cx_ju0d;
	self.cx_slot0.u3a = self.cx_ju3a;
	self.cx_slot0.u3b = self.cx_ju3b;
	self.cx_slot0.u3c = self.cx_ju3c;
	self.cx_slot0.u3d = self.cx_ju3d;
	self.cx_slot0.u4a = self.cx_ju4a;
	self.cx_slot0.u4b = self.cx_ju4b;
	self.cx_slot0.u4c = self.cx_ju4c;
	return self.cx_slot0.u4d = self.cx_ju4d;
}

template <class S> double cx_save_4_1_1 (S& self)
{
	self.cx_slot1.epoch = self.cx_epoch;
	self.cx_slot1.valid = self.cx_jvalid;
	self.cx_slot1.glo = self.cx_glo;
	self.cx_slot1.ghi = self.cx_ghi;
	self.cx_slot1.hlo = self.cx_hlo;
	self.cx_slot1.hhi = self.cx_hhi;
	self.cx_slot1.l0a = self.cx_jl0a;
	self.cx_slot1.l0b = self.cx_jl0b;
	self.cx_slot1.l0c = self.cx_jl0c;
	self.cx_slot1.l0d = self.cx_jl0d;
	self.cx_slot1.l4a = self.cx_jl4a;
	self.cx_slot1.l4b = self.cx_jl4b;
	self.cx_slot1.l4c = self.cx_jl4c;
	self.cx_slot1.l4d = self.cx_jl4d;
	self.cx_slot1.l5a = self.cx_jl5a;
	self.cx_slot1.l5b = self.cx_jl5b;
	self.cx_slot1.l5c = self.cx_jl5c;
	self.cx_slot1.l5d = self.cx_jl5d;
	self.cx_slot1.u0a = self.cx_ju0a;
	self.cx_slot1.u0b = self.cx_ju0b;
	self.cx_slot1.u0c = self.cx_ju0c;
	self.cx_slot1.u0d = self.cx_ju0d;
	self.cx_slot1.u3a = self.cx_ju3a;
	self.cx_slot1.u3b = self.cx_ju3b;
	self.cx_slot1.u3c = self.cx_ju3c;
	self.cx_slot1.u3d = self.cx_ju3d;
	self.cx_slot1.u4a = self.cx_ju4a;
	self.cx_slot1.u4b = self.cx_ju4b;
	self.cx_slot1.u4c = self.cx_ju4c;
	return self.cx_slot1.u4d = self.cx_ju4d;
}

template <class S> double cx_save_4_1_2 (S& self)
{
	self.cx_slot2.epoch = self.cx_epoch;
	self.cx_slot2.valid = self.cx_jvalid;
	self.cx_slot2.glo = self.cx_glo;
	self.cx_slot2.ghi = self.cx_ghi;
	self.cx_slot2.hlo = self.cx_hlo;
	self.cx_slot2.hhi = self.cx_hhi;
	self.cx_slot2.l0a = self.cx_jl0a;
	self.cx_slot2.l0b = self.cx_jl0b;
	self.cx_slot2.l0c = self.cx_jl0c;
	self.cx_slot2.l0d = self.cx_jl0d;
	self.cx_slot2.l4a = self.cx_jl4a;
	self.cx_slot2.l4b = self.cx_jl4b;
	self.cx_slot2.l4c = self.cx_jl4c;
	self.cx_slot2.l4d = self.cx_jl4d;
	self.cx_slot2.l5a = self.cx_jl5a;
	self.cx_slot2.l5b = self.cx_jl5b;
	self.cx_slot2.l5c = self.cx_jl5c;
	self.cx_slot2.l5d = self.cx_jl5d;
	self.cx_slot2.u0a = self.cx_ju0a;
	self.cx_slot2.u0b = self.cx_ju0b;
	self.cx_slot2.u0c = self.cx_ju0c;
	self.cx_slot2.u0d = self.cx_ju0d;
	self.cx_slot2.u3a = self.cx_ju3a;
	self.cx_slot2.u3b = self.cx_ju3b;
	self.cx_slot2.u3c = self.cx_ju3c;
	self.cx_slot2.u3d = self.cx_ju3d;
	self.cx_slot2.u4a = self.cx_ju4a;
	self.cx_slot2.u4b = self.cx_ju4b;
	self.cx_slot2.u4c = self.cx_ju4c;
	return self.cx_slot2.u4d = self.cx_ju4d;
}

template <class S> double cx_save_4_1_3 (S& self)
{
	self.cx_slot3.epoch = self.cx_epoch;
	self.cx_slot3.valid = self.cx_jvalid;
	self.cx_slot3.glo = self.cx_glo;
	self.cx_slot3.ghi = self.cx_ghi;
	self.cx_slot3.hlo = self.cx_hlo;
	self.cx_slot3.hhi = self.cx_hhi;
	self.cx_slot3.l0a = self.cx_jl0a;
	self.cx_slot3.l0b = self.cx_jl0b;
	self.cx_slot3.l0c = self.cx_jl0c;
	self.cx_slot3.l0d = self.cx_jl0d;
	self.cx_slot3.l4a = self.cx_jl4a;
	self.cx_slot3.l4b = self.cx_jl4b;
	self.cx_slot3.l4c = self.cx_jl4c;
	self.cx_slot3.l4d = self.cx_jl4d;
	self.cx_slot3.l5a = self.cx_jl5a;
	self.cx_slot3.l5b = self.cx_jl5b;
	self.cx_slot3.l5c = self.cx_jl5c;
	self.cx_slot3.l5d = self.cx_jl5d;
	self.cx_slot3.u0a = self.cx_ju0a;
	self.cx_slot3.u0b = self.cx_ju0b;
	self.cx_slot3.u0c = self.cx_ju0c;
	self.cx_slot3.u0d = self.cx_ju0d;
	self.cx_slot3.u3a = self.cx_ju3a;
	self.cx_slot3.u3b = self.cx_ju3b;
	self.cx_slot3.u3c = self.cx_ju3c;
	self.cx_slot3.u3d = self.cx_ju3d;
	self.cx_slot3.u4a = self.cx_ju4a;
	self.cx_slot3.u4b = self.cx_ju4b;
	self.cx_slot3.u4c = self.cx_ju4c;
	return self.cx_slot3.u4d = self.cx_ju4d;
}

template <class S, class O0> double cx_0_2 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double nf = 0, nq = 0, ng = 0, z = 0, v = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, lv0 = 0, lv1 = 0, lp = 0, lz = 0, nl = 0, u = 0, D = 0, nd = 0, nr = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = 1.0;
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
		if ((fc > 0.495) && (fc < 0.499)) {
			z = ((fc - 0.495) * 250.0);
			self.cx_t = ((z * z) * (3.0 - (2.0 * z)));
			self.cx_e = ((4.0 * self.cx_t) * (1.0 - self.cx_t));
		}
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
		self.cx_dr = (self.cx_xx - 1.0);
		self.cx_drr = (self.cx_dr * self.cx_dr);
	}
	if (yes (nq) || !yes (self.cx_ready)) {
		self.cx_z = (0.5 * (self.cx_iq / 1.0));
		z = ((self.cx_z * self.cx_z) - 1.0);
		self.cx_real = ((z >= 0.0) ? 1.0 : 0.0);
		self.cx_sp = sqrt (fabs (z));
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w / 1.0);
	if (yes (self.cx_real)) {
		r = exp ((wp * ((-self.cx_z) + self.cx_sp)));
		v = exp ((wp * ((-self.cx_z) - self.cx_sp)));
		dc = ((1.0 - r) * (1.0 - v));
		ny = ((1.0 + r) * (1.0 + v));
		dm = (1.0 - (r * v));
	} else {
		r = exp (((-wp) * self.cx_z));
		ang = (wp * self.cx_sp);
		v = (1.0 - r);
		dm = (v * (1.0 + r));
		if (ang >= 3.141592653589793) {
			dc = ((1.0 + r) * (1.0 + r));
			ny = (v * v);
		} else if (ang <= 1.5707963267948966) {
			ang = sin ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			dc = ((v * v) + ang);
			ny = (((1.0 + r) * (1.0 + r)) - ang);
		} else {
			ang = cos ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			ny = ((v * v) + ang);
			dc = (((1.0 + r) * (1.0 + r)) - ang);
		}
	}
	pny = (1.0 / sqrt ((self.cx_drr + self.cx_vv)));
	if (fc < 0.499) {
		cl_4 (self.cx_lut_left, base, most (fc, 0.0010000000474974513), self.cx_logq, g);
		lv0 = self.cx_lut_left.v0;
		lp = self.cx_lut_left.v4;
		lz = self.cx_lut_left.v5;
		lv1 = self.cx_lut_left.v1;
		nl = 0.0;
		if (fc <= 0.495) {
			u = (dc * lv0);
			D = (dm * lv1);
			nd = nl;
			cp = lp;
			cz = lz;
		} else {
			cu_4 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
			cb_4 (self.cx_lut_bridge, (base + 65536.0), fc, self.cx_logq, g);
			u = (dc * exp (((((1.0 - self.cx_t) * log (lv0)) + (self.cx_t * self.cx_lut_upper.v0)) + (self.cx_e * self.cx_lut_bridge.v0))));
			D = (dm * exp (((((1.0 - self.cx_t) * log (lv1)) + (self.cx_t * self.cx_lut_upper.v1)) + (self.cx_e * self.cx_lut_bridge.v1))));
			nd = 0.0;
			cp = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lp))) + (self.cx_t * self.cx_lut_upper.v3))));
			cz = (1.0 - exp (((((1.0 - self.cx_t) * log ((1.0 - lz))) + (self.cx_t * self.cx_lut_upper.v4)) + (self.cx_e * self.cx_lut_bridge.v3))));
		}
	} else {
		cu_4 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
		u = (dc * exp (self.cx_lut_upper.v0));
		D = (dm * exp (self.cx_lut_upper.v1));
		nd = 0.0;
		cp = (1.0 - exp (self.cx_lut_upper.v3));
		cz = (1.0 - exp (self.cx_lut_upper.v4));
	}
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = 0.0;
	nn = ((pny * ny) * r);
	nd *= r;
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = (((ns + nn) + (2.0 * nd)) * inv);
	self.mc_gain = 0.0;
	self.mc_first = 0.0;
	self.mc_prepared = 1.0;
	root = sqrt ((u * ny));
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * inv);
	out_o.mp = ((2.0 * (u + root)) * inv);
	out_o.mq = ((2.0 * (ny + root)) * inv);
	out_o.mo1 = ((nn - (ny * self.m0)) * ir);
	out_o.mt = (ny * ir);
	out_o.jp = ((2.0 * u) * inv);
	out_o.jq = ((2.0 * ny) * inv);
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cl_4 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 4.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 4.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 2934.0), (base + 2961.0), 17.0);
		ml_bind (self.qcoord, (base + 2951.0), (base + 2977.0), 9.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 3177.0) + (((((fi * 9.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 54.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 5.0);
			a += (tf * (m (p1 + 5.0) - a));
			b = m (p2 + 5.0);
			b += (tf * (m (p3 + 5.0) - b));
			self.qa5 = a;
			self.qb5 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v5 = (self.qa5 + (tQ * self.qb5));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 3177.0) + (((((fi * 9.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 54.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			a = m (p0 + 5.0);
			b = m (p1 + 5.0);
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
			self.a5 = a;
			self.b5 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v4 = (self.a4 + (tf * self.b4));
		self.v5 = (self.a5 + (tf * self.b5));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cu_4 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 4.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 4.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 2888.0), (base + 2923.0), 21.0);
		ml_bind (self.qcoord, (base + 2909.0), (base + 2943.0), 13.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 2955.0) + (((((fi * 13.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 78.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			self.qa4 = a;
			self.qb4 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v4 = (self.qa4 + (tQ * self.qb4));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 2955.0) + (((((fi * 13.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 78.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v3 = (self.a3 + (tf * self.b3));
		self.v4 = (self.a4 + (tf * self.b4));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cb_4 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 4.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 4.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 1788.0), (base + 1813.0), 10.0);
		ml_bind (self.qcoord, (base + 1798.0), (base + 1822.0), 14.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 1835.0) + (((((fi * 14.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 84.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 1835.0) + (((((fi * 14.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 84.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v3 = (self.a3 + (tf * self.b3));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S, class O0> double cx_1_2 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double nf = 0, nq = 0, ng = 0, z = 0, v = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, lv0 = 0, lv1 = 0, lp = 0, lz = 0, nl = 0, u = 0, D = 0, nd = 0, nr = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = 1.0;
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
		if ((fc > 0.495) && (fc < 0.499)) {
			z = ((fc - 0.495) * 250.0);
			self.cx_t = ((z * z) * (3.0 - (2.0 * z)));
			self.cx_e = ((4.0 * self.cx_t) * (1.0 - self.cx_t));
		}
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
		self.cx_dr = (self.cx_xx - 1.0);
		self.cx_drr = (self.cx_dr * self.cx_dr);
	}
	if (yes (nq) || !yes (self.cx_ready)) {
		self.cx_z = (0.5 * (self.cx_iq / 1.0));
		z = ((self.cx_z * self.cx_z) - 1.0);
		self.cx_real = ((z >= 0.0) ? 1.0 : 0.0);
		self.cx_sp = sqrt (fabs (z));
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w / 1.0);
	if (yes (self.cx_real)) {
		r = exp ((wp * ((-self.cx_z) + self.cx_sp)));
		v = exp ((wp * ((-self.cx_z) - self.cx_sp)));
		dc = ((1.0 - r) * (1.0 - v));
		ny = ((1.0 + r) * (1.0 + v));
		dm = (1.0 - (r * v));
	} else {
		r = exp (((-wp) * self.cx_z));
		ang = (wp * self.cx_sp);
		v = (1.0 - r);
		dm = (v * (1.0 + r));
		if (ang >= 3.141592653589793) {
			dc = ((1.0 + r) * (1.0 + r));
			ny = (v * v);
		} else if (ang <= 1.5707963267948966) {
			ang = sin ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			dc = ((v * v) + ang);
			ny = (((1.0 + r) * (1.0 + r)) - ang);
		} else {
			ang = cos ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			ny = ((v * v) + ang);
			dc = (((1.0 + r) * (1.0 + r)) - ang);
		}
	}
	pny = (self.cx_xx / sqrt ((self.cx_drr + self.cx_vv)));
	if (fc < 0.499) {
		cl_3 (self.cx_lut_left, base, most (fc, 0.0010000000474974513), self.cx_logq, g);
		lv0 = self.cx_lut_left.v0;
		lp = self.cx_lut_left.v4;
		lz = self.cx_lut_left.v5;
		lv1 = self.cx_lut_left.v1;
		nl = ((pny * self.cx_lut_left.v3) * ny);
		if (fc <= 0.495) {
			u = (dc * lv0);
			D = (dm * lv1);
			nd = nl;
			cp = lp;
			cz = lz;
		} else {
			cu_3 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
			cb_3 (self.cx_lut_bridge, (base + 65536.0), fc, self.cx_logq, g);
			u = (dc * exp (((((1.0 - self.cx_t) * log (lv0)) + (self.cx_t * self.cx_lut_upper.v0)) + (self.cx_e * self.cx_lut_bridge.v0))));
			D = (dm * exp (((((1.0 - self.cx_t) * log (lv1)) + (self.cx_t * self.cx_lut_upper.v1)) + (self.cx_e * self.cx_lut_bridge.v1))));
			nr = (nl / (dm * lv1));
			nd = (D * exp (((((1.0 - self.cx_t) * log (most (nr, 1e-30))) + (self.cx_t * self.cx_lut_upper.v2)) + (self.cx_e * self.cx_lut_bridge.v2))));
			cp = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lp))) + (self.cx_t * self.cx_lut_upper.v3))));
			cz = (1.0 - exp (((((1.0 - self.cx_t) * log ((1.0 - lz))) + (self.cx_t * self.cx_lut_upper.v4)) + (self.cx_e * self.cx_lut_bridge.v3))));
		}
	} else {
		cu_3 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
		u = (dc * exp (self.cx_lut_upper.v0));
		D = (dm * exp (self.cx_lut_upper.v1));
		nd = (D * exp (self.cx_lut_upper.v2));
		cp = (1.0 - exp (self.cx_lut_upper.v3));
		cz = (1.0 - exp (self.cx_lut_upper.v4));
	}
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = u;
	nn = ((pny * ny) * r);
	nd *= r;
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = (((ns + nn) + (2.0 * nd)) * inv);
	self.mc_gain = 1.0;
	self.mc_first = 0.0;
	self.mc_prepared = 1.0;
	root = sqrt ((u * ny));
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * inv);
	out_o.mp = ((2.0 * (u + root)) * inv);
	out_o.mq = ((2.0 * (ny + root)) * inv);
	out_o.mo1 = ((nn - (ny * self.m0)) * ir);
	out_o.mt = (ny * ir);
	out_o.jp = ((2.0 * u) * inv);
	out_o.jq = ((2.0 * ny) * inv);
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cl_3 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 3.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 3.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 1773.0), (base + 1800.0), 17.0);
		ml_bind (self.qcoord, (base + 1790.0), (base + 1816.0), 9.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 2016.0) + (((((fi * 9.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 54.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 5.0);
			a += (tf * (m (p1 + 5.0) - a));
			b = m (p2 + 5.0);
			b += (tf * (m (p3 + 5.0) - b));
			self.qa5 = a;
			self.qb5 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v5 = (self.qa5 + (tQ * self.qb5));
		self.v3 = (self.qa3 + (tQ * self.qb3));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 2016.0) + (((((fi * 9.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 54.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			a = m (p0 + 5.0);
			b = m (p1 + 5.0);
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
			self.a5 = a;
			self.b5 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v4 = (self.a4 + (tf * self.b4));
		self.v5 = (self.a5 + (tf * self.b5));
		self.v3 = (self.a3 + (tf * self.b3));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cu_3 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 3.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 3.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 1183.0), (base + 1218.0), 21.0);
		ml_bind (self.qcoord, (base + 1204.0), (base + 1238.0), 13.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 1250.0) + (((((fi * 13.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 78.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 2.0);
			a += (tf * (m (p1 + 2.0) - a));
			b = m (p2 + 2.0);
			b += (tf * (m (p3 + 2.0) - b));
			self.qa2 = a;
			self.qb2 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v2 = (self.qa2 + (tQ * self.qb2));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 1250.0) + (((((fi * 13.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 78.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			a = m (p0 + 2.0);
			b = m (p1 + 2.0);
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
			self.a2 = a;
			self.b2 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v3 = (self.a3 + (tf * self.b3));
		self.v4 = (self.a4 + (tf * self.b4));
		self.v2 = (self.a2 + (tf * self.b2));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cb_3 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 3.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 3.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 901.0), (base + 926.0), 10.0);
		ml_bind (self.qcoord, (base + 911.0), (base + 935.0), 14.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 948.0) + (((((fi * 14.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 84.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 2.0);
			a += (tf * (m (p1 + 2.0) - a));
			b = m (p2 + 2.0);
			b += (tf * (m (p3 + 2.0) - b));
			self.qa2 = a;
			self.qb2 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v2 = (self.qa2 + (tQ * self.qb2));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 948.0) + (((((fi * 14.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 84.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			a = m (p0 + 2.0);
			b = m (p1 + 2.0);
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
			self.a2 = a;
			self.b2 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v3 = (self.a3 + (tf * self.b3));
		self.v2 = (self.a2 + (tf * self.b2));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S, class O0> double cx_4_2 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double nf = 0, nq = 0, ng = 0, field = 0, fp = 0, fz = 0, z = 0, v = 0, wp = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, u = 0, D = 0, nd = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = exp ((g * 0.02878231366242557));
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
		self.cx_ih = (1.0 / self.cx_h);
		self.shelf_span = ((self.cx_a > 1.0) ? (1.0 / (self.cx_a - 1.0)) : 0.0);
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
		self.cx_z = (0.5 * self.cx_iq);
		z = ((self.cx_z * self.cx_z) - 1.0);
		self.cx_real = ((z >= 0.0) ? 1.0 : 0.0);
		self.cx_sp = sqrt (fabs (z));
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w * self.cx_ih);
	if (yes (self.cx_real)) {
		r = exp ((wp * ((-self.cx_z) + self.cx_sp)));
		v = exp ((wp * ((-self.cx_z) - self.cx_sp)));
		dc = ((1.0 - r) * (1.0 - v));
		ny = ((1.0 + r) * (1.0 + v));
		dm = (1.0 - (r * v));
	} else {
		r = exp (((-wp) * self.cx_z));
		ang = (wp * self.cx_sp);
		v = (1.0 - r);
		dm = (v * (1.0 + r));
		if (ang >= 3.141592653589793) {
			dc = ((1.0 + r) * (1.0 + r));
			ny = (v * v);
		} else if (ang <= 1.5707963267948966) {
			ang = sin ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			dc = ((v * v) + ang);
			ny = (((1.0 + r) * (1.0 + r)) - ang);
		} else {
			ang = cos ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			ny = ((v * v) + ang);
			dc = (((1.0 + r) * (1.0 + r)) - ang);
		}
	}
	z = ((self.cx_linear * self.cx_xx) - self.cx_a);
	v = (self.cx_xx - self.cx_a);
	pny = sqrt ((((z * z) + ((self.cx_a * self.cx_linear) * self.cx_vv)) / ((v * v) + (self.cx_a * self.cx_vv))));
	fz = (self.cx_x * self.cx_h);
	fp = (self.cx_x * self.cx_ih);
	field = ((fz < 1.0) ? fz : ((fp > 1.0) ? (1.0 + fp) : (1.0 + ((fz - 1.0) * self.shelf_span))));
	cs_shelf (self.cx_lut_upper, (base + 90740.0), field, self.cx_logq, g);
	u = (dc * exp (self.cx_lut_upper.v0));
	D = (dm * exp (self.cx_lut_upper.v1));
	nd = (D * exp (self.cx_lut_upper.v2));
	cp = (1.0 - exp (self.cx_lut_upper.v3));
	cz = (1.0 - exp (self.cx_lut_upper.v4));
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = (self.cx_linear * u);
	nn = ((pny * ny) * r);
	nd *= r;
	if (yes (flip)) {
		z = u;
		u = ns;
		ns = z;
		z = ny;
		ny = nn;
		nn = z;
		z = D;
		D = nd;
		nd = z;
		z = cp;
		cp = cz;
		cz = z;
		s = (1.0 / s);
	}
	if (yes (hs)) {
		z = (yes (negative) ? (1.0 / self.cx_linear) : self.cx_linear);
		ns *= z;
		nn *= z;
		nd *= z;
	}
	if (g == 0.0) {
		ns = u;
		nn = ny;
		nd = D;
		cz = cp;
		s = 1.0;
	}
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = (((ns + nn) + (2.0 * nd)) * inv);
	self.mc_gain = (yes (hs) ? 1.0 : (yes (negative) ? (1.0 / self.cx_linear) : self.cx_linear));
	self.mc_first = 0.0;
	self.mc_prepared = 1.0;
	root = sqrt ((u * ny));
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * inv);
	out_o.mp = ((2.0 * (u + root)) * inv);
	out_o.mq = ((2.0 * (ny + root)) * inv);
	out_o.mo1 = ((nn - (ny * self.m0)) * ir);
	out_o.mt = (ny * ir);
	out_o.jp = ((2.0 * u) * inv);
	out_o.jq = ((2.0 * ny) * inv);
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cs_shelf (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 9.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 9.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 0.0), (base + 75.0), 44.0);
		ml_bind (self.qcoord, (base + 44.0), (base + 118.0), 15.0);
		ml_bind (self.gc, (base + 59.0), (base + 132.0), 16.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	if (!yes (self.vg) || (self.gval != Gain)) {
		ml_coord (self.gc, Gain);
		self.vg = 1.0;
		self.gval = Gain;
	}
	gi = self.gc.cell;
	tg = self.gc.mix;
	if ((field == self.lf) && (Gain == self.lg)) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 147.0) + (((((fi * 15.0) + qi) * 16.0) + gi) * 5.0));
			p1 = (p0 + 1200.0);
			p2 = (p0 + 80.0);
			p3 = (p1 + 80.0);
			p4 = (p0 + 5.0);
			p5 = (p1 + 5.0);
			p6 = (p2 + 5.0);
			p7 = (p3 + 5.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			c = m (p4 + 0.0);
			c += (tf * (m (p5 + 0.0) - c));
			D = m (p6 + 0.0);
			D += (tf * (m (p7 + 0.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			c = m (p4 + 1.0);
			c += (tf * (m (p5 + 1.0) - c));
			D = m (p6 + 1.0);
			D += (tf * (m (p7 + 1.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			c = m (p4 + 3.0);
			c += (tf * (m (p5 + 3.0) - c));
			D = m (p6 + 3.0);
			D += (tf * (m (p7 + 3.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			c = m (p4 + 4.0);
			c += (tf * (m (p5 + 4.0) - c));
			D = m (p6 + 4.0);
			D += (tf * (m (p7 + 4.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 2.0);
			a += (tf * (m (p1 + 2.0) - a));
			b = m (p2 + 2.0);
			b += (tf * (m (p3 + 2.0) - b));
			c = m (p4 + 2.0);
			c += (tf * (m (p5 + 2.0) - c));
			D = m (p6 + 2.0);
			D += (tf * (m (p7 + 2.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa2 = a;
			self.qb2 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v2 = (self.qa2 + (tQ * self.qb2));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 147.0) + (((((fi * 15.0) + qi) * 16.0) + gi) * 5.0));
			p1 = (p0 + 1200.0);
			p2 = (p0 + 80.0);
			p3 = (p1 + 80.0);
			p4 = (p0 + 5.0);
			p5 = (p1 + 5.0);
			p6 = (p2 + 5.0);
			p7 = (p3 + 5.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			c = m (p4 + 0.0);
			D = m (p5 + 0.0);
			c += (tQ * (m (p6 + 0.0) - c));
			D += (tQ * (m (p7 + 0.0) - D));
			self.c0 = (c - a);
			self.d0 = (((D - c) - b) + a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			c = m (p4 + 1.0);
			D = m (p5 + 1.0);
			c += (tQ * (m (p6 + 1.0) - c));
			D += (tQ * (m (p7 + 1.0) - D));
			self.c1 = (c - a);
			self.d1 = (((D - c) - b) + a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			c = m (p4 + 3.0);
			D = m (p5 + 3.0);
			c += (tQ * (m (p6 + 3.0) - c));
			D += (tQ * (m (p7 + 3.0) - D));
			self.c3 = (c - a);
			self.d3 = (((D - c) - b) + a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			c = m (p4 + 4.0);
			D = m (p5 + 4.0);
			c += (tQ * (m (p6 + 4.0) - c));
			D += (tQ * (m (p7 + 4.0) - D));
			self.c4 = (c - a);
			self.d4 = (((D - c) - b) + a);
			a = m (p0 + 2.0);
			b = m (p1 + 2.0);
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
			self.a2 = a;
			self.b2 = (b - a);
			c = m (p4 + 2.0);
			D = m (p5 + 2.0);
			c += (tQ * (m (p6 + 2.0) - c));
			D += (tQ * (m (p7 + 2.0) - D));
			self.c2 = (c - a);
			self.d2 = (((D - c) - b) + a);
		}
		if (Gain == self.lg) {
			if (!yes (self.pgready) || (self.ptg != tg)) {
				self.pgready = 1.0;
				self.ptg = tg;
				self.ga0 = (self.a0 + (tg * self.c0));
				self.gb0 = (self.b0 + (tg * self.d0));
				self.ga1 = (self.a1 + (tg * self.c1));
				self.gb1 = (self.b1 + (tg * self.d1));
				self.ga3 = (self.a3 + (tg * self.c3));
				self.gb3 = (self.b3 + (tg * self.d3));
				self.ga4 = (self.a4 + (tg * self.c4));
				self.gb4 = (self.b4 + (tg * self.d4));
				self.ga2 = (self.a2 + (tg * self.c2));
				self.gb2 = (self.b2 + (tg * self.d2));
			}
			self.v0 = (self.ga0 + (tf * self.gb0));
			self.v1 = (self.ga1 + (tf * self.gb1));
			self.v3 = (self.ga3 + (tf * self.gb3));
			self.v4 = (self.ga4 + (tf * self.gb4));
			self.v2 = (self.ga2 + (tf * self.gb2));
		} else if (field == self.lf) {
			if (!yes (self.pfready) || (self.ptf != tf)) {
				self.pfready = 1.0;
				self.ptf = tf;
				self.fa0 = (self.a0 + (tf * self.b0));
				self.fb0 = (self.c0 + (tf * self.d0));
				self.fa1 = (self.a1 + (tf * self.b1));
				self.fb1 = (self.c1 + (tf * self.d1));
				self.fa3 = (self.a3 + (tf * self.b3));
				self.fb3 = (self.c3 + (tf * self.d3));
				self.fa4 = (self.a4 + (tf * self.b4));
				self.fb4 = (self.c4 + (tf * self.d4));
				self.fa2 = (self.a2 + (tf * self.b2));
				self.fb2 = (self.c2 + (tf * self.d2));
			}
			self.v0 = (self.fa0 + (tg * self.fb0));
			self.v1 = (self.fa1 + (tg * self.fb1));
			self.v3 = (self.fa3 + (tg * self.fb3));
			self.v4 = (self.fa4 + (tg * self.fb4));
			self.v2 = (self.fa2 + (tg * self.fb2));
		} else {
			self.v0 = ((self.a0 + (tf * self.b0)) + (tg * (self.c0 + (tf * self.d0))));
			self.v1 = ((self.a1 + (tf * self.b1)) + (tg * (self.c1 + (tf * self.d1))));
			self.v3 = ((self.a3 + (tf * self.b3)) + (tg * (self.c3 + (tf * self.d3))));
			self.v4 = ((self.a4 + (tf * self.b4)) + (tg * (self.c4 + (tf * self.d4))));
			self.v2 = ((self.a2 + (tf * self.b2)) + (tg * (self.c2 + (tf * self.d2))));
		}
		self.lf = field;
		self.lg = Gain;
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S, class O0> double cx_5_2 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double nf = 0, nq = 0, ng = 0, z = 0, v = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, lv0 = 0, lv1 = 0, lp = 0, lz = 0, nl = 0, u = 0, D = 0, nd = 0, nr = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = 1.0;
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
		if ((fc > 0.495) && (fc < 0.499)) {
			z = ((fc - 0.495) * 250.0);
			self.cx_t = ((z * z) * (3.0 - (2.0 * z)));
			self.cx_e = ((4.0 * self.cx_t) * (1.0 - self.cx_t));
		}
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
		self.cx_dr = (self.cx_xx - 1.0);
		self.cx_drr = (self.cx_dr * self.cx_dr);
	}
	if (yes (nq) || !yes (self.cx_ready)) {
		self.cx_z = (0.5 * (self.cx_iq / 1.0));
		z = ((self.cx_z * self.cx_z) - 1.0);
		self.cx_real = ((z >= 0.0) ? 1.0 : 0.0);
		self.cx_sp = sqrt (fabs (z));
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w / 1.0);
	if (yes (self.cx_real)) {
		r = exp ((wp * ((-self.cx_z) + self.cx_sp)));
		v = exp ((wp * ((-self.cx_z) - self.cx_sp)));
		dc = ((1.0 - r) * (1.0 - v));
		ny = ((1.0 + r) * (1.0 + v));
		dm = (1.0 - (r * v));
	} else {
		r = exp (((-wp) * self.cx_z));
		ang = (wp * self.cx_sp);
		v = (1.0 - r);
		dm = (v * (1.0 + r));
		if (ang >= 3.141592653589793) {
			dc = ((1.0 + r) * (1.0 + r));
			ny = (v * v);
		} else if (ang <= 1.5707963267948966) {
			ang = sin ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			dc = ((v * v) + ang);
			ny = (((1.0 + r) * (1.0 + r)) - ang);
		} else {
			ang = cos ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			ny = ((v * v) + ang);
			dc = (((1.0 + r) * (1.0 + r)) - ang);
		}
	}
	pny = (self.cx_v / sqrt ((self.cx_drr + self.cx_vv)));
	if (fc < 0.499) {
		cl_5 (self.cx_lut_left, base, most (fc, 0.0010000000474974513), self.cx_logq, g);
		lv0 = self.cx_lut_left.v0;
		lp = self.cx_lut_left.v4;
		lz = self.cx_lut_left.v5;
		lv1 = self.cx_lut_left.v1;
		nl = (((0.5 * pny) * self.cx_lut_left.v3) * ny);
		if (fc <= 0.495) {
			u = (dc * lv0);
			D = (dm * lv1);
			nd = nl;
			cp = lp;
			cz = lz;
		} else {
			cu_5 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
			cb_5 (self.cx_lut_bridge, (base + 65536.0), fc, self.cx_logq, g);
			u = (dc * exp (((((1.0 - self.cx_t) * log (lv0)) + (self.cx_t * self.cx_lut_upper.v0)) + (self.cx_e * self.cx_lut_bridge.v0))));
			D = (dm * exp (((((1.0 - self.cx_t) * log (lv1)) + (self.cx_t * self.cx_lut_upper.v1)) + (self.cx_e * self.cx_lut_bridge.v1))));
			nr = (nl / (dm * lv1));
			nd = (D * exp (((((1.0 - self.cx_t) * log (most (nr, 1e-30))) + (self.cx_t * self.cx_lut_upper.v2)) + (self.cx_e * self.cx_lut_bridge.v2))));
			cp = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lp))) + (self.cx_t * self.cx_lut_upper.v3))));
			cz = (1.0 - exp (((((1.0 - self.cx_t) * log ((1.0 - lz))) + (self.cx_t * self.cx_lut_upper.v4)) + (self.cx_e * self.cx_lut_bridge.v3))));
		}
	} else {
		cu_5 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
		u = (dc * exp (self.cx_lut_upper.v0));
		D = (dm * exp (self.cx_lut_upper.v1));
		nd = (D * exp (self.cx_lut_upper.v2));
		cp = (1.0 - exp (self.cx_lut_upper.v3));
		cz = (1.0 - exp (self.cx_lut_upper.v4));
	}
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = 0.0;
	nn = ((pny * ny) * r);
	nd *= r;
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = (((ns + nn) + (2.0 * nd)) * inv);
	self.mc_gain = 0.0;
	self.mc_first = 0.0;
	self.mc_prepared = 1.0;
	root = sqrt ((u * ny));
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * inv);
	out_o.mp = ((2.0 * (u + root)) * inv);
	out_o.mq = ((2.0 * (ny + root)) * inv);
	out_o.mo1 = ((nn - (ny * self.m0)) * ir);
	out_o.mt = (ny * ir);
	out_o.jp = ((2.0 * u) * inv);
	out_o.jq = ((2.0 * ny) * inv);
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cl_5 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 5.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 5.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 4095.0), (base + 4122.0), 17.0);
		ml_bind (self.qcoord, (base + 4112.0), (base + 4138.0), 9.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 4338.0) + (((((fi * 9.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 54.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 5.0);
			a += (tf * (m (p1 + 5.0) - a));
			b = m (p2 + 5.0);
			b += (tf * (m (p3 + 5.0) - b));
			self.qa5 = a;
			self.qb5 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v5 = (self.qa5 + (tQ * self.qb5));
		self.v3 = (self.qa3 + (tQ * self.qb3));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 4338.0) + (((((fi * 9.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 54.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			a = m (p0 + 5.0);
			b = m (p1 + 5.0);
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
			self.a5 = a;
			self.b5 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v4 = (self.a4 + (tf * self.b4));
		self.v5 = (self.a5 + (tf * self.b5));
		self.v3 = (self.a3 + (tf * self.b3));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cu_5 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 5.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 5.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 4593.0), (base + 4628.0), 21.0);
		ml_bind (self.qcoord, (base + 4614.0), (base + 4648.0), 13.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 4660.0) + (((((fi * 13.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 78.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 2.0);
			a += (tf * (m (p1 + 2.0) - a));
			b = m (p2 + 2.0);
			b += (tf * (m (p3 + 2.0) - b));
			self.qa2 = a;
			self.qb2 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v2 = (self.qa2 + (tQ * self.qb2));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 4660.0) + (((((fi * 13.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 78.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			a = m (p0 + 2.0);
			b = m (p1 + 2.0);
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
			self.a2 = a;
			self.b2 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v3 = (self.a3 + (tf * self.b3));
		self.v4 = (self.a4 + (tf * self.b4));
		self.v2 = (self.a2 + (tf * self.b2));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cb_5 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 5.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 5.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 2675.0), (base + 2700.0), 10.0);
		ml_bind (self.qcoord, (base + 2685.0), (base + 2709.0), 14.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	gi = (tg = 0.0);
	if (field == self.lf) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 2722.0) + (((((fi * 14.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 84.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 2.0);
			a += (tf * (m (p1 + 2.0) - a));
			b = m (p2 + 2.0);
			b += (tf * (m (p3 + 2.0) - b));
			self.qa2 = a;
			self.qb2 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v2 = (self.qa2 + (tQ * self.qb2));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 2722.0) + (((((fi * 14.0) + qi) * 1.0) + gi) * 6.0));
			p1 = (p0 + 84.0);
			p2 = (p0 + 6.0);
			p3 = (p1 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			a = m (p0 + 2.0);
			b = m (p1 + 2.0);
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
			self.a2 = a;
			self.b2 = (b - a);
		}
		self.v0 = (self.a0 + (tf * self.b0));
		self.v1 = (self.a1 + (tf * self.b1));
		self.v3 = (self.a3 + (tf * self.b3));
		self.v2 = (self.a2 + (tf * self.b2));
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S, class O0> double cx_7_2 (S& self, O0& out_o, double base, double fc, double Q, double g, double flip, double hs, double negative)
{
	double jfast = 0, jbuild = 0, jx = 0, jy = 0, jz = 0, jw = 0, jgh = 0, jgi = 0, jfa = 0, jfb = 0, jfc = 0, jfd = 0, jv0 = 0, jv1 = 0, jv3 = 0, jv4 = 0, jv2 = 0, nf = 0, nq = 0, ng = 0, z = 0, v = 0, wp = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, r = 0, ang = 0, dc = 0, ny = 0, dm = 0, pny = 0, lv0 = 0, lv1 = 0, lp = 0, lz = 0, nl = 0, u = 0, D = 0, nd = 0, nr = 0, cp = 0, cz = 0, s = 0, ns = 0, nn = 0, inv = 0, root = 0, ir = 0;
	nf = ((!yes (self.cx_ready) || (self.cx_fc != fc)) ? 1.0 : 0.0);
	nq = ((!yes (self.cx_ready) || (self.cx_q != Q)) ? 1.0 : 0.0);
	ng = ((!yes (self.cx_ready) || (self.cx_dbmag != g)) ? 1.0 : 0.0);
	if (yes (ng)) {
		self.cx_dbmag = g;
		self.cx_h = exp ((g * 0.02878231366242557));
		self.cx_a = (self.cx_h * self.cx_h);
		self.cx_linear = (self.cx_a * self.cx_a);
		self.cx_ih = 1.0;
	}
	if (yes (nq)) {
		self.cx_q = Q;
		self.cx_iq = (1.0 / Q);
		self.cx_logq = (log (Q) * 1.4426950408889634);
	}
	if (yes (nf)) {
		self.cx_fc = fc;
		self.cx_w = (6.283185307179586 * fc);
		self.cx_x = (2.0 * fc);
		self.cx_xx = (self.cx_x * self.cx_x);
		if ((fc > 0.495) && (fc < 0.499)) {
			z = ((fc - 0.495) * 250.0);
			self.cx_t = ((z * z) * (3.0 - (2.0 * z)));
			self.cx_e = ((4.0 * self.cx_t) * (1.0 - self.cx_t));
		}
	}
	if (yes (nf) || yes (nq)) {
		self.cx_v = (self.cx_x * self.cx_iq);
		self.cx_vv = (self.cx_v * self.cx_v);
		self.cx_dr = (self.cx_xx - 1.0);
		self.cx_drr = (self.cx_dr * self.cx_dr);
	}
	if (yes (nq) || yes (ng)) {
		self.cx_z = (0.5 * (self.cx_iq / self.cx_a));
		z = ((self.cx_z * self.cx_z) - 1.0);
		self.cx_real = ((z >= 0.0) ? 1.0 : 0.0);
		self.cx_sp = sqrt (fabs (z));
		self.cx_zb = ((0.5 * self.cx_iq) * self.cx_a);
		z = ((self.cx_zb * self.cx_zb) - 1.0);
		self.cx_realb = ((z >= 0.0) ? 1.0 : 0.0);
		self.cx_spb = sqrt (fabs (z));
	}
	if (yes (nf) || yes (nq)) {
		self.cx_jvalid = 0.0;
		self.cx_epoch += 1.0;
		jfast = (jbuild = 0.0);
	} else {
		jfast = (((((yes (self.cx_jvalid) && (g >= self.cx_glo)) && (g <= self.cx_ghi)) && (self.cx_h >= self.cx_hlo)) && (self.cx_h <= self.cx_hhi)) ? 1.0 : 0.0);
		if ((((!yes (jfast) && !yes (nf)) && !yes (nq)) && (fc > 0.495)) && (fc < 0.499)) {
			if ((((((self.cx_slot0.epoch == self.cx_epoch) && yes (self.cx_slot0.valid)) && (g >= self.cx_slot0.glo)) && (g <= self.cx_slot0.ghi)) && (self.cx_h >= self.cx_slot0.hlo)) && (self.cx_h <= self.cx_slot0.hhi)) {
				cx_load_7_2_0 (self);
				jfast = 1.0;
			} else if ((((((self.cx_slot1.epoch == self.cx_epoch) && yes (self.cx_slot1.valid)) && (g >= self.cx_slot1.glo)) && (g <= self.cx_slot1.ghi)) && (self.cx_h >= self.cx_slot1.hlo)) && (self.cx_h <= self.cx_slot1.hhi)) {
				cx_load_7_2_1 (self);
				jfast = 1.0;
			} else if ((((((self.cx_slot2.epoch == self.cx_epoch) && yes (self.cx_slot2.valid)) && (g >= self.cx_slot2.glo)) && (g <= self.cx_slot2.ghi)) && (self.cx_h >= self.cx_slot2.hlo)) && (self.cx_h <= self.cx_slot2.hhi)) {
				cx_load_7_2_2 (self);
				jfast = 1.0;
			} else if ((((((self.cx_slot3.epoch == self.cx_epoch) && yes (self.cx_slot3.valid)) && (g >= self.cx_slot3.glo)) && (g <= self.cx_slot3.ghi)) && (self.cx_h >= self.cx_slot3.hlo)) && (self.cx_h <= self.cx_slot3.hhi)) {
				cx_load_7_2_3 (self);
				jfast = 1.0;
			}
		}
		jbuild = ((((((!yes (jfast) && !yes (nf)) && !yes (nq)) && yes (ng)) && (fc > 0.495)) && (fc < 0.499)) ? 1.0 : 0.0);
	}
	self.cx_ready = 1.0;
	wp = (self.cx_w / 1.0);
	if (yes (self.cx_real)) {
		r = exp ((wp * ((-self.cx_z) + self.cx_sp)));
		v = exp ((wp * ((-self.cx_z) - self.cx_sp)));
		dc = ((1.0 - r) * (1.0 - v));
		ny = ((1.0 + r) * (1.0 + v));
		dm = (1.0 - (r * v));
	} else {
		r = exp (((-wp) * self.cx_z));
		ang = (wp * self.cx_sp);
		v = (1.0 - r);
		dm = (v * (1.0 + r));
		if (ang >= 3.141592653589793) {
			dc = ((1.0 + r) * (1.0 + r));
			ny = (v * v);
		} else if (ang <= 1.5707963267948966) {
			ang = sin ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			dc = ((v * v) + ang);
			ny = (((1.0 + r) * (1.0 + r)) - ang);
		} else {
			ang = cos ((0.5 * ang));
			ang = (((4.0 * r) * ang) * ang);
			ny = ((v * v) + ang);
			dc = (((1.0 + r) * (1.0 + r)) - ang);
		}
	}
	pny = sqrt (((self.cx_drr + (self.cx_linear * self.cx_vv)) / (self.cx_drr + (self.cx_vv / self.cx_linear))));
	if (fc < 0.499) {
		if (yes (jfast)) {
			self.cx_lut_left.v0 = (self.cx_jl0a + (self.cx_jl0c * g));
			self.cx_lut_left.v1 = (self.cx_jl1a + (self.cx_jl1c * g));
			self.cx_lut_left.v4 = (self.cx_jl4a + (self.cx_jl4c * g));
			self.cx_lut_left.v5 = (self.cx_jl5a + (self.cx_jl5c * g));
			self.cx_lut_left.v3 = (self.cx_jl3a + (self.cx_jl3c * g));
		} else {
			cl_8 (self.cx_lut_left, base, most (fc, 0.0010000000474974513), self.cx_logq, g);
		}
		lv0 = self.cx_lut_left.v0;
		lp = self.cx_lut_left.v4;
		lz = self.cx_lut_left.v5;
		lv1 = self.cx_lut_left.v1;
		wp = self.cx_w;
		if (yes (self.cx_realb)) {
			r = exp ((wp * ((-self.cx_zb) + self.cx_spb)));
			v = exp ((wp * ((-self.cx_zb) - self.cx_spb)));
			b1 = ((1.0 - r) * (1.0 - v));
			b2 = (1.0 - (r * v));
		} else {
			r = exp (((-wp) * self.cx_zb));
			ang = (wp * self.cx_spb);
			v = (1.0 - r);
			b2 = (v * (1.0 + r));
			if (ang >= 3.141592653589793) {
				b1 = ((1.0 + r) * (1.0 + r));
			} else {
				ang = sin ((0.5 * ang));
				b1 = ((v * v) + (((4.0 * r) * ang) * ang));
			}
		}
		nl = (((dc * 1.0) * b2) * (self.cx_lut_left.v3 / b1));
		if (g == 0.0) {
			lz = lp;
			nl = (dm * lv1);
		}
		if (fc <= 0.495) {
			u = (dc * lv0);
			D = (dm * lv1);
			nd = nl;
			cp = lp;
			cz = lz;
		} else {
			if (yes (jfast)) {
				jv0 = (self.cx_ju0a + (self.cx_ju0c * g));
				jv1 = (self.cx_ju1a + (self.cx_ju1c * g));
				jv3 = (self.cx_ju3a + (self.cx_ju3c * g));
				jv4 = (self.cx_ju4a + (self.cx_ju4c * g));
				jv2 = (self.cx_ju2a + (self.cx_ju2c * g));
			} else {
				cu_10 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
				cb_8 (self.cx_lut_bridge, (base + 65536.0), fc, self.cx_logq, g);
				jv0 = ((self.cx_t * self.cx_lut_upper.v0) + (self.cx_e * self.cx_lut_bridge.v0));
				jv1 = ((self.cx_t * self.cx_lut_upper.v1) + (self.cx_e * self.cx_lut_bridge.v1));
				jv3 = (self.cx_t * self.cx_lut_upper.v3);
				jv4 = ((self.cx_t * self.cx_lut_upper.v4) + (self.cx_e * self.cx_lut_bridge.v3));
				jv2 = ((self.cx_t * self.cx_lut_upper.v2) + (self.cx_e * self.cx_lut_bridge.v2));
				if (yes (jbuild)) {
					self.cx_glo = most (self.cx_lut_left.gc.lo, most (self.cx_lut_upper.gc.lo, self.cx_lut_bridge.gc.lo));
					self.cx_ghi = least (self.cx_lut_left.gc.hi, least (self.cx_lut_upper.gc.hi, self.cx_lut_bridge.gc.hi));
					self.cx_hlo = 0.0;
					self.cx_hhi = 1000000000.0;
					jy = 0.0;
					jz = self.cx_lut_left.f_ns.mix;
					jx = self.cx_lut_left.gc.inv;
					jw = ((-self.cx_lut_left.gc.lo) * jx);
					jfa = (self.cx_lut_left.a0 + (jz * self.cx_lut_left.b0));
					jfb = (jy * self.cx_lut_left.b0);
					jfc = (self.cx_lut_left.c0 + (jz * self.cx_lut_left.d0));
					jfd = (jy * self.cx_lut_left.d0);
					self.cx_jl0a = (jfa + (jw * jfc));
					self.cx_jl0b = (jfb + (jw * jfd));
					self.cx_jl0c = (jx * jfc);
					self.cx_jl0d = (jx * jfd);
					jfa = (self.cx_lut_left.a1 + (jz * self.cx_lut_left.b1));
					jfb = (jy * self.cx_lut_left.b1);
					jfc = (self.cx_lut_left.c1 + (jz * self.cx_lut_left.d1));
					jfd = (jy * self.cx_lut_left.d1);
					self.cx_jl1a = (jfa + (jw * jfc));
					self.cx_jl1b = (jfb + (jw * jfd));
					self.cx_jl1c = (jx * jfc);
					self.cx_jl1d = (jx * jfd);
					jfa = (self.cx_lut_left.a4 + (jz * self.cx_lut_left.b4));
					jfb = (jy * self.cx_lut_left.b4);
					jfc = (self.cx_lut_left.c4 + (jz * self.cx_lut_left.d4));
					jfd = (jy * self.cx_lut_left.d4);
					self.cx_jl4a = (jfa + (jw * jfc));
					self.cx_jl4b = (jfb + (jw * jfd));
					self.cx_jl4c = (jx * jfc);
					self.cx_jl4d = (jx * jfd);
					jfa = (self.cx_lut_left.a5 + (jz * self.cx_lut_left.b5));
					jfb = (jy * self.cx_lut_left.b5);
					jfc = (self.cx_lut_left.c5 + (jz * self.cx_lut_left.d5));
					jfd = (jy * self.cx_lut_left.d5);
					self.cx_jl5a = (jfa + (jw * jfc));
					self.cx_jl5b = (jfb + (jw * jfd));
					self.cx_jl5c = (jx * jfc);
					self.cx_jl5d = (jx * jfd);
					jfa = (self.cx_lut_left.a3 + (jz * self.cx_lut_left.b3));
					jfb = (jy * self.cx_lut_left.b3);
					jfc = (self.cx_lut_left.c3 + (jz * self.cx_lut_left.d3));
					jfd = (jy * self.cx_lut_left.d3);
					self.cx_jl3a = (jfa + (jw * jfc));
					self.cx_jl3b = (jfb + (jw * jfd));
					self.cx_jl3c = (jx * jfc);
					self.cx_jl3d = (jx * jfd);
					jy = 0.0;
					jz = self.cx_lut_upper.f_ns.mix;
					jx = self.cx_lut_upper.gc.inv;
					jw = ((-self.cx_lut_upper.gc.lo) * jx);
					jfa = (self.cx_lut_upper.a0 + (jz * self.cx_lut_upper.b0));
					jfb = (jy * self.cx_lut_upper.b0);
					jfc = (self.cx_lut_upper.c0 + (jz * self.cx_lut_upper.d0));
					jfd = (jy * self.cx_lut_upper.d0);
					self.cx_ju0a = (jfa + (jw * jfc));
					self.cx_ju0b = (jfb + (jw * jfd));
					self.cx_ju0c = (jx * jfc);
					self.cx_ju0d = (jx * jfd);
					jfa = (self.cx_lut_upper.a1 + (jz * self.cx_lut_upper.b1));
					jfb = (jy * self.cx_lut_upper.b1);
					jfc = (self.cx_lut_upper.c1 + (jz * self.cx_lut_upper.d1));
					jfd = (jy * self.cx_lut_upper.d1);
					self.cx_ju1a = (jfa + (jw * jfc));
					self.cx_ju1b = (jfb + (jw * jfd));
					self.cx_ju1c = (jx * jfc);
					self.cx_ju1d = (jx * jfd);
					jfa = (self.cx_lut_upper.a3 + (jz * self.cx_lut_upper.b3));
					jfb = (jy * self.cx_lut_upper.b3);
					jfc = (self.cx_lut_upper.c3 + (jz * self.cx_lut_upper.d3));
					jfd = (jy * self.cx_lut_upper.d3);
					self.cx_ju3a = (jfa + (jw * jfc));
					self.cx_ju3b = (jfb + (jw * jfd));
					self.cx_ju3c = (jx * jfc);
					self.cx_ju3d = (jx * jfd);
					jfa = (self.cx_lut_upper.a4 + (jz * self.cx_lut_upper.b4));
					jfb = (jy * self.cx_lut_upper.b4);
					jfc = (self.cx_lut_upper.c4 + (jz * self.cx_lut_upper.d4));
					jfd = (jy * self.cx_lut_upper.d4);
					self.cx_ju4a = (jfa + (jw * jfc));
					self.cx_ju4b = (jfb + (jw * jfd));
					self.cx_ju4c = (jx * jfc);
					self.cx_ju4d = (jx * jfd);
					jfa = (self.cx_lut_upper.a2 + (jz * self.cx_lut_upper.b2));
					jfb = (jy * self.cx_lut_upper.b2);
					jfc = (self.cx_lut_upper.c2 + (jz * self.cx_lut_upper.d2));
					jfd = (jy * self.cx_lut_upper.d2);
					self.cx_ju2a = (jfa + (jw * jfc));
					self.cx_ju2b = (jfb + (jw * jfd));
					self.cx_ju2c = (jx * jfc);
					self.cx_ju2d = (jx * jfd);
					jx = self.cx_lut_bridge.f_ns.mix;
					jy = self.cx_lut_bridge.gc.inv;
					jz = ((-self.cx_lut_bridge.gc.lo) * jy);
					self.cx_ju0a *= self.cx_t;
					self.cx_ju0b *= self.cx_t;
					self.cx_ju0c *= self.cx_t;
					self.cx_ju0d *= self.cx_t;
					jfa = (self.cx_lut_bridge.a0 + (jx * self.cx_lut_bridge.b0));
					jfb = (self.cx_lut_bridge.c0 + (jx * self.cx_lut_bridge.d0));
					self.cx_ju0a += (self.cx_e * (jfa + (jz * jfb)));
					self.cx_ju0c += ((self.cx_e * jy) * jfb);
					self.cx_ju1a *= self.cx_t;
					self.cx_ju1b *= self.cx_t;
					self.cx_ju1c *= self.cx_t;
					self.cx_ju1d *= self.cx_t;
					jfa = (self.cx_lut_bridge.a1 + (jx * self.cx_lut_bridge.b1));
					jfb = (self.cx_lut_bridge.c1 + (jx * self.cx_lut_bridge.d1));
					self.cx_ju1a += (self.cx_e * (jfa + (jz * jfb)));
					self.cx_ju1c += ((self.cx_e * jy) * jfb);
					self.cx_ju3a *= self.cx_t;
					self.cx_ju3b *= self.cx_t;
					self.cx_ju3c *= self.cx_t;
					self.cx_ju3d *= self.cx_t;
					self.cx_ju4a *= self.cx_t;
					self.cx_ju4b *= self.cx_t;
					self.cx_ju4c *= self.cx_t;
					self.cx_ju4d *= self.cx_t;
					jfa = (self.cx_lut_bridge.a3 + (jx * self.cx_lut_bridge.b3));
					jfb = (self.cx_lut_bridge.c3 + (jx * self.cx_lut_bridge.d3));
					self.cx_ju4a += (self.cx_e * (jfa + (jz * jfb)));
					self.cx_ju4c += ((self.cx_e * jy) * jfb);
					self.cx_ju2a *= self.cx_t;
					self.cx_ju2b *= self.cx_t;
					self.cx_ju2c *= self.cx_t;
					self.cx_ju2d *= self.cx_t;
					jfa = (self.cx_lut_bridge.a2 + (jx * self.cx_lut_bridge.b2));
					jfb = (self.cx_lut_bridge.c2 + (jx * self.cx_lut_bridge.d2));
					self.cx_ju2a += (self.cx_e * (jfa + (jz * jfb)));
					self.cx_ju2c += ((self.cx_e * jy) * jfb);
					self.cx_glo += 1e-06;
					self.cx_ghi -= 1e-06;
					self.cx_hlo *= 1.0000002;
					self.cx_hhi *= 0.9999998;
					self.cx_jvalid = 1.0;
					if (self.cx_slot_next == 0.0) {
						cx_save_7_2_0 (self);
					} else if (self.cx_slot_next == 1.0) {
						cx_save_7_2_1 (self);
					} else if (self.cx_slot_next == 2.0) {
						cx_save_7_2_2 (self);
					} else {
						cx_save_7_2_3 (self);
					}
					self.cx_slot_next = band ((self.cx_slot_next + 1.0), 3.0);
				}
			}
			u = (dc * exp ((((1.0 - self.cx_t) * log (lv0)) + jv0)));
			D = (dm * exp ((((1.0 - self.cx_t) * log (lv1)) + jv1)));
			nr = (nl / (dm * lv1));
			nd = (D * exp ((((1.0 - self.cx_t) * log (most (nr, 1e-30))) + jv2)));
			cp = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lp))) + jv3)));
			cz = (1.0 - exp ((((1.0 - self.cx_t) * log ((1.0 - lz))) + jv4)));
		}
	} else {
		cu_10 (self.cx_lut_upper, (base + 32768.0), fc, self.cx_logq, g);
		u = (dc * exp (self.cx_lut_upper.v0));
		D = (dm * exp (self.cx_lut_upper.v1));
		nd = (D * exp (self.cx_lut_upper.v2));
		cp = (1.0 - exp (self.cx_lut_upper.v3));
		cz = (1.0 - exp (self.cx_lut_upper.v4));
	}
	s = ((1.0 + cp) / (1.0 + cz));
	r = ((1.0 - cp) / ((1.0 - cz) * s));
	ns = u;
	nn = ((pny * ny) * r);
	nd *= r;
	if (yes (flip)) {
		z = u;
		u = ns;
		ns = z;
		z = ny;
		ny = nn;
		nn = z;
		z = D;
		D = nd;
		nd = z;
		z = cp;
		cp = cz;
		cz = z;
		s = (1.0 / s);
	}
	if (yes (hs)) {
		z = (yes (negative) ? (1.0 / self.cx_linear) : self.cx_linear);
		ns *= z;
		nn *= z;
		nd *= z;
	}
	if (g == 0.0) {
		ns = u;
		nn = ny;
		nd = D;
		cz = cp;
		s = 1.0;
	}
	inv = (1.0 / ((u + ny) + (2.0 * D)));
	self.m0 = (((ns + nn) + (2.0 * nd)) * inv);
	self.mc_gain = 1.0;
	self.mc_first = 0.0;
	self.mc_prepared = 1.0;
	root = sqrt ((u * ny));
	ir = (1.0 / root);
	out_o.mr = ((2.0 * root) * inv);
	out_o.mp = ((2.0 * (u + root)) * inv);
	out_o.mq = ((2.0 * (ny + root)) * inv);
	out_o.mo1 = ((nn - (ny * self.m0)) * ir);
	out_o.mt = (ny * ir);
	out_o.jp = ((2.0 * u) * inv);
	out_o.jq = ((2.0 * ny) * inv);
	out_o.md = self.m0;
	out_o.cp = (1.0 + cp);
	out_o.cd = s;
	out_o.co = (1.0 - s);
	return out_o.mo0 = (self.mc_gain - self.m0);
}

template <class S> double cx_load_7_2_0 (S& self)
{
	self.cx_jvalid = self.cx_slot0.valid;
	self.cx_glo = self.cx_slot0.glo;
	self.cx_ghi = self.cx_slot0.ghi;
	self.cx_hlo = self.cx_slot0.hlo;
	self.cx_hhi = self.cx_slot0.hhi;
	self.cx_jl0a = self.cx_slot0.l0a;
	self.cx_jl0b = self.cx_slot0.l0b;
	self.cx_jl0c = self.cx_slot0.l0c;
	self.cx_jl0d = self.cx_slot0.l0d;
	self.cx_jl1a = self.cx_slot0.l1a;
	self.cx_jl1b = self.cx_slot0.l1b;
	self.cx_jl1c = self.cx_slot0.l1c;
	self.cx_jl1d = self.cx_slot0.l1d;
	self.cx_jl4a = self.cx_slot0.l4a;
	self.cx_jl4b = self.cx_slot0.l4b;
	self.cx_jl4c = self.cx_slot0.l4c;
	self.cx_jl4d = self.cx_slot0.l4d;
	self.cx_jl5a = self.cx_slot0.l5a;
	self.cx_jl5b = self.cx_slot0.l5b;
	self.cx_jl5c = self.cx_slot0.l5c;
	self.cx_jl5d = self.cx_slot0.l5d;
	self.cx_jl3a = self.cx_slot0.l3a;
	self.cx_jl3b = self.cx_slot0.l3b;
	self.cx_jl3c = self.cx_slot0.l3c;
	self.cx_jl3d = self.cx_slot0.l3d;
	self.cx_ju0a = self.cx_slot0.u0a;
	self.cx_ju0b = self.cx_slot0.u0b;
	self.cx_ju0c = self.cx_slot0.u0c;
	self.cx_ju0d = self.cx_slot0.u0d;
	self.cx_ju1a = self.cx_slot0.u1a;
	self.cx_ju1b = self.cx_slot0.u1b;
	self.cx_ju1c = self.cx_slot0.u1c;
	self.cx_ju1d = self.cx_slot0.u1d;
	self.cx_ju3a = self.cx_slot0.u3a;
	self.cx_ju3b = self.cx_slot0.u3b;
	self.cx_ju3c = self.cx_slot0.u3c;
	self.cx_ju3d = self.cx_slot0.u3d;
	self.cx_ju4a = self.cx_slot0.u4a;
	self.cx_ju4b = self.cx_slot0.u4b;
	self.cx_ju4c = self.cx_slot0.u4c;
	self.cx_ju4d = self.cx_slot0.u4d;
	self.cx_ju2a = self.cx_slot0.u2a;
	self.cx_ju2b = self.cx_slot0.u2b;
	self.cx_ju2c = self.cx_slot0.u2c;
	return self.cx_ju2d = self.cx_slot0.u2d;
}

template <class S> double cx_load_7_2_1 (S& self)
{
	self.cx_jvalid = self.cx_slot1.valid;
	self.cx_glo = self.cx_slot1.glo;
	self.cx_ghi = self.cx_slot1.ghi;
	self.cx_hlo = self.cx_slot1.hlo;
	self.cx_hhi = self.cx_slot1.hhi;
	self.cx_jl0a = self.cx_slot1.l0a;
	self.cx_jl0b = self.cx_slot1.l0b;
	self.cx_jl0c = self.cx_slot1.l0c;
	self.cx_jl0d = self.cx_slot1.l0d;
	self.cx_jl1a = self.cx_slot1.l1a;
	self.cx_jl1b = self.cx_slot1.l1b;
	self.cx_jl1c = self.cx_slot1.l1c;
	self.cx_jl1d = self.cx_slot1.l1d;
	self.cx_jl4a = self.cx_slot1.l4a;
	self.cx_jl4b = self.cx_slot1.l4b;
	self.cx_jl4c = self.cx_slot1.l4c;
	self.cx_jl4d = self.cx_slot1.l4d;
	self.cx_jl5a = self.cx_slot1.l5a;
	self.cx_jl5b = self.cx_slot1.l5b;
	self.cx_jl5c = self.cx_slot1.l5c;
	self.cx_jl5d = self.cx_slot1.l5d;
	self.cx_jl3a = self.cx_slot1.l3a;
	self.cx_jl3b = self.cx_slot1.l3b;
	self.cx_jl3c = self.cx_slot1.l3c;
	self.cx_jl3d = self.cx_slot1.l3d;
	self.cx_ju0a = self.cx_slot1.u0a;
	self.cx_ju0b = self.cx_slot1.u0b;
	self.cx_ju0c = self.cx_slot1.u0c;
	self.cx_ju0d = self.cx_slot1.u0d;
	self.cx_ju1a = self.cx_slot1.u1a;
	self.cx_ju1b = self.cx_slot1.u1b;
	self.cx_ju1c = self.cx_slot1.u1c;
	self.cx_ju1d = self.cx_slot1.u1d;
	self.cx_ju3a = self.cx_slot1.u3a;
	self.cx_ju3b = self.cx_slot1.u3b;
	self.cx_ju3c = self.cx_slot1.u3c;
	self.cx_ju3d = self.cx_slot1.u3d;
	self.cx_ju4a = self.cx_slot1.u4a;
	self.cx_ju4b = self.cx_slot1.u4b;
	self.cx_ju4c = self.cx_slot1.u4c;
	self.cx_ju4d = self.cx_slot1.u4d;
	self.cx_ju2a = self.cx_slot1.u2a;
	self.cx_ju2b = self.cx_slot1.u2b;
	self.cx_ju2c = self.cx_slot1.u2c;
	return self.cx_ju2d = self.cx_slot1.u2d;
}

template <class S> double cx_load_7_2_2 (S& self)
{
	self.cx_jvalid = self.cx_slot2.valid;
	self.cx_glo = self.cx_slot2.glo;
	self.cx_ghi = self.cx_slot2.ghi;
	self.cx_hlo = self.cx_slot2.hlo;
	self.cx_hhi = self.cx_slot2.hhi;
	self.cx_jl0a = self.cx_slot2.l0a;
	self.cx_jl0b = self.cx_slot2.l0b;
	self.cx_jl0c = self.cx_slot2.l0c;
	self.cx_jl0d = self.cx_slot2.l0d;
	self.cx_jl1a = self.cx_slot2.l1a;
	self.cx_jl1b = self.cx_slot2.l1b;
	self.cx_jl1c = self.cx_slot2.l1c;
	self.cx_jl1d = self.cx_slot2.l1d;
	self.cx_jl4a = self.cx_slot2.l4a;
	self.cx_jl4b = self.cx_slot2.l4b;
	self.cx_jl4c = self.cx_slot2.l4c;
	self.cx_jl4d = self.cx_slot2.l4d;
	self.cx_jl5a = self.cx_slot2.l5a;
	self.cx_jl5b = self.cx_slot2.l5b;
	self.cx_jl5c = self.cx_slot2.l5c;
	self.cx_jl5d = self.cx_slot2.l5d;
	self.cx_jl3a = self.cx_slot2.l3a;
	self.cx_jl3b = self.cx_slot2.l3b;
	self.cx_jl3c = self.cx_slot2.l3c;
	self.cx_jl3d = self.cx_slot2.l3d;
	self.cx_ju0a = self.cx_slot2.u0a;
	self.cx_ju0b = self.cx_slot2.u0b;
	self.cx_ju0c = self.cx_slot2.u0c;
	self.cx_ju0d = self.cx_slot2.u0d;
	self.cx_ju1a = self.cx_slot2.u1a;
	self.cx_ju1b = self.cx_slot2.u1b;
	self.cx_ju1c = self.cx_slot2.u1c;
	self.cx_ju1d = self.cx_slot2.u1d;
	self.cx_ju3a = self.cx_slot2.u3a;
	self.cx_ju3b = self.cx_slot2.u3b;
	self.cx_ju3c = self.cx_slot2.u3c;
	self.cx_ju3d = self.cx_slot2.u3d;
	self.cx_ju4a = self.cx_slot2.u4a;
	self.cx_ju4b = self.cx_slot2.u4b;
	self.cx_ju4c = self.cx_slot2.u4c;
	self.cx_ju4d = self.cx_slot2.u4d;
	self.cx_ju2a = self.cx_slot2.u2a;
	self.cx_ju2b = self.cx_slot2.u2b;
	self.cx_ju2c = self.cx_slot2.u2c;
	return self.cx_ju2d = self.cx_slot2.u2d;
}

template <class S> double cx_load_7_2_3 (S& self)
{
	self.cx_jvalid = self.cx_slot3.valid;
	self.cx_glo = self.cx_slot3.glo;
	self.cx_ghi = self.cx_slot3.ghi;
	self.cx_hlo = self.cx_slot3.hlo;
	self.cx_hhi = self.cx_slot3.hhi;
	self.cx_jl0a = self.cx_slot3.l0a;
	self.cx_jl0b = self.cx_slot3.l0b;
	self.cx_jl0c = self.cx_slot3.l0c;
	self.cx_jl0d = self.cx_slot3.l0d;
	self.cx_jl1a = self.cx_slot3.l1a;
	self.cx_jl1b = self.cx_slot3.l1b;
	self.cx_jl1c = self.cx_slot3.l1c;
	self.cx_jl1d = self.cx_slot3.l1d;
	self.cx_jl4a = self.cx_slot3.l4a;
	self.cx_jl4b = self.cx_slot3.l4b;
	self.cx_jl4c = self.cx_slot3.l4c;
	self.cx_jl4d = self.cx_slot3.l4d;
	self.cx_jl5a = self.cx_slot3.l5a;
	self.cx_jl5b = self.cx_slot3.l5b;
	self.cx_jl5c = self.cx_slot3.l5c;
	self.cx_jl5d = self.cx_slot3.l5d;
	self.cx_jl3a = self.cx_slot3.l3a;
	self.cx_jl3b = self.cx_slot3.l3b;
	self.cx_jl3c = self.cx_slot3.l3c;
	self.cx_jl3d = self.cx_slot3.l3d;
	self.cx_ju0a = self.cx_slot3.u0a;
	self.cx_ju0b = self.cx_slot3.u0b;
	self.cx_ju0c = self.cx_slot3.u0c;
	self.cx_ju0d = self.cx_slot3.u0d;
	self.cx_ju1a = self.cx_slot3.u1a;
	self.cx_ju1b = self.cx_slot3.u1b;
	self.cx_ju1c = self.cx_slot3.u1c;
	self.cx_ju1d = self.cx_slot3.u1d;
	self.cx_ju3a = self.cx_slot3.u3a;
	self.cx_ju3b = self.cx_slot3.u3b;
	self.cx_ju3c = self.cx_slot3.u3c;
	self.cx_ju3d = self.cx_slot3.u3d;
	self.cx_ju4a = self.cx_slot3.u4a;
	self.cx_ju4b = self.cx_slot3.u4b;
	self.cx_ju4c = self.cx_slot3.u4c;
	self.cx_ju4d = self.cx_slot3.u4d;
	self.cx_ju2a = self.cx_slot3.u2a;
	self.cx_ju2b = self.cx_slot3.u2b;
	self.cx_ju2c = self.cx_slot3.u2c;
	return self.cx_ju2d = self.cx_slot3.u2d;
}

template <class S> double cl_8 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 8.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 8.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 23078.0), (base + 23107.0), 17.0);
		ml_bind (self.qcoord, (base + 23095.0), (base + 23123.0), 5.0);
		ml_bind (self.gc, (base + 23100.0), (base + 23127.0), 7.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	if (!yes (self.vg) || (self.gval != Gain)) {
		ml_coord (self.gc, Gain);
		self.vg = 1.0;
		self.gval = Gain;
	}
	gi = self.gc.cell;
	tg = self.gc.mix;
	if ((field == self.lf) && (Gain == self.lg)) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 23325.0) + (((((fi * 5.0) + qi) * 7.0) + gi) * 6.0));
			p1 = (p0 + 210.0);
			p2 = (p0 + 42.0);
			p3 = (p1 + 42.0);
			p4 = (p0 + 6.0);
			p5 = (p1 + 6.0);
			p6 = (p2 + 6.0);
			p7 = (p3 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			c = m (p4 + 0.0);
			c += (tf * (m (p5 + 0.0) - c));
			D = m (p6 + 0.0);
			D += (tf * (m (p7 + 0.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			c = m (p4 + 1.0);
			c += (tf * (m (p5 + 1.0) - c));
			D = m (p6 + 1.0);
			D += (tf * (m (p7 + 1.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			c = m (p4 + 4.0);
			c += (tf * (m (p5 + 4.0) - c));
			D = m (p6 + 4.0);
			D += (tf * (m (p7 + 4.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 5.0);
			a += (tf * (m (p1 + 5.0) - a));
			b = m (p2 + 5.0);
			b += (tf * (m (p3 + 5.0) - b));
			c = m (p4 + 5.0);
			c += (tf * (m (p5 + 5.0) - c));
			D = m (p6 + 5.0);
			D += (tf * (m (p7 + 5.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa5 = a;
			self.qb5 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			c = m (p4 + 3.0);
			c += (tf * (m (p5 + 3.0) - c));
			D = m (p6 + 3.0);
			D += (tf * (m (p7 + 3.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa3 = a;
			self.qb3 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v5 = (self.qa5 + (tQ * self.qb5));
		self.v3 = (self.qa3 + (tQ * self.qb3));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 23325.0) + (((((fi * 5.0) + qi) * 7.0) + gi) * 6.0));
			p1 = (p0 + 210.0);
			p2 = (p0 + 42.0);
			p3 = (p1 + 42.0);
			p4 = (p0 + 6.0);
			p5 = (p1 + 6.0);
			p6 = (p2 + 6.0);
			p7 = (p3 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			c = m (p4 + 0.0);
			D = m (p5 + 0.0);
			c += (tQ * (m (p6 + 0.0) - c));
			D += (tQ * (m (p7 + 0.0) - D));
			self.c0 = (c - a);
			self.d0 = (((D - c) - b) + a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			c = m (p4 + 1.0);
			D = m (p5 + 1.0);
			c += (tQ * (m (p6 + 1.0) - c));
			D += (tQ * (m (p7 + 1.0) - D));
			self.c1 = (c - a);
			self.d1 = (((D - c) - b) + a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			c = m (p4 + 4.0);
			D = m (p5 + 4.0);
			c += (tQ * (m (p6 + 4.0) - c));
			D += (tQ * (m (p7 + 4.0) - D));
			self.c4 = (c - a);
			self.d4 = (((D - c) - b) + a);
			a = m (p0 + 5.0);
			b = m (p1 + 5.0);
			a += (tQ * (m (p2 + 5.0) - a));
			b += (tQ * (m (p3 + 5.0) - b));
			self.a5 = a;
			self.b5 = (b - a);
			c = m (p4 + 5.0);
			D = m (p5 + 5.0);
			c += (tQ * (m (p6 + 5.0) - c));
			D += (tQ * (m (p7 + 5.0) - D));
			self.c5 = (c - a);
			self.d5 = (((D - c) - b) + a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			c = m (p4 + 3.0);
			D = m (p5 + 3.0);
			c += (tQ * (m (p6 + 3.0) - c));
			D += (tQ * (m (p7 + 3.0) - D));
			self.c3 = (c - a);
			self.d3 = (((D - c) - b) + a);
		}
		if (Gain == self.lg) {
			if (!yes (self.pgready) || (self.ptg != tg)) {
				self.pgready = 1.0;
				self.ptg = tg;
				self.ga0 = (self.a0 + (tg * self.c0));
				self.gb0 = (self.b0 + (tg * self.d0));
				self.ga1 = (self.a1 + (tg * self.c1));
				self.gb1 = (self.b1 + (tg * self.d1));
				self.ga4 = (self.a4 + (tg * self.c4));
				self.gb4 = (self.b4 + (tg * self.d4));
				self.ga5 = (self.a5 + (tg * self.c5));
				self.gb5 = (self.b5 + (tg * self.d5));
				self.ga3 = (self.a3 + (tg * self.c3));
				self.gb3 = (self.b3 + (tg * self.d3));
			}
			self.v0 = (self.ga0 + (tf * self.gb0));
			self.v1 = (self.ga1 + (tf * self.gb1));
			self.v4 = (self.ga4 + (tf * self.gb4));
			self.v5 = (self.ga5 + (tf * self.gb5));
			self.v3 = (self.ga3 + (tf * self.gb3));
		} else if (field == self.lf) {
			if (!yes (self.pfready) || (self.ptf != tf)) {
				self.pfready = 1.0;
				self.ptf = tf;
				self.fa0 = (self.a0 + (tf * self.b0));
				self.fb0 = (self.c0 + (tf * self.d0));
				self.fa1 = (self.a1 + (tf * self.b1));
				self.fb1 = (self.c1 + (tf * self.d1));
				self.fa4 = (self.a4 + (tf * self.b4));
				self.fb4 = (self.c4 + (tf * self.d4));
				self.fa5 = (self.a5 + (tf * self.b5));
				self.fb5 = (self.c5 + (tf * self.d5));
				self.fa3 = (self.a3 + (tf * self.b3));
				self.fb3 = (self.c3 + (tf * self.d3));
			}
			self.v0 = (self.fa0 + (tg * self.fb0));
			self.v1 = (self.fa1 + (tg * self.fb1));
			self.v4 = (self.fa4 + (tg * self.fb4));
			self.v5 = (self.fa5 + (tg * self.fb5));
			self.v3 = (self.fa3 + (tg * self.fb3));
		} else {
			self.v0 = ((self.a0 + (tf * self.b0)) + (tg * (self.c0 + (tf * self.d0))));
			self.v1 = ((self.a1 + (tf * self.b1)) + (tg * (self.c1 + (tf * self.d1))));
			self.v4 = ((self.a4 + (tf * self.b4)) + (tg * (self.c4 + (tf * self.d4))));
			self.v5 = ((self.a5 + (tf * self.b5)) + (tg * (self.c5 + (tf * self.d5))));
			self.v3 = ((self.a3 + (tf * self.b3)) + (tg * (self.c3 + (tf * self.d3))));
		}
		self.lf = field;
		self.lg = Gain;
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cu_10 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 10.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 10.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 22602.0), (base + 22639.0), 16.0);
		ml_bind (self.qcoord, (base + 22618.0), (base + 22654.0), 13.0);
		ml_bind (self.gc, (base + 22631.0), (base + 22666.0), 8.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	if (!yes (self.vg) || (self.gval != Gain)) {
		ml_coord (self.gc, Gain);
		self.vg = 1.0;
		self.gval = Gain;
	}
	gi = self.gc.cell;
	tg = self.gc.mix;
	if ((field == self.lf) && (Gain == self.lg)) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 22673.0) + (((((fi * 13.0) + qi) * 8.0) + gi) * 6.0));
			p1 = (p0 + 624.0);
			p2 = (p0 + 48.0);
			p3 = (p1 + 48.0);
			p4 = (p0 + 6.0);
			p5 = (p1 + 6.0);
			p6 = (p2 + 6.0);
			p7 = (p3 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			c = m (p4 + 0.0);
			c += (tf * (m (p5 + 0.0) - c));
			D = m (p6 + 0.0);
			D += (tf * (m (p7 + 0.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			c = m (p4 + 1.0);
			c += (tf * (m (p5 + 1.0) - c));
			D = m (p6 + 1.0);
			D += (tf * (m (p7 + 1.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			c = m (p4 + 3.0);
			c += (tf * (m (p5 + 3.0) - c));
			D = m (p6 + 3.0);
			D += (tf * (m (p7 + 3.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 4.0);
			a += (tf * (m (p1 + 4.0) - a));
			b = m (p2 + 4.0);
			b += (tf * (m (p3 + 4.0) - b));
			c = m (p4 + 4.0);
			c += (tf * (m (p5 + 4.0) - c));
			D = m (p6 + 4.0);
			D += (tf * (m (p7 + 4.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa4 = a;
			self.qb4 = (b - a);
			a = m (p0 + 2.0);
			a += (tf * (m (p1 + 2.0) - a));
			b = m (p2 + 2.0);
			b += (tf * (m (p3 + 2.0) - b));
			c = m (p4 + 2.0);
			c += (tf * (m (p5 + 2.0) - c));
			D = m (p6 + 2.0);
			D += (tf * (m (p7 + 2.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa2 = a;
			self.qb2 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v4 = (self.qa4 + (tQ * self.qb4));
		self.v2 = (self.qa2 + (tQ * self.qb2));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 22673.0) + (((((fi * 13.0) + qi) * 8.0) + gi) * 6.0));
			p1 = (p0 + 624.0);
			p2 = (p0 + 48.0);
			p3 = (p1 + 48.0);
			p4 = (p0 + 6.0);
			p5 = (p1 + 6.0);
			p6 = (p2 + 6.0);
			p7 = (p3 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			c = m (p4 + 0.0);
			D = m (p5 + 0.0);
			c += (tQ * (m (p6 + 0.0) - c));
			D += (tQ * (m (p7 + 0.0) - D));
			self.c0 = (c - a);
			self.d0 = (((D - c) - b) + a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			c = m (p4 + 1.0);
			D = m (p5 + 1.0);
			c += (tQ * (m (p6 + 1.0) - c));
			D += (tQ * (m (p7 + 1.0) - D));
			self.c1 = (c - a);
			self.d1 = (((D - c) - b) + a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			c = m (p4 + 3.0);
			D = m (p5 + 3.0);
			c += (tQ * (m (p6 + 3.0) - c));
			D += (tQ * (m (p7 + 3.0) - D));
			self.c3 = (c - a);
			self.d3 = (((D - c) - b) + a);
			a = m (p0 + 4.0);
			b = m (p1 + 4.0);
			a += (tQ * (m (p2 + 4.0) - a));
			b += (tQ * (m (p3 + 4.0) - b));
			self.a4 = a;
			self.b4 = (b - a);
			c = m (p4 + 4.0);
			D = m (p5 + 4.0);
			c += (tQ * (m (p6 + 4.0) - c));
			D += (tQ * (m (p7 + 4.0) - D));
			self.c4 = (c - a);
			self.d4 = (((D - c) - b) + a);
			a = m (p0 + 2.0);
			b = m (p1 + 2.0);
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
			self.a2 = a;
			self.b2 = (b - a);
			c = m (p4 + 2.0);
			D = m (p5 + 2.0);
			c += (tQ * (m (p6 + 2.0) - c));
			D += (tQ * (m (p7 + 2.0) - D));
			self.c2 = (c - a);
			self.d2 = (((D - c) - b) + a);
		}
		if (Gain == self.lg) {
			if (!yes (self.pgready) || (self.ptg != tg)) {
				self.pgready = 1.0;
				self.ptg = tg;
				self.ga0 = (self.a0 + (tg * self.c0));
				self.gb0 = (self.b0 + (tg * self.d0));
				self.ga1 = (self.a1 + (tg * self.c1));
				self.gb1 = (self.b1 + (tg * self.d1));
				self.ga3 = (self.a3 + (tg * self.c3));
				self.gb3 = (self.b3 + (tg * self.d3));
				self.ga4 = (self.a4 + (tg * self.c4));
				self.gb4 = (self.b4 + (tg * self.d4));
				self.ga2 = (self.a2 + (tg * self.c2));
				self.gb2 = (self.b2 + (tg * self.d2));
			}
			self.v0 = (self.ga0 + (tf * self.gb0));
			self.v1 = (self.ga1 + (tf * self.gb1));
			self.v3 = (self.ga3 + (tf * self.gb3));
			self.v4 = (self.ga4 + (tf * self.gb4));
			self.v2 = (self.ga2 + (tf * self.gb2));
		} else if (field == self.lf) {
			if (!yes (self.pfready) || (self.ptf != tf)) {
				self.pfready = 1.0;
				self.ptf = tf;
				self.fa0 = (self.a0 + (tf * self.b0));
				self.fb0 = (self.c0 + (tf * self.d0));
				self.fa1 = (self.a1 + (tf * self.b1));
				self.fb1 = (self.c1 + (tf * self.d1));
				self.fa3 = (self.a3 + (tf * self.b3));
				self.fb3 = (self.c3 + (tf * self.d3));
				self.fa4 = (self.a4 + (tf * self.b4));
				self.fb4 = (self.c4 + (tf * self.d4));
				self.fa2 = (self.a2 + (tf * self.b2));
				self.fb2 = (self.c2 + (tf * self.d2));
			}
			self.v0 = (self.fa0 + (tg * self.fb0));
			self.v1 = (self.fa1 + (tg * self.fb1));
			self.v3 = (self.fa3 + (tg * self.fb3));
			self.v4 = (self.fa4 + (tg * self.fb4));
			self.v2 = (self.fa2 + (tg * self.fb2));
		} else {
			self.v0 = ((self.a0 + (tf * self.b0)) + (tg * (self.c0 + (tf * self.d0))));
			self.v1 = ((self.a1 + (tf * self.b1)) + (tg * (self.c1 + (tf * self.d1))));
			self.v3 = ((self.a3 + (tf * self.b3)) + (tg * (self.c3 + (tf * self.d3))));
			self.v4 = ((self.a4 + (tf * self.b4)) + (tg * (self.c4 + (tf * self.d4))));
			self.v2 = ((self.a2 + (tf * self.b2)) + (tg * (self.c2 + (tf * self.d2))));
		}
		self.lf = field;
		self.lg = Gain;
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cb_8 (S& self, double base, double field, double res, double Gain)
{
	double fi = 0, qi = 0, gi = 0, tf = 0, tQ = 0, tg = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, a = 0, b = 0, c = 0, D = 0;
	if ((!yes (self.ready) || (self.owner != base)) || (self.key != 8.0)) {
		self.ready = 1.0;
		self.owner = base;
		self.key = 8.0;
		self.qready = (self.plane = (self.pgready = (self.pfready = (self.vf = (self.vq = (self.vg = 0.0))))));
		ml_bind (self.f_ns, (base + 12914.0), (base + 12948.0), 10.0);
		ml_bind (self.qcoord, (base + 12924.0), (base + 12957.0), 14.0);
		ml_bind (self.gc, (base + 12938.0), (base + 12970.0), 10.0);
	}
	if (!yes (self.vf) || (self.fval != field)) {
		ml_coord (self.f_ns, field);
		self.vf = 1.0;
		self.fval = field;
	}
	fi = self.f_ns.cell;
	tf = self.f_ns.mix;
	if (!yes (self.vq) || (self.qval != res)) {
		ml_coord (self.qcoord, res);
		self.vq = 1.0;
		self.qval = res;
	}
	qi = self.qcoord.cell;
	tQ = self.qcoord.mix;
	if (!yes (self.vg) || (self.gval != Gain)) {
		ml_coord (self.gc, Gain);
		self.vg = 1.0;
		self.gval = Gain;
	}
	gi = self.gc.cell;
	tg = self.gc.mix;
	if ((field == self.lf) && (Gain == self.lg)) {
		if (((((!yes (self.qready) || (fi != self.qfi)) || (qi != self.qqi)) || (gi != self.qgi)) || (tf != self.qtf)) || (tg != self.qtg)) {
			self.qready = 1.0;
			self.qfi = fi;
			self.qqi = qi;
			self.qgi = gi;
			self.qtf = tf;
			self.qtg = tg;
			p0 = ((base + 12979.0) + (((((fi * 14.0) + qi) * 10.0) + gi) * 6.0));
			p1 = (p0 + 840.0);
			p2 = (p0 + 60.0);
			p3 = (p1 + 60.0);
			p4 = (p0 + 6.0);
			p5 = (p1 + 6.0);
			p6 = (p2 + 6.0);
			p7 = (p3 + 6.0);
			a = m (p0 + 0.0);
			a += (tf * (m (p1 + 0.0) - a));
			b = m (p2 + 0.0);
			b += (tf * (m (p3 + 0.0) - b));
			c = m (p4 + 0.0);
			c += (tf * (m (p5 + 0.0) - c));
			D = m (p6 + 0.0);
			D += (tf * (m (p7 + 0.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa0 = a;
			self.qb0 = (b - a);
			a = m (p0 + 1.0);
			a += (tf * (m (p1 + 1.0) - a));
			b = m (p2 + 1.0);
			b += (tf * (m (p3 + 1.0) - b));
			c = m (p4 + 1.0);
			c += (tf * (m (p5 + 1.0) - c));
			D = m (p6 + 1.0);
			D += (tf * (m (p7 + 1.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa1 = a;
			self.qb1 = (b - a);
			a = m (p0 + 3.0);
			a += (tf * (m (p1 + 3.0) - a));
			b = m (p2 + 3.0);
			b += (tf * (m (p3 + 3.0) - b));
			c = m (p4 + 3.0);
			c += (tf * (m (p5 + 3.0) - c));
			D = m (p6 + 3.0);
			D += (tf * (m (p7 + 3.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa3 = a;
			self.qb3 = (b - a);
			a = m (p0 + 2.0);
			a += (tf * (m (p1 + 2.0) - a));
			b = m (p2 + 2.0);
			b += (tf * (m (p3 + 2.0) - b));
			c = m (p4 + 2.0);
			c += (tf * (m (p5 + 2.0) - c));
			D = m (p6 + 2.0);
			D += (tf * (m (p7 + 2.0) - D));
			a += (tg * (c - a));
			b += (tg * (D - b));
			self.qa2 = a;
			self.qb2 = (b - a);
		}
		self.v0 = (self.qa0 + (tQ * self.qb0));
		self.v1 = (self.qa1 + (tQ * self.qb1));
		self.v3 = (self.qa3 + (tQ * self.qb3));
		self.v2 = (self.qa2 + (tQ * self.qb2));
	} else {
		if ((((!yes (self.plane) || (fi != self.cf)) || (qi != self.cq)) || (gi != self.cg)) || (tQ != self.ftq)) {
			self.plane = 1.0;
			self.cf = fi;
			self.cq = qi;
			self.cg = gi;
			self.ftq = tQ;
			self.pgready = (self.pfready = 0.0);
			p0 = ((base + 12979.0) + (((((fi * 14.0) + qi) * 10.0) + gi) * 6.0));
			p1 = (p0 + 840.0);
			p2 = (p0 + 60.0);
			p3 = (p1 + 60.0);
			p4 = (p0 + 6.0);
			p5 = (p1 + 6.0);
			p6 = (p2 + 6.0);
			p7 = (p3 + 6.0);
			a = m (p0 + 0.0);
			b = m (p1 + 0.0);
			a += (tQ * (m (p2 + 0.0) - a));
			b += (tQ * (m (p3 + 0.0) - b));
			self.a0 = a;
			self.b0 = (b - a);
			c = m (p4 + 0.0);
			D = m (p5 + 0.0);
			c += (tQ * (m (p6 + 0.0) - c));
			D += (tQ * (m (p7 + 0.0) - D));
			self.c0 = (c - a);
			self.d0 = (((D - c) - b) + a);
			a = m (p0 + 1.0);
			b = m (p1 + 1.0);
			a += (tQ * (m (p2 + 1.0) - a));
			b += (tQ * (m (p3 + 1.0) - b));
			self.a1 = a;
			self.b1 = (b - a);
			c = m (p4 + 1.0);
			D = m (p5 + 1.0);
			c += (tQ * (m (p6 + 1.0) - c));
			D += (tQ * (m (p7 + 1.0) - D));
			self.c1 = (c - a);
			self.d1 = (((D - c) - b) + a);
			a = m (p0 + 3.0);
			b = m (p1 + 3.0);
			a += (tQ * (m (p2 + 3.0) - a));
			b += (tQ * (m (p3 + 3.0) - b));
			self.a3 = a;
			self.b3 = (b - a);
			c = m (p4 + 3.0);
			D = m (p5 + 3.0);
			c += (tQ * (m (p6 + 3.0) - c));
			D += (tQ * (m (p7 + 3.0) - D));
			self.c3 = (c - a);
			self.d3 = (((D - c) - b) + a);
			a = m (p0 + 2.0);
			b = m (p1 + 2.0);
			a += (tQ * (m (p2 + 2.0) - a));
			b += (tQ * (m (p3 + 2.0) - b));
			self.a2 = a;
			self.b2 = (b - a);
			c = m (p4 + 2.0);
			D = m (p5 + 2.0);
			c += (tQ * (m (p6 + 2.0) - c));
			D += (tQ * (m (p7 + 2.0) - D));
			self.c2 = (c - a);
			self.d2 = (((D - c) - b) + a);
		}
		if (Gain == self.lg) {
			if (!yes (self.pgready) || (self.ptg != tg)) {
				self.pgready = 1.0;
				self.ptg = tg;
				self.ga0 = (self.a0 + (tg * self.c0));
				self.gb0 = (self.b0 + (tg * self.d0));
				self.ga1 = (self.a1 + (tg * self.c1));
				self.gb1 = (self.b1 + (tg * self.d1));
				self.ga3 = (self.a3 + (tg * self.c3));
				self.gb3 = (self.b3 + (tg * self.d3));
				self.ga2 = (self.a2 + (tg * self.c2));
				self.gb2 = (self.b2 + (tg * self.d2));
			}
			self.v0 = (self.ga0 + (tf * self.gb0));
			self.v1 = (self.ga1 + (tf * self.gb1));
			self.v3 = (self.ga3 + (tf * self.gb3));
			self.v2 = (self.ga2 + (tf * self.gb2));
		} else if (field == self.lf) {
			if (!yes (self.pfready) || (self.ptf != tf)) {
				self.pfready = 1.0;
				self.ptf = tf;
				self.fa0 = (self.a0 + (tf * self.b0));
				self.fb0 = (self.c0 + (tf * self.d0));
				self.fa1 = (self.a1 + (tf * self.b1));
				self.fb1 = (self.c1 + (tf * self.d1));
				self.fa3 = (self.a3 + (tf * self.b3));
				self.fb3 = (self.c3 + (tf * self.d3));
				self.fa2 = (self.a2 + (tf * self.b2));
				self.fb2 = (self.c2 + (tf * self.d2));
			}
			self.v0 = (self.fa0 + (tg * self.fb0));
			self.v1 = (self.fa1 + (tg * self.fb1));
			self.v3 = (self.fa3 + (tg * self.fb3));
			self.v2 = (self.fa2 + (tg * self.fb2));
		} else {
			self.v0 = ((self.a0 + (tf * self.b0)) + (tg * (self.c0 + (tf * self.d0))));
			self.v1 = ((self.a1 + (tf * self.b1)) + (tg * (self.c1 + (tf * self.d1))));
			self.v3 = ((self.a3 + (tf * self.b3)) + (tg * (self.c3 + (tf * self.d3))));
			self.v2 = ((self.a2 + (tf * self.b2)) + (tg * (self.c2 + (tf * self.d2))));
		}
		self.lf = field;
		self.lg = Gain;
	}
	self.lf = field;
	return self.lg = Gain;
}

template <class S> double cx_save_7_2_0 (S& self)
{
	self.cx_slot0.epoch = self.cx_epoch;
	self.cx_slot0.valid = self.cx_jvalid;
	self.cx_slot0.glo = self.cx_glo;
	self.cx_slot0.ghi = self.cx_ghi;
	self.cx_slot0.hlo = self.cx_hlo;
	self.cx_slot0.hhi = self.cx_hhi;
	self.cx_slot0.l0a = self.cx_jl0a;
	self.cx_slot0.l0b = self.cx_jl0b;
	self.cx_slot0.l0c = self.cx_jl0c;
	self.cx_slot0.l0d = self.cx_jl0d;
	self.cx_slot0.l1a = self.cx_jl1a;
	self.cx_slot0.l1b = self.cx_jl1b;
	self.cx_slot0.l1c = self.cx_jl1c;
	self.cx_slot0.l1d = self.cx_jl1d;
	self.cx_slot0.l4a = self.cx_jl4a;
	self.cx_slot0.l4b = self.cx_jl4b;
	self.cx_slot0.l4c = self.cx_jl4c;
	self.cx_slot0.l4d = self.cx_jl4d;
	self.cx_slot0.l5a = self.cx_jl5a;
	self.cx_slot0.l5b = self.cx_jl5b;
	self.cx_slot0.l5c = self.cx_jl5c;
	self.cx_slot0.l5d = self.cx_jl5d;
	self.cx_slot0.l3a = self.cx_jl3a;
	self.cx_slot0.l3b = self.cx_jl3b;
	self.cx_slot0.l3c = self.cx_jl3c;
	self.cx_slot0.l3d = self.cx_jl3d;
	self.cx_slot0.u0a = self.cx_ju0a;
	self.cx_slot0.u0b = self.cx_ju0b;
	self.cx_slot0.u0c = self.cx_ju0c;
	self.cx_slot0.u0d = self.cx_ju0d;
	self.cx_slot0.u1a = self.cx_ju1a;
	self.cx_slot0.u1b = self.cx_ju1b;
	self.cx_slot0.u1c = self.cx_ju1c;
	self.cx_slot0.u1d = self.cx_ju1d;
	self.cx_slot0.u3a = self.cx_ju3a;
	self.cx_slot0.u3b = self.cx_ju3b;
	self.cx_slot0.u3c = self.cx_ju3c;
	self.cx_slot0.u3d = self.cx_ju3d;
	self.cx_slot0.u4a = self.cx_ju4a;
	self.cx_slot0.u4b = self.cx_ju4b;
	self.cx_slot0.u4c = self.cx_ju4c;
	self.cx_slot0.u4d = self.cx_ju4d;
	self.cx_slot0.u2a = self.cx_ju2a;
	self.cx_slot0.u2b = self.cx_ju2b;
	self.cx_slot0.u2c = self.cx_ju2c;
	return self.cx_slot0.u2d = self.cx_ju2d;
}

template <class S> double cx_save_7_2_1 (S& self)
{
	self.cx_slot1.epoch = self.cx_epoch;
	self.cx_slot1.valid = self.cx_jvalid;
	self.cx_slot1.glo = self.cx_glo;
	self.cx_slot1.ghi = self.cx_ghi;
	self.cx_slot1.hlo = self.cx_hlo;
	self.cx_slot1.hhi = self.cx_hhi;
	self.cx_slot1.l0a = self.cx_jl0a;
	self.cx_slot1.l0b = self.cx_jl0b;
	self.cx_slot1.l0c = self.cx_jl0c;
	self.cx_slot1.l0d = self.cx_jl0d;
	self.cx_slot1.l1a = self.cx_jl1a;
	self.cx_slot1.l1b = self.cx_jl1b;
	self.cx_slot1.l1c = self.cx_jl1c;
	self.cx_slot1.l1d = self.cx_jl1d;
	self.cx_slot1.l4a = self.cx_jl4a;
	self.cx_slot1.l4b = self.cx_jl4b;
	self.cx_slot1.l4c = self.cx_jl4c;
	self.cx_slot1.l4d = self.cx_jl4d;
	self.cx_slot1.l5a = self.cx_jl5a;
	self.cx_slot1.l5b = self.cx_jl5b;
	self.cx_slot1.l5c = self.cx_jl5c;
	self.cx_slot1.l5d = self.cx_jl5d;
	self.cx_slot1.l3a = self.cx_jl3a;
	self.cx_slot1.l3b = self.cx_jl3b;
	self.cx_slot1.l3c = self.cx_jl3c;
	self.cx_slot1.l3d = self.cx_jl3d;
	self.cx_slot1.u0a = self.cx_ju0a;
	self.cx_slot1.u0b = self.cx_ju0b;
	self.cx_slot1.u0c = self.cx_ju0c;
	self.cx_slot1.u0d = self.cx_ju0d;
	self.cx_slot1.u1a = self.cx_ju1a;
	self.cx_slot1.u1b = self.cx_ju1b;
	self.cx_slot1.u1c = self.cx_ju1c;
	self.cx_slot1.u1d = self.cx_ju1d;
	self.cx_slot1.u3a = self.cx_ju3a;
	self.cx_slot1.u3b = self.cx_ju3b;
	self.cx_slot1.u3c = self.cx_ju3c;
	self.cx_slot1.u3d = self.cx_ju3d;
	self.cx_slot1.u4a = self.cx_ju4a;
	self.cx_slot1.u4b = self.cx_ju4b;
	self.cx_slot1.u4c = self.cx_ju4c;
	self.cx_slot1.u4d = self.cx_ju4d;
	self.cx_slot1.u2a = self.cx_ju2a;
	self.cx_slot1.u2b = self.cx_ju2b;
	self.cx_slot1.u2c = self.cx_ju2c;
	return self.cx_slot1.u2d = self.cx_ju2d;
}

template <class S> double cx_save_7_2_2 (S& self)
{
	self.cx_slot2.epoch = self.cx_epoch;
	self.cx_slot2.valid = self.cx_jvalid;
	self.cx_slot2.glo = self.cx_glo;
	self.cx_slot2.ghi = self.cx_ghi;
	self.cx_slot2.hlo = self.cx_hlo;
	self.cx_slot2.hhi = self.cx_hhi;
	self.cx_slot2.l0a = self.cx_jl0a;
	self.cx_slot2.l0b = self.cx_jl0b;
	self.cx_slot2.l0c = self.cx_jl0c;
	self.cx_slot2.l0d = self.cx_jl0d;
	self.cx_slot2.l1a = self.cx_jl1a;
	self.cx_slot2.l1b = self.cx_jl1b;
	self.cx_slot2.l1c = self.cx_jl1c;
	self.cx_slot2.l1d = self.cx_jl1d;
	self.cx_slot2.l4a = self.cx_jl4a;
	self.cx_slot2.l4b = self.cx_jl4b;
	self.cx_slot2.l4c = self.cx_jl4c;
	self.cx_slot2.l4d = self.cx_jl4d;
	self.cx_slot2.l5a = self.cx_jl5a;
	self.cx_slot2.l5b = self.cx_jl5b;
	self.cx_slot2.l5c = self.cx_jl5c;
	self.cx_slot2.l5d = self.cx_jl5d;
	self.cx_slot2.l3a = self.cx_jl3a;
	self.cx_slot2.l3b = self.cx_jl3b;
	self.cx_slot2.l3c = self.cx_jl3c;
	self.cx_slot2.l3d = self.cx_jl3d;
	self.cx_slot2.u0a = self.cx_ju0a;
	self.cx_slot2.u0b = self.cx_ju0b;
	self.cx_slot2.u0c = self.cx_ju0c;
	self.cx_slot2.u0d = self.cx_ju0d;
	self.cx_slot2.u1a = self.cx_ju1a;
	self.cx_slot2.u1b = self.cx_ju1b;
	self.cx_slot2.u1c = self.cx_ju1c;
	self.cx_slot2.u1d = self.cx_ju1d;
	self.cx_slot2.u3a = self.cx_ju3a;
	self.cx_slot2.u3b = self.cx_ju3b;
	self.cx_slot2.u3c = self.cx_ju3c;
	self.cx_slot2.u3d = self.cx_ju3d;
	self.cx_slot2.u4a = self.cx_ju4a;
	self.cx_slot2.u4b = self.cx_ju4b;
	self.cx_slot2.u4c = self.cx_ju4c;
	self.cx_slot2.u4d = self.cx_ju4d;
	self.cx_slot2.u2a = self.cx_ju2a;
	self.cx_slot2.u2b = self.cx_ju2b;
	self.cx_slot2.u2c = self.cx_ju2c;
	return self.cx_slot2.u2d = self.cx_ju2d;
}

template <class S> double cx_save_7_2_3 (S& self)
{
	self.cx_slot3.epoch = self.cx_epoch;
	self.cx_slot3.valid = self.cx_jvalid;
	self.cx_slot3.glo = self.cx_glo;
	self.cx_slot3.ghi = self.cx_ghi;
	self.cx_slot3.hlo = self.cx_hlo;
	self.cx_slot3.hhi = self.cx_hhi;
	self.cx_slot3.l0a = self.cx_jl0a;
	self.cx_slot3.l0b = self.cx_jl0b;
	self.cx_slot3.l0c = self.cx_jl0c;
	self.cx_slot3.l0d = self.cx_jl0d;
	self.cx_slot3.l1a = self.cx_jl1a;
	self.cx_slot3.l1b = self.cx_jl1b;
	self.cx_slot3.l1c = self.cx_jl1c;
	self.cx_slot3.l1d = self.cx_jl1d;
	self.cx_slot3.l4a = self.cx_jl4a;
	self.cx_slot3.l4b = self.cx_jl4b;
	self.cx_slot3.l4c = self.cx_jl4c;
	self.cx_slot3.l4d = self.cx_jl4d;
	self.cx_slot3.l5a = self.cx_jl5a;
	self.cx_slot3.l5b = self.cx_jl5b;
	self.cx_slot3.l5c = self.cx_jl5c;
	self.cx_slot3.l5d = self.cx_jl5d;
	self.cx_slot3.l3a = self.cx_jl3a;
	self.cx_slot3.l3b = self.cx_jl3b;
	self.cx_slot3.l3c = self.cx_jl3c;
	self.cx_slot3.l3d = self.cx_jl3d;
	self.cx_slot3.u0a = self.cx_ju0a;
	self.cx_slot3.u0b = self.cx_ju0b;
	self.cx_slot3.u0c = self.cx_ju0c;
	self.cx_slot3.u0d = self.cx_ju0d;
	self.cx_slot3.u1a = self.cx_ju1a;
	self.cx_slot3.u1b = self.cx_ju1b;
	self.cx_slot3.u1c = self.cx_ju1c;
	self.cx_slot3.u1d = self.cx_ju1d;
	self.cx_slot3.u3a = self.cx_ju3a;
	self.cx_slot3.u3b = self.cx_ju3b;
	self.cx_slot3.u3c = self.cx_ju3c;
	self.cx_slot3.u3d = self.cx_ju3d;
	self.cx_slot3.u4a = self.cx_ju4a;
	self.cx_slot3.u4b = self.cx_ju4b;
	self.cx_slot3.u4c = self.cx_ju4c;
	self.cx_slot3.u4d = self.cx_ju4d;
	self.cx_slot3.u2a = self.cx_ju2a;
	self.cx_slot3.u2b = self.cx_ju2b;
	self.cx_slot3.u2c = self.cx_ju2c;
	return self.cx_slot3.u2d = self.cx_ju2d;
}

template <class S, class O0> double wf_design_normal (S& self, O0& out_o, double bank, double wide, double kind, double order, double fc, double Q, double db)
{
	double en = 0, ed = 0, ec = 0, es = 0, ez = 0, ep = 0, k = 0, g = 0, t = 0, tab = 0, lq = 0, fsz = 0, fsp = 0, shn = 0, shd = 0, scn = 0, scd = 0, saz = 0, HN = 0, hd = 0, cn = 0, cd = 0, aZ = 0, ap = 0, dc = 0, g0 = 0, nl = 0, nh = 0, nm = 0, dl = 0, dh = 0, dm = 0, swap = 0, Scale = 0, total = 0, rr = 0;
	k = ((kind == 3.0) ? 4.0 : kind);
	g = fabs (db);
	t = wf_weight (fc, Q, g);
	wf_basis (self.b_ns, k, order, fc, Q, g);
	tab = (wide + m (wide + ((2.0 * k) + (order - 1.0))));
	lq = log (Q);
	fsz = ((order == 1.0) ? log (fc) : wf_feature (self.b_ns.znf, self.b_ns.znq));
	fsp = ((order == 1.0) ? log (fc) : wf_feature (self.b_ns.pof, self.b_ns.poq));
	wf_lookup (self.z_ns, tab, 0.0, fsz, lq, g);
	wf_lookup (self.P_ns, tab, 1.0, fsp, lq, g);
	shn = (self.z_ns.h_shift * (((order == 2.0) && (k != 0.0)) ? least (1.0, (self.b_ns.cn / sqrt (self.b_ns.HN))) : 1.0));
	shd = (self.P_ns.h_shift * ((order == 2.0) ? least (1.0, (self.b_ns.cd / sqrt (self.b_ns.hd))) : 1.0));
	scn = self.z_ns.c_shift;
	scd = self.P_ns.c_shift;
	saz = (0.5 * ((self.z_ns.f_shift + (self.P_ns.f_shift - shn)) + shd));
	HN = (self.b_ns.HN * exp (shn));
	hd = (self.b_ns.hd * exp (shd));
	cn = (self.b_ns.cn * exp (scn));
	cd = (self.b_ns.cd * exp (scd));
	aZ = (self.b_ns.aZ * exp (saz));
	ap = (aZ * (HN / (self.b_ns.edge * hd)));
	if (t < 1.0) {
		wf_seam (self, bank, k, order, least (most (fc, 2.604166666666667e-05), 3.75), least (most (Q, 0.25), 30.0), least (g, 24.0));
		if (order == 2.0) {
			en = (self.b_ns.HN * exp (self.ehn));
			ed = (self.b_ns.hd * exp (self.ehd));
			ec = (self.b_ns.cn * exp (self.ecn));
			es = (self.b_ns.cd * exp (self.ecd));
			ez = (self.b_ns.aZ * exp (self.eaz));
			ep = (ez * (en / (self.b_ns.edge * ed)));
			wf_spectral_blend (self.sn, ((self.b_ns.dc == 0.0) ? 0.0 : 1.0), en, ec, ez, HN, cn, aZ, t, exp ((((1.0 - t) * log (ez)) + (t * log (aZ)))));
			wf_spectral_blend (self.sD_ns, 1.0, ed, es, ep, hd, cd, ap, t, exp ((((1.0 - t) * log (ep)) + (t * log (ap)))));
			HN = self.sn.h;
			cn = self.sn.c;
			aZ = self.sn.z;
			hd = self.sD_ns.h;
			cd = self.sD_ns.c;
			ap = self.sD_ns.z;
		} else {
			HN = (self.b_ns.HN * exp ((self.ehn + (t * (shn - self.ehn)))));
			hd = (self.b_ns.hd * exp ((self.ehd + (t * (shd - self.ehd)))));
			aZ = (self.b_ns.aZ * exp ((self.eaz + (t * (saz - self.eaz)))));
			ap = (aZ * (HN / (self.b_ns.edge * hd)));
		}
	}
	dc = self.b_ns.dc;
	g0 = ((dc == 0.0) ? 1.0 : dc);
	nl = dc;
	nh = (HN * g0);
	nm = (cn * g0);
	dl = 1.0;
	dh = hd;
	dm = cd;
	if (((k == 4.0) || (k == 7.0)) && (((db < 0.0) ? 1.0 : 0.0) != ((kind == 3.0) ? 1.0 : 0.0))) {
		swap = nl;
		nl = dl;
		dl = swap;
		swap = nh;
		nh = dh;
		dh = swap;
		swap = nm;
		nm = dm;
		dm = swap;
		swap = ap;
		ap = aZ;
		aZ = swap;
	}
	if (kind == 3.0) {
		Scale = exp ((db * 0.11512925464970228));
		nl *= Scale;
		nh *= Scale;
		nm *= Scale;
	}
	if (((k == 4.0) || (k == 7.0)) && (db == 0.0)) {
		nl = dl;
		nh = dh;
		nm = dm;
		aZ = ap;
	}
	if (order == 1.0) {
		total = (dl + dh);
		out_o.md = ((nl + nh) / total);
		out_o.mp = (2.0 * (dl / total));
		out_o.mr = (out_o.mq = (out_o.mo1 = (out_o.jq = 0.0)));
		out_o.jp = out_o.mp;
		out_o.mt = 1.0;
	} else {
		total = ((dl + dh) + dm);
		rr = sqrt ((dl * dh));
		out_o.md = (((nl + nh) + nm) / total);
		out_o.jp = (2.0 * (dl / total));
		out_o.jq = (2.0 * (dh / total));
		out_o.mr = (2.0 * (rr / total));
		out_o.mp = (out_o.jp + out_o.mr);
		out_o.mq = (out_o.jq + out_o.mr);
		out_o.mo1 = ((nh - (dh * out_o.md)) / rr);
		out_o.mt = (dh / rr);
	}
	out_o.mo0 = ((nl / dl) - out_o.md);
	out_o.cp = (2.0 / (1.0 + ap));
	out_o.cd = ((1.0 + aZ) / (1.0 + ap));
	return out_o.co = (1.0 - out_o.cd);
}

template <class S> double wf_basis (S& self, double kind, double order, double fc, double Q, double g)
{
	double z = 0;
	self.amp = exp ((g * 0.05756462732485114));
	z = (2.0 * fc);
	self.znf = (self.pof = fc);
	self.znq = (self.poq = Q);
	if (kind == 4.0) {
		if (order == 1.0) {
			self.znf *= self.amp;
			self.pof /= self.amp;
		} else {
			self.znf *= sqrt (self.amp);
			self.pof /= sqrt (self.amp);
		}
	}
	if (kind == 7.0) {
		self.znq /= self.amp;
		self.poq *= self.amp;
	}
	wf_factor (self.pole, self.pof, self.poq, order);
	self.hd = self.pole.h;
	self.cd = self.pole.c;
	self.aZ = self.pole.real_scale;
	self.dc = ((kind == 4.0) ? (self.amp * self.amp) : (((kind == 0.0) || (kind == 5.0)) ? 0.0 : 1.0));
	if ((kind == 4.0) || (kind == 7.0)) {
		wf_factor (self.zero, self.znf, self.znq, order);
		self.HN = self.zero.h;
		self.cn = self.zero.c;
		return self.edge = (self.zero.edge / self.pole.edge);
	}
	if (kind == 0.0) {
		self.HN = ((order == 1.0) ? (1.0 / z) : (0.4052847345693511 / (z * z)));
		self.cn = ((order == 1.0) ? 1.0 : 0.0);
		return self.edge = (((order == 1.0) ? (1.0 / z) : (1.0 / (z * z))) / self.pole.edge);
	}
	if (kind == 5.0) {
		self.HN = (sqrt (0.1894305308612978) / (z * Q));
		self.cn = (0.6366197723675814 / (z * Q));
		return self.edge = (1.0 / ((z * Q) * self.pole.edge));
	}
	self.HN = 1.0;
	self.cn = ((order == 1.0) ? 1.0 : 2.0);
	return self.edge = (1.0 / self.pole.edge);
}

double wf_feature (double f, double Q)
{
	double v = 0;
	v = (log ((2.0 * f)) * most (1.0, (2.0 * Q)));
	return signum (v) * log ((fabs (v) + sqrt ((1.0 + (v * v)))));
}

// A 48-bit word contains three signed, offset 16-bit calibrated corrections.
template <class S> double wf_lookup (S& self, double tab, double side, double feature, double logq, double Gain)
{
	double nf = 0, nq = 0, ng = 0, fx = 0, qx = 0, gx = 0, fi = 0, qi = 0, gi = 0, df = 0, dq = 0, dg = 0, values = 0, i = 0, j = 0, k = 0, word = 0, upper = 0, mid = 0, weight = 0;
	nf = m (tab + 0.0);
	nq = m (tab + 1.0);
	ng = m (tab + 2.0);
	values = (((((tab + 4.0) + nf) + nq) + ng) + (((side * nf) * nq) * ng));
	fx = wf_axis ((tab + 4.0), nf, feature);
	qx = wf_axis (((tab + 4.0) + nf), nq, logq);
	gx = wf_axis ((((tab + 4.0) + nf) + nq), ng, Gain);
	fi = least (floor (fx), (nf - 2.0));
	qi = most (0.0, least (floor (qx), (nq - 2.0)));
	gi = most (0.0, least (floor (gx), (ng - 2.0)));
	df = (fx - fi);
	dq = (qx - qi);
	dg = (gx - gi);
	self.h_shift = (self.c_shift = (self.f_shift = 0.0));
	i = 0.0;
	for (int t_45 = times (2.0); t_45 > 0; --t_45) {
		j = 0.0;
		for (int t_46 = times (least (2.0, nq)); t_46 > 0; --t_46) {
			k = 0.0;
			for (int t_47 = times (least (2.0, ng)); t_47 > 0; --t_47) {
				weight = (((yes (i) ? df : (1.0 - df)) * (yes (j) ? dq : (1.0 - dq))) * (yes (k) ? dg : (1.0 - dg)));
				word = m (values + (((((((fi + i) * nq) + qi) + j) * ng) + gi) + k));
				upper = floor ((word / 4294967296.0));
				mid = floor (((word - (upper * 4294967296.0)) / 65536.0));
				self.h_shift += (weight * (((word - (upper * 4294967296.0)) - (mid * 65536.0)) - 32768.0));
				self.c_shift += (weight * (mid - 32768.0));
				self.f_shift += (weight * (upper - 32768.0));
				k += 1.0;
			}
			j += 1.0;
		}
		i += 1.0;
	}
	self.h_shift *= m (tab + 3.0);
	self.c_shift *= m (tab + 3.0);
	return self.f_shift *= m (tab + 3.0);
}

// Read the calibration of the validated model at the range seam. Transport it
// on the physical pole/zero factors, so the requested Q/gain still participates.
template <class S> double wf_seam (S& self, double bank, double kind, double order, double fc, double Q, double g)
{
	double pp = 0, qq = 0, rr = 0, dcgain = 0, ny = 0, high = 0, denmid = 0;
	cx_calc (self.edgecalc, self.old, bank, kind, order, fc, Q, g);
	wf_basis (self.edgebase, kind, order, fc, Q, g);
	rr = self.old.mr;
	pp = (self.old.mp - rr);
	qq = (self.old.mq - rr);
	dcgain = self.edgebase.dc;
	if (order == 1.0) {
		self.ehd = log ((((2.0 - pp) / pp) / self.edgebase.hd));
		self.ehn = log ((most (1e-20, (((2.0 * self.old.md) - (dcgain * pp)) / (pp * ((dcgain == 0.0) ? 1.0 : dcgain)))) / self.edgebase.HN));
		self.ecn = (self.ecd = 0.0);
	} else {
		ny = ((self.old.md * qq) + (self.old.mo1 * rr));
		self.ehd = log (((qq / pp) / self.edgebase.hd));
		self.ehn = log ((most (1e-20, (ny / (pp * ((dcgain == 0.0) ? 1.0 : dcgain)))) / self.edgebase.HN));
		self.ecd = log ((most (1e-20, (((2.0 - pp) - qq) / pp)) / self.edgebase.cd));
		self.ecn = ((kind == 0.0) ? 0.0 : log ((most (1e-20, ((((2.0 * self.old.md) - (dcgain * pp)) - ny) / (pp * ((dcgain == 0.0) ? 1.0 : dcgain)))) / self.edgebase.cn)));
	}
	return self.eaz = log (((((2.0 * self.old.cd) - self.old.cp) / self.old.cp) / self.edgebase.aZ));
}

template <class S, class O0> double ef_plot_coefficients (S& self, O0& section_o, double kind, double first)
{
	double direct = 0, dc_gain = 0, residual = 0, pole_p = 0, pole_q = 0, cross = 0, det_offset = 0, dl = 0, dh = 0, dm = 0, nl = 0, nh = 0, nm = 0, corr_dl = 0, corr_dh = 0, corr_nl = 0, corr_nh = 0, parallel = 0;
	direct = section_o.md;
	dc_gain = (((kind == 0.0) || (kind == 5.0)) ? 0.0 : ((kind == 4.0) ? (direct + section_o.mo0) : 1.0));
	residual = ((kind == 4.0) ? section_o.mo0 : (dc_gain - direct));
	if (yes (first)) {
		dl = (0.5 * section_o.mp);
		dh = (1.0 - dl);
		nl = (dc_gain * dl);
		nh = (direct - nl);
	} else {
		cross = section_o.mr;
		pole_p = (section_o.mp - cross);
		pole_q = (section_o.mq - cross);
		det_offset = (0.5 * ((cross * cross) - (pole_p * pole_q)));
		dl = (pole_p + det_offset);
		dh = (pole_q + det_offset);
		nl = (dc_gain * dl);
		nh = (((direct * dh) + (residual * det_offset)) + (section_o.mo1 * cross));
	}
	dm = ((2.0 - dl) - dh);
	nm = (((2.0 * direct) - nl) - nh);
	parallel = ((kind == 6.0) ? 1.0 : 0.0);
	if (yes (parallel)) {
		corr_dl = (1.0 + section_o.cp);
		corr_dh = (1.0 - section_o.cp);
		corr_nl = corr_dl;
		corr_nh = corr_dh;
	} else if (kind == 2.0) {
		corr_dl = (corr_dh = (corr_nl = (corr_nh = 1.0)));
	} else {
		corr_dl = (corr_nl = section_o.cp);
		corr_dh = (2.0 - section_o.cp);
		corr_nh = ((2.0 * section_o.cd) - section_o.cp);
	}
	return ef_plot_combine (self, dl, dh, dm, nl, nh, nm, corr_dl, corr_dh, corr_nl, corr_nh, 0.0, (yes (parallel) ? (2.0 * section_o.nv_k) : 0.0));
}

template <class S> double ef_plot_combine (S& self, double dl, double dh, double dm, double nl, double nh, double nm, double corr_dl, double corr_dh, double corr_nl, double corr_nh, double add_low, double add_high)
{
	self.den_dc = (dl * corr_dl);
	self.den_real_mix = ((dh * corr_dl) + (dm * corr_dh));
	self.den_imag_mix = ((dl * corr_dh) + (dm * corr_dl));
	self.den_ny = (dh * corr_dh);
	self.num_dc = ((nl * corr_nl) + (dl * add_low));
	self.num_real_mix = ((((nh * corr_nl) + (nm * corr_nh)) + (dh * add_low)) + (dm * add_high));
	self.num_imag_mix = ((((nl * corr_nh) + (nm * corr_nl)) + (dl * add_high)) + (dm * add_low));
	return self.num_ny = ((nh * corr_nh) + (dh * add_high));
}

template <class S> double ri_compute (S& self, double plan, double curve, double graphics)
{
	double n = 0, r = 0, k = 0, o = 0, f = 0, Q = 0, g = 0, prev = 0;
	n = m (plan + 0.0);
	if (n > 0.0) {
		r = (plan + 4.0);
		ri_target (self, r, curve, m (r + 0.0), m (r + 1.0), m (r + 2.0), m (r + 3.0), m (r + 4.0), graphics);
		if (n > 1.0) {
			for (int t_48 = times ((n - 1.0)); t_48 > 0; --t_48) {
				prev = r;
				r += 24.0;
				k = m (r + 0.0);
				o = m (r + 1.0);
				f = m (r + 2.0);
				Q = m (r + 3.0);
				g = m (r + 4.0);
				if (((((k == m (prev + 0.0)) && (o == m (prev + 1.0))) && (f == m (prev + 2.0))) && (Q == m (prev + 3.0))) && (g == m (prev + 4.0))) {
					memcpy ((r + 5.0), (prev + 5.0), (yes (graphics) ? 17.0 : 10.0));
				} else {
					ri_target (self.following, r, curve, k, o, f, Q, g, graphics);
				}
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

template <class S> double ri_prepare_visual (S& self)
{
	self.n_run = least (m (self.plan + 0.0), 20.0);
	self.op_run = 0.0;
	if (self.n_run > 0.0) {
		ri_visual_section (self.s1, (self.plan + 4.0));
	}
	if (self.n_run > 1.0) {
		ri_visual_section (self.s2, (self.plan + 28.0));
	}
	if (self.n_run > 2.0) {
		ri_visual_section (self.s3, (self.plan + 52.0));
	}
	if (self.n_run > 3.0) {
		ri_visual_section (self.s4, (self.plan + 76.0));
	}
	if (self.n_run > 4.0) {
		ri_visual_section (self.s5, (self.plan + 100.0));
	}
	if (self.n_run > 5.0) {
		ri_visual_section (self.s6, (self.plan + 124.0));
	}
	if (self.n_run > 6.0) {
		ri_visual_section (self.s7, (self.plan + 148.0));
	}
	if (self.n_run > 7.0) {
		ri_visual_section (self.s8, (self.plan + 172.0));
	}
	if (self.n_run > 8.0) {
		ri_visual_section (self.s9, (self.plan + 196.0));
	}
	if (self.n_run > 9.0) {
		ri_visual_section (self.s10, (self.plan + 220.0));
	}
	if (self.n_run > 10.0) {
		ri_visual_section (self.s11, (self.plan + 244.0));
	}
	if (self.n_run > 11.0) {
		ri_visual_section (self.s12, (self.plan + 268.0));
	}
	if (self.n_run > 12.0) {
		ri_visual_section (self.s13, (self.plan + 292.0));
	}
	if (self.n_run > 13.0) {
		ri_visual_section (self.s14, (self.plan + 316.0));
	}
	if (self.n_run > 14.0) {
		ri_visual_section (self.s15, (self.plan + 340.0));
	}
	if (self.n_run > 15.0) {
		ri_visual_section (self.s16, (self.plan + 364.0));
	}
	if (self.n_run > 16.0) {
		ri_visual_section (self.s17, (self.plan + 388.0));
	}
	if (self.n_run > 17.0) {
		ri_visual_section (self.s18, (self.plan + 412.0));
	}
	if (self.n_run > 18.0) {
		ri_visual_section (self.s19, (self.plan + 436.0));
	}
	if (self.n_run > 19.0) {
		return ri_visual_section (self.s20, (self.plan + 460.0));
	}
	return 0;
}

// Supply the original analog magnitude evaluator with the same section recipe as the audio.
template <class S> double ri_visual_section (S& self, double r)
{
	self.aT = m (r + 0.0);
	self.aO = ((m (r + 1.0) == 1.0) ? 1.0 : 0.0);
	self.aF = (m (r + 2.0) * srate);
	self.aZ = (0.5 / m (r + 3.0));
	return self.aG = ((m (r + 4.0) == 0.0) ? 1.0 : power (10.0, (m (r + 4.0) / 40.0)));
}

/*
 * ReEQ3: the Q a band is designed at. With the analogue Gain-Q interaction on, a bell narrows as its
 * gain grows (twice as narrow at 15dB), the way many console EQs behave.
 */
// ReEQ3 3.8: the slope a band is designed with: a brickwall cut (Band_Brick) asks the recipe for its
// elliptic design with slope 99
double band_slope_eff (double b)
{
	double t = 0;
	t = m (Band_Type + b);
	if (yes (m (Band_Brick + b)) && (((same (t, FILTER_LOW_CUT) || same (t, FILTER_LOW_CUT_BUTTERWORTH)) || same (t, FILTER_HIGH_CUT)) || same (t, FILTER_HIGH_CUT_BUTTERWORTH))) {
		return 99.0;
	}
	return m (Band_Slope + b);
}

template <class S> double band_dyn_section (S& self, double t, double f, double qval, double db)
{
	return ri_config (self.filter, t, f, db, qval, (same (t, FILTER_PEAK) ? most (self.dslope, 1.0) : self.dslope), 1.0);
}

template <class S> double dyn_det_put (S& self, double b)
{
	double t = 0, f = 0, w = 0, fl = 0, fh = 0, n = 0, m_ = 0;
	t = m (Band_Type + b);
	if (yes (m (Band_Dyn_Link + b))) {
		f = m (Band_Frequency + b);
		if (same (t, FILTER_LOW_SHELF)) {
			ivf_put (self, 1.0, 1.0, f, 0.7071, 1.0);
		} else if (same (t, FILTER_HIGH_SHELF)) {
			ivf_put (self, 1.0, 0.0, f, 0.7071, 1.0);
		} else {
			ivf_put (self, 1.0, 5.0, f, (0.5 / m (Band_Q + b)), 1.0);
		}
		ivf_commit (self, 1.0, 0.0);
		ivf_set_to_target (self);
		return 1.0;
	}
	f = dyn_det_freq_u (b);
	w = dyn_det_width (b);
	fl = most ((f * power (2.0, ((-0.5) * w))), 10.0);
	fh = least ((f * power (2.0, (0.5 * w))), (0.45 * srate));
	if (fh < (fl * 1.05)) {
		fl = (fh / 1.05);
	}
	n = ivf_put_butterworth (self, 1.0, 0.0, fl, 4.0);
	n = ivf_put_butterworth (self, n, 1.0, fh, 4.0);
	ivf_commit (self, (n - 1.0), 0.0);
	ivf_set_to_target (self);
	m_ = ivf_magnitude (self, sqrt ((fl * fh)));
	return 1.0 / most (m_, 0.05);
}

/*
 * Set section i (1 to 10) of the design
 */
template <class S> double ivf_put (S& self, double i, double t, double fc, double zeta, double gn)
{
	if (same (i, 1.0)) {
		return ivf_sec_calc (self.s1, t, fc, zeta, gn);
	}
	if (same (i, 2.0)) {
		return ivf_sec_calc (self.s2, t, fc, zeta, gn);
	}
	if (same (i, 3.0)) {
		return ivf_sec_calc (self.s3, t, fc, zeta, gn);
	}
	if (same (i, 4.0)) {
		return ivf_sec_calc (self.s4, t, fc, zeta, gn);
	}
	if (same (i, 5.0)) {
		return ivf_sec_calc (self.s5, t, fc, zeta, gn);
	}
	if (same (i, 6.0)) {
		return ivf_sec_calc (self.s6, t, fc, zeta, gn);
	}
	if (same (i, 7.0)) {
		return ivf_sec_calc (self.s7, t, fc, zeta, gn);
	}
	if (same (i, 8.0)) {
		return ivf_sec_calc (self.s8, t, fc, zeta, gn);
	}
	if (same (i, 9.0)) {
		return ivf_sec_calc (self.s9, t, fc, zeta, gn);
	}
	if (same (i, 10.0)) {
		return ivf_sec_calc (self.s10, t, fc, zeta, gn);
	}
	return 0;
}

/*
 * Target coefficients for a second order section
 * gn is the section's gain factor: the square root of the amplitude for
 * shelves and bells, 1 otherwise.
 */
template <class S> double ivf_sec_calc (S& self, double t, double fc, double zeta, double gn)
{
	double x = 0, r = 0, w = 0, s = 0, ss = 0, zp = 0, zz = 0, tt = 0, k = 0, v = 0, ka = 0, va = 0, b0 = 0, b1 = 0, b2 = 0, b3 = 0, og = 0;
	self.aT = t;
	self.aF = fc;
	self.aZ = zeta;
	self.aG = gn;
	w = (srate / (3.141592653589793 * fc));
	s = (2.0 / 3.141592653589793);
	if (fc < (srate * 0.5)) {
		x = (3.141592653589793 * (fc / srate));
		r = (cos (x) / sin (x));
		s = sqrt (most (((w * w) - (r * r)), 0.0));
	}
	ss = (s * s);
	zp = (same (t, 7.0) ? (zeta / gn) : zeta);
	tt = (same (t, 4.0) ? ((w * w) * gn) : (same (t, 3.0) ? (w * (w / gn)) : (w * w)));
	k = (tt * (((2.0 * zp) * zp) - 1.0));
	v = sqrt (((tt * tt) + (ss * ((2.0 * k) + ss))));
	k += ss;
	b0 = (2.0 / ((1.0 + sqrt ((2.0 * (k + v)))) + v));
	b1 = sqrt (v);
	if ((same (t, 3.0) || same (t, 4.0)) || same (t, 7.0)) {
		zz = (same (t, 7.0) ? (zeta * gn) : zp);
		tt = (same (t, 4.0) ? (w * (w / gn)) : (same (t, 3.0) ? ((w * w) * gn) : (w * w)));
		ka = (tt * (((2.0 * zz) * zz) - 1.0));
		va = sqrt (((tt * tt) + (ss * ((2.0 * ka) + ss))));
		ka += ss;
		b2 = (va / b1);
		b3 = (((1.0 + sqrt ((2.0 * (ka + va)))) + va) * 0.5);
	} else if (same (t, 0.0)) {
		b2 = (w * (w / b1));
		b3 = ((w * w) * 0.5);
	} else if (same (t, 1.0)) {
		b2 = (ss / b1);
		b3 = (square ((1.0 + s)) * 0.5);
	} else if (same (t, 2.0)) {
		b2 = b1;
		b3 = (((1.0 - sqrt ((2.0 * (k + v)))) + v) * 0.5);
	} else if (same (t, 5.0)) {
		b2 = (((2.0 * w) * zeta) * (s / b1));
		b3 = ((w * zeta) * (1.0 + s));
	} else {
		b2 = (((w * w) - ss) / b1);
		b3 = ((1.0 + ((w * w) - ss)) * 0.5);
	}
	og = (same (t, 4.0) ? (gn * gn) : 1.0);
	self.tP = b0;
	self.tQ = ((b0 * b1) * b1);
	self.tD = ((b0 * b3) * og);
	self.tE = (b2 * (og / b1));
	return self.tC = ((same (t, 0.0) || same (t, 5.0)) ? 0.0 : og);
}

/*
 * A dynamic band's detector design, into this filter. Linked to the band: a band-pass at its frequency
 * and Q for a bell, a low or high pass at a shelf's frequency. Unlinked: 24dB/oct Butterworth high and
 * low passes either side of the detector frequency, Band_Dyn_DetWidth octaves apart, with the centre
 * brought back to 0dB (so a narrow pair is a band-pass). Returns that centre gain (1 when linked).
 */
/*
 * An unlinked detector's frequency (20Hz to 20kHz, below Nyquist) and width (0.25 to 8 octaves), clamped
 * whatever was loaded or dragged
 */
double dyn_det_freq_u (double b)
{
	return least (most (m (Band_Dyn_DetFreq + b), 20.0), least (20000.0, (0.45 * srate)));
}

double dyn_det_width (double b)
{
	return least (most (m (Band_Dyn_DetWidth + b), 0.25), 8.0);
}

/*
 * Butterworth sections of the given order, from section i
 * Returns the next free section.
 */
template <class S> double ivf_put_butterworth (S& self, double i, double t, double fc, double order)
{
	double j = 0, odd = 0;
	odd = band (order, 1.0);
	j = 0.0;
	for (int t_49 = times (shr (order, 1.0)); t_49 > 0; --t_49) {
		ivf_put (self, i, t, fc, cos ((3.141592653589793 * (((2.0 * (j + odd)) + (1.0 - odd)) / (2.0 * order)))), 1.0);
		i += 1.0;
		j += 1.0;
	}
	return i;
}

/*
 * Magnitude of the filter at a frequency, with the current coefficients.
 * There is nothing to filter above Nyquist, so the response holds its
 * Nyquist value there.
 */
template <class S> double ivf_magnitude (S& self, double freq)
{
	double m_ = 0, x = 0, sn = 0, cs = 0;
	x = (3.141592653589793 * (least (freq, (srate * 0.5)) / srate));
	sn = square (sin (x));
	cs = square (cos (x));
	m_ = 1.0;
	if (self.n_run > 0.0) {
		m_ *= ivf_sec_mag (self.s1, sn, cs);
	}
	if (self.n_run > 1.0) {
		m_ *= ivf_sec_mag (self.s2, sn, cs);
	}
	if (self.n_run > 2.0) {
		m_ *= ivf_sec_mag (self.s3, sn, cs);
	}
	if (self.n_run > 3.0) {
		m_ *= ivf_sec_mag (self.s4, sn, cs);
	}
	if (self.n_run > 4.0) {
		m_ *= ivf_sec_mag (self.s5, sn, cs);
	}
	if (self.n_run > 5.0) {
		m_ *= ivf_sec_mag (self.s6, sn, cs);
	}
	if (self.n_run > 6.0) {
		m_ *= ivf_sec_mag (self.s7, sn, cs);
	}
	if (self.n_run > 7.0) {
		m_ *= ivf_sec_mag (self.s8, sn, cs);
	}
	if (self.n_run > 8.0) {
		m_ *= ivf_sec_mag (self.s9, sn, cs);
	}
	if (self.n_run > 9.0) {
		m_ *= ivf_sec_mag (self.s10, sn, cs);
	}
	if (yes (self.op_run)) {
		m_ *= ivf_op_mag (self.op, sn, cs);
	}
	return m_;
}

/*
 * Magnitude of one section, given sin^2 and cos^2 of half the angle
 * |H|^2 = (cs (CP - 2D sn)^2 + sn (2D cs - EQ)^2) / (cs (P - 2 sn)^2 + sn (2 cs - Q)^2)
 */
template <class S> double ivf_sec_mag (S& self, double sn, double cs)
{
	return sqrt ((((cs * square (((self.c * self.P) - ((2.0 * self.D) * sn)))) + (sn * square ((((2.0 * self.D) * cs) - (self.E * self.Q))))) / ((cs * square ((self.P - (2.0 * sn)))) + (sn * square (((2.0 * cs) - self.Q))))));
}

template <class S> double ivf_op_mag (S& self, double sn, double cs)
{
	return sqrt (((square (((self.c * self.P) - ((2.0 * self.b) * sn))) + ((((4.0 * self.b) * self.b) * sn) * cs)) / (square ((self.P - (2.0 * sn))) + ((4.0 * sn) * cs))));
}

/*
 * The detector's lowest frequency of interest (for the RMS time), and its frequency and Q for Auto timing
 */
double dyn_det_low (double b)
{
	if (yes (m (Band_Dyn_Link + b))) {
		return m (Band_Frequency + b);
	}
	return most ((dyn_det_freq_u (b) * power (2.0, ((-0.5) * dyn_det_width (b)))), 10.0);
}

double ri_block_work ()
{
	double i = 0, b = 0, r = 0, curve = 0, valid = 0;
	i = 0.0;
	for (int t_50 = times (16.0); t_50 > 0; --t_50) {
		if (yes (band (AF_Pending, shl (1.0, i)))) {
			r = (AF_Requests + (8.0 * i));
			m (r + 6.0) += samplesblock;
		}
		i += 1.0;
	}
	if (AF_Job >= 0.0) {
		r = (AF_Requests + (8.0 * AF_Job));
		if (!yes (m (r + 0.0)) || (m (r + 7.0) != AF_Generation)) {
			AF_Job = (-1.0);
		}
	}
	if (AF_Job < 0.0) {
		i = 0.0;
		for (int t_51 = LOOPS; t_51 > 0; --t_51) {
			if (!((i < 16.0) && (AF_Job < 0.0))) { break; }
			b = band ((AF_Next + i), 15.0);
			r = (AF_Requests + (b * 8.0));
			curve = (AF_Curves + (b * AF_CurveSlots));
			valid = (((((((m (curve + 0.0) > 0.0) && (m (curve + 1.0) == m (r + 1.0))) && (m (curve + 3.0) == m (r + 2.0))) && (m (curve + 4.0) == m (r + 3.0))) && (m (curve + 8.0) == m (r + 4.0))) && (m (curve + ((8.0 + (40.0 * (m (curve + 0.0) - 1.0))) + 1.0)) == m (r + 5.0))) ? 1.0 : 0.0);
			if (yes (band (AF_Pending, shl (1.0, b))) && yes (valid)) {
				AF_Pending = band (AF_Pending, (65535.0 - shl (1.0, b)));
			}
			if (((yes (band (AF_Pending, shl (1.0, b))) && yes (m (r + 0.0))) && !yes (valid)) && (m (r + 6.0) >= (0.025 * srate))) {
				AF_Job = b;
				AF_Generation = m (r + 7.0);
				AF_Next = band ((b + 1.0), 15.0);
				wf_curve_begin (AF_builder, curve, AF_Scratch, AF_Bank, AF_Notch, AF_Wide, m (r + 1.0), 2.0, m (r + 2.0), m (r + 3.0), m (r + 4.0), m (r + 5.0));
			}
			i += 1.0;
		}
	}
	if (AF_Job >= 0.0) {
		wf_curve_step (AF_builder);
		if ((AF_builder.phase == 3.0) || (AF_builder.phase < 0.0)) {
			AF_Pending = band (AF_Pending, (65535.0 - shl (1.0, AF_Job)));
			return AF_Job = (-1.0);
		}
		return 0;
	}
	return 0;
}

// One owner per builder. Start and advance on the audio/control thread.
// base[0] is the publication flag. It stays zero until both data and index are ready.
template <class S> double wf_curve_begin (S& self, double dst, double tmp, double fit_bank, double notch_bank, double wide_bank, double type, double ord, double frequency, double resonance, double lower_db, double upper_db)
{
	self.base = dst;
	self.scratch_ = tmp;
	self.bank = fit_bank;
	self.notch = notch_bank;
	self.wide = wide_bank;
	self.kind = type;
	self.order = ord;
	self.fc = frequency;
	self.Q = resonance;
	self.lo = most ((-108.0), floor (lower_db));
	self.hi = least (108.0, ceil (upper_db));
	if (self.hi <= self.lo) {
		self.lo = most ((-108.0), least (self.lo, 107.0));
		self.hi = (self.lo + 1.0);
	}
	m (self.base + 0.0) = 0.0;
	m (self.base + 1.0) = self.kind;
	m (self.base + 2.0) = self.order;
	m (self.base + 3.0) = self.fc;
	m (self.base + 4.0) = self.Q;
	m (self.base + 6.0) += 1.0;
	m (self.base + 7.0) = 72631.0;
	self.root_start = (self.root = (self.count = (self.top = (self.di = (self.dj = (self.failures = 0.0))))));
	self.roots = most (1.0, ceil ((self.hi - self.lo)));
	self.root_width = ((self.hi - self.lo) / self.roots);
	self.a = self.lo;
	self.b = (self.lo + self.root_width);
	return self.phase = 1.0;
}

// One call attempts one polynomial cell, or writes up to 32 directory entries.
template <class S> double wf_curve_step (S& self)
{
	double vals = 0, co = 0, co3 = 0, stack = 0, h = 0, t = 0, safe = 0, safe3 = 0, metric = 0, metric3 = 0, node = 0, dc = 0, degree = 0, valid = 0, dst = 0, j = 0, dir = 0, n = 0, g = 0;
	if (self.phase == 1.0) {
		vals = self.scratch_;
		co = (self.scratch_ + 40.0);
		co3 = (self.scratch_ + 80.0);
		stack = (self.scratch_ + 120.0);
		h = (self.b - self.a);
		t = 0.0;
		wf_design (self.bg_work, self.bg_ref, self.bank, self.notch, self.wide, self.kind, self.order, self.fc, self.Q, (self.a + (h * t)));
		m (vals + 0.0) = sqrt (most (0.0, (self.bg_ref.mp - self.bg_ref.mr)));
		m (vals + 1.0) = sqrt (most (0.0, (self.bg_ref.mq - self.bg_ref.mr)));
		m (vals + 2.0) = self.bg_ref.md;
		m (vals + 3.0) = ((self.order == 1.0) ? 0.0 : self.bg_ref.mo1);
		m (vals + 4.0) = self.bg_ref.cp;
		m (vals + 5.0) = self.bg_ref.cd;
		t = 0.09549150281252627;
		wf_design (self.bg_work, self.bg_ref, self.bank, self.notch, self.wide, self.kind, self.order, self.fc, self.Q, (self.a + (h * t)));
		m (vals + 6.0) = sqrt (most (0.0, (self.bg_ref.mp - self.bg_ref.mr)));
		m (vals + 7.0) = sqrt (most (0.0, (self.bg_ref.mq - self.bg_ref.mr)));
		m (vals + 8.0) = self.bg_ref.md;
		m (vals + 9.0) = ((self.order == 1.0) ? 0.0 : self.bg_ref.mo1);
		m (vals + 10.0) = self.bg_ref.cp;
		m (vals + 11.0) = self.bg_ref.cd;
		t = 0.3454915028125263;
		wf_design (self.bg_work, self.bg_ref, self.bank, self.notch, self.wide, self.kind, self.order, self.fc, self.Q, (self.a + (h * t)));
		m (vals + 12.0) = sqrt (most (0.0, (self.bg_ref.mp - self.bg_ref.mr)));
		m (vals + 13.0) = sqrt (most (0.0, (self.bg_ref.mq - self.bg_ref.mr)));
		m (vals + 14.0) = self.bg_ref.md;
		m (vals + 15.0) = ((self.order == 1.0) ? 0.0 : self.bg_ref.mo1);
		m (vals + 16.0) = self.bg_ref.cp;
		m (vals + 17.0) = self.bg_ref.cd;
		t = 0.6545084971874737;
		wf_design (self.bg_work, self.bg_ref, self.bank, self.notch, self.wide, self.kind, self.order, self.fc, self.Q, (self.a + (h * t)));
		m (vals + 18.0) = sqrt (most (0.0, (self.bg_ref.mp - self.bg_ref.mr)));
		m (vals + 19.0) = sqrt (most (0.0, (self.bg_ref.mq - self.bg_ref.mr)));
		m (vals + 20.0) = self.bg_ref.md;
		m (vals + 21.0) = ((self.order == 1.0) ? 0.0 : self.bg_ref.mo1);
		m (vals + 22.0) = self.bg_ref.cp;
		m (vals + 23.0) = self.bg_ref.cd;
		t = 0.9045084971874737;
		wf_design (self.bg_work, self.bg_ref, self.bank, self.notch, self.wide, self.kind, self.order, self.fc, self.Q, (self.a + (h * t)));
		m (vals + 24.0) = sqrt (most (0.0, (self.bg_ref.mp - self.bg_ref.mr)));
		m (vals + 25.0) = sqrt (most (0.0, (self.bg_ref.mq - self.bg_ref.mr)));
		m (vals + 26.0) = self.bg_ref.md;
		m (vals + 27.0) = ((self.order == 1.0) ? 0.0 : self.bg_ref.mo1);
		m (vals + 28.0) = self.bg_ref.cp;
		m (vals + 29.0) = self.bg_ref.cd;
		t = 1.0;
		wf_design (self.bg_work, self.bg_ref, self.bank, self.notch, self.wide, self.kind, self.order, self.fc, self.Q, (self.a + (h * t)));
		m (vals + 30.0) = sqrt (most (0.0, (self.bg_ref.mp - self.bg_ref.mr)));
		m (vals + 31.0) = sqrt (most (0.0, (self.bg_ref.mq - self.bg_ref.mr)));
		m (vals + 32.0) = self.bg_ref.md;
		m (vals + 33.0) = ((self.order == 1.0) ? 0.0 : self.bg_ref.mo1);
		m (vals + 34.0) = self.bg_ref.cp;
		m (vals + 35.0) = self.bg_ref.cd;
		bg_fit (vals, co);
		bg_fit3 (vals, co3);
		safe = bg_safe (co);
		safe3 = bg_safe (co3);
		metric = (metric3 = 0.0);
		node = 1.0;
		for (int t_52 = times (7.0); t_52 > 0; --t_52) {
			t = (node * 0.125);
			wf_design (self.bg_work, self.bg_ref, self.bank, self.notch, self.wide, self.kind, self.order, self.fc, self.Q, (self.a + (h * t)));
			bg_poly (self.bg_eval, co, t);
			dc = ((self.kind == 4.0) ? exp (((self.a + (h * t)) * 0.11512925464970228)) : 1.0);
			metric = most (metric, bg_error (self.bg_eval, self.bg_ref, dc, ((self.order == 1.0) ? 1.0 : 0.0)));
			bg_poly (self.bg_eval3, co3, t);
			metric3 = most (metric3, bg_error (self.bg_eval3, self.bg_ref, dc, ((self.order == 1.0) ? 1.0 : 0.0)));
			node += 1.0;
		}
		degree = ((yes (safe3) && (metric3 < 5e-06)) ? 3.0 : 5.0);
		valid = (((degree == 3.0) || (yes (safe) && (metric < 5e-06))) ? 1.0 : 0.0);
		if (((!yes (valid) && (h > 1e-05)) && (self.top < 24.0)) && ((((self.count - self.root_start) + self.top) + 2.0) <= (floor ((512.0 * ((self.root + 1.0) / self.roots))) - floor ((512.0 * (self.root / self.roots)))))) {
			m (stack + (self.top * 2.0)) = (0.5 * (self.a + self.b));
			m (stack + ((self.top * 2.0) + 1.0)) = self.b;
			self.top += 1.0;
			self.b = (0.5 * (self.a + self.b));
		} else if (self.count >= 512.0) {
			self.phase = (-1.0);
		} else {
			if (degree == 3.0) {
				memcpy (co, co3, 36.0);
			}
			dst = ((self.base + 8.0) + (40.0 * self.count));
			m (dst + 0.0) = self.a;
			m (dst + 1.0) = self.b;
			m (dst + 2.0) = (1.0 / h);
			m (dst + 3.0) = (yes (valid) ? degree : 0.0);
			memcpy ((dst + 4.0), co, 36.0);
			if (!yes (valid)) {
				self.failures += 1.0;
			}
			self.count += 1.0;
			if (self.top > 0.0) {
				self.top -= 1.0;
				self.a = m (stack + (self.top * 2.0));
				self.b = m (stack + ((self.top * 2.0) + 1.0));
			} else {
				self.root += 1.0;
				self.root_start = self.count;
				if (self.root >= self.roots) {
					self.phase = 2.0;
				} else {
					self.a = (self.lo + (self.root * self.root_width));
					self.b = (self.lo + ((self.root + 1.0) * self.root_width));
				}
			}
		}
	} else if (self.phase == 2.0) {
		dir = ((self.base + 8.0) + (40.0 * self.count));
		n = (ceil ((16.0 * (self.hi - self.lo))) + 1.0);
		for (int t_53 = times (least (32.0, (n - self.di))); t_53 > 0; --t_53) {
			g = (self.lo + (self.di * 0.0625));
			for (int t_54 = LOOPS; t_54 > 0; --t_54) {
				if (!(((self.dj + 1.0) < self.count) && (m (self.base + (8.0 + (40.0 * (self.dj + 1.0)))) <= g))) { break; }
				self.dj += 1.0;
			}
			m (dir + self.di) = self.dj;
			self.di += 1.0;
		}
		if (self.di >= n) {
			m (self.base + 5.0) = dir;
			m (self.base + 0.0) = self.count;
			self.phase = 3.0;
		}
	}
	return self.phase;
}

double bg_fit (double nodes, double co)
{
	double j = 0;
	m (co + 0.0) = m (nodes + 0.0);
	m (co + 1.0) = (((((20.944271909999202 * (m (nodes + 6.0) - m (nodes + 0.0))) + ((-5.78885438199994) * (m (nodes + 12.0) - m (nodes + 0.0)))) + (3.055728090000862 * (m (nodes + 18.0) - m (nodes + 0.0)))) + ((-2.2111456180002307) * (m (nodes + 24.0) - m (nodes + 0.0)))) + (1.000000000000032 * (m (nodes + 30.0) - m (nodes + 0.0))));
	m (co + 2.0) = ((((((-136.72135954999703) * (m (nodes + 6.0) - m (nodes + 0.0))) + (81.65510696599894 * (m (nodes + 12.0) - m (nodes + 0.0)))) + ((-47.27864045000508) * (m (nodes + 18.0) - m (nodes + 0.0)))) + (35.144893034003104 * (m (nodes + 24.0) - m (nodes + 0.0)))) + ((-16.00000000000043) * (m (nodes + 30.0) - m (nodes + 0.0))));
	m (co + 3.0) = (((((310.7987577519987 * (m (nodes + 6.0) - m (nodes + 0.0))) + ((-245.28792269599933) * (m (nodes + 12.0) - m (nodes + 0.0)))) + (182.0012422480095 * (m (nodes + 18.0) - m (nodes + 0.0)))) + ((-145.11207730400798) * (m (nodes + 24.0) - m (nodes + 0.0)))) + (67.20000000000157 * (m (nodes + 30.0) - m (nodes + 0.0))));
	m (co + 4.0) = ((((((-297.42167011200377) * (m (nodes + 6.0) - m (nodes + 0.0))) + (271.8216701120028 * (m (nodes + 12.0) - m (nodes + 0.0)))) + ((-240.1783298880074) * (m (nodes + 18.0) - m (nodes + 0.0)))) + (214.57832988800706 * (m (nodes + 24.0) - m (nodes + 0.0)))) + ((-102.40000000000212) * (m (nodes + 30.0) - m (nodes + 0.0))));
	m (co + 5.0) = (((((102.40000000000288 * (m (nodes + 6.0) - m (nodes + 0.0))) + ((-102.40000000000245) * (m (nodes + 12.0) - m (nodes + 0.0)))) + (102.40000000000211 * (m (nodes + 18.0) - m (nodes + 0.0)))) + ((-102.40000000000195) * (m (nodes + 24.0) - m (nodes + 0.0)))) + (51.200000000000955 * (m (nodes + 30.0) - m (nodes + 0.0))));
	m (co + 6.0) = m (nodes + 1.0);
	m (co + 7.0) = (((((20.944271909999202 * (m (nodes + 7.0) - m (nodes + 1.0))) + ((-5.78885438199994) * (m (nodes + 13.0) - m (nodes + 1.0)))) + (3.055728090000862 * (m (nodes + 19.0) - m (nodes + 1.0)))) + ((-2.2111456180002307) * (m (nodes + 25.0) - m (nodes + 1.0)))) + (1.000000000000032 * (m (nodes + 31.0) - m (nodes + 1.0))));
	m (co + 8.0) = ((((((-136.72135954999703) * (m (nodes + 7.0) - m (nodes + 1.0))) + (81.65510696599894 * (m (nodes + 13.0) - m (nodes + 1.0)))) + ((-47.27864045000508) * (m (nodes + 19.0) - m (nodes + 1.0)))) + (35.144893034003104 * (m (nodes + 25.0) - m (nodes + 1.0)))) + ((-16.00000000000043) * (m (nodes + 31.0) - m (nodes + 1.0))));
	m (co + 9.0) = (((((310.7987577519987 * (m (nodes + 7.0) - m (nodes + 1.0))) + ((-245.28792269599933) * (m (nodes + 13.0) - m (nodes + 1.0)))) + (182.0012422480095 * (m (nodes + 19.0) - m (nodes + 1.0)))) + ((-145.11207730400798) * (m (nodes + 25.0) - m (nodes + 1.0)))) + (67.20000000000157 * (m (nodes + 31.0) - m (nodes + 1.0))));
	m (co + 10.0) = ((((((-297.42167011200377) * (m (nodes + 7.0) - m (nodes + 1.0))) + (271.8216701120028 * (m (nodes + 13.0) - m (nodes + 1.0)))) + ((-240.1783298880074) * (m (nodes + 19.0) - m (nodes + 1.0)))) + (214.57832988800706 * (m (nodes + 25.0) - m (nodes + 1.0)))) + ((-102.40000000000212) * (m (nodes + 31.0) - m (nodes + 1.0))));
	m (co + 11.0) = (((((102.40000000000288 * (m (nodes + 7.0) - m (nodes + 1.0))) + ((-102.40000000000245) * (m (nodes + 13.0) - m (nodes + 1.0)))) + (102.40000000000211 * (m (nodes + 19.0) - m (nodes + 1.0)))) + ((-102.40000000000195) * (m (nodes + 25.0) - m (nodes + 1.0)))) + (51.200000000000955 * (m (nodes + 31.0) - m (nodes + 1.0))));
	m (co + 12.0) = m (nodes + 2.0);
	m (co + 13.0) = (((((20.944271909999202 * (m (nodes + 8.0) - m (nodes + 2.0))) + ((-5.78885438199994) * (m (nodes + 14.0) - m (nodes + 2.0)))) + (3.055728090000862 * (m (nodes + 20.0) - m (nodes + 2.0)))) + ((-2.2111456180002307) * (m (nodes + 26.0) - m (nodes + 2.0)))) + (1.000000000000032 * (m (nodes + 32.0) - m (nodes + 2.0))));
	m (co + 14.0) = ((((((-136.72135954999703) * (m (nodes + 8.0) - m (nodes + 2.0))) + (81.65510696599894 * (m (nodes + 14.0) - m (nodes + 2.0)))) + ((-47.27864045000508) * (m (nodes + 20.0) - m (nodes + 2.0)))) + (35.144893034003104 * (m (nodes + 26.0) - m (nodes + 2.0)))) + ((-16.00000000000043) * (m (nodes + 32.0) - m (nodes + 2.0))));
	m (co + 15.0) = (((((310.7987577519987 * (m (nodes + 8.0) - m (nodes + 2.0))) + ((-245.28792269599933) * (m (nodes + 14.0) - m (nodes + 2.0)))) + (182.0012422480095 * (m (nodes + 20.0) - m (nodes + 2.0)))) + ((-145.11207730400798) * (m (nodes + 26.0) - m (nodes + 2.0)))) + (67.20000000000157 * (m (nodes + 32.0) - m (nodes + 2.0))));
	m (co + 16.0) = ((((((-297.42167011200377) * (m (nodes + 8.0) - m (nodes + 2.0))) + (271.8216701120028 * (m (nodes + 14.0) - m (nodes + 2.0)))) + ((-240.1783298880074) * (m (nodes + 20.0) - m (nodes + 2.0)))) + (214.57832988800706 * (m (nodes + 26.0) - m (nodes + 2.0)))) + ((-102.40000000000212) * (m (nodes + 32.0) - m (nodes + 2.0))));
	m (co + 17.0) = (((((102.40000000000288 * (m (nodes + 8.0) - m (nodes + 2.0))) + ((-102.40000000000245) * (m (nodes + 14.0) - m (nodes + 2.0)))) + (102.40000000000211 * (m (nodes + 20.0) - m (nodes + 2.0)))) + ((-102.40000000000195) * (m (nodes + 26.0) - m (nodes + 2.0)))) + (51.200000000000955 * (m (nodes + 32.0) - m (nodes + 2.0))));
	m (co + 18.0) = m (nodes + 3.0);
	m (co + 19.0) = (((((20.944271909999202 * (m (nodes + 9.0) - m (nodes + 3.0))) + ((-5.78885438199994) * (m (nodes + 15.0) - m (nodes + 3.0)))) + (3.055728090000862 * (m (nodes + 21.0) - m (nodes + 3.0)))) + ((-2.2111456180002307) * (m (nodes + 27.0) - m (nodes + 3.0)))) + (1.000000000000032 * (m (nodes + 33.0) - m (nodes + 3.0))));
	m (co + 20.0) = ((((((-136.72135954999703) * (m (nodes + 9.0) - m (nodes + 3.0))) + (81.65510696599894 * (m (nodes + 15.0) - m (nodes + 3.0)))) + ((-47.27864045000508) * (m (nodes + 21.0) - m (nodes + 3.0)))) + (35.144893034003104 * (m (nodes + 27.0) - m (nodes + 3.0)))) + ((-16.00000000000043) * (m (nodes + 33.0) - m (nodes + 3.0))));
	m (co + 21.0) = (((((310.7987577519987 * (m (nodes + 9.0) - m (nodes + 3.0))) + ((-245.28792269599933) * (m (nodes + 15.0) - m (nodes + 3.0)))) + (182.0012422480095 * (m (nodes + 21.0) - m (nodes + 3.0)))) + ((-145.11207730400798) * (m (nodes + 27.0) - m (nodes + 3.0)))) + (67.20000000000157 * (m (nodes + 33.0) - m (nodes + 3.0))));
	m (co + 22.0) = ((((((-297.42167011200377) * (m (nodes + 9.0) - m (nodes + 3.0))) + (271.8216701120028 * (m (nodes + 15.0) - m (nodes + 3.0)))) + ((-240.1783298880074) * (m (nodes + 21.0) - m (nodes + 3.0)))) + (214.57832988800706 * (m (nodes + 27.0) - m (nodes + 3.0)))) + ((-102.40000000000212) * (m (nodes + 33.0) - m (nodes + 3.0))));
	m (co + 23.0) = (((((102.40000000000288 * (m (nodes + 9.0) - m (nodes + 3.0))) + ((-102.40000000000245) * (m (nodes + 15.0) - m (nodes + 3.0)))) + (102.40000000000211 * (m (nodes + 21.0) - m (nodes + 3.0)))) + ((-102.40000000000195) * (m (nodes + 27.0) - m (nodes + 3.0)))) + (51.200000000000955 * (m (nodes + 33.0) - m (nodes + 3.0))));
	m (co + 24.0) = m (nodes + 4.0);
	m (co + 25.0) = (((((20.944271909999202 * (m (nodes + 10.0) - m (nodes + 4.0))) + ((-5.78885438199994) * (m (nodes + 16.0) - m (nodes + 4.0)))) + (3.055728090000862 * (m (nodes + 22.0) - m (nodes + 4.0)))) + ((-2.2111456180002307) * (m (nodes + 28.0) - m (nodes + 4.0)))) + (1.000000000000032 * (m (nodes + 34.0) - m (nodes + 4.0))));
	m (co + 26.0) = ((((((-136.72135954999703) * (m (nodes + 10.0) - m (nodes + 4.0))) + (81.65510696599894 * (m (nodes + 16.0) - m (nodes + 4.0)))) + ((-47.27864045000508) * (m (nodes + 22.0) - m (nodes + 4.0)))) + (35.144893034003104 * (m (nodes + 28.0) - m (nodes + 4.0)))) + ((-16.00000000000043) * (m (nodes + 34.0) - m (nodes + 4.0))));
	m (co + 27.0) = (((((310.7987577519987 * (m (nodes + 10.0) - m (nodes + 4.0))) + ((-245.28792269599933) * (m (nodes + 16.0) - m (nodes + 4.0)))) + (182.0012422480095 * (m (nodes + 22.0) - m (nodes + 4.0)))) + ((-145.11207730400798) * (m (nodes + 28.0) - m (nodes + 4.0)))) + (67.20000000000157 * (m (nodes + 34.0) - m (nodes + 4.0))));
	m (co + 28.0) = ((((((-297.42167011200377) * (m (nodes + 10.0) - m (nodes + 4.0))) + (271.8216701120028 * (m (nodes + 16.0) - m (nodes + 4.0)))) + ((-240.1783298880074) * (m (nodes + 22.0) - m (nodes + 4.0)))) + (214.57832988800706 * (m (nodes + 28.0) - m (nodes + 4.0)))) + ((-102.40000000000212) * (m (nodes + 34.0) - m (nodes + 4.0))));
	m (co + 29.0) = (((((102.40000000000288 * (m (nodes + 10.0) - m (nodes + 4.0))) + ((-102.40000000000245) * (m (nodes + 16.0) - m (nodes + 4.0)))) + (102.40000000000211 * (m (nodes + 22.0) - m (nodes + 4.0)))) + ((-102.40000000000195) * (m (nodes + 28.0) - m (nodes + 4.0)))) + (51.200000000000955 * (m (nodes + 34.0) - m (nodes + 4.0))));
	m (co + 30.0) = m (nodes + 5.0);
	m (co + 31.0) = (((((20.944271909999202 * (m (nodes + 11.0) - m (nodes + 5.0))) + ((-5.78885438199994) * (m (nodes + 17.0) - m (nodes + 5.0)))) + (3.055728090000862 * (m (nodes + 23.0) - m (nodes + 5.0)))) + ((-2.2111456180002307) * (m (nodes + 29.0) - m (nodes + 5.0)))) + (1.000000000000032 * (m (nodes + 35.0) - m (nodes + 5.0))));
	m (co + 32.0) = ((((((-136.72135954999703) * (m (nodes + 11.0) - m (nodes + 5.0))) + (81.65510696599894 * (m (nodes + 17.0) - m (nodes + 5.0)))) + ((-47.27864045000508) * (m (nodes + 23.0) - m (nodes + 5.0)))) + (35.144893034003104 * (m (nodes + 29.0) - m (nodes + 5.0)))) + ((-16.00000000000043) * (m (nodes + 35.0) - m (nodes + 5.0))));
	m (co + 33.0) = (((((310.7987577519987 * (m (nodes + 11.0) - m (nodes + 5.0))) + ((-245.28792269599933) * (m (nodes + 17.0) - m (nodes + 5.0)))) + (182.0012422480095 * (m (nodes + 23.0) - m (nodes + 5.0)))) + ((-145.11207730400798) * (m (nodes + 29.0) - m (nodes + 5.0)))) + (67.20000000000157 * (m (nodes + 35.0) - m (nodes + 5.0))));
	m (co + 34.0) = ((((((-297.42167011200377) * (m (nodes + 11.0) - m (nodes + 5.0))) + (271.8216701120028 * (m (nodes + 17.0) - m (nodes + 5.0)))) + ((-240.1783298880074) * (m (nodes + 23.0) - m (nodes + 5.0)))) + (214.57832988800706 * (m (nodes + 29.0) - m (nodes + 5.0)))) + ((-102.40000000000212) * (m (nodes + 35.0) - m (nodes + 5.0))));
	return m (co + 35.0) = (((((102.40000000000288 * (m (nodes + 11.0) - m (nodes + 5.0))) + ((-102.40000000000245) * (m (nodes + 17.0) - m (nodes + 5.0)))) + (102.40000000000211 * (m (nodes + 23.0) - m (nodes + 5.0)))) + ((-102.40000000000195) * (m (nodes + 29.0) - m (nodes + 5.0)))) + (51.200000000000955 * (m (nodes + 35.0) - m (nodes + 5.0))));
}

double bg_fit3 (double nodes, double co)
{
	m (co + 0.0) = m (nodes + 0.0);
	m (co + 1.0) = (((9.3665631459995 * (m (nodes + 12.0) - m (nodes + 0.0))) + ((-4.9442719099991645) * (m (nodes + 18.0) - m (nodes + 0.0)))) + (1.0000000000000009 * (m (nodes + 30.0) - m (nodes + 0.0))));
	m (co + 2.0) = ((((-23.677398201998162) * (m (nodes + 12.0) - m (nodes + 0.0))) + (19.255106965997825 * (m (nodes + 18.0) - m (nodes + 0.0)))) + ((-4.42229123600034) * (m (nodes + 30.0) - m (nodes + 0.0))));
	m (co + 3.0) = (((14.310835055998663 * (m (nodes + 12.0) - m (nodes + 0.0))) + ((-14.31083505599866) * (m (nodes + 18.0) - m (nodes + 0.0)))) + (4.422291236000339 * (m (nodes + 30.0) - m (nodes + 0.0))));
	{ double& t_55 = m (co + 4.0); t_55 = (m (co + 5.0) = 0.0); };
	m (co + 6.0) = m (nodes + 1.0);
	m (co + 7.0) = (((9.3665631459995 * (m (nodes + 13.0) - m (nodes + 1.0))) + ((-4.9442719099991645) * (m (nodes + 19.0) - m (nodes + 1.0)))) + (1.0000000000000009 * (m (nodes + 31.0) - m (nodes + 1.0))));
	m (co + 8.0) = ((((-23.677398201998162) * (m (nodes + 13.0) - m (nodes + 1.0))) + (19.255106965997825 * (m (nodes + 19.0) - m (nodes + 1.0)))) + ((-4.42229123600034) * (m (nodes + 31.0) - m (nodes + 1.0))));
	m (co + 9.0) = (((14.310835055998663 * (m (nodes + 13.0) - m (nodes + 1.0))) + ((-14.31083505599866) * (m (nodes + 19.0) - m (nodes + 1.0)))) + (4.422291236000339 * (m (nodes + 31.0) - m (nodes + 1.0))));
	{ double& t_56 = m (co + 10.0); t_56 = (m (co + 11.0) = 0.0); };
	m (co + 12.0) = m (nodes + 2.0);
	m (co + 13.0) = (((9.3665631459995 * (m (nodes + 14.0) - m (nodes + 2.0))) + ((-4.9442719099991645) * (m (nodes + 20.0) - m (nodes + 2.0)))) + (1.0000000000000009 * (m (nodes + 32.0) - m (nodes + 2.0))));
	m (co + 14.0) = ((((-23.677398201998162) * (m (nodes + 14.0) - m (nodes + 2.0))) + (19.255106965997825 * (m (nodes + 20.0) - m (nodes + 2.0)))) + ((-4.42229123600034) * (m (nodes + 32.0) - m (nodes + 2.0))));
	m (co + 15.0) = (((14.310835055998663 * (m (nodes + 14.0) - m (nodes + 2.0))) + ((-14.31083505599866) * (m (nodes + 20.0) - m (nodes + 2.0)))) + (4.422291236000339 * (m (nodes + 32.0) - m (nodes + 2.0))));
	{ double& t_57 = m (co + 16.0); t_57 = (m (co + 17.0) = 0.0); };
	m (co + 18.0) = m (nodes + 3.0);
	m (co + 19.0) = (((9.3665631459995 * (m (nodes + 15.0) - m (nodes + 3.0))) + ((-4.9442719099991645) * (m (nodes + 21.0) - m (nodes + 3.0)))) + (1.0000000000000009 * (m (nodes + 33.0) - m (nodes + 3.0))));
	m (co + 20.0) = ((((-23.677398201998162) * (m (nodes + 15.0) - m (nodes + 3.0))) + (19.255106965997825 * (m (nodes + 21.0) - m (nodes + 3.0)))) + ((-4.42229123600034) * (m (nodes + 33.0) - m (nodes + 3.0))));
	m (co + 21.0) = (((14.310835055998663 * (m (nodes + 15.0) - m (nodes + 3.0))) + ((-14.31083505599866) * (m (nodes + 21.0) - m (nodes + 3.0)))) + (4.422291236000339 * (m (nodes + 33.0) - m (nodes + 3.0))));
	{ double& t_58 = m (co + 22.0); t_58 = (m (co + 23.0) = 0.0); };
	m (co + 24.0) = m (nodes + 4.0);
	m (co + 25.0) = (((9.3665631459995 * (m (nodes + 16.0) - m (nodes + 4.0))) + ((-4.9442719099991645) * (m (nodes + 22.0) - m (nodes + 4.0)))) + (1.0000000000000009 * (m (nodes + 34.0) - m (nodes + 4.0))));
	m (co + 26.0) = ((((-23.677398201998162) * (m (nodes + 16.0) - m (nodes + 4.0))) + (19.255106965997825 * (m (nodes + 22.0) - m (nodes + 4.0)))) + ((-4.42229123600034) * (m (nodes + 34.0) - m (nodes + 4.0))));
	m (co + 27.0) = (((14.310835055998663 * (m (nodes + 16.0) - m (nodes + 4.0))) + ((-14.31083505599866) * (m (nodes + 22.0) - m (nodes + 4.0)))) + (4.422291236000339 * (m (nodes + 34.0) - m (nodes + 4.0))));
	{ double& t_59 = m (co + 28.0); t_59 = (m (co + 29.0) = 0.0); };
	m (co + 30.0) = m (nodes + 5.0);
	m (co + 31.0) = (((9.3665631459995 * (m (nodes + 17.0) - m (nodes + 5.0))) + ((-4.9442719099991645) * (m (nodes + 23.0) - m (nodes + 5.0)))) + (1.0000000000000009 * (m (nodes + 35.0) - m (nodes + 5.0))));
	m (co + 32.0) = ((((-23.677398201998162) * (m (nodes + 17.0) - m (nodes + 5.0))) + (19.255106965997825 * (m (nodes + 23.0) - m (nodes + 5.0)))) + ((-4.42229123600034) * (m (nodes + 35.0) - m (nodes + 5.0))));
	m (co + 33.0) = (((14.310835055998663 * (m (nodes + 17.0) - m (nodes + 5.0))) + ((-14.31083505599866) * (m (nodes + 23.0) - m (nodes + 5.0)))) + (4.422291236000339 * (m (nodes + 35.0) - m (nodes + 5.0))));
	return ({ double& t_60 = m (co + 34.0); t_60 = (m (co + 35.0) = 0.0); });
}

double bg_safe (double co)
{
	double P = 0, Q = 0, c = 0, ok = 0;
	ok = 1.0;
	P = (1.0 * m (co + 0.0));
	Q = (1.0 * m (co + 6.0));
	c = (1.0 * m (co + 24.0));
	if (((((P <= 0.0) || (Q < 0.0)) || (((P * P) + (Q * Q)) >= 2.0)) || (c <= 0.0)) || (c >= 2.0)) {
		ok = 0.0;
	}
	P = ((1.0 * m (co + 0.0)) + (0.2 * m (co + 1.0)));
	Q = ((1.0 * m (co + 6.0)) + (0.2 * m (co + 7.0)));
	c = ((1.0 * m (co + 24.0)) + (0.2 * m (co + 25.0)));
	if (((((P <= 0.0) || (Q < 0.0)) || (((P * P) + (Q * Q)) >= 2.0)) || (c <= 0.0)) || (c >= 2.0)) {
		ok = 0.0;
	}
	P = (((1.0 * m (co + 0.0)) + (0.4 * m (co + 1.0))) + (0.1 * m (co + 2.0)));
	Q = (((1.0 * m (co + 6.0)) + (0.4 * m (co + 7.0))) + (0.1 * m (co + 8.0)));
	c = (((1.0 * m (co + 24.0)) + (0.4 * m (co + 25.0))) + (0.1 * m (co + 26.0)));
	if (((((P <= 0.0) || (Q < 0.0)) || (((P * P) + (Q * Q)) >= 2.0)) || (c <= 0.0)) || (c >= 2.0)) {
		ok = 0.0;
	}
	P = ((((1.0 * m (co + 0.0)) + (0.6 * m (co + 1.0))) + (0.3 * m (co + 2.0))) + (0.1 * m (co + 3.0)));
	Q = ((((1.0 * m (co + 6.0)) + (0.6 * m (co + 7.0))) + (0.3 * m (co + 8.0))) + (0.1 * m (co + 9.0)));
	c = ((((1.0 * m (co + 24.0)) + (0.6 * m (co + 25.0))) + (0.3 * m (co + 26.0))) + (0.1 * m (co + 27.0)));
	if (((((P <= 0.0) || (Q < 0.0)) || (((P * P) + (Q * Q)) >= 2.0)) || (c <= 0.0)) || (c >= 2.0)) {
		ok = 0.0;
	}
	P = (((((1.0 * m (co + 0.0)) + (0.8 * m (co + 1.0))) + (0.6 * m (co + 2.0))) + (0.4 * m (co + 3.0))) + (0.2 * m (co + 4.0)));
	Q = (((((1.0 * m (co + 6.0)) + (0.8 * m (co + 7.0))) + (0.6 * m (co + 8.0))) + (0.4 * m (co + 9.0))) + (0.2 * m (co + 10.0)));
	c = (((((1.0 * m (co + 24.0)) + (0.8 * m (co + 25.0))) + (0.6 * m (co + 26.0))) + (0.4 * m (co + 27.0))) + (0.2 * m (co + 28.0)));
	if (((((P <= 0.0) || (Q < 0.0)) || (((P * P) + (Q * Q)) >= 2.0)) || (c <= 0.0)) || (c >= 2.0)) {
		ok = 0.0;
	}
	P = ((((((1.0 * m (co + 0.0)) + (1.0 * m (co + 1.0))) + (1.0 * m (co + 2.0))) + (1.0 * m (co + 3.0))) + (1.0 * m (co + 4.0))) + (1.0 * m (co + 5.0)));
	Q = ((((((1.0 * m (co + 6.0)) + (1.0 * m (co + 7.0))) + (1.0 * m (co + 8.0))) + (1.0 * m (co + 9.0))) + (1.0 * m (co + 10.0))) + (1.0 * m (co + 11.0)));
	c = ((((((1.0 * m (co + 24.0)) + (1.0 * m (co + 25.0))) + (1.0 * m (co + 26.0))) + (1.0 * m (co + 27.0))) + (1.0 * m (co + 28.0))) + (1.0 * m (co + 29.0)));
	if (((((P <= 0.0) || (Q < 0.0)) || (((P * P) + (Q * Q)) >= 2.0)) || (c <= 0.0)) || (c >= 2.0)) {
		ok = 0.0;
	}
	return ok;
}

template <class O0> double bg_poly (O0& out_o, double co, double t)
{
	double vp = 0, vq = 0;
	out_o.vp = (m (co + 0.0) + (t * (m (co + 1.0) + (t * (m (co + 2.0) + (t * (m (co + 3.0) + (t * (m (co + 4.0) + (t * m (co + 5.0)))))))))));
	out_o.vq = (m (co + 6.0) + (t * (m (co + 7.0) + (t * (m (co + 8.0) + (t * (m (co + 9.0) + (t * (m (co + 10.0) + (t * m (co + 11.0)))))))))));
	out_o.md = (m (co + 12.0) + (t * (m (co + 13.0) + (t * (m (co + 14.0) + (t * (m (co + 15.0) + (t * (m (co + 16.0) + (t * m (co + 17.0)))))))))));
	out_o.mo1 = (m (co + 18.0) + (t * (m (co + 19.0) + (t * (m (co + 20.0) + (t * (m (co + 21.0) + (t * (m (co + 22.0) + (t * m (co + 23.0)))))))))));
	out_o.cp = (m (co + 24.0) + (t * (m (co + 25.0) + (t * (m (co + 26.0) + (t * (m (co + 27.0) + (t * (m (co + 28.0) + (t * m (co + 29.0)))))))))));
	return out_o.cd = (m (co + 30.0) + (t * (m (co + 31.0) + (t * (m (co + 32.0) + (t * (m (co + 33.0) + (t * (m (co + 34.0) + (t * m (co + 35.0)))))))))));
}

template <class O0, class O1> double bg_error (O0& E_o, O1& r_o, double dc, double first)
{
	double P = 0, Q = 0, r = 0, p0 = 0, Q0 = 0, r0 = 0, dP = 0, dq = 0, dr = 0, dm = 0, dn = 0, an = 0, bn = 0, da = 0, db = 0, ac = 0, bc = 0, dd = 0;
	P = (E_o.vp * E_o.vp);
	Q = (E_o.vq * E_o.vq);
	r = (E_o.vp * E_o.vq);
	p0 = (r_o.mp - r_o.mr);
	Q0 = (r_o.mq - r_o.mr);
	r0 = r_o.mr;
	dP = (P - p0);
	dq = (Q - Q0);
	dm = (E_o.md - r_o.md);
	dP = (E_o.cp - r_o.cp);
	dd = (E_o.cd - r_o.cd);
	if (yes (first)) {
		an = least (p0, (2.0 - p0));
		bn = least (fabs ((dc * p0)), fabs (((2.0 * r_o.md) - (dc * p0))));
		da = (fabs (dP) / an);
		db = ((fabs (dm) + fabs (((dc * dP) - dm))) / bn);
		an = (bn = 1.0);
	} else {
		dn = ((E_o.md * Q) + (((E_o.mo1 * r) - (r_o.md * Q0)) - (r_o.mo1 * r0)));
		an = (bn = 1.0);
		da = bg_ratio (p0, Q0, ((2.0 - p0) - Q0), dP, dq, ((-dP) - dq));
		db = bg_ratio ((dc * p0), ((r_o.md * Q0) + (r_o.mo1 * r0)), ((((2.0 * r_o.md) - (dc * p0)) - (r_o.md * Q0)) - (r_o.mo1 * r0)), (dc * dP), dn, (((2.0 * dm) - (dc * dP)) - dn));
	}
	ac = least (r_o.cp, (2.0 - r_o.cp));
	bc = least (fabs (r_o.cp), fabs (((2.0 * r_o.cd) - r_o.cp)));
	if (least (least (an, bn), least (ac, bc)) > 0.0) {
		return (((da / an) + (db / bn)) + (fabs (dP) / ac)) + ((fabs (dd) + fabs ((dP - dd))) / bc);
	}
	return 1000000.0;
}

double bg_ratio (double P, double Q, double D, double ep, double eq, double ed)
{
	double n0 = 0, n1 = 0, n2 = 0, d0 = 0, d1 = 0, d2 = 0, a = 0, b = 0, c = 0, z = 0, t = 0, x = 0, m_ = 0, v = 0, iv = 0;
	n0 = (ep * ep);
	n1 = ((ed * ed) - ((2.0 * ep) * (ep + eq)));
	n2 = (((ep + eq) * (ep + eq)) - (ed * ed));
	d0 = (P * P);
	d1 = ((D * D) - ((2.0 * P) * (P + Q)));
	d2 = (((P + Q) * (P + Q)) - (D * D));
	a = ((n2 * d1) - (n1 * d2));
	b = (2.0 * ((n2 * d0) - (n0 * d2)));
	c = ((n1 * d0) - (n0 * d1));
	m_ = most (((ep / P) * (ep / P)), ((eq / Q) * (eq / Q)));
	v = most (fabs (a), most (fabs (b), fabs (c)));
	if (v > 0.0) {
		iv = (1.0 / v);
		a *= iv;
		b *= iv;
		c *= iv;
		if (a == 0.0) {
			if (b != 0.0) {
				x = ((-c) / b);
				if ((x > 0.0) && (x < 1.0)) {
					m_ = most (m_, bg_ratio_at (x, P, Q, D, ep, eq, ed));
				}
			}
		} else {
			z = ((b * b) - ((4.0 * a) * c));
			if (z >= 0.0) {
				t = ((-0.5) * (b + (((b < 0.0) ? (-1.0) : 1.0) * sqrt (z))));
				x = (t / a);
				if ((x > 0.0) && (x < 1.0)) {
					m_ = most (m_, bg_ratio_at (x, P, Q, D, ep, eq, ed));
				}
				if (t != 0.0) {
					x = (c / t);
					if ((x > 0.0) && (x < 1.0)) {
						m_ = most (m_, bg_ratio_at (x, P, Q, D, ep, eq, ed));
					}
				}
			}
		}
	}
	return sqrt (m_);
}

double bg_ratio_at (double x, double P, double Q, double D, double ep, double eq, double ed)
{
	double a = 0, b = 0, v = 0;
	a = (P - ((P + Q) * x));
	b = (ep - ((ep + eq) * x));
	v = (x * (1.0 - x));
	return ((b * b) + ((ed * ed) * v)) / ((a * a) + ((D * D) * v));
}

/*
 * Re-measure changed bands and recompute the make-up gain (AG_Target)
 */
double update_auto_gain ()
{
	double b = 0, i = 0, changed = 0, pw = 0, gm_ = 0, gs = 0, group = 0, sum = 0, wsum = 0;
	changed = 0.0;
	b = 0.0;
	for (int t_61 = times (NUM_BANDS); t_61 > 0; --t_61) {
		if (!same (m (Band_Group + b), m (AG_Group + b)) || !same (m (Band_Enabled + b), m (AG_Enabled + b))) {
			m (AG_Group + b) = m (Band_Group + b);
			m (AG_Enabled + b) = m (Band_Enabled + b);
			m (Band_AgUpdate + b) = 1.0;
		}
		if (yes (m (Band_AgUpdate + b))) {
			m (Band_AgUpdate + b) = 0.0;
			ag_measure_band (b);
			changed = 1.0;
		}
		b += 1.0;
	}
	if (yes (changed)) {
		sum = (wsum = 0.0);
		i = 0.0;
		for (int t_62 = times (AG_POINTS); t_62 > 0; --t_62) {
			gm_ = (gs = 1.0);
			b = 0.0;
			for (int t_63 = times (NUM_BANDS); t_63 > 0; --t_63) {
				if (same (m (Band_Enabled + b), BAND_STATE_ENABLED)) {
					pw = m (AG_Power + ((b * AG_POINTS) + i));
					group = m (Band_Group + b);
					if (same (group, 0.0)) {
						gm_ *= pw;
						gs *= pw;
					} else if (same (group, 1.0)) {
						gm_ *= pw;
					} else if (same (group, 2.0)) {
						gs *= pw;
					} else {
						pw = ((pw + 1.0) * 0.5);
						gm_ *= pw;
						gs *= pw;
					}
				}
				b += 1.0;
			}
			sum += (m (AG_Weight + i) * ((AG_MID_SHARE * gm_) + ((1.0 - AG_MID_SHARE) * gs)));
			wsum += m (AG_Weight + i);
			i += 1.0;
		}
		AG_Target = (((sum > 0.0) && (wsum > 0.0)) ? sqrt ((wsum / sum)) : 1.0);
		return AG_Target = least (most (AG_Target, AG_MIN), AG_MAX);
	}
	return 0;
}

double ag_measure_band (double b)
{
	if (same (b, 0.0)) {
		return ag_measure (ag_band1, 0.0);
	}
	if (same (b, 1.0)) {
		return ag_measure (ag_band2, 1.0);
	}
	if (same (b, 2.0)) {
		return ag_measure (ag_band3, 2.0);
	}
	if (same (b, 3.0)) {
		return ag_measure (ag_band4, 3.0);
	}
	if (same (b, 4.0)) {
		return ag_measure (ag_band5, 4.0);
	}
	if (same (b, 5.0)) {
		return ag_measure (ag_band6, 5.0);
	}
	if (same (b, 6.0)) {
		return ag_measure (ag_band7, 6.0);
	}
	if (same (b, 7.0)) {
		return ag_measure (ag_band8, 7.0);
	}
	if (same (b, 8.0)) {
		return ag_measure (ag_band9, 8.0);
	}
	if (same (b, 9.0)) {
		return ag_measure (ag_band10, 9.0);
	}
	if (same (b, 10.0)) {
		return ag_measure (ag_band11, 10.0);
	}
	if (same (b, 11.0)) {
		return ag_measure (ag_band12, 11.0);
	}
	if (same (b, 12.0)) {
		return ag_measure (ag_band13, 12.0);
	}
	if (same (b, 13.0)) {
		return ag_measure (ag_band14, 13.0);
	}
	if (same (b, 14.0)) {
		return ag_measure (ag_band15, 14.0);
	}
	if (same (b, 15.0)) {
		return ag_measure (ag_band16, 15.0);
	}
	return 0;
}

/*
 * Measure one band's power response into its row of AG_Power
 */
template <class S> double ag_measure (S& self, double b)
{
	double i = 0, m_ = 0, P = 0;
	P = (AG_Power + (b * AG_POINTS));
	if (same (m (Band_Enabled + b), BAND_STATE_ENABLED)) {
		band_set_meter (self, m (Band_Type + b), m (Band_Frequency + b), ((m (Band_Gain + b) * (Scale / 100.0)) * MixK), band_q_eff (b, ((m (Band_Gain + b) * (Scale / 100.0)) * MixK)), band_slope_eff (b));
		i = 0.0;
		for (int t_64 = times (AG_POINTS); t_64 > 0; --t_64) {
			m_ = ri_magnitude (self.filter, m (AG_Freq + i));
			m (P + i) = (m_ * m_);
			i += 1.0;
		}
		return 0;
	}
	return memset (P, 1.0, AG_POINTS);
}

template <class S> double band_set_meter (S& self, double t, double f, double g, double qval, double slope)
{
	self.type = t;
	self.frequency = f;
	self.Gain = g;
	self.Q = qval;
	mix_morph (t, g, qval, slope);
	ri_recipe (self.filter.plan, MM_T, f, MM_Q, MM_G, MM_S, 0.0);
	return ri_compute (AF_meter, self.filter.plan, (-1.0), 1.0);
}

template <class S> double ri_magnitude (S& self, double hz)
{
	double x = 0, y = 0, i = 0, r = 0, n = 0, D = 0, power_ = 0;
	hz = least (most (hz, 0.0), (srate * 0.5));
	if (hz <= (srate * 0.25)) {
		x = square (sin ((hz * (3.141592653589793 / srate))));
		y = (1.0 - x);
	} else {
		y = square (sin ((((srate * 0.5) - hz) * (3.141592653589793 / srate))));
		x = (1.0 - y);
	}
	i = 0.0;
	power_ = 1.0;
	for (int t_65 = times (m (self.plan + 0.0)); t_65 > 0; --t_65) {
		r = ((self.plan + 4.0) + (24.0 * i));
		n = ((y * square (((m (r + 14.0) * y) - (m (r + 15.0) * x)))) + (x * square (((m (r + 16.0) * y) - (m (r + 17.0) * x)))));
		D = ((y * square (((m (r + 18.0) * y) - (m (r + 19.0) * x)))) + (x * square (((m (r + 20.0) * y) - (m (r + 21.0) * x)))));
		power_ *= (n / D);
		i += 1.0;
	}
	return sqrt (power_);
}

// Per block: count samples and measure every PUB_HOP
double pub_block ()
{
	if (({ double t_66 = (HD_Count += samplesblock); (t_66 >= HD_HOP); })) {
		HD_Count = 0.0;
		hd_block ();
	}
	if (({ double t_67 = (Pub_Count += samplesblock); (t_67 >= PUB_HOP); })) {
		Pub_Count = 0.0;
		pub_measure (PUB_RPOST, PUB_POST_DB, 0.5);
		if (yes (EQM_Run) || yes (EQM_Capturing)) {
			pub_measure (PUB_RPRE, PUB_PRE_DB, 1.0);
		}
		if ((yes (EQM_Run) && same (EQM_Src, 1.0)) || same (Ext_Src, 1.0)) {
			pub_measure (PUB_RSC, PUB_SC_DB, 0.5);
		}
		pub_publish ();
		if (yes (EQM_Run)) {
			eqm_tick ();
		}
		if (yes (EQM_Capturing)) {
			return eqm_capture_tick ();
		}
		return 0;
	}
	return 0;
}

// Every HD_HOP: the high-definition spectrum, while someone watches this instance's slot
double hd_block ()
{
	double h = 0, n = 0;
	if (Pub_Slot >= 0.0) {
		h = (GM_HD + (Pub_Slot * HD_SLOT));
		if (({ double t_68 = time_precise (); (t_68 - gm (h)); }) < 1.5) {
			n = gm ((h + 1.0));
			n = ((n >= 16384.0) ? 16384.0 : ((n >= 8192.0) ? 8192.0 : ((n >= 4096.0) ? 4096.0 : 2048.0)));
			hd_measure (n, (h + HD_SPEC));
			{ double& t_69 = gm ((h + 2.0)); t_69 = time_precise (); };
			return gm ((h + 3.0)) = n;
		}
		return 0;
	}
	return 0;
}

/*
 * The output's last n samples into HD_PTS points of dB in gmem at g (a sine reads its peak level, as
 * pub_measure): the loudest bin in a point's span where bins are dense, between bins where they are
 * further apart than the points (the low end). No smoothing over time: whoever draws it does that.
 */
double hd_measure (double n, double g)
{
	double i = 0, P = 0, k = 0, f = 0, df = 0, kl = 0, kh = 0, acc = 0, v = 0, x = 0, r = 0, t = 0;
	if (!same (n, HD_WinN)) {
		HD_WinN = n;
		i = 0.0;
		for (int t_70 = times (n); t_70 > 0; --t_70) {
			m (HD_WIN + i) = (0.5 - (0.5 * cos (((2.0 * 3.141592653589793) * (i / n)))));
			i += 1.0;
		}
	}
	P = (HD_POS - n);
	if (P < 0.0) {
		P += HD_NMAX;
	}
	i = 0.0;
	for (int t_71 = times (n); t_71 > 0; --t_71) {
		m (HD_FFT + i) = (m (HD_RING + P) * m (HD_WIN + i));
		if (({ double t_72 = (P += 1.0); (t_72 >= HD_NMAX); })) {
			P = 0.0;
		}
		i += 1.0;
	}
	fft_real (HD_FFT, n);
	fft_permute (HD_FFT, (n / 2.0));
	m (HD_FFT + 1.0) = 0.0;
	k = 0.0;
	for (int t_73 = times ((n / 2.0)); t_73 > 0; --t_73) {
		m (HD_FFT + k) = (square (m (HD_FFT + (2.0 * k))) + square (m (HD_FFT + ((2.0 * k) + 1.0))));
		k += 1.0;
	}
	df = (srate / n);
	r = power (3000.0, (0.5 / (HD_PTS - 1.0)));
	i = 0.0;
	for (int t_74 = times (HD_PTS); t_74 > 0; --t_74) {
		f = hd_freq (i);
		if (f >= (srate * 0.5)) {
			v = (-120.0);
		} else {
			kl = most (ceil (((f / r) / df)), 1.0);
			kh = least (floor ((f * (r / df))), ((n / 2.0) - 1.0));
			if (kh >= kl) {
				acc = 0.0;
				k = kl;
				for (int t_75 = times (((kh - kl) + 1.0)); t_75 > 0; --t_75) {
					acc = most (acc, m (HD_FFT + k));
					k += 1.0;
				}
			} else {
				x = (f / df);
				k = least (most (floor (x), 1.0), ((n / 2.0) - 2.0));
				t = least (most ((x - k), 0.0), 1.0);
				acc = exp (((log ((m (HD_FFT + k) + HD_TINY)) * (1.0 - t)) + (log ((m (HD_FFT + (k + 1.0)) + HD_TINY)) * t)));
			}
			v = (10.0 * log10 (((acc * (4.0 / (n * n))) + 1e-12)));
		}
		gm ((g + i)) = v;
		i += 1.0;
	}
	return 0;
}

double hd_freq (double i)
{
	return 10.0 * power (3000.0, (i / (HD_PTS - 1.0)));
}

// One ring's last PUB_N samples into 256 points of dB (power per point, a sine reads its peak level),
// smoothed over time into out (sm 0..1: the share of the new measurement)
double pub_measure (double ring, double out, double sm)
{
	double i = 0, P = 0, k = 0, w = 0, f = 0, lo = 0, hi = 0, kl = 0, kh = 0, acc = 0, n = 0, v = 0, df = 0;
	i = 0.0;
	P = PUB_POS;
	for (int t_76 = times (PUB_N); t_76 > 0; --t_76) {
		w = (0.5 - (0.5 * cos (((2.0 * 3.141592653589793) * (i / PUB_N)))));
		m (PUB_FFT + i) = (m (ring + P) * w);
		if (({ double t_77 = (P += 1.0); (t_77 >= PUB_N); })) {
			P = 0.0;
		}
		i += 1.0;
	}
	fft_real (PUB_FFT, PUB_N);
	fft_permute (PUB_FFT, (PUB_N / 2.0));
	m (PUB_FFT + 1.0) = 0.0;
	df = (srate / PUB_N);
	i = 0.0;
	for (int t_78 = times (PUB_PTS); t_78 > 0; --t_78) {
		f = pub_freq (i);
		lo = (f * power (2.0, (((-1.0) / 48.0) * 5.0)));
		hi = (f * power (2.0, ((1.0 / 48.0) * 5.0)));
		kl = most (1.0, floor (((lo / df) + 0.5)));
		kh = least (((PUB_N / 2.0) - 1.0), most (kl, floor (((hi / df) + 0.5))));
		acc = 0.0;
		n = 0.0;
		k = kl;
		for (int t_79 = times (((kh - kl) + 1.0)); t_79 > 0; --t_79) {
			acc = most (acc, (square (m (PUB_FFT + (2.0 * k))) + square (m (PUB_FFT + ((2.0 * k) + 1.0)))));
			k += 1.0;
		}
		v = (10.0 * log10 (((acc * (4.0 / (PUB_N * PUB_N))) + 1e-12)));
		if (f >= (srate * 0.5)) {
			v = (-120.0);
		}
		m (out + i) = ((m (out + i) <= (-119.0)) ? v : (m (out + i) + (sm * (v - m (out + i)))));
		i += 1.0;
	}
	return 0;
}

double pub_freq (double i)
{
	return 20.0 * power (1000.0, (i / (PUB_PTS - 1.0)));
}

// Publish the output spectrum, place and name
double pub_publish ()
{
	double b = 0, i = 0, n = 0, pos = 0, tr = 0;
	if ((Pub_Slot < 0.0) || !same (gm (((GM_REG + (Pub_Slot * GM_SLOT)) + 1.0)), Instance_Tag)) {
		Pub_Slot = pub_claim ();
	}
	if ((((Pub_Slot >= 0.0) && !same (gm (((GM_REG + (Pub_Slot * GM_SLOT)) + 5.0)), Pub_RT)) && (({ double t_80 = time_precise (); (t_80 - gm ((GM_REG + (Pub_Slot * GM_SLOT)))); }) < 0.6)) && !same (gm (((GM_REG + (Pub_Slot * GM_SLOT)) + 5.0)), 0.0)) {
		Instance_Tag = (floor (random (1000000000.0)) + 1.0);
		Pub_Slot = pub_claim ();
	}
	if (Pub_Slot >= 0.0) {
		b = (GM_REG + (Pub_Slot * GM_SLOT));
		{ double& t_81 = gm (b); t_81 = time_precise (); };
		gm ((b + 5.0)) = Pub_RT;
		pos = 0.0;
		tr = 0.0;
		gm ((b + 2.0)) = tr;
		gm ((b + 3.0)) = pos;
		n = least (double (s_instance_name.size ()), GM_NAME_LEN);
		gm ((b + 4.0)) = n;
		i = 0.0;
		for (int t_82 = times (n); t_82 > 0; --t_82) {
			gm (((b + 8.0) + i)) = str_char (s_instance_name, i);
			i += 1.0;
		}
		i = 0.0;
		for (int t_83 = times (PUB_PTS); t_83 > 0; --t_83) {
			gm (((b + GM_SPEC) + i)) = m (PUB_POST_DB + i);
			i += 1.0;
		}
		return 0;
	}
	return 0;
}

// This instance's slot: the one with its tag, else a free or stale one (no heartbeat for 20 s)
double pub_claim ()
{
	double i = 0, b = 0, best = 0, now = 0;
	now = time_precise ();
	best = (-1.0);
	i = 0.0;
	for (int t_84 = LOOPS; t_84 > 0; --t_84) {
		if (!((i < GM_SLOTS) && (best < 0.0))) { break; }
		if (same (gm (((GM_REG + (i * GM_SLOT)) + 1.0)), Instance_Tag)) {
			best = i;
		}
		i += 1.0;
	}
	i = 0.0;
	for (int t_85 = LOOPS; t_85 > 0; --t_85) {
		if (!((best < 0.0) && (i < GM_SLOTS))) { break; }
		b = (GM_REG + (i * GM_SLOT));
		if (same (gm ((b + 1.0)), 0.0) || ((now - gm (b)) > 20.0)) {
			best = i;
		}
		i += 1.0;
	}
	if (best >= 0.0) {
		b = (GM_REG + (best * GM_SLOT));
		if ((now - gm (b)) >= 0.6) {
			gm ((b + 5.0)) = 0.0;
		}
		gm ((b + 1.0)) = Instance_Tag;
		gm (b) = now;
	}
	return best;
}

/*
 * EQ Match: averages of this instance's input and of the reference (power, per point), taken while
 * the analysis runs. The reference is the sidechain, another instance's output, or a captured spectrum.
 */
double eqm_tick ()
{
	double i = 0, rb = 0, ref = 0;
	rb = (same (EQM_Src, 2.0) ? pub_find (EQM_Tag) : (-1.0));
	if (same (EQM_Src, 2.0) && (rb < 0.0)) {
		return EQM_Status = 3.0;
	}
	i = 0.0;
	for (int t_86 = times (PUB_PTS); t_86 > 0; --t_86) {
		m (EQM_SUM_IN + i) += power (10.0, (m (PUB_PRE_DB + i) / 10.0));
		ref = (same (EQM_Src, 1.0) ? m (PUB_SC_DB + i) : (same (EQM_Src, 2.0) ? gm ((((GM_REG + (rb * GM_SLOT)) + GM_SPEC) + i)) : m (EQM_CAP + i)));
		m (EQM_SUM_REF + i) += power (10.0, (ref / 10.0));
		i += 1.0;
	}
	return EQM_Count += 1.0;
}

// Another instance's slot by its tag (-1 when it is gone)
double pub_find (double tag)
{
	double i = 0, r = 0;
	r = (-1.0);
	i = 0.0;
	for (int t_87 = LOOPS; t_87 > 0; --t_87) {
		if (!((i < GM_SLOTS) && (r < 0.0))) { break; }
		if (same (gm (((GM_REG + (i * GM_SLOT)) + 1.0)), tag) && (({ double t_88 = time_precise (); (t_88 - gm ((GM_REG + (i * GM_SLOT)))); }) < 30.0)) {
			r = i;
		}
		i += 1.0;
	}
	return r;
}

// Capturing a reference: the average of this instance's input
double eqm_capture_tick ()
{
	double i = 0;
	i = 0.0;
	for (int t_89 = times (PUB_PTS); t_89 > 0; --t_89) {
		m (EQM_CAPSUM + i) += power (10.0, (m (PUB_PRE_DB + i) / 10.0));
		i += 1.0;
	}
	EQM_CapCount += 1.0;
	i = 0.0;
	for (int t_90 = times (PUB_PTS); t_90 > 0; --t_90) {
		m (EQM_CAP + i) = (10.0 * log10 (((m (EQM_CAPSUM + i) / EQM_CapCount) + 1e-12)));
		i += 1.0;
	}
	return EQM_HasCap = 1.0;
}

/*
 * Per block: the band's dynamics settings into its smoothing coefficients
 */
template <class S> double band_dyn_block (S& self, double b)
{
	double a = 0, rf = 0, rs = 0, k = 0;
	self.dthr = (yes (m (Band_Dyn_AutoThr + b)) ? (m (Band_Dyn_AutoLvl + b) + DYN_AUTO_OFS) : m (Band_Dyn_Thresh + b));
	self.dratio = most (m (Band_Dyn_Ratio + b), 1.0);
	self.drange = m (Band_Dynamic_Range + b);
	self.dauto = m (Band_Dyn_Auto + b);
	k = (DYN_STEP / (0.001 * srate));
	if (yes (self.dauto)) {
		a = band_dyn_auto_attack (b);
		rf = band_dyn_auto_release (b);
		rs = least (most ((40.0 * a), 150.0), 1500.0);
		self.datt = (1.0 - exp (((-k) / a)));
		self.drel = (1.0 - exp (((-k) / rf)));
		self.datt2 = (1.0 - exp (((-k) / most ((10.0 * a), 50.0))));
		return self.drel2 = (1.0 - exp (((-k) / rs)));
	}
	self.datt = (1.0 - exp (((-k) / most (m (Band_Dyn_Attack + b), 0.05))));
	return self.drel = (1.0 - exp (((-k) / most (m (Band_Dyn_Release + b), 1.0))));
}

/*
 * Auto timing: the attack from the detector's frequency and Q (about 1.5 cycles, plus the detector's
 * settling time Q / (pi f), plus 0.5ms), and the fast release from the attack, in ms
 */
double band_dyn_auto_attack (double b)
{
	double f = 0;
	f = dyn_det_freq (b);
	return least (most (((1000.0 * ((1.5 / f) + (dyn_det_q (b) / (3.141592653589793 * f)))) + 0.5), 0.5), 30.0);
}

double dyn_det_freq (double b)
{
	if (yes (m (Band_Dyn_Link + b))) {
		return m (Band_Frequency + b);
	}
	return dyn_det_freq_u (b);
}

double dyn_det_q (double b)
{
	if (yes (m (Band_Dyn_Link + b))) {
		return m (Band_Q + b);
	}
	return 1.41 / dyn_det_width (b);
}

double band_dyn_auto_release (double b)
{
	return least (most ((8.0 * band_dyn_auto_attack (b)), 25.0), 300.0);
}

// A band's rotation in degrees (its Gain, 6 degrees a dB)
double rot_band_deg (double b)
{
	return m (Band_Gain + b) * PR_DEG;
}

/*
 * Set up for a frame of l samples (a power of two). Clears everything; sets LP_LAT, the latency.
 */
double lp_setup (double l)
{
	double i = 0, n = 0;
	LP_L = least (l, LP_LMAX);
	LP_N = (2.0 * LP_L);
	LP_H = (LP_L / 2.0);
	LP_D = (LP_L / 2.0);
	LP_NB = (LP_L + 1.0);
	LP_LAT = (LP_L + LP_D);
	i = 0.0;
	for (int t_91 = times (LP_L); t_91 > 0; --t_91) {
		m (LP_WIN + i) = (0.5 - (0.5 * cos (((2.0 * 3.141592653589793) * (i / LP_L)))));
		m (LP_IRWIN + i) = ((0.42 - (0.5 * cos (((2.0 * 3.141592653589793) * ((i + 0.5) / LP_L))))) + (0.08 * cos (((4.0 * 3.141592653589793) * ((i + 0.5) / LP_L)))));
		i += 1.0;
	}
	memset (LP_INL, 0.0, LP_L);
	memset (LP_INR, 0.0, LP_L);
	memset (LP_SCL, 0.0, LP_L);
	memset (LP_SCR, 0.0, LP_L);
	memset (LP_OUTL, 0.0, LP_N);
	memset (LP_OUTR, 0.0, LP_N);
	memset (LP_DLY, 0.0, (2.0 * ((LP_LMAX + (LP_LMAX / 2.0)) + 2.0)));
	memset (LP_LV, (-150.0), (4.0 * LP_ROWL));
	memset (LP_SLV, (-150.0), (4.0 * LP_ROWL));
	LP_POS = 0.0;
	LP_HOPC = 0.0;
	LP_OPOS = 0.0;
	LP_DPOS = 0.0;
	lp_identity ();
	return lp_design_full ();
}

/*
 * The response matrix: identity
 */
double lp_identity ()
{
	memset (LP_M11, 1.0, LP_NB);
	memset (LP_M22, 1.0, LP_NB);
	memset (LP_M12, 0.0, LP_NB);
	memset (LP_M21, 0.0, LP_NB);
	LP_CROSS = 0.0;
	return LP_CPLX = 0.0;
}

/*
 * Design the whole filter from the response matrix (the cross terms only when something mixes the
 * channels)
 */
double lp_design_full ()
{
	lp_design_pair (LP_M11, LP_M22, LP_H11, LP_H22, (yes (LP_CPLX) ? LP_M11I : (-1.0)), (yes (LP_CPLX) ? LP_M22I : (-1.0)));
	if (yes (LP_CROSS)) {
		lp_design_pair (LP_M12, LP_M21, LP_H12, LP_H21, (yes (LP_CPLX) ? LP_M12I : (-1.0)), (yes (LP_CPLX) ? LP_M21I : (-1.0)));
	} else {
		memset (LP_H12, 0.0, (2.0 * LP_NB));
		memset (LP_H21, 0.0, (2.0 * LP_NB));
	}
	return LP_HCROSS = LP_CROSS;
}

/*
 * Design two real zero-phase responses ga, gb (per bin 0..LP_N/2) into the linear-phase filters ha, hb
 * (complex, per bin 0..LP_N/2, with the 1/LP_N of the engine's inverse transform folded in)
 */
double lp_design_pair (double ga, double gb, double ha, double hb, double gai, double gbi)
{
	double k = 0, j = 0, b = 0, kk = 0, n = 0, zr = 0, zi = 0, wr = 0, wi = 0, sC = 0, w = 0, ar = 0, ai = 0, br = 0, bi = 0;
	b = LP_DBUF;
	if (gai >= 0.0) {
		k = 0.0;
		for (int t_92 = times (LP_NB); t_92 > 0; --t_92) {
			ar = m (ga + k);
			ai = m (gai + k);
			br = m (gb + k);
			bi = m (gbi + k);
			if (same (k, 0.0) || same (k, LP_L)) {
				ai = (bi = 0.0);
			}
			m (b + (2.0 * k)) = (ar - bi);
			m (b + ((2.0 * k) + 1.0)) = (ai + br);
			if ((k > 0.0) && (k < LP_L)) {
				j = (LP_N - k);
				m (b + (2.0 * j)) = (ar + bi);
				m (b + ((2.0 * j) + 1.0)) = (br - ai);
			}
			k += 1.0;
		}
	} else {
		k = 0.0;
		for (int t_93 = times (LP_NB); t_93 > 0; --t_93) {
			m (b + (2.0 * k)) = m (ga + k);
			m (b + ((2.0 * k) + 1.0)) = m (gb + k);
			if ((k > 0.0) && (k < LP_L)) {
				j = (LP_N - k);
				m (b + (2.0 * j)) = m (ga + k);
				m (b + ((2.0 * j) + 1.0)) = m (gb + k);
			}
			k += 1.0;
		}
	}
	fft_ipermute (b, LP_N);
	ifft (b, LP_N);
	sC = (1.0 / (LP_N * LP_N));
	memcpy (LP_SCBUF, b, (2.0 * LP_N));
	memset (b, 0.0, (2.0 * LP_N));
	n = 0.0;
	for (int t_94 = times (LP_L); t_94 > 0; --t_94) {
		kk = (n - LP_D);
		if (kk < 0.0) {
			kk += LP_N;
		}
		w = (m (LP_IRWIN + n) * sC);
		m (b + (2.0 * n)) = (m (LP_SCBUF + (2.0 * kk)) * w);
		m (b + ((2.0 * n) + 1.0)) = (m (LP_SCBUF + ((2.0 * kk) + 1.0)) * w);
		n += 1.0;
	}
	fft (b, LP_N);
	fft_permute (b, LP_N);
	k = 0.0;
	for (int t_95 = times (LP_NB); t_95 > 0; --t_95) {
		j = (same (k, 0.0) ? 0.0 : (LP_N - k));
		zr = m (b + (2.0 * k));
		zi = m (b + ((2.0 * k) + 1.0));
		wr = m (b + (2.0 * j));
		wi = m (b + ((2.0 * j) + 1.0));
		m (ha + (2.0 * k)) = ((zr + wr) * 0.5);
		m (ha + ((2.0 * k) + 1.0)) = ((zi - wi) * 0.5);
		m (hb + (2.0 * k)) = ((zi + wi) * 0.5);
		m (hb + ((2.0 * k) + 1.0)) = ((wr - zr) * 0.5);
		k += 1.0;
	}
	return 0;
}

double lp_fill_band (double b, double g)
{
	if (same (b, 0.0)) {
		return lp_fill (lpb1, 0.0, g);
	}
	if (same (b, 1.0)) {
		return lp_fill (lpb2, 1.0, g);
	}
	if (same (b, 2.0)) {
		return lp_fill (lpb3, 2.0, g);
	}
	if (same (b, 3.0)) {
		return lp_fill (lpb4, 3.0, g);
	}
	if (same (b, 4.0)) {
		return lp_fill (lpb5, 4.0, g);
	}
	if (same (b, 5.0)) {
		return lp_fill (lpb6, 5.0, g);
	}
	if (same (b, 6.0)) {
		return lp_fill (lpb7, 6.0, g);
	}
	if (same (b, 7.0)) {
		return lp_fill (lpb8, 7.0, g);
	}
	if (same (b, 8.0)) {
		return lp_fill (lpb9, 8.0, g);
	}
	if (same (b, 9.0)) {
		return lp_fill (lpb10, 9.0, g);
	}
	if (same (b, 10.0)) {
		return lp_fill (lpb11, 10.0, g);
	}
	if (same (b, 11.0)) {
		return lp_fill (lpb12, 11.0, g);
	}
	if (same (b, 12.0)) {
		return lp_fill (lpb13, 12.0, g);
	}
	if (same (b, 13.0)) {
		return lp_fill (lpb14, 13.0, g);
	}
	if (same (b, 14.0)) {
		return lp_fill (lpb15, 14.0, g);
	}
	return lp_fill (lpb16, 15.0, g);
}

// A band's magnitude row (and, for spectral bands, its shape row: how much of the band's effect each bin
// gets, 0..1) at gain g. Cincel: a Phase Rot band's rows are instead the cos and the sin of its rotation.
template <class S> double lp_fill (S& self, double b, double g)
{
	double k = 0, row = 0, df = 0, sh = 0, m_ = 0, t = 0, th = 0, fc = 0;
	t = m (Band_Type + b);
	if (same (t, FILTER_PHASE_ROT)) {
		row = (LP_BMAG + (b * LP_ROW));
		sh = (LP_BSHAPE + (b * LP_ROW));
		df = (srate / LP_N);
		th = (rot_band_deg (b) * (3.141592653589793 / 180.0));
		fc = rot_corner (m (Band_Frequency + b), rot_band_deg (b));
		k = 0.0;
		for (int t_96 = times (LP_NB); t_96 > 0; --t_96) {
			m_ = (th * rot_w ((k * df), fc));
			m (row + k) = cos (m_);
			m (sh + k) = sin (m_);
			k += 1.0;
		}
	} else {
		band_set_visual (self, t, m (Band_Frequency + b), g, band_q_eff (b, g), band_slope_eff (b));
		row = (LP_BMAG + (b * LP_ROW));
		df = (srate / LP_N);
		k = 0.0;
		for (int t_97 = times (LP_NB); t_97 > 0; --t_97) {
			m (row + k) = ivf_analog_magnitude (self.filter, (k * df));
			k += 1.0;
		}
		if (yes (m (Band_Spectral + b))) {
			band_set_visual (self, t, m (Band_Frequency + b), 12.0, band_q_eff (b, 12.0), m (Band_Slope + b));
			sh = (LP_BSHAPE + (b * LP_ROW));
			k = 0.0;
			for (int t_98 = times (LP_NB); t_98 > 0; --t_98) {
				m_ = (20.0 * (log10 (most (ivf_analog_magnitude (self.filter, (k * df)), 1e-06)) / 12.0));
				m (sh + k) = least (most (m_, 0.0), 1.0);
				k += 1.0;
			}
		}
	}
	return m (LP_LastG + b) = g;
}

/*
 * Cincel: phase rotation. In the FFT engine a rotation is exact: each bin's response is e^(j theta w(f)),
 * the same angle theta at every frequency where w is 1, with no change of level and no delay against
 * the dry signal (only the engine's own latency, which REAPER is told). w rises from 0 to 1 over two
 * octaves centred on the corner (a smoothstep in log frequency) and falls back to 0 above 0.92 of
 * Nyquist, where a real filter's response must turn real. A ramp is as sharp as the frame lets it be:
 * the corner stays at least max(76 a, 46 sqrt(a)) bins up (a = the sum of every active rotation's |theta|,
 * this one's at least, over 90 degrees; 8 bins at least),
 * which keeps the result within 0.01 dB and 0.5 degree of the ideal rotation at any angle, at 44.1 to
 * 96 kHz and every resolution (measured on the engine's design: centred response, Blackman taper over
 * one frame). Above the ramp the error is below 0.00001 dB. ROT_N is the transform the
 * engine runs at (or would run at), so the graph and the labels show the same corner.
 */
double rot_corner (double fc, double deg)
{
	double a = 0;
	a = (most (fabs (deg), ROT_SUM) / 90.0);
	return most (fc, (most (most ((76.0 * a), (46.0 * sqrt (a))), 8.0) * (srate / ROT_N)));
}

double rot_w (double f, double fc)
{
	double x = 0, y = 0, t0 = 0;
	x = least (most ((((log ((most (f, 1e-06) / fc)) / log (2.0)) + 1.0) * 0.5), 0.0), 1.0);
	x = ((x * x) * (3.0 - (2.0 * x)));
	t0 = (srate * 0.46);
	y = least (most (((f - t0) / ((srate * 0.5) - t0)), 0.0), 1.0);
	return x * (1.0 - ((y * y) * (3.0 - (2.0 * y))));
}

/*
 * Dynamics, per band (band b, in the band's namespace with its filter).
 *
 * A dynamic band always runs its one section, at its static gain plus the dynamic change (both scaled
 * by Scale). Its detector hears ReEQ's input after the IN trim (or a sidechain pair) in the band's
 * placement, through its own filter: a band-pass at the band's frequency and Q for a bell, a low or
 * high pass at a shelf's frequency. The level is RMS-style, over about a cycle. Every DYN_STEP samples
 * the gain computer (soft knee, ratio, range) gives the change it wants, attack and release move the
 * change towards it, and when it has moved the section glides to it over the next DYN_STEP samples.
 */
template <class S> double band_set_visual (S& self, double t, double f, double g, double qval, double slope)
{
	self.type = t;
	self.frequency = f;
	self.Gain = g;
	self.Q = qval;
	Gfx_CurveVer += 1.0;
	mix_morph (t, g, qval, slope);
	ri_recipe (self.filter.plan, MM_T, f, MM_Q, MM_G, MM_S, 0.0);
	return ri_prepare_visual (self.filter);
}

/*
 * Magnitude of the analogue filter the design is matching, for drawing the
 * curve. The digital response (ivf_magnitude) follows it closely, apart from
 * the last octave below Nyquist, where any filter that isn't oversampled has
 * to level off.
 */
template <class S> double ivf_analog_magnitude (S& self, double freq)
{
	double m_ = 0;
	m_ = 1.0;
	if (self.n_run > 0.0) {
		m_ *= ivf_sec_amag (self.s1, freq);
	}
	if (self.n_run > 1.0) {
		m_ *= ivf_sec_amag (self.s2, freq);
	}
	if (self.n_run > 2.0) {
		m_ *= ivf_sec_amag (self.s3, freq);
	}
	if (self.n_run > 3.0) {
		m_ *= ivf_sec_amag (self.s4, freq);
	}
	if (self.n_run > 4.0) {
		m_ *= ivf_sec_amag (self.s5, freq);
	}
	if (self.n_run > 5.0) {
		m_ *= ivf_sec_amag (self.s6, freq);
	}
	if (self.n_run > 6.0) {
		m_ *= ivf_sec_amag (self.s7, freq);
	}
	if (self.n_run > 7.0) {
		m_ *= ivf_sec_amag (self.s8, freq);
	}
	if (self.n_run > 8.0) {
		m_ *= ivf_sec_amag (self.s9, freq);
	}
	if (self.n_run > 9.0) {
		m_ *= ivf_sec_amag (self.s10, freq);
	}
	if (self.n_run > 10.0) {
		m_ *= ivf_sec_amag (self.s11, freq);
	}
	if (self.n_run > 11.0) {
		m_ *= ivf_sec_amag (self.s12, freq);
	}
	if (self.n_run > 12.0) {
		m_ *= ivf_sec_amag (self.s13, freq);
	}
	if (self.n_run > 13.0) {
		m_ *= ivf_sec_amag (self.s14, freq);
	}
	if (self.n_run > 14.0) {
		m_ *= ivf_sec_amag (self.s15, freq);
	}
	if (self.n_run > 15.0) {
		m_ *= ivf_sec_amag (self.s16, freq);
	}
	if (self.n_run > 16.0) {
		m_ *= ivf_sec_amag (self.s17, freq);
	}
	if (self.n_run > 17.0) {
		m_ *= ivf_sec_amag (self.s18, freq);
	}
	if (self.n_run > 18.0) {
		m_ *= ivf_sec_amag (self.s19, freq);
	}
	if (self.n_run > 19.0) {
		m_ *= ivf_sec_amag (self.s20, freq);
	}
	if (yes (self.op_run)) {
		m_ *= ivf_op_amag (self.op, freq);
	}
	return m_;
}

/*
 * Magnitude of a section's analogue prototype at a frequency
 */
template <class S> double ivf_sec_amag (S& self, double f)
{
	double o = 0, o2 = 0, r = 0, nr = 0, ni = 0, dr = 0, di = 0, g2 = 0;
	o = (f / self.aF);
	o2 = (o * o);
	if (yes (self.aO)) {
		g2 = (self.aG * self.aG);
		if (same (self.aT, 1.0)) {
			return 1.0 / sqrt ((1.0 + o2));
		}
		if (same (self.aT, 0.0)) {
			return o / sqrt ((1.0 + o2));
		}
		if (same (self.aT, 4.0)) {
			return sqrt (((o2 + g2) / (o2 + (1.0 / g2))));
		}
		if (same (self.aT, 3.0)) {
			return g2 * sqrt (((o2 + (1.0 / g2)) / (o2 + g2)));
		}
		return 1.0;
	}
	dr = (1.0 - o2);
	di = ((2.0 * self.aZ) * o);
	nr = 1.0;
	ni = 0.0;
	if (same (self.aT, 0.0)) {
		nr = (-o2);
	} else if (same (self.aT, 2.0)) {
		nr = dr;
		ni = (-di);
	} else if (same (self.aT, 3.0)) {
		r = sqrt (self.aG);
		dr = (self.aG - o2);
		di = (((2.0 * self.aZ) * r) * o);
		nr = (self.aG * (1.0 - (self.aG * o2)));
		ni = (self.aG * di);
	} else if (same (self.aT, 4.0)) {
		r = sqrt (self.aG);
		dr = (1.0 - (self.aG * o2));
		di = (((2.0 * self.aZ) * r) * o);
		nr = (self.aG * (self.aG - o2));
		ni = (self.aG * di);
	} else if (same (self.aT, 5.0)) {
		nr = 0.0;
		ni = di;
	} else if (same (self.aT, 6.0)) {
		nr = dr;
	} else if (same (self.aT, 7.0)) {
		nr = dr;
		ni = (di * self.aG);
		di /= self.aG;
	}
	return sqrt ((((nr * nr) + (ni * ni)) / ((dr * dr) + (di * di))));
}

template <class S> double ivf_op_amag (S& self, double f)
{
	double o = 0;
	o = (f / self.aF);
	if (same (self.aT, 1.0)) {
		return 1.0 / sqrt ((1.0 + (o * o)));
	}
	return o / sqrt ((1.0 + (o * o)));
}

// The gain a band in the engine is drawn at now: its static gain, plus its dynamic change unless it is
// spectral (whose change is per bin), times Scale
double lp_band_gain (double b)
{
	return ((m (Band_Gain + b) + ((yes (m (LP_DynB + b)) && !yes (m (LP_Spec + b))) ? m (Band_Dyn_Gain + b) : 0.0)) * (Scale / 100.0)) * MixK;
}

// Per block in Natural Phase: rows for bands whose design changed, and the corrections when any did
double nat_update ()
{
	double b = 0, sig = 0, t = 0, on = 0, sC = 0, changed = 0, nl = 0, nr = 0, nm = 0, ns = 0, k = 0;
	sC = ((Scale / 100.0) * MixK);
	NAT_NF = ((srate > 64000.0) ? 16384.0 : 8192.0);
	NAT_NB = ((NAT_NF / 2.0) + 1.0);
	changed = ((yes (NAT_Changed) || !same (LP_N, NAT_LastN)) ? 1.0 : 0.0);
	b = 0.0;
	for (int t_99 = times (NUM_BANDS); t_99 > 0; --t_99) {
		t = m (Band_Type + b);
		on = (((same (m (Band_Enabled + b), BAND_STATE_ENABLED) && !yes (m (LP_Band + b))) && !same (t, FILTER_ALL_PASS)) ? 1.0 : 0.0);
		sig = (b * 8.0);
		if (yes (on) && (((((((!same (m (NAT_SIG + sig), t) || !same (m (NAT_SIG + (sig + 1.0)), m (Band_Frequency + b))) || !same (m (NAT_SIG + (sig + 2.0)), (m (Band_Gain + b) * sC))) || !same (m (NAT_SIG + (sig + 3.0)), m (Band_Q + b))) || !same (m (NAT_SIG + (sig + 4.0)), band_slope_eff (b))) || !same (m (NAT_SIG + (sig + 5.0)), NAT_NF)) || !same (m (NAT_SIG + (sig + 6.0)), MixK)) || !same (m (NAT_SIG + (sig + 7.0)), m (Band_Group + b)))) {
			m (NAT_SIG + sig) = t;
			m (NAT_SIG + (sig + 1.0)) = m (Band_Frequency + b);
			m (NAT_SIG + (sig + 2.0)) = (m (Band_Gain + b) * sC);
			m (NAT_SIG + (sig + 3.0)) = m (Band_Q + b);
			m (NAT_SIG + (sig + 4.0)) = band_slope_eff (b);
			m (NAT_SIG + (sig + 5.0)) = NAT_NF;
			m (NAT_SIG + (sig + 6.0)) = MixK;
			m (NAT_SIG + (sig + 7.0)) = m (Band_Group + b);
			nat_fill_band (b);
			changed = 1.0;
		}
		if (!same (on, m (NAT_Elig + b))) {
			m (NAT_Elig + b) = on;
			changed = 1.0;
			if (!yes (on)) {
				m (NAT_SIG + sig) = (-1.0);
			}
		}
		b += 1.0;
	}
	if (yes (changed)) {
		NAT_Changed = 0.0;
		NAT_LastN = LP_N;
		nl = nat_group (0.0, NAT_EL);
		nr = 0.0;
		b = 0.0;
		for (int t_100 = times (NUM_BANDS); t_100 > 0; --t_100) {
			if (yes (m (NAT_Elig + b)) && same (m (Band_Group + b), 4.0)) {
				nr = 1.0;
			}
			if (yes (m (NAT_Elig + b)) && same (m (Band_Group + b), 3.0)) {
				nr = 1.0;
			}
			b += 1.0;
		}
		if (yes (nr)) {
			nat_group (1.0, NAT_ER);
		} else {
			memcpy (NAT_ER, NAT_EL, (2.0 * LP_NB));
		}
		nm = nat_group (2.0, NAT_EM);
		ns = nat_group (3.0, NAT_ES);
		NAT_MSX = ((yes (nm) || yes (ns)) ? 1.0 : 0.0);
		return LP_Changed = 1.0;
	}
	return 0;
}

double nat_fill_band (double b)
{
	if (same (b, 0.0)) {
		return nat_row (nat1, 0.0);
	}
	if (same (b, 1.0)) {
		return nat_row (nat2, 1.0);
	}
	if (same (b, 2.0)) {
		return nat_row (nat3, 2.0);
	}
	if (same (b, 3.0)) {
		return nat_row (nat4, 3.0);
	}
	if (same (b, 4.0)) {
		return nat_row (nat5, 4.0);
	}
	if (same (b, 5.0)) {
		return nat_row (nat6, 5.0);
	}
	if (same (b, 6.0)) {
		return nat_row (nat7, 6.0);
	}
	if (same (b, 7.0)) {
		return nat_row (nat8, 7.0);
	}
	if (same (b, 8.0)) {
		return nat_row (nat9, 8.0);
	}
	if (same (b, 9.0)) {
		return nat_row (nat10, 9.0);
	}
	if (same (b, 10.0)) {
		return nat_row (nat11, 10.0);
	}
	if (same (b, 11.0)) {
		return nat_row (nat12, 11.0);
	}
	if (same (b, 12.0)) {
		return nat_row (nat13, 12.0);
	}
	if (same (b, 13.0)) {
		return nat_row (nat14, 13.0);
	}
	if (same (b, 14.0)) {
		return nat_row (nat15, 14.0);
	}
	return nat_row (nat16, 15.0);
}

// One band's three rows on the fine grid, from its design (its digital magnitude for the meters and its
// analogue sections for drawing, in this instance)
template <class S> double nat_row (S& self, double b)
{
	double k = 0, f = 0, df = 0, D = 0, a = 0, row = 0, sC = 0, t = 0;
	sC = ((Scale / 100.0) * MixK);
	t = m (Band_Type + b);
	band_set_meter (self, t, m (Band_Frequency + b), (m (Band_Gain + b) * sC), band_q_eff (b, (m (Band_Gain + b) * sC)), band_slope_eff (b));
	ri_prepare_visual (self.filter);
	df = (srate / NAT_NF);
	row = (b * NAT_NBMAX);
	k = 0.0;
	for (int t_101 = times (NAT_NB); t_101 > 0; --t_101) {
		f = (most (k, 0.25) * df);
		D = ri_magnitude (self.filter, f);
		a = ivf_analog_magnitude (self.filter, f);
		m (NAT_D + (row + k)) = log (most (D, 1e-07));
		m (NAT_A + (row + k)) = log (most (a, 1e-07));
		m (NAT_P + (row + k)) = ivf_analog_phase (self.filter, f);
		k += 1.0;
	}
	return 0;
}

template <class S> double ivf_analog_phase (S& self, double freq)
{
	double P = 0;
	P = 0.0;
	if (self.n_run > 0.0) {
		P += ivf_sec_aph (self.s1, freq);
	}
	if (self.n_run > 1.0) {
		P += ivf_sec_aph (self.s2, freq);
	}
	if (self.n_run > 2.0) {
		P += ivf_sec_aph (self.s3, freq);
	}
	if (self.n_run > 3.0) {
		P += ivf_sec_aph (self.s4, freq);
	}
	if (self.n_run > 4.0) {
		P += ivf_sec_aph (self.s5, freq);
	}
	if (self.n_run > 5.0) {
		P += ivf_sec_aph (self.s6, freq);
	}
	if (self.n_run > 6.0) {
		P += ivf_sec_aph (self.s7, freq);
	}
	if (self.n_run > 7.0) {
		P += ivf_sec_aph (self.s8, freq);
	}
	if (self.n_run > 8.0) {
		P += ivf_sec_aph (self.s9, freq);
	}
	if (self.n_run > 9.0) {
		P += ivf_sec_aph (self.s10, freq);
	}
	if (self.n_run > 10.0) {
		P += ivf_sec_aph (self.s11, freq);
	}
	if (self.n_run > 11.0) {
		P += ivf_sec_aph (self.s12, freq);
	}
	if (self.n_run > 12.0) {
		P += ivf_sec_aph (self.s13, freq);
	}
	if (self.n_run > 13.0) {
		P += ivf_sec_aph (self.s14, freq);
	}
	if (self.n_run > 14.0) {
		P += ivf_sec_aph (self.s15, freq);
	}
	if (self.n_run > 15.0) {
		P += ivf_sec_aph (self.s16, freq);
	}
	if (self.n_run > 16.0) {
		P += ivf_sec_aph (self.s17, freq);
	}
	if (self.n_run > 17.0) {
		P += ivf_sec_aph (self.s18, freq);
	}
	if (self.n_run > 18.0) {
		P += ivf_sec_aph (self.s19, freq);
	}
	if (self.n_run > 19.0) {
		P += ivf_sec_aph (self.s20, freq);
	}
	if (yes (self.op_run)) {
		P += ivf_op_aph (self.op, freq);
	}
	return P;
}

/*
 * ReEQ3: phase (radians) of the analogue prototype the design matches, for drawing, as the magnitude
 * above: per section, the numerator's angle less the denominator's
 */
template <class S> double ivf_sec_aph (S& self, double f)
{
	double o = 0, o2 = 0, r = 0, nr = 0, ni = 0, dr = 0, di = 0;
	o = (f / self.aF);
	o2 = (o * o);
	if (yes (self.aO)) {
		if (same (self.aT, 1.0)) {
			return -atan (o);
		}
		if (same (self.aT, 0.0)) {
			return (0.5 * 3.141592653589793) - atan (o);
		}
		if (same (self.aT, 4.0)) {
			return atan2 (o, self.aG) - atan2 (o, (1.0 / self.aG));
		}
		if (same (self.aT, 3.0)) {
			return atan2 (o, (1.0 / self.aG)) - atan2 (o, self.aG);
		}
		return 0.0;
	}
	dr = (1.0 - o2);
	di = ((2.0 * self.aZ) * o);
	nr = 1.0;
	ni = 0.0;
	if (same (self.aT, 0.0)) {
		nr = (-o2);
	} else if (same (self.aT, 2.0)) {
		nr = dr;
		ni = (-di);
	} else if (same (self.aT, 3.0)) {
		r = sqrt (self.aG);
		dr = (self.aG - o2);
		di = (((2.0 * self.aZ) * r) * o);
		nr = (self.aG * (1.0 - (self.aG * o2)));
		ni = (self.aG * di);
	} else if (same (self.aT, 4.0)) {
		r = sqrt (self.aG);
		dr = (1.0 - (self.aG * o2));
		di = (((2.0 * self.aZ) * r) * o);
		nr = (self.aG * (self.aG - o2));
		ni = (self.aG * di);
	} else if (same (self.aT, 5.0)) {
		nr = 0.0;
		ni = di;
	} else if (same (self.aT, 6.0)) {
		nr = dr;
	} else if (same (self.aT, 7.0)) {
		nr = dr;
		ni = (di * self.aG);
		di /= self.aG;
	}
	return atan2 (ni, nr) - atan2 (di, dr);
}

template <class S> double ivf_op_aph (S& self, double f)
{
	double o = 0;
	o = (f / self.aF);
	if (same (self.aT, 1.0)) {
		return -atan (o);
	}
	return (0.5 * 3.141592653589793) - atan (o);
}

// Sum the rows of the bands in a placement set (sel: 0 left, 1 right, 2 mid, 3 side) and make its
// correction on the engine's bins, into out (complex). Returns 0 when no band is in it (out = 1).
double nat_group (double sel, double out)
{
	double b = 0, g = 0, n = 0, k = 0, row = 0, buf = 0, nf = 0, sC = 0, x = 0, i = 0, fr = 0, D = 0, ph = 0, a = 0, P = 0, w = 0, lc = 0, pc = 0, f = 0, l0 = 0, l1 = 0;
	memset (NAT_SD, 0.0, NAT_NB);
	memset (NAT_SA, 0.0, NAT_NB);
	memset (NAT_SP, 0.0, NAT_NB);
	n = 0.0;
	b = 0.0;
	for (int t_102 = times (NUM_BANDS); t_102 > 0; --t_102) {
		g = m (Band_Group + b);
		if (yes (m (NAT_Elig + b)) && yes ((same (sel, 0.0) ? ((same (g, 0.0) || same (g, 3.0)) ? 1.0 : 0.0) : (same (sel, 1.0) ? ((same (g, 0.0) || same (g, 4.0)) ? 1.0 : 0.0) : (same (sel, 2.0) ? (same (g, 1.0) ? 1.0 : 0.0) : (same (g, 2.0) ? 1.0 : 0.0)))))) {
			row = (b * NAT_NBMAX);
			k = 0.0;
			for (int t_103 = times (NAT_NB); t_103 > 0; --t_103) {
				m (NAT_SD + k) += m (NAT_D + (row + k));
				m (NAT_SA + k) += m (NAT_A + (row + k));
				m (NAT_SP + k) += m (NAT_P + (row + k));
				k += 1.0;
			}
			n += 1.0;
		}
		b += 1.0;
	}
	if (yes (n)) {
		nf = NAT_NF;
		buf = LP_DBUF;
		k = 0.0;
		for (int t_104 = times (NAT_NB); t_104 > 0; --t_104) {
			m (buf + (2.0 * k)) = m (NAT_SD + k);
			m (buf + ((2.0 * k) + 1.0)) = 0.0;
			if ((k > 0.0) && (k < (nf / 2.0))) {
				m (buf + (2.0 * (nf - k))) = m (NAT_SD + k);
				m (buf + ((2.0 * (nf - k)) + 1.0)) = 0.0;
			}
			k += 1.0;
		}
		fft_ipermute (buf, nf);
		ifft (buf, nf);
		sC = (1.0 / nf);
		m (buf + 0.0) *= sC;
		m (buf + 1.0) = 0.0;
		m (buf + nf) *= sC;
		m (buf + (nf + 1.0)) = 0.0;
		k = 1.0;
		for (int t_105 = times (((nf / 2.0) - 1.0)); t_105 > 0; --t_105) {
			m (buf + (2.0 * k)) *= (2.0 * sC);
			m (buf + ((2.0 * k) + 1.0)) = 0.0;
			k += 1.0;
		}
		memset (((buf + nf) + 2.0), 0.0, (nf - 2.0));
		fft (buf, nf);
		fft_permute (buf, nf);
		l0 = log (190.0);
		l1 = log (3000.0);
		k = 0.0;
		for (int t_106 = times (LP_NB); t_106 > 0; --t_106) {
			f = (k * (srate / LP_N));
			x = (f / (srate / nf));
			i = least (floor (x), (NAT_NB - 2.0));
			fr = (x - i);
			D = (m (NAT_SD + i) + (fr * (m (NAT_SD + (i + 1.0)) - m (NAT_SD + i))));
			ph = (m (buf + ((2.0 * i) + 1.0)) + (fr * (m (buf + ((2.0 * i) + 3.0)) - m (buf + ((2.0 * i) + 1.0)))));
			a = (m (NAT_SA + i) + (fr * (m (NAT_SA + (i + 1.0)) - m (NAT_SA + i))));
			P = (m (NAT_SP + i) + (fr * (m (NAT_SP + (i + 1.0)) - m (NAT_SP + i))));
			w = ((f <= 190.0) ? 0.0 : ((f >= 3000.0) ? 1.0 : ({ x = ((log (f) - l0) / (l1 - l0)); ((x * x) * (3.0 - (2.0 * x))); })));
			pc = (P - (NAT_SIGN * ph));
			pc -= ((2.0 * 3.141592653589793) * floor (((pc + 3.141592653589793) / (2.0 * 3.141592653589793))));
			lc = least (most ((w * (a - D)), (-4.6)), 4.6);
			pc *= w;
			m (out + (2.0 * k)) = (exp (lc) * cos (pc));
			m (out + ((2.0 * k) + 1.0)) = (exp (lc) * sin (pc));
			k += 1.0;
		}
		m (out + 1.0) = 0.0;
		m (out + ((2.0 * LP_L) + 1.0)) = 0.0;
	} else {
		k = 0.0;
		for (int t_107 = times (LP_NB); t_107 > 0; --t_107) {
			m (out + (2.0 * k)) = 1.0;
			m (out + ((2.0 * k) + 1.0)) = 0.0;
			k += 1.0;
		}
	}
	return n;
}

// The M/S row's cos and sin rows, made again when an angle, the corner or the frame changes
double msr_rows ()
{
	double k = 0, df = 0, tm = 0, ts = 0, fm = 0, fs = 0, m_ = 0;
	if (((!same (MSR_KeyM, MSR_Mid) || !same (MSR_KeyS, MSR_Side)) || !same (MSR_KeyF, MSR_Freq)) || !same (MSR_KeyN, LP_N)) {
		MSR_KeyM = MSR_Mid;
		MSR_KeyS = MSR_Side;
		MSR_KeyF = MSR_Freq;
		MSR_KeyN = LP_N;
		df = (srate / LP_N);
		tm = (MSR_Mid * (3.141592653589793 / 180.0));
		ts = (MSR_Side * (3.141592653589793 / 180.0));
		fm = rot_corner (MSR_Freq, MSR_Mid);
		fs = rot_corner (MSR_Freq, MSR_Side);
		k = 0.0;
		for (int t_108 = times (LP_NB); t_108 > 0; --t_108) {
			m_ = (tm * rot_w ((k * df), fm));
			m (MSR_CM + k) = cos (m_);
			m (MSR_SM + k) = sin (m_);
			m_ = (ts * rot_w ((k * df), fs));
			m (MSR_CS + k) = cos (m_);
			m (MSR_SS + k) = sin (m_);
			k += 1.0;
		}
		return LP_Changed = 1.0;
	}
	return 0;
}

double lp_build ()
{
	if (yes (LP_ROT)) {
		return lp_build_c ();
	}
	return lp_build_r ();
}

double lp_build_c ()
{
	double b = 0, k = 0, row = 0, sP = 0, sh = 0, g = 0, m_ = 0, sC = 0, rot = 0;
	lp_identity ();
	memset (LP_M11I, 0.0, LP_NB);
	memset (LP_M12I, 0.0, LP_NB);
	memset (LP_M21I, 0.0, LP_NB);
	memset (LP_M22I, 0.0, LP_NB);
	sC = ((Scale / 100.0) * MixK);
	b = 0.0;
	for (int t_109 = times (NUM_BANDS); t_109 > 0; --t_109) {
		if (yes (m (LP_Band + b))) {
			g = m (Band_Group + b);
			rot = (same (m (Band_Type + b), FILTER_PHASE_ROT) ? 1.0 : 0.0);
			row = (LP_BMAG + (b * LP_ROW));
			sP = (yes (m (LP_Spec + b)) ? (LP_SPG + (b * LP_ROW)) : (-1.0));
			sh = (LP_BSHAPE + (b * LP_ROW));
			if (same (g, 1.0) || same (g, 2.0)) {
				LP_CROSS = 1.0;
			}
			k = 0.0;
			for (int t_110 = times (LP_NB); t_110 > 0; --t_110) {
				if (yes (rot)) {
					lp_cmul (k, g, m (row + k), m (sh + k));
				} else {
					m_ = m (row + k);
					if (sP >= 0.0) {
						m_ *= exp ((((m (sP + k) * m (sh + k)) * sC) * 0.1151292546497023));
					}
					lp_cmul (k, g, m_, 0.0);
				}
				k += 1.0;
			}
		}
		b += 1.0;
	}
	if (yes (MSR_Live)) {
		k = 0.0;
		for (int t_111 = times (LP_NB); t_111 > 0; --t_111) {
			lp_cmul (k, 1.0, m (MSR_CM + k), m (MSR_SM + k));
			lp_cmul (k, 2.0, m (MSR_CS + k), m (MSR_SS + k));
			k += 1.0;
		}
		LP_CROSS = 1.0;
	}
	return LP_CPLX = 1.0;
}

/*
 * Cincel: the same in complex numbers, when a rotation is in the engine (LP_ROT): a Phase Rot band
 * multiplies in e^(j theta w) (cos and sin from its rows) in its placement, and the M/S rotation comes
 * last, after every band. B times the matrix, B in the band's placement as in lp_build_r.
 */
double lp_cmul (double k, double g, double br, double bi)
{
	double ar = 0, ai = 0, cr = 0, ci = 0, x0r = 0, x0i = 0, x1r = 0, x1i = 0;
	if (same (g, 0.0)) {
		x0r = m (LP_M11 + k);
		x0i = m (LP_M11I + k);
		m (LP_M11 + k) = ((br * x0r) - (bi * x0i));
		m (LP_M11I + k) = ((br * x0i) + (bi * x0r));
		x0r = m (LP_M12 + k);
		x0i = m (LP_M12I + k);
		m (LP_M12 + k) = ((br * x0r) - (bi * x0i));
		m (LP_M12I + k) = ((br * x0i) + (bi * x0r));
		x0r = m (LP_M21 + k);
		x0i = m (LP_M21I + k);
		m (LP_M21 + k) = ((br * x0r) - (bi * x0i));
		m (LP_M21I + k) = ((br * x0i) + (bi * x0r));
		x0r = m (LP_M22 + k);
		x0i = m (LP_M22I + k);
		m (LP_M22 + k) = ((br * x0r) - (bi * x0i));
		return m (LP_M22I + k) = ((br * x0i) + (bi * x0r));
	}
	if (same (g, 3.0)) {
		x0r = m (LP_M11 + k);
		x0i = m (LP_M11I + k);
		m (LP_M11 + k) = ((br * x0r) - (bi * x0i));
		m (LP_M11I + k) = ((br * x0i) + (bi * x0r));
		x0r = m (LP_M12 + k);
		x0i = m (LP_M12I + k);
		m (LP_M12 + k) = ((br * x0r) - (bi * x0i));
		return m (LP_M12I + k) = ((br * x0i) + (bi * x0r));
	}
	if (same (g, 4.0)) {
		x0r = m (LP_M21 + k);
		x0i = m (LP_M21I + k);
		m (LP_M21 + k) = ((br * x0r) - (bi * x0i));
		m (LP_M21I + k) = ((br * x0i) + (bi * x0r));
		x0r = m (LP_M22 + k);
		x0i = m (LP_M22I + k);
		m (LP_M22 + k) = ((br * x0r) - (bi * x0i));
		return m (LP_M22I + k) = ((br * x0i) + (bi * x0r));
	}
	ar = ((1.0 + br) * 0.5);
	ai = (bi * 0.5);
	if (same (g, 1.0)) {
		cr = ((br - 1.0) * 0.5);
		ci = (bi * 0.5);
	} else {
		cr = ((1.0 - br) * 0.5);
		ci = ((-bi) * 0.5);
	}
	x0r = m (LP_M11 + k);
	x0i = m (LP_M11I + k);
	x1r = m (LP_M21 + k);
	x1i = m (LP_M21I + k);
	m (LP_M11 + k) = (((ar * x0r) - (ai * x0i)) + ((cr * x1r) - (ci * x1i)));
	m (LP_M11I + k) = ((((ar * x0i) + (ai * x0r)) + (cr * x1i)) + (ci * x1r));
	m (LP_M21 + k) = (((cr * x0r) - (ci * x0i)) + ((ar * x1r) - (ai * x1i)));
	m (LP_M21I + k) = ((((cr * x0i) + (ci * x0r)) + (ar * x1i)) + (ai * x1r));
	x0r = m (LP_M12 + k);
	x0i = m (LP_M12I + k);
	x1r = m (LP_M22 + k);
	x1i = m (LP_M22I + k);
	m (LP_M12 + k) = (((ar * x0r) - (ai * x0i)) + ((cr * x1r) - (ci * x1i)));
	m (LP_M12I + k) = ((((ar * x0i) + (ai * x0r)) + (cr * x1i)) + (ci * x1r));
	m (LP_M22 + k) = (((cr * x0r) - (ci * x0i)) + ((ar * x1r) - (ai * x1i)));
	return m (LP_M22I + k) = ((((cr * x0i) + (ci * x0r)) + (ar * x1i)) + (ai * x1r));
}

/*
 * The response matrix from the rows, in band order. A spectral band's row is scaled bin by bin by its
 * live gain change (in dB, times its shape).
 */
double lp_build_r ()
{
	double b = 0, k = 0, row = 0, sP = 0, sh = 0, g = 0, m_ = 0, a = 0, c = 0, mm = 0, x0 = 0, x1 = 0, sC = 0;
	lp_identity ();
	sC = ((Scale / 100.0) * MixK);
	b = 0.0;
	for (int t_112 = times (NUM_BANDS); t_112 > 0; --t_112) {
		if (yes (m (LP_Band + b))) {
			g = m (Band_Group + b);
			row = (LP_BMAG + (b * LP_ROW));
			sP = (yes (m (LP_Spec + b)) ? (LP_SPG + (b * LP_ROW)) : (-1.0));
			sh = (LP_BSHAPE + (b * LP_ROW));
			if (same (g, 1.0) || same (g, 2.0)) {
				LP_CROSS = 1.0;
			}
			k = 0.0;
			for (int t_113 = times (LP_NB); t_113 > 0; --t_113) {
				m_ = m (row + k);
				if (sP >= 0.0) {
					m_ *= exp ((((m (sP + k) * m (sh + k)) * sC) * 0.1151292546497023));
				}
				if (same (g, 0.0)) {
					m (LP_M11 + k) *= m_;
					m (LP_M12 + k) *= m_;
					m (LP_M21 + k) *= m_;
					m (LP_M22 + k) *= m_;
				} else if (same (g, 3.0)) {
					m (LP_M11 + k) *= m_;
					m (LP_M12 + k) *= m_;
				} else if (same (g, 4.0)) {
					m (LP_M21 + k) *= m_;
					m (LP_M22 + k) *= m_;
				} else {
					a = ((1.0 + m_) * 0.5);
					c = ((same (g, 1.0) ? (m_ - 1.0) : (1.0 - m_)) * 0.5);
					x0 = m (LP_M11 + k);
					x1 = m (LP_M21 + k);
					m (LP_M11 + k) = ((a * x0) + (c * x1));
					m (LP_M21 + k) = ((c * x0) + (a * x1));
					x0 = m (LP_M12 + k);
					x1 = m (LP_M22 + k);
					m (LP_M12 + k) = ((a * x0) + (c * x1));
					m (LP_M22 + k) = ((c * x0) + (a * x1));
				}
				k += 1.0;
			}
		}
		b += 1.0;
	}
	return 0;
}

// After the bands' rows are multiplied into the response matrix: times the correction (left and right
// diagonal, after mid and side), complex from then on
double nat_apply ()
{
	double k = 0, h = 0, cmr = 0, cmi = 0, csr = 0, csi = 0, ar = 0, ai = 0, cr = 0, ci = 0, lar = 0, lai = 0, lcr = 0, lci = 0, rar = 0, rai = 0, rcr = 0, rci = 0, m11 = 0, m12 = 0, m21 = 0, m22 = 0, m11i = 0, m12i = 0, m21i = 0, m22i = 0;
	if (yes (LP_Nat)) {
		k = 0.0;
		for (int t_114 = times (LP_NB); t_114 > 0; --t_114) {
			h = (2.0 * k);
			cmr = m (NAT_EM + h);
			cmi = m (NAT_EM + (h + 1.0));
			csr = m (NAT_ES + h);
			csi = m (NAT_ES + (h + 1.0));
			ar = ((cmr + csr) * 0.5);
			ai = ((cmi + csi) * 0.5);
			cr = ((cmr - csr) * 0.5);
			ci = ((cmi - csi) * 0.5);
			lar = ((m (NAT_EL + h) * ar) - (m (NAT_EL + (h + 1.0)) * ai));
			lai = ((m (NAT_EL + h) * ai) + (m (NAT_EL + (h + 1.0)) * ar));
			lcr = ((m (NAT_EL + h) * cr) - (m (NAT_EL + (h + 1.0)) * ci));
			lci = ((m (NAT_EL + h) * ci) + (m (NAT_EL + (h + 1.0)) * cr));
			rar = ((m (NAT_ER + h) * ar) - (m (NAT_ER + (h + 1.0)) * ai));
			rai = ((m (NAT_ER + h) * ai) + (m (NAT_ER + (h + 1.0)) * ar));
			rcr = ((m (NAT_ER + h) * cr) - (m (NAT_ER + (h + 1.0)) * ci));
			rci = ((m (NAT_ER + h) * ci) + (m (NAT_ER + (h + 1.0)) * cr));
			m11 = m (LP_M11 + k);
			m12 = m (LP_M12 + k);
			m21 = m (LP_M21 + k);
			m22 = m (LP_M22 + k);
			if (yes (LP_ROT)) {
				m11i = m (LP_M11I + k);
				m12i = m (LP_M12I + k);
				m21i = m (LP_M21I + k);
				m22i = m (LP_M22I + k);
				m (LP_M11 + k) = (((m11 * lar) - (m11i * lai)) + ((m12 * rcr) - (m12i * rci)));
				m (LP_M11I + k) = ((((m11 * lai) + (m11i * lar)) + (m12 * rci)) + (m12i * rcr));
				m (LP_M12 + k) = (((m11 * lcr) - (m11i * lci)) + ((m12 * rar) - (m12i * rai)));
				m (LP_M12I + k) = ((((m11 * lci) + (m11i * lcr)) + (m12 * rai)) + (m12i * rar));
				m (LP_M21 + k) = (((m21 * lar) - (m21i * lai)) + ((m22 * rcr) - (m22i * rci)));
				m (LP_M21I + k) = ((((m21 * lai) + (m21i * lar)) + (m22 * rci)) + (m22i * rcr));
				m (LP_M22 + k) = (((m21 * lcr) - (m21i * lci)) + ((m22 * rar) - (m22i * rai)));
				m (LP_M22I + k) = ((((m21 * lci) + (m21i * lcr)) + (m22 * rai)) + (m22i * rar));
			} else {
				m (LP_M11 + k) = ((m11 * lar) + (m12 * rcr));
				m (LP_M11I + k) = ((m11 * lai) + (m12 * rci));
				m (LP_M12 + k) = ((m11 * lcr) + (m12 * rar));
				m (LP_M12I + k) = ((m11 * lci) + (m12 * rai));
				m (LP_M21 + k) = ((m21 * lar) + (m22 * rcr));
				m (LP_M21I + k) = ((m21 * lai) + (m22 * rci));
				m (LP_M22 + k) = ((m21 * lcr) + (m22 * rar));
				m (LP_M22I + k) = ((m21 * lci) + (m22 * rai));
			}
			k += 1.0;
		}
		LP_CPLX = 1.0;
		if (yes (NAT_MSX)) {
			return LP_CROSS = 1.0;
		}
		return 0;
	}
	return LP_CPLX = LP_ROT;
}

template <class S> double ri_resting (S& self)
{
	return ((self.fade_left <= 0.0) && ((self.nrun == 0.0) || yes (((self.s1.kind == 6.0) ? ((self.s1.left <= 0.0) ? 1.0 : 0.0) : ((self.s1.cold.j9_left <= 0.0) ? 1.0 : 0.0))))) ? 1.0 : 0.0;
}

template <class S> double ri_fast_kind (S& self)
{
	if ((self.nrun == 1.0) && (self.fade_left <= 0.0)) {
		if (yes (self.s1.first)) {
			if (self.s1.kind == 0.0) {
				return 5.0;
			}
			return 6.0;
		}
		if (self.s1.kind == 6.0) {
			return 7.0;
		}
		if (self.s1.kind == 2.0) {
			return 4.0;
		}
		if (self.s1.kind == 4.0) {
			return 3.0;
		}
		if ((self.s1.kind == 0.0) || (self.s1.kind == 5.0)) {
			return 2.0;
		}
		return 1.0;
	}
	return 0.0;
}

// The band's region filter's coefficients (per block)
template <class S> double band_post_set (S& self, double b)
{
	double t = 0, f = 0, Q = 0, g = 0;
	t = m (Band_Type + b);
	f = least (most (m (Band_Frequency + b), 10.0), (srate * 0.45));
	self.m_ = ((((same (t, FILTER_PEAK) || same (t, FILTER_NOTCH)) || same (t, FILTER_BAND_PASS)) || same (t, FILTER_ALL_PASS)) ? 1.0 : (((((same (t, FILTER_LOW_SHELF) || same (t, FILTER_PULTEC_LOW_SHELF)) || same (t, FILTER_HIGH_CUT)) || same (t, FILTER_HIGH_CUT_BUTTERWORTH)) || same (t, FILTER_HIGH_CUT_ANALOG)) ? 2.0 : ((((same (t, FILTER_HIGH_SHELF) || same (t, FILTER_LOW_CUT)) || same (t, FILTER_LOW_CUT_BUTTERWORTH)) || same (t, FILTER_LOW_CUT_ANALOG)) ? 3.0 : 0.0)));
	Q = (same (self.m_, 1.0) ? least (most (m (Band_Q + b), 0.1), 40.0) : 0.7071);
	g = tan ((3.141592653589793 * (f / srate)));
	self.k = (1.0 / Q);
	self.a1 = (1.0 / (1.0 + (g * (g + self.k))));
	self.a2 = (g * self.a1);
	return self.a3 = (g * self.a2);
}

/*
 * True once the glide has finished
 */
template <class S> double ivf_is_resting (S& self)
{
	return (self.iter_t >= 1.0) ? 1.0 : 0.0;
}

/*
 * Cincel 1.2.1: the output stage's settings glide over 20 ms, so moving or automating them doesn't click.
 * At rest nothing changes: a glide ends exactly on its target, and the sums are the ones there were.
 * sm_to: a new target (at once while SM_Snap); sm_step: one sample; v: the value now. Its mx_ version is a 2x2 matrix
 * (left and right in, left and right out), which carries gains, polarity, pan and the change of placement.
 */
template <class S> double sm_to (S& self, double x)
{
	if (yes (SM_Snap)) {
		self.v = (self.t = x);
		return self.n = 0.0;
	}
	if (!same (x, self.t)) {
		self.t = x;
		self.n = SM_N;
		return self.D = ((self.t - self.v) / self.n);
	}
	return 0;
}

// A mid and side (ms) or left and right pair of gains as that matrix, times g
template <class S> double mx_pair (S& self, double ms, double m_, double Q, double g)
{
	if (yes (ms)) {
		return mx_to (self, (((m_ + Q) * 0.5) * g), (((m_ - Q) * 0.5) * g), (((m_ - Q) * 0.5) * g), (((m_ + Q) * 0.5) * g));
	}
	return mx_to (self, (m_ * g), 0.0, 0.0, (Q * g));
}

template <class S> double mx_to (S& self, double a, double b, double c, double E)
{
	if (yes (SM_Snap)) {
		self.v0 = (self.t0 = a);
		self.v1 = (self.t1 = b);
		self.v2 = (self.t2 = c);
		self.v3 = (self.t3 = E);
		return self.n = 0.0;
	}
	if (((!same (a, self.t0) || !same (b, self.t1)) || !same (c, self.t2)) || !same (E, self.t3)) {
		self.t0 = a;
		self.t1 = b;
		self.t2 = c;
		self.t3 = E;
		self.n = SM_N;
		self.d0 = ((self.t0 - self.v0) / self.n);
		self.d1 = ((self.t1 - self.v1) / self.n);
		self.d2 = ((self.t2 - self.v2) / self.n);
		return self.d3 = ((self.t3 - self.v3) / self.n);
	}
	return 0;
}

double chr_set (double mode)
{
	if (same (mode, 1.0)) {
		chr_d = 0.55;
		chr_b = 0.12;
	} else {
		chr_d = 1.25;
		chr_b = 0.32;
	}
	chr_t = tanh_ ((chr_d * chr_b));
	return chr_k = (1.0 / (chr_d * (1.0 - (chr_t * chr_t))));
}

/*
 * ===================================================================================================
 * ReEQ3: Character (output saturation) and output pan
 * ===================================================================================================
 *
 * Subtle and Warm: an asymmetric tanh curve with unity slope at zero, so quiet material passes clean and
 * the colour grows with level (Warm more, and with more even harmonics). Its bias is taken out by a 5Hz
 * high pass. HQ (the Quality setting) runs it at twice the rate through a half-band FIR.
 */
double tanh_ (double x)
{
	double E = 0;
	E = exp ((2.0 * least (most (x, (-20.0)), 20.0)));
	return (E - 1.0) / (E + 1.0);
}

// The latency of a factor (0 none, 1 2x, 2 4x), in host samples
double os_latency (double Q)
{
	if (same (Q, 0.0)) {
		return 0.0;
	}
	if (same (Q, 1.0)) {
		return (OS_T1 - 1.0) / 2.0;
	}
	return ((OS_T1 - 1.0) / 2.0) + ((OS_T2 - 1.0) / 4.0);
}

template <class S> double os_clear (S& self)
{
	return memset (self.ha, 0.0, 128.0);
}

template <class S> double chr_aa_reset (S& self)
{
	return self.x1 = (self.ax1 = (self.ay1 = 0.0));
}

// A fractional delay of d samples (Thiran, first order): the dry paths' share of ADAA's half sample
template <class S> double frac_set (S& self, double D)
{
	return self.a = ((1.0 - D) / (1.0 + D));
}

template <class S> double sm_step (S& self)
{
	if (self.n > 0.0) {
		if (same ((self.n -= 1.0), 0.0)) {
			self.v = self.t;
		} else {
			self.v += self.D;
		}
	}
	return self.v;
}

/*
 * One sample of a dynamic band's detector, and every DYN_STEP samples its gain
 */
template <class S> double band_dyn_tick (S& self, double b, double grp, double src)
{
	double l = 0, r = 0, x = 0, lvl = 0, over = 0, y = 0, want = 0, mv = 0, kt = 0;
	if (src > 0.0) {
		l = (spl_at ((2.0 * src)) + 1e-10);
		r = (spl_at (((2.0 * src) + 1.0)) + 1e-10);
	} else {
		l = spl[0];
		r = spl[1];
	}
	if (same (grp, 0.0)) {
		x = ({ double t_115 = ivf_process0 (self.det, l); (t_115 * self.dnorm); });
		self.dms0 += ((self.dkrms * ((x * x) - self.dms0)) + 1e-30);
		if (same (b, Dyn_Listen)) {
			Dyn_ListenL = x;
		}
		x = ({ double t_116 = ivf_process1 (self.det, r); (t_116 * self.dnorm); });
		self.dms1 += ((self.dkrms * ((x * x) - self.dms1)) + 1e-30);
		if (same (b, Dyn_Listen)) {
			Dyn_ListenR = x;
		}
	} else {
		x = ({ double t_117 = ivf_process0 (self.det, (same (grp, 1.0) ? ((l + r) * 0.5) : (same (grp, 2.0) ? ((l - r) * 0.5) : (same (grp, 3.0) ? l : r)))); (t_117 * self.dnorm); });
		self.dms0 += ((self.dkrms * ((x * x) - self.dms0)) + 1e-30);
		if (same (b, Dyn_Listen)) {
			Dyn_ListenL = (Dyn_ListenR = x);
		}
	}
	if ((self.dcnt -= 1.0) <= 0.0) {
		self.dcnt = DYN_STEP;
		lvl = ((10.0 * log10 (most ((same (grp, 0.0) ? most (self.dms0, self.dms1) : self.dms0), 1e-20))) + 3.0103);
		m (Band_Dyn_Level + b) = lvl;
		if (yes (m (Band_Dyn_AutoThr + b))) {
			if (lvl > (-80.0)) {
				m (Band_Dyn_AutoLvl + b) += ((((lvl > (m (Band_Dyn_AutoLvl + b) + 12.0)) ? 20.0 : 1.0) * DYN_AUTO_K) * (lvl - m (Band_Dyn_AutoLvl + b)));
			}
			self.dthr = (m (Band_Dyn_AutoLvl + b) + DYN_AUTO_OFS);
		}
		over = (lvl - self.dthr);
		y = ((over <= ((-DYN_KNEE) * 0.5)) ? 0.0 : ((over >= (DYN_KNEE * 0.5)) ? over : (square ((over + (DYN_KNEE * 0.5))) / (2.0 * DYN_KNEE))));
		y *= (1.0 - (1.0 / self.dratio));
		want = ((self.drange < 0.0) ? (-least (y, (-self.drange))) : least (y, self.drange));
		if (yes (self.dauto)) {
			self.dg1 += (((fabs (want) > fabs (self.dg1)) ? self.datt : self.drel) * (want - self.dg1));
			self.dg2 += (((fabs (want) > fabs (self.dg2)) ? self.datt2 : self.drel2) * (want - self.dg2));
			self.dg = ((fabs (self.dg1) > fabs (self.dg2)) ? self.dg1 : self.dg2);
		} else {
			self.dg += (((fabs (want) > fabs (self.dg)) ? self.datt : self.drel) * (want - self.dg));
			self.dg1 = (self.dg2 = self.dg);
		}
		if (!yes (m (LP_Spec + b))) {
			m (Band_Dyn_Gain + b) = self.dg;
		}
		if (yes (self.dpar)) {
			kt = ((fabs (self.dpar_r) > 0.01) ? ((power (10.0, ((self.dg * self.dts) * 0.05)) - 1.0) / (power (10.0, (self.dpar_r * 0.05)) - 1.0)) : 0.0);
			kt = least (most (kt, 0.0), 1.2);
			self.pkstep = ((kt - self.pk) / DYN_STEP);
			return self.pcnt = DYN_STEP;
		}
		mv = ((fabs ((self.dg - self.dgap)) > (yes (ri_single_section (m (Band_Type + b), self.dslope)) ? 0.01 : 0.2)) ? 1.0 : 0.0);
		if (yes (self.dlive) && (((!same (self.dsf, self.dtf) || !same (self.dsq, self.dtq)) || !same (self.dsg, self.dtg)) || !same (self.dss, self.dts))) {
			self.dsf *= power ((self.dtf / self.dsf), self.dsmooth);
			self.dsq *= power ((self.dtq / self.dsq), self.dsmooth);
			self.dsg += ((self.dtg - self.dsg) * self.dsmooth);
			self.dss += ((self.dts - self.dss) * self.dsmooth);
			if ((((fabs (((self.dtf / self.dsf) - 1.0)) < 0.0005) && (fabs (((self.dtq / self.dsq) - 1.0)) < 0.0005)) && (fabs ((self.dtg - self.dsg)) < 0.005)) && (fabs ((self.dts - self.dss)) < 0.0005)) {
				self.dsf = self.dtf;
				self.dsq = self.dtq;
				self.dsg = self.dtg;
				self.dss = self.dts;
			}
			mv = 1.0;
		}
		if (yes (self.dstatic_glide) && yes (ri_resting (self.filter))) {
			self.dstatic_glide = 0.0;
		}
		if (yes (self.dstatic_glide)) {
			if (yes (mv)) {
				self.dpend = 1.0;
			}
			mv = 0.0;
		} else if (yes (self.dpend)) {
			mv = 1.0;
			self.dpend = 0.0;
		}
		if ((yes (self.dlive) && yes (mv)) && !yes (m (LP_Band + b))) {
			self.dgap = self.dg;
			return band_dyn_section (self, m (Band_Type + b), self.dsf, self.dsq, ((self.dsg + self.dgap) * self.dss));
		}
		return 0;
	}
	return 0;
}

/*
 * Filter one sample on channel 0
 */
template <class S> double ivf_process0 (S& self, double x)
{
	if (self.n_run > 0.0) {
		x = ivf_sec0 (self.s1, x);
		if (self.n_run > 1.0) {
			x = ivf_sec0 (self.s2, x);
			if (self.n_run > 2.0) {
				x = ivf_sec0 (self.s3, x);
				if (self.n_run > 3.0) {
					x = ivf_sec0 (self.s4, x);
					if (self.n_run > 4.0) {
						x = ivf_sec0 (self.s5, x);
						if (self.n_run > 5.0) {
							x = ivf_sec0 (self.s6, x);
							if (self.n_run > 6.0) {
								x = ivf_sec0 (self.s7, x);
								if (self.n_run > 7.0) {
									x = ivf_sec0 (self.s8, x);
									if (self.n_run > 8.0) {
										x = ivf_sec0 (self.s9, x);
										if (self.n_run > 9.0) {
											x = ivf_sec0 (self.s10, x);
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	if (yes (self.op_run)) {
		x = ivf_op0 (self.op, x);
	}
	return x;
}

/*
 * One sample of a section, for channel 0 and channel 1
 */
template <class S> double ivf_sec0 (S& self, double x)
{
	double u = 0;
	u = ((x - self.z0a) - self.z1a);
	x = ((x * self.D) + ((self.z1a * self.E2) + (self.z0a * self.c2)));
	self.z0a += (u * self.P);
	self.z1a = ((-self.z1a) - (u * self.Q));
	return x;
}

template <class S> double ivf_op0 (S& self, double x)
{
	double u = 0;
	u = (x - self.z0a);
	x = ((x * self.b) + (self.z0a * self.c2));
	self.z0a += (u * self.P);
	return x;
}

/*
 * Filter one sample on channel 1
 */
template <class S> double ivf_process1 (S& self, double x)
{
	if (self.n_run > 0.0) {
		x = ivf_sec1 (self.s1, x);
		if (self.n_run > 1.0) {
			x = ivf_sec1 (self.s2, x);
			if (self.n_run > 2.0) {
				x = ivf_sec1 (self.s3, x);
				if (self.n_run > 3.0) {
					x = ivf_sec1 (self.s4, x);
					if (self.n_run > 4.0) {
						x = ivf_sec1 (self.s5, x);
						if (self.n_run > 5.0) {
							x = ivf_sec1 (self.s6, x);
							if (self.n_run > 6.0) {
								x = ivf_sec1 (self.s7, x);
								if (self.n_run > 7.0) {
									x = ivf_sec1 (self.s8, x);
									if (self.n_run > 8.0) {
										x = ivf_sec1 (self.s9, x);
										if (self.n_run > 9.0) {
											x = ivf_sec1 (self.s10, x);
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	if (yes (self.op_run)) {
		x = ivf_op1 (self.op, x);
	}
	return x;
}

template <class S> double ivf_sec1 (S& self, double x)
{
	double u = 0;
	u = ((x - self.z0b) - self.z1b);
	x = ((x * self.D) + ((self.z1b * self.E2) + (self.z0b * self.c2)));
	self.z0b += (u * self.P);
	self.z1b = ((-self.z1b) - (u * self.Q));
	return x;
}

template <class S> double ivf_op1 (S& self, double x)
{
	double u = 0;
	u = (x - self.z0b);
	x = ((x * self.b) + (self.z0b * self.c2));
	self.z0b += (u * self.P);
	return x;
}

/*
 * Put sample in spectrum buffer 6 (ReEQ's ghost spectrum: a dynamic band's detector input)
 */
double spectrum_sample6 (double s)
{
	m (spectrum.pos6) = s;
	spectrum.pos6 += 1.0;
	if (spectrum.pos6 >= spectrum.end6) {
		return spectrum.pos6 = spectrum.samples6;
	}
	return 0;
}

/*
 * Put sample in spectrum buffer 2
 */
double spectrum_sample2 (double s)
{
	m (spectrum.pos2) = s;
	spectrum.pos2 += 1.0;
	if (spectrum.pos2 >= spectrum.end2) {
		return spectrum.pos2 = spectrum.samples2;
	}
	return 0;
}

/*
 * Put sample in spectrum buffer 3
 */
double spectrum_sample3 (double s)
{
	m (spectrum.pos3) = s;
	spectrum.pos3 += 1.0;
	if (spectrum.pos3 >= spectrum.end3) {
		return spectrum.pos3 = spectrum.samples3;
	}
	return 0;
}

/*
 * Glide towards the target, once per sample
 */
template <class S> double ivf_tick (S& self)
{
	if (self.iter_t < 1.0) {
		self.iter_t = least (1.0, (self.iter_t + self.iter_step));
		if (self.n_run > 0.0) {
			ivf_sec_lerp (self.s1, self.iter_t);
			if (self.n_run > 1.0) {
				ivf_sec_lerp (self.s2, self.iter_t);
				if (self.n_run > 2.0) {
					ivf_sec_lerp (self.s3, self.iter_t);
					if (self.n_run > 3.0) {
						ivf_sec_lerp (self.s4, self.iter_t);
						if (self.n_run > 4.0) {
							ivf_sec_lerp (self.s5, self.iter_t);
							if (self.n_run > 5.0) {
								ivf_sec_lerp (self.s6, self.iter_t);
								if (self.n_run > 6.0) {
									ivf_sec_lerp (self.s7, self.iter_t);
									if (self.n_run > 7.0) {
										ivf_sec_lerp (self.s8, self.iter_t);
										if (self.n_run > 8.0) {
											ivf_sec_lerp (self.s9, self.iter_t);
											if (self.n_run > 9.0) {
												ivf_sec_lerp (self.s10, self.iter_t);
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
		if (yes (self.op_run)) {
			ivf_op_lerp (self.op, self.iter_t);
		}
		if (self.iter_t >= 1.0) {
			self.n_run = self.n_target;
			return self.op_run = self.op_target;
		}
		return 0;
	}
	return 0;
}

template <class S> double ivf_sec_lerp (S& self, double t)
{
	self.P = (self.sP + (t * (self.tP - self.sP)));
	self.Q = (self.sQ + (t * (self.tQ - self.sQ)));
	self.D = (self.sD + (t * (self.tD - self.sD)));
	self.E = (self.sE + (t * (self.tE - self.sE)));
	self.c = (self.sC + (t * (self.tC - self.sC)));
	self.E2 = (self.E - self.D);
	return self.c2 = (self.c - self.D);
}

template <class S> double ivf_op_lerp (S& self, double t)
{
	self.P = (self.sP + (t * (self.tP - self.sP)));
	self.b = (self.sB + (t * (self.tB - self.sB)));
	self.c = (self.sC + (t * (self.tC - self.sC)));
	return self.c2 = (self.c - self.b);
}

template <class S, class O0> double ip_unity3 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	if (self.cold.j9_left > 0.0) {
		self.cold.md += self.cold.step_md;
		self.cold.mp += self.cold.step_mp;
		self.cold.mr += self.cold.step_mr;
		self.cold.mq += self.cold.step_mq;
		self.cold.mo1 += self.cold.step_mo1;
		self.cold.cp += self.cold.step_cp;
		self.cold.cd += self.cold.step_cd;
		self.cold.j9_left -= 1.0;
		if (self.cold.j9_left == 0.0) {
			j9_land (self.cold);
		}
		u = (audio_o.l - self.cold.mz0);
		r_u = (audio_o.r - self.cold.r_mz0);
		y = ((self.cold.mz0 + (self.cold.md * u)) + (self.cold.mo1 * self.cold.mz1));
		r_y = ((self.cold.r_mz0 + (self.cold.md * r_u)) + (self.cold.mo1 * self.cold.r_mz1));
		t = (self.cold.mr * (u + self.cold.mz1));
		r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
		self.cold.mz0 += ((self.cold.mp * u) - t);
		self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
		self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
		self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
		u = (y - self.cold.cz0);
		r_u = (r_y - self.cold.r_cz0);
		audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
		audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
		self.cold.cz0 += (self.cold.cp * u);
		return self.cold.r_cz0 += (self.cold.cp * r_u);
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z2));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z2));
		t = self.hot.z0;
		r_t = self.hot.r_z0;
		self.hot.z0 = (((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * t)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * r_t)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.pu1 * audio_o.l) - (self.hot.pa2 * t));
		self.hot.r_z1 = ((self.hot.pu1 * audio_o.r) - (self.hot.pa2 * r_t));
		self.hot.z2 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z2));
		self.hot.r_z2 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z2));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	return ip_slow_unity3 (self, audio_o);
}

template <class S, class O0> double ip_slow_unity3 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	bs_prepare (self);
	if (self.active == 5.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		y = ((self.hot.ed * audio_o.l) + ((self.hot.eo1 * self.hot.z1) + (self.hot.eo0 * self.hot.z0)));
		r_y = ((self.hot.ed * audio_o.r) + ((self.hot.eo1 * self.hot.r_z1) + (self.hot.eo0 * self.hot.r_z0)));
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		result = (y + (self.hot.eco * self.hot.z2));
		r_result = (r_y + (self.hot.eco * self.hot.r_z2));
		self.hot.z2 += (self.hot.ecp * (y - self.hot.z2));
		self.hot.r_z2 += (self.hot.ecp * (r_y - self.hot.r_z2));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z2));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z2));
		t = self.hot.z0;
		r_t = self.hot.r_z0;
		self.hot.z0 = (((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * t)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * r_t)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.pu1 * audio_o.l) - (self.hot.pa2 * t));
		self.hot.r_z1 = ((self.hot.pu1 * audio_o.r) - (self.hot.pa2 * r_t));
		self.hot.z2 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z2));
		self.hot.r_z2 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z2));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = (((self.hot.b2 * audio_o.l) - (self.hot.a2 * y)) + self.hot.z2);
		self.hot.r_z1 = (((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y)) + self.hot.r_z2);
		self.hot.z2 = ((self.hot.b3 * audio_o.l) - (self.hot.a3 * y));
		self.hot.r_z2 = ((self.hot.b3 * audio_o.r) - (self.hot.a3 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	u = (audio_o.l - self.cold.mz0);
	r_u = (audio_o.r - self.cold.r_mz0);
	y = ((self.cold.mz0 + (self.cold.md * u)) + (self.cold.mo1 * self.cold.mz1));
	r_y = ((self.cold.r_mz0 + (self.cold.md * r_u)) + (self.cold.mo1 * self.cold.r_mz1));
	t = (self.cold.mr * (u + self.cold.mz1));
	r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
	self.cold.mz0 += ((self.cold.mp * u) - t);
	self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
	self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
	self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
	u = (y - self.cold.cz0);
	r_u = (r_y - self.cold.r_cz0);
	audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
	audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
	self.cold.cz0 += (self.cold.cp * u);
	return self.cold.r_cz0 += (self.cold.cp * r_u);
}

template <class S, class O0> double ip_zero3 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	if (self.cold.j9_left > 0.0) {
		self.cold.md += self.cold.step_md;
		self.cold.mp += self.cold.step_mp;
		self.cold.mr += self.cold.step_mr;
		self.cold.mq += self.cold.step_mq;
		self.cold.mo1 += self.cold.step_mo1;
		self.cold.cp += self.cold.step_cp;
		self.cold.cd += self.cold.step_cd;
		self.cold.j9_left -= 1.0;
		if (self.cold.j9_left == 0.0) {
			j9_land (self.cold);
		}
		u = (audio_o.l - self.cold.mz0);
		r_u = (audio_o.r - self.cold.r_mz0);
		y = ((self.cold.md * u) + (self.cold.mo1 * self.cold.mz1));
		r_y = ((self.cold.md * r_u) + (self.cold.mo1 * self.cold.r_mz1));
		t = (self.cold.mr * (u + self.cold.mz1));
		r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
		self.cold.mz0 += ((self.cold.mp * u) - t);
		self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
		self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
		self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
		u = (y - self.cold.cz0);
		r_u = (r_y - self.cold.r_cz0);
		audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
		audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
		self.cold.cz0 += (self.cold.cp * u);
		return self.cold.r_cz0 += (self.cold.cp * r_u);
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z2));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z2));
		t = self.hot.z0;
		r_t = self.hot.r_z0;
		self.hot.z0 = (((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * t)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * r_t)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.pu1 * audio_o.l) - (self.hot.pa2 * t));
		self.hot.r_z1 = ((self.hot.pu1 * audio_o.r) - (self.hot.pa2 * r_t));
		self.hot.z2 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z2));
		self.hot.r_z2 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z2));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	return ip_slow_zero3 (self, audio_o);
}

template <class S, class O0> double ip_slow_zero3 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	bs_prepare (self);
	if (self.active == 5.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		y = ((self.hot.ed * audio_o.l) + ((self.hot.eo1 * self.hot.z1) + (self.hot.eo0 * self.hot.z0)));
		r_y = ((self.hot.ed * audio_o.r) + ((self.hot.eo1 * self.hot.r_z1) + (self.hot.eo0 * self.hot.r_z0)));
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		result = (y + (self.hot.eco * self.hot.z2));
		r_result = (r_y + (self.hot.eco * self.hot.r_z2));
		self.hot.z2 += (self.hot.ecp * (y - self.hot.z2));
		self.hot.r_z2 += (self.hot.ecp * (r_y - self.hot.r_z2));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z2));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z2));
		t = self.hot.z0;
		r_t = self.hot.r_z0;
		self.hot.z0 = (((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * t)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * r_t)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.pu1 * audio_o.l) - (self.hot.pa2 * t));
		self.hot.r_z1 = ((self.hot.pu1 * audio_o.r) - (self.hot.pa2 * r_t));
		self.hot.z2 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z2));
		self.hot.r_z2 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z2));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = (((self.hot.b2 * audio_o.l) - (self.hot.a2 * y)) + self.hot.z2);
		self.hot.r_z1 = (((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y)) + self.hot.r_z2);
		self.hot.z2 = ((self.hot.b3 * audio_o.l) - (self.hot.a3 * y));
		self.hot.r_z2 = ((self.hot.b3 * audio_o.r) - (self.hot.a3 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	u = (audio_o.l - self.cold.mz0);
	r_u = (audio_o.r - self.cold.r_mz0);
	y = ((self.cold.md * u) + (self.cold.mo1 * self.cold.mz1));
	r_y = ((self.cold.md * r_u) + (self.cold.mo1 * self.cold.r_mz1));
	t = (self.cold.mr * (u + self.cold.mz1));
	r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
	self.cold.mz0 += ((self.cold.mp * u) - t);
	self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
	self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
	self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
	u = (y - self.cold.cz0);
	r_u = (r_y - self.cold.r_cz0);
	audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
	audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
	self.cold.cz0 += (self.cold.cp * u);
	return self.cold.r_cz0 += (self.cold.cp * r_u);
}

template <class S, class O0> double ip_gain3 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	if (self.cold.j9_left > 0.0) {
		self.cold.md += self.cold.step_md;
		self.cold.mp += self.cold.step_mp;
		self.cold.mr += self.cold.step_mr;
		self.cold.mq += self.cold.step_mq;
		self.cold.mo0 += self.cold.step_mo0;
		self.cold.mo1 += self.cold.step_mo1;
		self.cold.cp += self.cold.step_cp;
		self.cold.cd += self.cold.step_cd;
		self.cold.j9_left -= 1.0;
		if (self.cold.j9_left == 0.0) {
			j9_land (self.cold);
		}
		u = (audio_o.l - self.cold.mz0);
		r_u = (audio_o.r - self.cold.r_mz0);
		y = ((self.cold.md * audio_o.l) + ((self.cold.mo1 * self.cold.mz1) + (self.cold.mo0 * self.cold.mz0)));
		r_y = ((self.cold.md * audio_o.r) + ((self.cold.mo1 * self.cold.r_mz1) + (self.cold.mo0 * self.cold.r_mz0)));
		t = (self.cold.mr * (u + self.cold.mz1));
		r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
		self.cold.mz0 += ((self.cold.mp * u) - t);
		self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
		self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
		self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
		u = (y - self.cold.cz0);
		r_u = (r_y - self.cold.r_cz0);
		audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
		audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
		self.cold.cz0 += (self.cold.cp * u);
		return self.cold.r_cz0 += (self.cold.cp * r_u);
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z2));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z2));
		t = self.hot.z0;
		r_t = self.hot.r_z0;
		self.hot.z0 = (((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * t)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * r_t)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.pu1 * audio_o.l) - (self.hot.pa2 * t));
		self.hot.r_z1 = ((self.hot.pu1 * audio_o.r) - (self.hot.pa2 * r_t));
		self.hot.z2 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z2));
		self.hot.r_z2 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z2));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	return ip_slow_gain3 (self, audio_o);
}

template <class S, class O0> double ip_slow_gain3 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	bs_prepare (self);
	if (self.active == 5.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		y = ((self.hot.ed * audio_o.l) + ((self.hot.eo1 * self.hot.z1) + (self.hot.eo0 * self.hot.z0)));
		r_y = ((self.hot.ed * audio_o.r) + ((self.hot.eo1 * self.hot.r_z1) + (self.hot.eo0 * self.hot.r_z0)));
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		result = (y + (self.hot.eco * self.hot.z2));
		r_result = (r_y + (self.hot.eco * self.hot.r_z2));
		self.hot.z2 += (self.hot.ecp * (y - self.hot.z2));
		self.hot.r_z2 += (self.hot.ecp * (r_y - self.hot.r_z2));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z2));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z2));
		t = self.hot.z0;
		r_t = self.hot.r_z0;
		self.hot.z0 = (((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * t)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * r_t)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.pu1 * audio_o.l) - (self.hot.pa2 * t));
		self.hot.r_z1 = ((self.hot.pu1 * audio_o.r) - (self.hot.pa2 * r_t));
		self.hot.z2 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z2));
		self.hot.r_z2 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z2));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = (((self.hot.b2 * audio_o.l) - (self.hot.a2 * y)) + self.hot.z2);
		self.hot.r_z1 = (((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y)) + self.hot.r_z2);
		self.hot.z2 = ((self.hot.b3 * audio_o.l) - (self.hot.a3 * y));
		self.hot.r_z2 = ((self.hot.b3 * audio_o.r) - (self.hot.a3 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	u = (audio_o.l - self.cold.mz0);
	r_u = (audio_o.r - self.cold.r_mz0);
	y = ((self.cold.md * audio_o.l) + ((self.cold.mo1 * self.cold.mz1) + (self.cold.mo0 * self.cold.mz0)));
	r_y = ((self.cold.md * audio_o.r) + ((self.cold.mo1 * self.cold.r_mz1) + (self.cold.mo0 * self.cold.r_mz0)));
	t = (self.cold.mr * (u + self.cold.mz1));
	r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
	self.cold.mz0 += ((self.cold.mp * u) - t);
	self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
	self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
	self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
	u = (y - self.cold.cz0);
	r_u = (r_y - self.cold.r_cz0);
	audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
	audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
	self.cold.cz0 += (self.cold.cp * u);
	return self.cold.r_cz0 += (self.cold.cp * r_u);
}

template <class S, class O0> double ip_allpass2 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	if (self.cold.j9_left > 0.0) {
		self.cold.md += self.cold.step_md;
		self.cold.mp += self.cold.step_mp;
		self.cold.mr += self.cold.step_mr;
		self.cold.mq += self.cold.step_mq;
		self.cold.mo1 += self.cold.step_mo1;
		self.cold.j9_left -= 1.0;
		if (self.cold.j9_left == 0.0) {
			j9_land (self.cold);
		}
		u = (audio_o.l - self.cold.mz0);
		r_u = (audio_o.r - self.cold.r_mz0);
		y = ((self.cold.mz0 + (self.cold.md * u)) + (self.cold.mo1 * self.cold.mz1));
		r_y = ((self.cold.r_mz0 + (self.cold.md * r_u)) + (self.cold.mo1 * self.cold.r_mz1));
		t = (self.cold.mr * (u + self.cold.mz1));
		r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
		self.cold.mz0 += ((self.cold.mp * u) - t);
		self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
		self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
		self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z1));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z1));
		self.hot.z0 = ((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * self.hot.z0));
		self.hot.r_z0 = ((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * self.hot.r_z0));
		self.hot.z1 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z1));
		self.hot.r_z1 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z1));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.b2 * audio_o.l) - (self.hot.a2 * y));
		self.hot.r_z1 = ((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		self.hot.z0 += (self.hot.ep * (audio_o.l - self.hot.z0));
		self.hot.r_z0 += (self.hot.ep * (audio_o.r - self.hot.r_z0));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	return ip_slow_allpass2 (self, audio_o);
}

template <class S, class O0> double ip_slow_allpass2 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	bs_prepare (self);
	if (self.active == 5.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		y = ((self.hot.ed * audio_o.l) + ((self.hot.eo1 * self.hot.z1) + (self.hot.eo0 * self.hot.z0)));
		r_y = ((self.hot.ed * audio_o.r) + ((self.hot.eo1 * self.hot.r_z1) + (self.hot.eo0 * self.hot.r_z0)));
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		result = (y + (self.hot.eco * self.hot.z2));
		r_result = (r_y + (self.hot.eco * self.hot.r_z2));
		self.hot.z2 += (self.hot.ecp * (y - self.hot.z2));
		self.hot.r_z2 += (self.hot.ecp * (r_y - self.hot.r_z2));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z1));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z1));
		self.hot.z0 = ((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * self.hot.z0));
		self.hot.r_z0 = ((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * self.hot.r_z0));
		self.hot.z1 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z1));
		self.hot.r_z1 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z1));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.b2 * audio_o.l) - (self.hot.a2 * y));
		self.hot.r_z1 = ((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	u = (audio_o.l - self.cold.mz0);
	r_u = (audio_o.r - self.cold.r_mz0);
	y = ((self.cold.mz0 + (self.cold.md * u)) + (self.cold.mo1 * self.cold.mz1));
	r_y = ((self.cold.r_mz0 + (self.cold.md * r_u)) + (self.cold.mo1 * self.cold.r_mz1));
	t = (self.cold.mr * (u + self.cold.mz1));
	r_t = (self.cold.mr * (r_u + self.cold.r_mz1));
	self.cold.mz0 += ((self.cold.mp * u) - t);
	self.cold.r_mz0 += ((self.cold.mp * r_u) - r_t);
	self.cold.mz1 = (((self.cold.mq * self.cold.mz1) - self.cold.mz1) - t);
	self.cold.r_mz1 = (((self.cold.mq * self.cold.r_mz1) - self.cold.r_mz1) - r_t);
	audio_o.l = y;
	return audio_o.r = r_y;
}

template <class S, class O0> double ip_zero2 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	if (self.cold.j9_left > 0.0) {
		self.cold.md += self.cold.step_md;
		self.cold.mp += self.cold.step_mp;
		self.cold.cp += self.cold.step_cp;
		self.cold.cd += self.cold.step_cd;
		self.cold.j9_left -= 1.0;
		if (self.cold.j9_left == 0.0) {
			j9_land (self.cold);
		}
		u = (audio_o.l - self.cold.mz0);
		r_u = (audio_o.r - self.cold.r_mz0);
		y = (self.cold.md * u);
		r_y = (self.cold.md * r_u);
		self.cold.mz0 += (self.cold.mp * u);
		self.cold.r_mz0 += (self.cold.mp * r_u);
		u = (y - self.cold.cz0);
		r_u = (r_y - self.cold.r_cz0);
		audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
		audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
		self.cold.cz0 += (self.cold.cp * u);
		return self.cold.r_cz0 += (self.cold.cp * r_u);
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z1));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z1));
		self.hot.z0 = ((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * self.hot.z0));
		self.hot.r_z0 = ((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * self.hot.r_z0));
		self.hot.z1 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z1));
		self.hot.r_z1 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z1));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.b2 * audio_o.l) - (self.hot.a2 * y));
		self.hot.r_z1 = ((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		self.hot.z0 += (self.hot.ep * (audio_o.l - self.hot.z0));
		self.hot.r_z0 += (self.hot.ep * (audio_o.r - self.hot.r_z0));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	return ip_slow_zero2 (self, audio_o);
}

template <class S, class O0> double ip_slow_zero2 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	bs_prepare (self);
	if (self.active == 5.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		y = ((self.hot.ed * audio_o.l) + ((self.hot.eo1 * self.hot.z1) + (self.hot.eo0 * self.hot.z0)));
		r_y = ((self.hot.ed * audio_o.r) + ((self.hot.eo1 * self.hot.r_z1) + (self.hot.eo0 * self.hot.r_z0)));
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		result = (y + (self.hot.eco * self.hot.z2));
		r_result = (r_y + (self.hot.eco * self.hot.r_z2));
		self.hot.z2 += (self.hot.ecp * (y - self.hot.z2));
		self.hot.r_z2 += (self.hot.ecp * (r_y - self.hot.r_z2));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z1));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z1));
		self.hot.z0 = ((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * self.hot.z0));
		self.hot.r_z0 = ((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * self.hot.r_z0));
		self.hot.z1 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z1));
		self.hot.r_z1 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z1));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		self.hot.z0 += (self.hot.ep * (audio_o.l - self.hot.z0));
		self.hot.r_z0 += (self.hot.ep * (audio_o.r - self.hot.r_z0));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.b2 * audio_o.l) - (self.hot.a2 * y));
		self.hot.r_z1 = ((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	u = (audio_o.l - self.cold.mz0);
	r_u = (audio_o.r - self.cold.r_mz0);
	y = (self.cold.md * u);
	r_y = (self.cold.md * r_u);
	self.cold.mz0 += (self.cold.mp * u);
	self.cold.r_mz0 += (self.cold.mp * r_u);
	u = (y - self.cold.cz0);
	r_u = (r_y - self.cold.r_cz0);
	audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
	audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
	self.cold.cz0 += (self.cold.cp * u);
	return self.cold.r_cz0 += (self.cold.cp * r_u);
}

template <class S, class O0> double ip_unity2 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	if (self.cold.j9_left > 0.0) {
		self.cold.md += self.cold.step_md;
		self.cold.mp += self.cold.step_mp;
		self.cold.cp += self.cold.step_cp;
		self.cold.cd += self.cold.step_cd;
		self.cold.j9_left -= 1.0;
		if (self.cold.j9_left == 0.0) {
			j9_land (self.cold);
		}
		u = (audio_o.l - self.cold.mz0);
		r_u = (audio_o.r - self.cold.r_mz0);
		y = (self.cold.mz0 + (self.cold.md * u));
		r_y = (self.cold.r_mz0 + (self.cold.md * r_u));
		self.cold.mz0 += (self.cold.mp * u);
		self.cold.r_mz0 += (self.cold.mp * r_u);
		u = (y - self.cold.cz0);
		r_u = (r_y - self.cold.r_cz0);
		audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
		audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
		self.cold.cz0 += (self.cold.cp * u);
		return self.cold.r_cz0 += (self.cold.cp * r_u);
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z1));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z1));
		self.hot.z0 = ((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * self.hot.z0));
		self.hot.r_z0 = ((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * self.hot.r_z0));
		self.hot.z1 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z1));
		self.hot.r_z1 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z1));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.b2 * audio_o.l) - (self.hot.a2 * y));
		self.hot.r_z1 = ((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		self.hot.z0 += (self.hot.ep * (audio_o.l - self.hot.z0));
		self.hot.r_z0 += (self.hot.ep * (audio_o.r - self.hot.r_z0));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	return ip_slow_unity2 (self, audio_o);
}

template <class S, class O0> double ip_slow_unity2 (S& self, O0& audio_o)
{
	double x = 0, u = 0, y = 0, t = 0, result = 0, r_u = 0, r_y = 0, r_t = 0, r_result = 0;
	bs_prepare (self);
	if (self.active == 5.0) {
		u = ((audio_o.l - self.hot.z0) - self.hot.z1);
		r_u = ((audio_o.r - self.hot.r_z0) - self.hot.r_z1);
		y = ((self.hot.ed * audio_o.l) + ((self.hot.eo1 * self.hot.z1) + (self.hot.eo0 * self.hot.z0)));
		r_y = ((self.hot.ed * audio_o.r) + ((self.hot.eo1 * self.hot.r_z1) + (self.hot.eo0 * self.hot.r_z0)));
		self.hot.z0 += (self.hot.ep * u);
		self.hot.r_z0 += (self.hot.ep * r_u);
		self.hot.z1 = ((-self.hot.z1) - (self.hot.eq * u));
		self.hot.r_z1 = ((-self.hot.r_z1) - (self.hot.eq * r_u));
		result = (y + (self.hot.eco * self.hot.z2));
		r_result = (r_y + (self.hot.eco * self.hot.r_z2));
		self.hot.z2 += (self.hot.ecp * (y - self.hot.z2));
		self.hot.r_z2 += (self.hot.ecp * (r_y - self.hot.r_z2));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 4.0) {
		u = ((audio_o.l - (self.hot.ea1 * self.hot.z0)) - (self.hot.ea2 * self.hot.z1));
		r_u = ((audio_o.r - (self.hot.ea1 * self.hot.r_z0)) - (self.hot.ea2 * self.hot.r_z1));
		y = (((self.hot.ed * audio_o.l) + (self.hot.eb0 * self.hot.z0)) + (self.hot.eb1 * self.hot.z1));
		r_y = (((self.hot.ed * audio_o.r) + (self.hot.eb0 * self.hot.r_z0)) + (self.hot.eb1 * self.hot.r_z1));
		self.hot.z1 = self.hot.z0;
		self.hot.r_z1 = self.hot.r_z0;
		self.hot.z0 = u;
		self.hot.r_z0 = r_u;
		result = (y + self.hot.z2);
		r_result = (r_y + self.hot.r_z2);
		self.hot.z2 = ((self.hot.eca * self.hot.z2) + (self.hot.ecb * y));
		self.hot.r_z2 = ((self.hot.eca * self.hot.r_z2) + (self.hot.ecb * r_y));
		audio_o.l = result;
		return audio_o.r = r_result;
	}
	if (self.active == 2.0) {
		y = ((self.hot.b0 * audio_o.l) + (self.hot.z0 + self.hot.z1));
		r_y = ((self.hot.b0 * audio_o.r) + (self.hot.r_z0 + self.hot.r_z1));
		self.hot.z0 = ((self.hot.pu0 * audio_o.l) - (self.hot.pa1 * self.hot.z0));
		self.hot.r_z0 = ((self.hot.pu0 * audio_o.r) - (self.hot.pa1 * self.hot.r_z0));
		self.hot.z1 = ((self.hot.pv * audio_o.l) - (self.hot.pp * self.hot.z1));
		self.hot.r_z1 = ((self.hot.pv * audio_o.r) - (self.hot.pp * self.hot.r_z1));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	if (self.active == 3.0) {
		self.hot.z0 += (self.hot.ep * (audio_o.l - self.hot.z0));
		self.hot.r_z0 += (self.hot.ep * (audio_o.r - self.hot.r_z0));
		self.hot.z2 += (self.hot.ecp * (audio_o.l - self.hot.z2));
		return self.hot.r_z2 += (self.hot.ecp * (audio_o.r - self.hot.r_z2));
	}
	if (self.active == 1.0) {
		y = ((self.hot.b0 * audio_o.l) + self.hot.z0);
		r_y = ((self.hot.b0 * audio_o.r) + self.hot.r_z0);
		self.hot.z0 = (((self.hot.b1 * audio_o.l) - (self.hot.a1 * y)) + self.hot.z1);
		self.hot.r_z0 = (((self.hot.b1 * audio_o.r) - (self.hot.a1 * r_y)) + self.hot.r_z1);
		self.hot.z1 = ((self.hot.b2 * audio_o.l) - (self.hot.a2 * y));
		self.hot.r_z1 = ((self.hot.b2 * audio_o.r) - (self.hot.a2 * r_y));
		audio_o.l = y;
		return audio_o.r = r_y;
	}
	u = (audio_o.l - self.cold.mz0);
	r_u = (audio_o.r - self.cold.r_mz0);
	y = (self.cold.mz0 + (self.cold.md * u));
	r_y = (self.cold.r_mz0 + (self.cold.md * r_u));
	self.cold.mz0 += (self.cold.mp * u);
	self.cold.r_mz0 += (self.cold.mp * r_u);
	u = (y - self.cold.cz0);
	r_u = (r_y - self.cold.r_cz0);
	audio_o.l = (self.cold.cz0 + (self.cold.cd * u));
	audio_o.r = (self.cold.r_cz0 + (self.cold.cd * r_u));
	self.cold.cz0 += (self.cold.cp * u);
	return self.cold.r_cz0 += (self.cold.cp * r_u);
}

template <class S, class O0> double ip_notch_parallel (S& self, O0& audio_o)
{
	double u = 0, ru = 0, t = 0, rt = 0, yl = 0, yr = 0;
	if (self.packed == 2.0) {
		yl = ((self.npB0 * audio_o.l) + (self.nz0 + self.ns0));
		yr = ((self.npB0 * audio_o.r) + (self.rnz0 + self.rns0));
		t = self.nz0;
		rt = self.rnz0;
		self.nz0 = (((self.npC0 * audio_o.l) - (self.a1 * t)) + self.nz1);
		self.rnz0 = (((self.npC0 * audio_o.r) - (self.a1 * rt)) + self.rnz1);
		self.nz1 = ((self.npC1 * audio_o.l) - (self.a2 * t));
		self.rnz1 = ((self.npC1 * audio_o.r) - (self.a2 * rt));
		self.ns0 = ((self.npPv * audio_o.l) - (self.cp * self.ns0));
		self.rns0 = ((self.npPv * audio_o.r) - (self.cp * self.rns0));
		self.xprev = audio_o.l;
		self.r_xprev = audio_o.r;
		audio_o.l = yl;
		return audio_o.r = yr;
	}
	if (self.packed == 3.0) {
		yl = ((self.npB0 * audio_o.l) + (((self.npC0 * self.nz0) + (self.npC1 * self.nz1)) + self.ns0));
		yr = ((self.npB0 * audio_o.r) + (((self.npC0 * self.rnz0) + (self.npC1 * self.rnz1)) + self.rns0));
		t = ((audio_o.l - (self.a1 * self.nz0)) - (self.a2 * self.nz1));
		rt = ((audio_o.r - (self.a1 * self.rnz0)) - (self.a2 * self.rnz1));
		self.nz1 = self.nz0;
		self.rnz1 = self.rnz0;
		self.nz0 = t;
		self.rnz0 = rt;
		self.ns0 = ((self.npPv * audio_o.l) - (self.cp * self.ns0));
		self.rns0 = ((self.npPv * audio_o.r) - (self.cp * self.rns0));
		self.xprev = audio_o.l;
		self.r_xprev = audio_o.r;
		audio_o.l = yl;
		return audio_o.r = yr;
	}
	if (yes (self.packed)) {
		u = (audio_o.l - self.xprev);
		ru = (audio_o.r - self.r_xprev);
		self.nv_v = ((self.nv_k * u) - (self.cp * self.nv_v));
		self.nv_rv = ((self.nv_k * ru) - (self.cp * self.nv_rv));
		t = ((u - (self.a1 * self.z0)) - (self.a2 * self.z1));
		rt = ((ru - (self.a1 * self.r_z0)) - (self.a2 * self.r_z1));
		yl = (((audio_o.l + (self.nc0 * t)) + (self.nc1 * self.z0)) + self.nv_v);
		yr = (((audio_o.r + (self.nc0 * rt)) + (self.nc1 * self.r_z0)) + self.nv_rv);
		self.z1 = self.z0;
		self.r_z1 = self.r_z0;
		self.z0 = t;
		self.r_z0 = rt;
		self.xprev = audio_o.l;
		self.r_xprev = audio_o.r;
		audio_o.l = yl;
		return audio_o.r = yr;
	}
	if (self.left > 0.0) {
		self.md += self.step_md;
		self.mp += self.step_mp;
		self.mr += self.step_mr;
		self.mq += self.step_mq;
		self.mo1 += self.step_mo1;
		self.cp += self.step_cp;
		self.nv_k += self.step_nv_k;
		self.left -= 1.0;
		if (self.left == 0.0) {
			nv_land (self);
		}
		u = (audio_o.l - self.xprev);
		ru = (audio_o.r - self.r_xprev);
		self.nv_v = ((self.nv_k * u) - (self.cp * self.nv_v));
		self.nv_rv = ((self.nv_k * ru) - (self.cp * self.nv_rv));
		u = (audio_o.l - self.mz0);
		ru = (audio_o.r - self.r_mz0);
		yl = (((self.mz0 + (self.md * u)) + (self.mo1 * self.mz1)) + self.nv_v);
		yr = (((self.r_mz0 + (self.md * ru)) + (self.mo1 * self.r_mz1)) + self.nv_rv);
		t = (self.mr * (u + self.mz1));
		rt = (self.mr * (ru + self.r_mz1));
		self.mz0 += ((self.mp * u) - t);
		self.r_mz0 += ((self.mp * ru) - rt);
		self.mz1 = (((self.mq * self.mz1) - self.mz1) - t);
		self.r_mz1 = (((self.mq * self.r_mz1) - self.r_mz1) - rt);
		self.xprev = audio_o.l;
		self.r_xprev = audio_o.r;
		audio_o.l = yl;
		return audio_o.r = yr;
	}
	return nt_slow (self, audio_o);
}

template <class S, class O0> double nt_slow (S& self, O0& audio_o)
{
	double u = 0, ru = 0, t = 0, rt = 0, yl = 0, yr = 0;
	if (!yes (self.checked)) {
		nt_pack (self);
		self.checked = 1.0;
	}
	if (self.packed == 2.0) {
		yl = ((self.npB0 * audio_o.l) + (self.nz0 + self.ns0));
		yr = ((self.npB0 * audio_o.r) + (self.rnz0 + self.rns0));
		t = self.nz0;
		rt = self.rnz0;
		self.nz0 = (((self.npC0 * audio_o.l) - (self.a1 * t)) + self.nz1);
		self.rnz0 = (((self.npC0 * audio_o.r) - (self.a1 * rt)) + self.rnz1);
		self.nz1 = ((self.npC1 * audio_o.l) - (self.a2 * t));
		self.rnz1 = ((self.npC1 * audio_o.r) - (self.a2 * rt));
		self.ns0 = ((self.npPv * audio_o.l) - (self.cp * self.ns0));
		self.rns0 = ((self.npPv * audio_o.r) - (self.cp * self.rns0));
		self.xprev = audio_o.l;
		self.r_xprev = audio_o.r;
		audio_o.l = yl;
		return audio_o.r = yr;
	}
	if (self.packed == 3.0) {
		yl = ((self.npB0 * audio_o.l) + (((self.npC0 * self.nz0) + (self.npC1 * self.nz1)) + self.ns0));
		yr = ((self.npB0 * audio_o.r) + (((self.npC0 * self.rnz0) + (self.npC1 * self.rnz1)) + self.rns0));
		t = ((audio_o.l - (self.a1 * self.nz0)) - (self.a2 * self.nz1));
		rt = ((audio_o.r - (self.a1 * self.rnz0)) - (self.a2 * self.rnz1));
		self.nz1 = self.nz0;
		self.rnz1 = self.rnz0;
		self.nz0 = t;
		self.rnz0 = rt;
		self.ns0 = ((self.npPv * audio_o.l) - (self.cp * self.ns0));
		self.rns0 = ((self.npPv * audio_o.r) - (self.cp * self.rns0));
		self.xprev = audio_o.l;
		self.r_xprev = audio_o.r;
		audio_o.l = yl;
		return audio_o.r = yr;
	}
	if (self.packed == 1.0) {
		u = (audio_o.l - self.xprev);
		ru = (audio_o.r - self.r_xprev);
		self.nv_v = ((self.nv_k * u) - (self.cp * self.nv_v));
		self.nv_rv = ((self.nv_k * ru) - (self.cp * self.nv_rv));
		t = ((u - (self.a1 * self.z0)) - (self.a2 * self.z1));
		rt = ((ru - (self.a1 * self.r_z0)) - (self.a2 * self.r_z1));
		yl = (((audio_o.l + (self.nc0 * t)) + (self.nc1 * self.z0)) + self.nv_v);
		yr = (((audio_o.r + (self.nc0 * rt)) + (self.nc1 * self.r_z0)) + self.nv_rv);
		self.z1 = self.z0;
		self.r_z1 = self.r_z0;
		self.z0 = t;
		self.r_z0 = rt;
		self.xprev = audio_o.l;
		self.r_xprev = audio_o.r;
		audio_o.l = yl;
		return audio_o.r = yr;
	}
	u = (audio_o.l - self.xprev);
	ru = (audio_o.r - self.r_xprev);
	self.nv_v = ((self.nv_k * u) - (self.cp * self.nv_v));
	self.nv_rv = ((self.nv_k * ru) - (self.cp * self.nv_rv));
	u = (audio_o.l - self.mz0);
	ru = (audio_o.r - self.r_mz0);
	yl = (((self.mz0 + (self.md * u)) + (self.mo1 * self.mz1)) + self.nv_v);
	yr = (((self.r_mz0 + (self.md * ru)) + (self.mo1 * self.r_mz1)) + self.nv_rv);
	t = (self.mr * (u + self.mz1));
	rt = (self.mr * (ru + self.r_mz1));
	self.mz0 += ((self.mp * u) - t);
	self.r_mz0 += ((self.mp * ru) - rt);
	self.mz1 = (((self.mq * self.mz1) - self.mz1) - t);
	self.r_mz1 = (((self.mq * self.r_mz1) - self.r_mz1) - rt);
	self.xprev = audio_o.l;
	self.r_xprev = audio_o.r;
	audio_o.l = yl;
	return audio_o.r = yr;
}

double encodeMS (double l, double r, double& mid, double& side)
{
	mid = ((l + r) * 0.5);
	return side = ((l - r) * 0.5);
}

template <class S, class O0> double ri_process (S& self, O0& io__o)
{
	double l = 0, r = 0;
	if (self.fade_left > 0.0) {
		l = io__o.l;
		r = io__o.r;
	}
	if (self.nrun > 0.0) {
		ri_section (self.s1, io__o);
		if (self.nrun > 1.0) {
			ri_section (self.s2, io__o);
			if (self.nrun > 2.0) {
				ri_section (self.s3, io__o);
			}
			if (self.nrun > 3.0) {
				ri_section (self.s4, io__o);
			}
			if (self.nrun > 4.0) {
				ri_section (self.s5, io__o);
			}
			if (self.nrun > 5.0) {
				ri_section (self.s6, io__o);
			}
			if (self.nrun > 6.0) {
				ri_section (self.s7, io__o);
			}
			if (self.nrun > 7.0) {
				ri_section (self.s8, io__o);
			}
			if (self.nrun > 8.0) {
				ri_section (self.s9, io__o);
			}
			if (self.nrun > 9.0) {
				ri_section (self.s10, io__o);
			}
			if (self.nrun > 10.0) {
				ri_section (self.s11, io__o);
			}
			if (self.nrun > 11.0) {
				ri_section (self.s12, io__o);
			}
			if (self.nrun > 12.0) {
				ri_section (self.s13, io__o);
			}
			if (self.nrun > 13.0) {
				ri_section (self.s14, io__o);
			}
			if (self.nrun > 14.0) {
				ri_section (self.s15, io__o);
			}
			if (self.nrun > 15.0) {
				ri_section (self.s16, io__o);
			}
			if (self.nrun > 16.0) {
				ri_section (self.s17, io__o);
			}
			if (self.nrun > 17.0) {
				ri_section (self.s18, io__o);
			}
			if (self.nrun > 18.0) {
				ri_section (self.s19, io__o);
			}
			if (self.nrun > 19.0) {
				ri_section (self.s20, io__o);
			}
		}
	}
	if (self.fade_left > 0.0) {
		self.wet += self.mix_step;
		self.fade_left -= 1.0;
		if (self.fade_left == 0.0) {
			self.wet = self.goal;
		}
		io__o.l = (l + (self.wet * (io__o.l - l)));
		io__o.r = (r + (self.wet * (io__o.r - r)));
		if ((self.fade_left == 0.0) && (self.goal == 0.0)) {
			ri_commit (self, 1.0);
			if (yes (self.nrun)) {
				return ri_fade (self, 1.0);
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

template <class S, class O0> double ri_section (S& self, O0& io__o)
{
	if (yes (self.first)) {
		if (self.kind == 0.0) {
			return ip_zero2 (self, io__o);
		}
		return ip_unity2 (self, io__o);
	}
	if (self.kind == 6.0) {
		return ip_notch_parallel (self, io__o);
	}
	if (self.kind == 2.0) {
		return ip_allpass2 (self, io__o);
	}
	if (self.kind == 4.0) {
		return ip_gain3 (self, io__o);
	}
	if ((self.kind == 0.0) || (self.kind == 5.0)) {
		return ip_zero3 (self, io__o);
	}
	return ip_unity3 (self, io__o);
}

double decodeMS (double mid, double side, double& l, double& r)
{
	l = (mid + side);
	return r = (mid - side);
}

/*
 * ReEQ3 3.9: one sample of a parallel dynamic band's blend, after the band's own filter, in its placement
 */
template <class S> double band_par (S& self, double grp)
{
	double m_ = 0, sD = 0;
	if (self.pcnt > 0.0) {
		self.pk += self.pkstep;
		self.pcnt -= 1.0;
	}
	if ((grp == 1.0) || (grp == 2.0)) {
		m_ = ((spl[0] + spl[1]) * 0.5);
		sD = ((spl[0] - spl[1]) * 0.5);
		par_io.l = ((grp == 1.0) ? m_ : 0.0);
		par_io.r = ((grp == 2.0) ? sD : 0.0);
		ri_process (self.pfilt, par_io);
		if (grp == 1.0) {
			m_ += (self.pk * (par_io.l - m_));
		} else {
			sD += (self.pk * (par_io.r - sD));
		}
		spl[0] = (m_ + sD);
		return spl[1] = (m_ - sD);
	}
	par_io.l = ((grp == 4.0) ? 0.0 : spl[0]);
	par_io.r = ((grp == 3.0) ? 0.0 : spl[1]);
	ri_process (self.pfilt, par_io);
	if (grp != 4.0) {
		spl[0] += (self.pk * (par_io.l - spl[0]));
	}
	if (grp != 3.0) {
		return spl[1] += (self.pk * (par_io.r - spl[1]));
	}
	return 0;
}

template <class S> double band_post (S& self, double b, double grp)
{
	double cm = 0, x0 = 0, x1 = 0, ra = 0, rb = 0, ad = 0, mm = 0, sD = 0, sel = 0, buf = 0, tg = 0, bo = 0;
	svf_load (self);
	cm = m (Band_Char + b);
	if (cm > 0.0) {
		if ((grp == 1.0) || (grp == 2.0)) {
			mm = ((spl[0] + spl[1]) * 0.5);
			sD = ((spl[0] - spl[1]) * 0.5);
			x0 = ((grp == 1.0) ? mm : sD);
			ra = svf_reg (self.ra, x0);
			ad = chr2_add (self.chA, ra, cm);
			self.dca += (CH2_HP * (ad - self.dca));
			ad -= self.dca;
			if (grp == 1.0) {
				mm += ad;
			} else {
				sD += ad;
			}
			spl[0] = (mm + sD);
			spl[1] = (mm - sD);
		} else {
			if (grp != 4.0) {
				ra = svf_reg (self.ra, spl[0]);
				ad = chr2_add (self.chA, ra, cm);
				self.dca += (CH2_HP * (ad - self.dca));
				spl[0] += (ad - self.dca);
			}
			if (grp != 3.0) {
				rb = svf_reg (self.rb, spl[1]);
				ad = chr2_add (self.chB, rb, cm);
				self.dcb += (CH2_HP * (ad - self.dcb));
				spl[1] += (ad - self.dcb);
			}
		}
	}
	tg = ((m (Band_Ofs + b) * 0.001) * srate);
	self.ofd += (OFS_K * (tg - self.ofd));
	if (yes (m (Band_OfsOn + b))) {
		self.ofd = ((fabs ((tg - self.ofd)) < 1e-06) ? tg : self.ofd);
		m (Band_OfsD + b) = self.ofd;
		ra = svf_reg (self.oL, spl[0]);
		rb = svf_reg (self.oR, spl[1]);
		sel = ((self.ofd > 0.0) ? 1.0 : 0.0);
		bo = (b * OFS_N);
		x0 = OFS_W;
		m (Band_OfsM + (bo + x0)) = ((ra + rb) * 0.5);
		m (Band_OfsS + (bo + x0)) = ((ra - rb) * 0.5);
		m (Band_OfsL + (bo + x0)) = spl[0];
		m (Band_OfsR + (bo + x0)) = spl[1];
		buf = ((yes (sel) ? Band_OfsS : Band_OfsM) + bo);
		ad = ({ double t_118 = ofs_sinc_read (b, buf, least (fabs (self.ofd), (OFS_N - 132.0))); (t_118 - m (buf + band ((x0 - MSD_C), (OFS_N - 1.0)))); });
		spl[0] = (m (Band_OfsL + (bo + band ((x0 - MSD_C), (OFS_N - 1.0)))) + ad);
		return spl[1] = (m (Band_OfsR + (bo + band ((x0 - MSD_C), (OFS_N - 1.0)))) + (yes (sel) ? (-ad) : ad));
	}
	return 0;
}

template <class S> double svf_load (S& self)
{
	SV_A1 = self.a1;
	SV_A2 = self.a2;
	SV_A3 = self.a3;
	SV_K = self.k;
	return SV_M = self.m_;
}

// Simper's SVF: the region of v0 (mode 0 all, 1 band-pass of unity peak, 2 low, 3 high)
template <class S> double svf_reg (S& self, double v0)
{
	double v1 = 0, v2 = 0, v3 = 0;
	v3 = (v0 - self.ic2);
	v1 = ((SV_A1 * self.ic1) + (SV_A2 * v3));
	v2 = ((self.ic2 + (SV_A2 * self.ic1)) + (SV_A3 * v3));
	self.ic1 = ((2.0 * v1) - self.ic1);
	self.ic2 = ((2.0 * v2) - self.ic2);
	if (same (SV_M, 0.0)) {
		return v0;
	}
	if (same (SV_M, 1.0)) {
		return SV_K * v1;
	}
	if (same (SV_M, 2.0)) {
		return v2;
	}
	return (v0 - (SV_K * v1)) - v2;
}

// What the curve adds to x, ADAA'd (one instance per channel)
template <class S> double chr2_add (S& self, double x, double m_)
{
	double D = 0, r = 0;
	if (yes (ADAA_On)) {
		D = (x - self.x1);
		r = ((fabs (D) > 1e-05) ? ((chr2_G (x, m_) - chr2_G (self.x1, m_)) / D) : chr2_res ((0.5 * (x + self.x1)), m_));
		self.x1 = x;
		return r;
	}
	return chr2_res (x, m_);
}

double chr2_G (double x, double m_)
{
	double y = 0, ay = 0;
	y = (m (CH2_D + m_) * (x + m (CH2_B + m_)));
	ay = fabs (y);
	return (m (CH2_K + m_) * (((ay + (log ((1.0 + exp (((-2.0) * ay)))) - 0.6931471805599453)) / m (CH2_D + m_)) - (m (CH2_T + m_) * x))) - ((0.5 * x) * x);
}

double chr2_res (double x, double m_)
{
	return ((chr2_tanh ((m (CH2_D + m_) * (x + m (CH2_B + m_)))) - m (CH2_T + m_)) * m (CH2_K + m_)) - x;
}

double ofs_sinc_read (double b, double buf, double dd)
{
	double i0 = 0, mu = 0, h = 0, P = 0, acc = 0, k = 0;
	i0 = floor (dd);
	mu = (dd - i0);
	if (mu < 1e-09) {
		mu = 0.0;
	} else if (mu > 0.999999999) {
		i0 += 1.0;
		mu = 0.0;
	}
	if (mu > 0.0) {
		h = (Band_OfsH + (b * 128.0));
		if (!same (mu, m (Band_OfsMu + b))) {
			ofs_taps (h, mu);
			m (Band_OfsMu + b) = mu;
		}
		P = (OFS_W - i0);
		acc = 0.0;
		k = 0.0;
		for (int t_119 = times (MSD_NT); t_119 > 0; --t_119) {
			acc += (m (h + k) * m (buf + band ((P - k), (OFS_N - 1.0))));
			k += 1.0;
		}
		return acc;
	}
	return m (buf + band (((OFS_W - i0) - MSD_C), (OFS_N - 1.0)));
}

// One sample of a band's Character and offset, after its filter, in its placement
// Cincel 1.1: the taps for a fraction mu into h (as msd_taps), and a read d samples behind the MSD_C
// centre of band b's ring buf (whole samples exact, the fraction through the taps)
double ofs_taps (double h, double mu)
{
	double k = 0, t = 0, sP = 0, sg = 0, acc = 0;
	memset (h, 0.0, MSD_NT);
	if (mu <= 0.0) {
		return m (h + MSD_C) = 1.0;
	}
	sP = (sin ((3.141592653589793 * mu)) / 3.141592653589793);
	sg = (yes (mod (MSD_C, 2.0)) ? 1.0 : (-1.0));
	acc = 0.0;
	k = 0.0;
	for (int t_120 = times (MSD_NT); t_120 > 0; --t_120) {
		t = ((k - MSD_C) - mu);
		m (h + k) = ((sg * (sP / t)) * msd_win (t));
		acc += m (h + k);
		sg = (-sg);
		k += 1.0;
	}
	k = 0.0;
	for (int t_121 = times (MSD_NT); t_121 > 0; --t_121) {
		m (h + k) /= acc;
		k += 1.0;
	}
	return 0;
}

double msd_win (double t)
{
	double u = 0, i = 0;
	u = ((fabs (t) * MSD_IHALF) * MSD_WN);
	i = floor (u);
	if (i >= MSD_WN) {
		return 0.0;
	}
	return m (MSD_WT + i) + ((u - i) * (m (MSD_WT + (i + 1.0)) - m (MSD_WT + i)));
}

/*
 * One sample through the engine: l and r in, lp_ol and lp_or out (LP_LAT samples late). scl, scr feed
 * the sidechain ring. Returns 1 when a frame is due.
 */
double lp_tick (double l, double r, double scl, double scr)
{
	m (LP_INL + LP_POS) = l;
	m (LP_INR + LP_POS) = r;
	if (yes (LP_WANT_SC)) {
		m (LP_SCL + LP_POS) = scl;
		m (LP_SCR + LP_POS) = scr;
	}
	if (({ double t_122 = (LP_POS += 1.0); (t_122 >= LP_L); })) {
		LP_POS = 0.0;
	}
	lp_ol = m (LP_OUTL + LP_OPOS);
	lp_or = m (LP_OUTR + LP_OPOS);
	m (LP_OUTL + LP_OPOS) = 0.0;
	m (LP_OUTR + LP_OPOS) = 0.0;
	if (({ double t_123 = (LP_OPOS += 1.0); (t_123 >= LP_N); })) {
		LP_OPOS = 0.0;
	}
	if (({ double t_124 = (LP_HOPC += 1.0); (t_124 >= LP_H); })) {
		LP_HOPC = 0.0;
		return 1.0;
	}
	return 0.0;
}

/*
 * One frame, in two halves so the main file can work out spectral gains in between: lp_frame_in
 * transforms the windowed input (and measures the detector levels when asked); lp_frame_out applies the
 * filter and overlap-adds the result.
 */
double lp_frame_in ()
{
	double i = 0, P = 0, b = 0;
	b = LP_FBUF;
	i = 0.0;
	P = LP_POS;
	for (int t_125 = times (LP_L); t_125 > 0; --t_125) {
		m (b + (2.0 * i)) = (m (LP_INL + P) * m (LP_WIN + i));
		m (b + ((2.0 * i) + 1.0)) = (m (LP_INR + P) * m (LP_WIN + i));
		if (({ double t_126 = (P += 1.0); (t_126 >= LP_L); })) {
			P = 0.0;
		}
		i += 1.0;
	}
	memset ((b + (2.0 * LP_L)), 0.0, (2.0 * LP_L));
	fft (b, LP_N);
	fft_permute (b, LP_N);
	if (yes (LP_WANT_LEVELS)) {
		lp_levels (b, LP_LV);
		if (yes (LP_WANT_SC)) {
			i = 0.0;
			P = LP_POS;
			for (int t_127 = times (LP_L); t_127 > 0; --t_127) {
				m (LP_SCBUF + (2.0 * i)) = (m (LP_SCL + P) * m (LP_WIN + i));
				m (LP_SCBUF + ((2.0 * i) + 1.0)) = (m (LP_SCR + P) * m (LP_WIN + i));
				if (({ double t_128 = (P += 1.0); (t_128 >= LP_L); })) {
					P = 0.0;
				}
				i += 1.0;
			}
			memset ((LP_SCBUF + (2.0 * LP_L)), 0.0, (2.0 * LP_L));
			fft (LP_SCBUF, LP_N);
			fft_permute (LP_SCBUF, LP_N);
			return lp_levels (LP_SCBUF, LP_SLV);
		}
		return 0;
	}
	return 0;
}

/*
 * Per-bin levels of a transformed frame (packed left + i right), in dB, into four rows from out (left,
 * right, mid, side; LP_ROWL apart)
 */
double lp_levels (double buf, double out)
{
	double k = 0, j = 0, zr = 0, zi = 0, wr = 0, wi = 0, lr = 0, li = 0, rr = 0, ri = 0, sC = 0, o1 = 0, o2 = 0, o3 = 0;
	sC = (16.0 / (LP_L * LP_L));
	o1 = (out + LP_ROWL);
	o2 = (o1 + LP_ROWL);
	o3 = (o2 + LP_ROWL);
	k = 0.0;
	for (int t_129 = times (LP_NB); t_129 > 0; --t_129) {
		j = (same (k, 0.0) ? 0.0 : (LP_N - k));
		zr = m (buf + (2.0 * k));
		zi = m (buf + ((2.0 * k) + 1.0));
		wr = m (buf + (2.0 * j));
		wi = m (buf + ((2.0 * j) + 1.0));
		lr = ((zr + wr) * 0.5);
		li = ((zi - wi) * 0.5);
		rr = ((zi + wi) * 0.5);
		ri = ((wr - zr) * 0.5);
		m (out + k) = (10.0 * log10 (((((lr * lr) + (li * li)) * sC) + 1e-20)));
		m (o1 + k) = (10.0 * log10 (((((rr * rr) + (ri * ri)) * sC) + 1e-20)));
		m (o2 + k) = (10.0 * log10 ((((square (((lr + rr) * 0.5)) + square (((li + ri) * 0.5))) * sC) + 1e-20)));
		m (o3 + k) = (10.0 * log10 ((((square (((lr - rr) * 0.5)) + square (((li - ri) * 0.5))) * sC) + 1e-20)));
		k += 1.0;
	}
	return 0;
}

/*
 * Once per frame, before the filter is applied: dynamic bands follow their gain, spectral bands work
 * out theirs, and the filter is designed again when anything moved
 */
double lp_frame_dynamics ()
{
	double b = 0, g = 0, changed = 0;
	changed = 0.0;
	b = 0.0;
	for (int t_130 = times (NUM_BANDS); t_130 > 0; --t_130) {
		if (yes (m (LP_Band + b)) && yes (m (LP_DynB + b))) {
			if (yes (m (LP_Spec + b))) {
				lp_spectral (b);
				changed = 1.0;
			} else {
				g = lp_band_gain (b);
				if (fabs ((g - m (LP_LastG + b))) > 0.05) {
					lp_fill_band (b, g);
					changed = 1.0;
				}
			}
		}
		b += 1.0;
	}
	if (yes (changed)) {
		lp_build ();
		nat_apply ();
		return lp_design_full ();
	}
	return 0;
}

/*
 * Spectral dynamics for band b, once per frame: the gain change each bin wants from its own level
 * (soft knee, ratio, range), spread over neighbouring bins by the density, then attack and release per
 * bin. Leaves the change in dB (before the band's shape) in its LP_SPG row.
 */
double lp_spectral (double b)
{
	double g = 0, lv = 0, sh = 0, sP = 0, k = 0, thr = 0, ratio = 0, range = 0, over = 0, y = 0, want = 0, tilt = 0, f = 0, df = 0, dens = 0, wo = 0, a = 0, v = 0, hop_ms = 0, atk = 0, rel = 0, att_ms = 0, rel_ms = 0, worst = 0, lvl = 0, lmax = 0, i0 = 0, resm = 0, RL = 0, acc = 0, lo = 0, hi = 0, skw = 0, den = 0, atr = 0, rlr = 0, key = 0;
	df = (srate / LP_N);
	g = m (Band_Group + b);
	lv = ((m (Band_Dyn_Source + b) > 0.0) ? LP_SLV : LP_LV);
	sh = (LP_BSHAPE + (b * LP_ROW));
	sP = (LP_SPG + (b * LP_ROW));
	thr = (yes (m (Band_Dyn_AutoThr + b)) ? (m (Band_Dyn_AutoLvl + b) + DYN_AUTO_OFS) : m (Band_Dyn_Thresh + b));
	ratio = most (m (Band_Dyn_Ratio + b), 1.0);
	range = m (Band_Dynamic_Range + b);
	tilt = m (Band_SpecTilt + b);
	resm = m (Band_SpecMode + b);
	if (yes (resm)) {
		RL = (((thr - DYN_THRESH_MIN) / (-DYN_THRESH_MIN)) * 24.0);
		acc = 0.0;
		m (LP_RPS + 0.0) = 0.0;
		k = 0.0;
		for (int t_131 = times (LP_NB); t_131 > 0; --t_131) {
			lvl = (same (g, 0.0) ? most (m (lv + k), m (lv + (LP_ROWL + k))) : (same (g, 1.0) ? m (lv + ((2.0 * LP_ROWL) + k)) : (same (g, 2.0) ? m (lv + ((3.0 * LP_ROWL) + k)) : (same (g, 3.0) ? m (lv + k) : m (lv + (LP_ROWL + k))))));
			acc += power (10.0, (most (lvl, (-200.0)) / 10.0));
			m (LP_RPS + (k + 1.0)) = acc;
			k += 1.0;
		}
	}
	if (!same (LP_TLT_N, LP_N)) {
		LP_TLT_N = LP_N;
		k = 0.0;
		for (int t_132 = times (LP_NB); t_132 > 0; --t_132) {
			m (LP_TLT + k) = (3.0 * (log ((most ((k * df), 20.0) / 1000.0)) / log (2.0)));
			k += 1.0;
		}
	}
	lmax = (-150.0);
	k = 0.0;
	for (int t_133 = times (LP_NB); t_133 > 0; --t_133) {
		if (m (sh + k) > 0.02) {
			lvl = (same (g, 0.0) ? most (m (lv + k), m (lv + (LP_ROWL + k))) : (same (g, 1.0) ? m (lv + ((2.0 * LP_ROWL) + k)) : (same (g, 2.0) ? m (lv + ((3.0 * LP_ROWL) + k)) : (same (g, 3.0) ? m (lv + k) : m (lv + (LP_ROWL + k))))));
			if (yes (tilt) && !yes (resm)) {
				lvl += m (LP_TLT + k);
			}
			if (m (sh + k) > 0.5) {
				lmax = most (lmax, lvl);
			}
			if (yes (resm)) {
				lo = most (floor ((k * 0.7071)), 1.0);
				hi = least (most (ceil ((k * 1.4142)), (k + 8.0)), (LP_NB - 1.0));
				acc = ((m (LP_RPS + (hi + 1.0)) - m (LP_RPS + lo)) - (m (LP_RPS + least ((k + 3.0), (hi + 1.0))) - m (LP_RPS + most ((k - 2.0), lo))));
				over = ((lvl - (10.0 * log10 (((acc / most (((hi - lo) + (1.0 - (least ((k + 3.0), (hi + 1.0)) - most ((k - 2.0), lo)))), 1.0)) + 1e-20)))) - RL);
			} else {
				over = (lvl - thr);
			}
			y = ((over <= ((-DYN_KNEE) * 0.5)) ? 0.0 : ((over >= (DYN_KNEE * 0.5)) ? over : (square ((over + (DYN_KNEE * 0.5))) / (2.0 * DYN_KNEE))));
			y *= (1.0 - (1.0 / ratio));
			want = ((range < 0.0) ? (-least (y, (-range))) : least (y, range));
		} else {
			want = 0.0;
		}
		m (LP_TMP + k) = want;
		k += 1.0;
	}
	m (Band_Spec_Level + b) = lmax;
	dens = least (most (m (Band_SpecDensity + b), 0.0), 100.0);
	wo = power (2.0, (((-dens) / 100.0) * 4.585));
	i0 = 2.0;
	den = (LP_DEN + (b * LP_ROW));
	key = (wo + (LP_N * 1000.0));
	if (!same (m (LP_KEYS + (2.0 * b)), key)) {
		m (LP_KEYS + (2.0 * b)) = key;
		k = i0;
		for (int t_134 = times ((LP_NB - i0)); t_134 > 0; --t_134) {
			m (den + k) = exp ((((-(log (((k + 1.0) / k)) / log (2.0))) / wo) * 3.0));
			k += 1.0;
		}
	}
	v = 0.0;
	k = i0;
	for (int t_135 = times ((LP_NB - i0)); t_135 > 0; --t_135) {
		a = m (den + k);
		v = ((range < 0.0) ? least (m (LP_TMP + k), (v * a)) : most (m (LP_TMP + k), (v * a)));
		m (LP_TMP + k) = v;
		k += 1.0;
	}
	v = 0.0;
	k = (LP_NB - 1.0);
	for (int t_136 = times ((LP_NB - i0)); t_136 > 0; --t_136) {
		a = m (den + k);
		v = ((range < 0.0) ? least (m (LP_TMP + k), (v * a)) : most (m (LP_TMP + k), (v * a)));
		m (LP_TMP + k) = v;
		k -= 1.0;
	}
	hop_ms = (1000.0 * (LP_H / srate));
	att_ms = (yes (m (Band_Dyn_Auto + b)) ? 5.0 : m (Band_Dyn_Attack + b));
	rel_ms = (yes (m (Band_Dyn_Auto + b)) ? 120.0 : m (Band_Dyn_Release + b));
	atk = (1.0 - exp (((-hop_ms) / most (att_ms, 0.1))));
	rel = (1.0 - exp (((-hop_ms) / most (rel_ms, 1.0))));
	skw = m (Band_SpecSkew + b);
	if (yes (skw) && !same (LP_SK_N, LP_N)) {
		LP_SK_N = LP_N;
		k = 0.0;
		for (int t_137 = times (LP_NB); t_137 > 0; --t_137) {
			f = least (most ((k * df), 20.0), 20000.0);
			m (LP_SKA + k) = power ((1000.0 / f), 0.25);
			m (LP_SKR + k) = power ((1000.0 / f), 0.15);
			k += 1.0;
		}
	}
	atr = (LP_ATR + (b * LP_ROW));
	rlr = (LP_RLR + (b * LP_ROW));
	key = ((((att_ms + (rel_ms * 1000.7)) + (LP_N * 0.37)) + (hop_ms * 3.1)) + (skw * 0.5));
	if (yes (skw) && !same (m (LP_KEYS + ((2.0 * b) + 1.0)), key)) {
		m (LP_KEYS + ((2.0 * b) + 1.0)) = key;
		k = 0.0;
		for (int t_138 = times (LP_NB); t_138 > 0; --t_138) {
			m (atr + k) = (1.0 - exp (((-hop_ms) / most ((att_ms * m (LP_SKA + k)), 0.1))));
			m (rlr + k) = (1.0 - exp (((-hop_ms) / most ((rel_ms * m (LP_SKR + k)), 1.0))));
			k += 1.0;
		}
	}
	worst = 0.0;
	k = 0.0;
	for (int t_139 = times (LP_NB); t_139 > 0; --t_139) {
		want = m (LP_TMP + k);
		v = m (sP + k);
		if (yes (skw)) {
			v += (((fabs (want) > fabs (v)) ? m (atr + k) : m (rlr + k)) * (want - v));
		} else {
			v += (((fabs (want) > fabs (v)) ? atk : rel) * (want - v));
		}
		m (sP + k) = v;
		if (fabs ((v * m (sh + k))) > fabs (worst)) {
			worst = (v * m (sh + k));
		}
		k += 1.0;
	}
	return m (Band_Dyn_Gain + b) = worst;
}

double lp_frame_out ()
{
	double k = 0, j = 0, i = 0, b = 0, zr = 0, zi = 0, wr = 0, wi = 0, xlr = 0, xli = 0, xrr = 0, xri = 0, h = 0, ylr = 0, yli = 0, yrr = 0, yri = 0, u = 0;
	b = LP_FBUF;
	k = 0.0;
	for (int t_140 = times (LP_NB); t_140 > 0; --t_140) {
		j = (same (k, 0.0) ? 0.0 : (LP_N - k));
		zr = m (b + (2.0 * k));
		zi = m (b + ((2.0 * k) + 1.0));
		wr = m (b + (2.0 * j));
		wi = m (b + ((2.0 * j) + 1.0));
		xlr = ((zr + wr) * 0.5);
		xli = ((zi - wi) * 0.5);
		xrr = ((zi + wi) * 0.5);
		xri = ((wr - zr) * 0.5);
		h = (2.0 * k);
		ylr = ((m (LP_H11 + h) * xlr) - (m (LP_H11 + (h + 1.0)) * xli));
		yli = ((m (LP_H11 + h) * xli) + (m (LP_H11 + (h + 1.0)) * xlr));
		yrr = ((m (LP_H22 + h) * xrr) - (m (LP_H22 + (h + 1.0)) * xri));
		yri = ((m (LP_H22 + h) * xri) + (m (LP_H22 + (h + 1.0)) * xrr));
		if (yes (LP_HCROSS)) {
			ylr += ((m (LP_H12 + h) * xrr) - (m (LP_H12 + (h + 1.0)) * xri));
			yli += ((m (LP_H12 + h) * xri) + (m (LP_H12 + (h + 1.0)) * xrr));
			yrr += ((m (LP_H21 + h) * xlr) - (m (LP_H21 + (h + 1.0)) * xli));
			yri += ((m (LP_H21 + h) * xli) + (m (LP_H21 + (h + 1.0)) * xlr));
		}
		m (b + (2.0 * k)) = (ylr - yri);
		m (b + ((2.0 * k) + 1.0)) = (yli + yrr);
		if ((k > 0.0) && (k < LP_L)) {
			m (b + (2.0 * j)) = (ylr + yri);
			m (b + ((2.0 * j) + 1.0)) = (yrr - yli);
		}
		k += 1.0;
	}
	fft_ipermute (b, LP_N);
	ifft (b, LP_N);
	u = LP_OPOS;
	i = 0.0;
	for (int t_141 = times (LP_N); t_141 > 0; --t_141) {
		m (LP_OUTL + u) += m (b + (2.0 * i));
		m (LP_OUTR + u) += m (b + ((2.0 * i) + 1.0));
		if (({ double t_142 = (u += 1.0); (t_142 >= LP_N); })) {
			u = 0.0;
		}
		i += 1.0;
	}
	return 0;
}

/*
 * Delay a pair by the engine's latency (for what bypasses it): returns in lp_dl, lp_dr
 */
double lp_delay (double l, double r)
{
	double P = 0, n = 0;
	n = LP_LAT;
	P = (LP_DLY + (2.0 * LP_DPOS));
	lp_dl = m (P + 0.0);
	lp_dr = m (P + 1.0);
	m (P + 0.0) = l;
	m (P + 1.0) = r;
	if (({ double t_143 = (LP_DPOS += 1.0); (t_143 >= n); })) {
		return LP_DPOS = 0.0;
	}
	return 0;
}

template <class S> double chr_aa (S& self, double x)
{
	double D = 0, r = 0, lin = 0;
	if (yes (ADAA_On) && same (OS_Q, 0.0)) {
		D = (x - self.x1);
		r = ((fabs (D) > 1e-05) ? ((chr_G (x) - chr_G (self.x1)) / D) : (chr_curve ((0.5 * (x + self.x1))) - (0.5 * (x + self.x1))));
		lin = ((0.3333333333333333 * x) + (self.ax1 - (0.3333333333333333 * self.ay1)));
		self.ax1 = x;
		self.ay1 = lin;
		self.x1 = x;
		return lin + r;
	}
	return chr_curve (x);
}

/*
 * ReEQ3 3.8 antiderivative anti-aliasing (ADAA, first order) of Character: the curve's departure from a
 * straight line, g(x) = curve(x) - x, through the difference quotient of its antiderivative
 * G(x) = k (log cosh(d (x + b)) / d - t x) - x^2 / 2; the straight part through a half-sample all-pass
 * so both stay lined up (quiet material is untouched). One instance per channel and rate.
 */
double chr_G (double x)
{
	double y = 0, ay = 0;
	y = (chr_d * (x + chr_b));
	ay = fabs (y);
	return (chr_k * (((ay + (log ((1.0 + exp (((-2.0) * ay)))) - 0.6931471805599453)) / chr_d) - (chr_t * x))) - ((0.5 * x) * x);
}

double chr_curve (double x)
{
	return (tanh_ ((chr_d * (x + chr_b))) - chr_t) * chr_k;
}

// Up: one sample in, two out (y0 then y1)
template <class S> double os_up (S& self, double x)
{
	double i = 0, j = 0, a = 0, h = 0;
	self.P = (same (self.P, 0.0) ? (self.len - 1.0) : (self.P - 1.0));
	{ double& t_144 = m (self.ha + self.P); t_144 = (m (self.ha + (self.P + self.len)) = x); };
	h = (self.ha + self.P);
	a = 0.0;
	i = 0.0;
	j = (self.nz - 1.0);
	for (int t_145 = times (self.nh); t_145 > 0; --t_145) {
		a += (m (self.fe + i) * (m (h + i) + m (h + j)));
		i += 1.0;
		j -= 1.0;
	}
	if (yes (self.par)) {
		self.y0_ = a;
		return self.y1_ = m (h + self.dly);
	}
	self.y0_ = m (h + self.dly);
	return self.y1_ = a;
}

// Down: two samples in (older a, newer b), one out
template <class S> double os_down (S& self, double a, double b)
{
	double i = 0, j = 0, o = 0, h = 0;
	self.P = (same (self.P, 0.0) ? (self.len - 1.0) : (self.P - 1.0));
	{ double& t_146 = m (self.ha + self.P); t_146 = (m (self.ha + (self.P + self.len)) = a); };
	{ double& t_147 = m (self.hb + self.P); t_147 = (m (self.hb + (self.P + self.len)) = b); };
	o = 0.0;
	i = 0.0;
	j = (self.nz - 1.0);
	if (yes (self.par)) {
		h = (self.ha + self.P);
		for (int t_148 = times (self.nh); t_148 > 0; --t_148) {
			o += (m (self.fe + i) * (m (h + i) + m (h + j)));
			i += 1.0;
			j -= 1.0;
		}
		return 0.5 * (o + m (self.hb + (self.P + ((self.c + 1.0) / 2.0))));
	}
	h = ((self.hb + self.P) + 1.0);
	for (int t_149 = times (self.nh); t_149 > 0; --t_149) {
		o += (m (self.fe + i) * (m (h + i) + m (h + j)));
		i += 1.0;
		j -= 1.0;
	}
	return 0.5 * (o + m (self.ha + (self.P + (self.c / 2.0))));
}

template <class S> double frac_tick (S& self, double x)
{
	double y = 0;
	y = ((self.a * x) + (self.x1 - (self.a * self.y1_)));
	self.x1 = x;
	self.y1_ = y;
	return y;
}

// One sample of l, r into MSD_OL, MSD_OR
double msd_tick (double l, double r)
{
	double m_ = 0, sD = 0, tg = 0, dd = 0, i0 = 0, mu = 0, buf = 0, P = 0, acc = 0, k = 0, b0 = 0;
	m_ = ((l + r) * 0.5);
	sD = ((l - r) * 0.5);
	m (MSD_BM + MSD_W) = m_;
	m (MSD_BS + MSD_W) = sD;
	tg = msd_target ();
	if (fabs ((tg - MSD_D)) < 1e-06) {
		MSD_D = tg;
	} else {
		MSD_D += (OFS_K * (tg - MSD_D));
	}
	dd = least (fabs (MSD_D), ((MSD_RN - MSD_NT) - 2.0));
	i0 = floor (dd);
	mu = (dd - i0);
	if (mu < 1e-09) {
		mu = 0.0;
	} else if (mu > 0.999999999) {
		i0 += 1.0;
		mu = 0.0;
	}
	b0 = band ((MSD_W - MSD_C), (MSD_RN - 1.0));
	buf = ((MSD_D > 0.0) ? MSD_BS : MSD_BM);
	if (mu > 0.0) {
		if (!same (mu, MSD_Mu)) {
			msd_taps (mu);
		}
		P = (MSD_W - i0);
		acc = 0.0;
		k = 0.0;
		for (int t_150 = times (MSD_NT); t_150 > 0; --t_150) {
			acc += (m (MSD_H + k) * m (buf + band ((P - k), (MSD_RN - 1.0))));
			k += 1.0;
		}
	} else {
		acc = m (buf + band (((MSD_W - i0) - MSD_C), (MSD_RN - 1.0)));
	}
	if (MSD_D > 0.0) {
		sD = acc;
		m_ = m (MSD_BM + b0);
	} else {
		m_ = acc;
		sD = m (MSD_BS + b0);
	}
	MSD_W = band ((MSD_W + 1.0), (MSD_RN - 1.0));
	MSD_OL = (m_ + sD);
	return MSD_OR = (m_ - sD);
}

// The taps for a fraction mu (0 <= mu < 1): the impulse centred at MSD_C + mu
double msd_taps (double mu)
{
	double k = 0, t = 0, sP = 0, sg = 0, acc = 0;
	memset (MSD_H, 0.0, MSD_NT);
	if (mu <= 0.0) {
		m (MSD_H + MSD_C) = 1.0;
	} else {
		sP = (sin ((3.141592653589793 * mu)) / 3.141592653589793);
		sg = (yes (mod (MSD_C, 2.0)) ? 1.0 : (-1.0));
		acc = 0.0;
		k = 0.0;
		for (int t_151 = times (MSD_NT); t_151 > 0; --t_151) {
			t = ((k - MSD_C) - mu);
			m (MSD_H + k) = ((sg * (sP / t)) * msd_win (t));
			acc += m (MSD_H + k);
			sg = (-sg);
			k += 1.0;
		}
		k = 0.0;
		for (int t_152 = times (MSD_NT); t_152 > 0; --t_152) {
			m (MSD_H + k) /= acc;
			k += 1.0;
		}
	}
	return MSD_Mu = mu;
}

template <class S> double mx_step (S& self)
{
	if (same ((self.n -= 1.0), 0.0)) {
		self.v0 = self.t0;
		self.v1 = self.t1;
		self.v2 = self.t2;
		return self.v3 = self.t3;
	}
	self.v0 += self.d0;
	self.v1 += self.d1;
	self.v2 += self.d2;
	return self.v3 += self.d3;
}

/*
 * Put sample in spectrum buffer 0
 */
double spectrum_sample0 (double s)
{
	m (spectrum.pos0) = s;
	spectrum.pos0 += 1.0;
	if (spectrum.pos0 >= spectrum.end0) {
		return spectrum.pos0 = spectrum.samples0;
	}
	return 0;
}

/*
 * Put sample in spectrum buffer 1
 */
double spectrum_sample1 (double s)
{
	m (spectrum.pos1) = s;
	spectrum.pos1 += 1.0;
	if (spectrum.pos1 >= spectrum.end1) {
		return spectrum.pos1 = spectrum.samples1;
	}
	return 0;
}

/*
 * Put sample in spectrum buffer 4
 */
double spectrum_sample4 (double s)
{
	m (spectrum.pos4) = s;
	spectrum.pos4 += 1.0;
	if (spectrum.pos4 >= spectrum.end4) {
		return spectrum.pos4 = spectrum.samples4;
	}
	return 0;
}

/*
 * Put sample in spectrum buffer 5
 */
double spectrum_sample5 (double s)
{
	m (spectrum.pos5) = s;
	spectrum.pos5 += 1.0;
	if (spectrum.pos5 >= spectrum.end5) {
		return spectrum.pos5 = spectrum.samples5;
	}
	return 0;
}

// ReEQ3: one sample of the output transformer (channel ch), at whatever rate it runs; the Neve's make-up
// follows the two channels together, updated on the right channel's sample
double tx_os (double x, double ch)
{
	double y = 0;
	if (same (Tx_Live, 1.0)) {
		y = (same (ch, 0.0) ? tx_tick (tx0, x, Tx_DriveGain) : tx_tick (tx1, x, Tx_DriveGain));
	} else {
		y = (same (ch, 0.0) ? ne_tick (ne0, x, Tx_DriveGain) : ne_tick (ne1, x, Tx_DriveGain));
		if (same (ch, 1.0)) {
			ne_makeup (nemk, (ne0.pu + ne1.pu), (ne0.pc + ne1.pc));
		}
		y *= nemk.gm_;
	}
	return y;
}

/*
 * One sample of one channel (its state in the instance): x in, the transformed sample out, at the same
 * level. g is the drive as a gain. ReEQ3 3.9: Newton stops as soon as its step is below 1e-12 of the knee
 * flux (one or two steps for most samples; at most three, as before).
 */
template <class S> double tx_tick (S& self, double x, double g)
{
	double vs = 0, base = 0, l = 0, f = 0, fp = 0, va = 0, y = 0, n = 0, dl = 0, ht = 0;
	vs = ((x * TX_VFS) * g);
	ht = (TX_T * (0.5 / TX_G));
	base = (self.lam + ((TX_T * 0.5) * self.vp));
	l = (self.lam + (TX_T * self.vp));
	n = 0.0;
	for (int t_153 = LOOPS; t_153 > 0; --t_153) {
		tx_idi (l);
		f = ((l - base) - (ht * ((vs / TX_R1) - TXI)));
		fp = (1.0 + (ht * TXD));
		dl = (f / fp);
		l -= dl;
		n += 1.0;
		if (!((n < 3.0) && (fabs (dl) > (TX_LK * 1e-12)))) { break; }
	}
	self.lam = l;
	TXI += (TXD * (-dl));
	va = (((vs / TX_R1) - TXI) / TX_G);
	self.vp = va;
	va *= (TX_NORM / (TX_VFS * g));
	y = (((TX_B0 * va) + (TX_B1 * self.x1)) + (((TX_B2 * self.x2) - (TX_A1 * self.y1_)) - (TX_A2 * self.y2)));
	self.x2 = self.x1;
	self.x1 = va;
	self.y2 = self.y1_;
	self.y1_ = y;
	return y;
}

// ReEQ3 3.9: the current and its slope together (they share the powers), a^3.5 as a^3 sqrt(a) rather
// than a pow, for the solver below
double tx_idi (double l)
{
	double a = 0, s = 0, ap = 0, Q = 0;
	a = (fabs (l) / TX_LK);
	ap = (((a * a) * a) * sqrt (a));
	Q = (l / TX_LS);
	s = (1.0 - (Q * Q));
	if (s > 0.02) {
		TXI = ((l / TX_L0) * ((1.0 + ap) / s));
		return TXD = (((1.0 + ((1.0 + TX_P) * ap)) / (TX_L0 * s)) + ((l * ((1.0 + ap) / TX_L0)) * ((2.0 * (l / (TX_LS * TX_LS))) / (s * s))));
	}
	TXI = ((l / TX_L0) * ((1.0 + ap) / 0.02));
	return TXD = ((1.0 + ((1.0 + TX_P) * ap)) / (TX_L0 * 0.02));
}

template <class S> double ne_tick (S& self, double x, double g)
{
	double vs = 0, base = 0, l = 0, f = 0, fp = 0, va = 0, y = 0, n = 0, dl = 0, ht = 0;
	vs = ((x * TX_VFS) * (g / NE_N));
	self.pu = (vs * vs);
	vs = ((yes (ADAA_On) && same (OS_Q, 0.0)) ? ne_amp_aa (self.aa, vs) : ne_amp_t (vs));
	self.pc = (vs * vs);
	self.hy = (NE_HP * (self.hy + (vs - self.hx)));
	self.hx = vs;
	vs = self.hy;
	ht = (NE_T * (0.5 / NE_G));
	base = (self.lam + ((NE_T * 0.5) * self.vp));
	l = (self.lam + (NE_T * self.vp));
	n = 0.0;
	for (int t_154 = LOOPS; t_154 > 0; --t_154) {
		ne_idi ((l + NE_L0B));
		f = ((l - base) - (ht * ((vs / NE_R1) - (NEI - NE_IDC))));
		fp = (1.0 + (ht * NED));
		dl = (f / fp);
		l -= dl;
		n += 1.0;
		if (!((n < 3.0) && (fabs (dl) > (NE_LK * 1e-12)))) { break; }
	}
	self.lam = l;
	NEI += (NED * (-dl));
	va = (((vs / NE_R1) - (NEI - NE_IDC)) / NE_G);
	self.vp = va;
	va *= (NE_NORM * (NE_N / (TX_VFS * g)));
	y = (((NE_B0 * va) + (NE_B1 * self.x1)) + (((NE_B2 * self.x2) - (NE_A1 * self.y1_)) - (NE_A2 * self.y2)));
	self.x2 = self.x1;
	self.x1 = va;
	self.y2 = self.y1_;
	self.y1_ = y;
	return y;
}

template <class S> double ne_amp_aa (S& self, double v)
{
	double D = 0, r = 0, lin = 0;
	D = (v - self.v1);
	r = ((fabs (D) > 0.0001) ? ((ne_G (v) - ne_G (self.v1)) / D) : (ne_amp_t ((0.5 * (v + self.v1))) - ((NE_AAK * 0.5) * (v + self.v1))));
	lin = ((0.3333333333333333 * v) + (self.ax1 - (0.3333333333333333 * self.ay1)));
	self.ax1 = v;
	self.ay1 = lin;
	self.v1 = v;
	return (NE_AAK * lin) + r;
}

double ne_G (double v)
{
	double u = 0, i = 0, t = 0, t2 = 0, t3 = 0, f0 = 0, f1 = 0, g0 = 0, g1 = 0, va = 0, vb = 0, aa = 0, ab = 0;
	u = ((v + NE_AAV) / NE_AAH);
	if (u < 0.0) {
		vb = (-NE_AAV);
		ab = ne_amp (vb);
		return m (NE_AAF + 0.0) + ((ab * (v - vb)) - ((0.5 * NE_AAK) * ((v * v) - (vb * vb))));
	}
	if (u >= (NE_AAN - 1.0)) {
		va = NE_AAV;
		aa = ne_amp (va);
		return m (NE_AAF + (NE_AAN - 1.0)) + ((aa * (v - va)) - ((0.5 * NE_AAK) * ((v * v) - (va * va))));
	}
	i = floor (u);
	t = (u - i);
	t2 = (t * t);
	t3 = (t2 * t);
	f0 = m (NE_AAF + i);
	f1 = m (NE_AAF + (i + 1.0));
	g0 = (m (NE_AAG + i) * NE_AAH);
	g1 = (m (NE_AAG + (i + 1.0)) * NE_AAH);
	return ((((((2.0 * t3) - (3.0 * t2)) + 1.0) * f0) + (((t3 - (2.0 * t2)) + t) * g0)) + ((((-2.0) * t3) + (3.0 * t2)) * f1)) + ((t3 - t2) * g1);
}

// ReEQ3 3.9: the BA283 stage as a table (32768 points over +-NE_AAV volts, linear between them; the
// error is below -110 dB of the signal), instead of two pows a sample
double ne_amp_t (double v)
{
	double u = 0, i = 0;
	u = ((v + NE_AAV) * NE_ATI);
	if (u <= 0.0) {
		return ne_amp (v);
	}
	if (u >= (NE_ATN - 1.0)) {
		return ne_amp (v);
	}
	i = floor (u);
	return m (NE_AT + i) + ((u - i) * (m (NE_AT + (i + 1.0)) - m (NE_AT + i)));
}

// ReEQ3 3.9: the same for the LO1166's core (power 6: multiplications)
double ne_idi (double l)
{
	double a = 0, s = 0, a2 = 0, ap = 0, Q = 0;
	a = (fabs (l) / NE_LK);
	a2 = (a * a);
	ap = ((a2 * a2) * a2);
	Q = (l / NE_LS);
	s = (1.0 - (Q * Q));
	if (s > 0.02) {
		NEI = ((l / NE_L0) * ((1.0 + ap) / s));
		return NED = (((1.0 + ((1.0 + NE_P) * ap)) / (NE_L0 * s)) + ((l * ((1.0 + ap) / NE_L0)) * ((2.0 * (l / (NE_LS * NE_LS))) / (s * s))));
	}
	NEI = ((l / NE_L0) * ((1.0 + ap) / 0.02));
	return NED = ((1.0 + ((1.0 + NE_P) * ap)) / (NE_L0 * 0.02));
}

/*
 * Make-up for the stage's clipping: the drive is taken off again after the transformer, but once the
 * BA283 clips, its ceiling would make the output drop by every dB of drive past it. So the power lost in
 * the clipping (before against after, both channels, about 300 ms) is given back, slowly, as a pushed
 * console channel would be ridden down by hand rather than pulled down by the drive. Below the clip it
 * stays at 0 dB. Call once per sample after both channels' ne_tick.
 */
template <class S> double ne_makeup (S& self, double u, double c)
{
	self.eu += (NE_MK * (u - self.eu));
	self.ec += (NE_MK * (c - self.ec));
	return self.gm_ = ((self.ec > 1e-10) ? least (most (sqrt ((self.eu / self.ec)), 1.0), 31.6) : 1.0);
}

template <class S> double ag_kw (S& self, double x)
{
	double y = 0;
	y = ((self.b0 * x) + self.z1);
	self.z1 = (((self.b1 * x) - (self.a1 * y)) + self.z2);
	self.z2 = ((self.b2 * x) - (self.a2 * y));
	return y;
}

void run_init ()
{
	SMOOTHING_TIME_MS = 30.0;
	RI_MAX_SECTIONS = 20.0;
	s_version = "1.2.2", 0.0;
	gfx_ext_retina = 1.0;
	gfx_ext_flags = bor (gfx_ext_flags, 256.0);
	ext_nodenorm = 1.0;
	ext_noinit = 1.0;
	last_gfx_ext_retina = (-1.0);
	FONT_BASE = 1.0;
	FONT_CAP = 3.0;
	FONT_CAP_B = 4.0;
	FONT_BODY = 5.0;
	FONT_BODY_B = 6.0;
	FONT_EMPH = 7.0;
	FONT_DISPLAY = 8.0;
	FONT_DISPLAY_B = 9.0;
	FONT_NODE = 10.0;
	FONT_SUP = 11.0;
	FONT_LOGO = 12.0;
	FONT_LOGO_B = 13.0;
	FONT_LOGO_SUP = 14.0;
	T_TEXT = 0.0;
	T_TEXT_SECONDARY = 1.0;
	T_TEXT_DIM = 2.0;
	T_TEXT_FAINT = 3.0;
	T_TEXT_DISABLED = 4.0;
	T_BADGE_TEXT = 5.0;
	T_BAR = 6.0;
	T_CONTROL = 7.0;
	T_CONTROL_HOVER = 8.0;
	T_TILE = 9.0;
	T_PANEL = 10.0;
	T_POPOVER = 11.0;
	T_SCRIM = 12.0;
	T_HOVER_WASH = 13.0;
	T_BORDER = 14.0;
	T_BORDER_SUBTLE = 15.0;
	T_BORDER_HOVER = 16.0;
	T_DIAL_FACE = 17.0;
	T_DIAL_FACE_LIT = 18.0;
	T_DIAL_TRACK = 19.0;
	T_DIAL_RIM = 20.0;
	T_DIAL_EDGE = 21.0;
	T_DIAL_POINTER = 22.0;
	T_DIAL_SHADOW = 23.0;
	T_METER_OK = 24.0;
	T_METER_WARN = 25.0;
	T_ACCENT = 26.0;
	T_ACCENT_FILL = 27.0;
	T_ACCENT_BORDER = 28.0;
	T_SELECTED = 29.0;
	T_DANGER = 30.0;
	T_DANGER_FILL = 31.0;
	T_DANGER_BORDER = 32.0;
	T_CLIP = 33.0;
	T_GRAPH_BG = 34.0;
	T_GRAPH_BG_LOW = 35.0;
	T_GRAPH_SHADE = 36.0;
	T_GRID = 37.0;
	T_GRID_DECADE = 38.0;
	T_ZERO_LINE = 39.0;
	T_DB_LABEL = 40.0;
	T_AXIS_LABEL = 41.0;
	T_CURVE = 42.0;
	T_CURVE_MID = 43.0;
	T_CURVE_SIDE = 44.0;
	T_CURVE_LEFT = 45.0;
	T_CURVE_RIGHT = 46.0;
	T_BAND_AREA = 47.0;
	T_HIGHLIGHT = 48.0;
	T_NODE_EDGE = 49.0;
	T_LISTEN = 50.0;
	T_LISTEN_SHADOW = 51.0;
	T_BAND1 = 52.0;
	T_BAND2 = 53.0;
	T_BAND3 = 54.0;
	T_BAND4 = 55.0;
	T_BAND5 = 56.0;
	T_BAND6 = 57.0;
	T_BAND7 = 58.0;
	T_BAND8 = 59.0;
	T_AN_FILL = 60.0;
	T_AN_FILL_2 = 61.0;
	T_AN_LINE = 62.0;
	T_AN_LINE_2 = 63.0;
	T_AN_HEAT_LOW = 64.0;
	T_AN_HEAT_HIGH = 65.0;
	T_AN_HEAT_2 = 66.0;
	T_AN_PRE_EQ = 67.0;
	T_AN_PRE_EQ_2 = 68.0;
	T_AN_GHOST = 69.0;
	T_AN_LISTEN = 70.0;
	T_WORDMARK_RE = 71.0;
	T_WORDMARK_EQ = 72.0;
	PAL_N = 73.0;
	GM_MAGIC = 20261031.0;
	GM_UI_SIZE = 4.0;
	GM_TOKENS = 8.0;
	UI_W_FULL = 620.0;
	UI_H_FULL = 420.0;
	UI_SIZE_INITIAL = 125.0;
	PUB_PTS = 256.0;
	PUB_N = 4096.0;
	PUB_HOP = 2048.0;
	GM_REG = 4096.0;
	GM_SLOTS = 64.0;
	GM_SLOT = 320.0;
	GM_NAME_LEN = 31.0;
	GM_SPEC = 40.0;
	GM_RMT = (GM_REG + (GM_SLOTS * GM_SLOT));
	RM_SLOT = 512.0;
	RM_BANDS = 8.0;
	RM_CURVE = 136.0;
	RM_CMD = 400.0;
	GM_TBX = (GM_RMT + (GM_SLOTS * RM_SLOT));
	HD_PTS = 1024.0;
	HD_NMAX = 16384.0;
	HD_HOP = 1024.0;
	GM_HD = 131072.0;
	HD_SLOT = 1040.0;
	HD_SPEC = 8.0;
	HD_TINY = power (10.0, (-30.0));
	EXT_MAX = 4.0;
	if (!same (init_rate, srate)) {
		init_rate = srate;
		init_memory (MEMORY);
		spectrum_init_memory (spectrum, 0.0);
		spectrum_init ();
		MEMORY.index_ = spectrum_get_memory_index (spectrum);
		BAND_STATE_OFF = 0.0;
		BAND_STATE_DISABLED = 1.0;
		BAND_STATE_ENABLED = 2.0;
		BAND_STATE_INFORM_DISABLE = 3.0;
		NUM_BANDS = 16.0;
		DYN_STEP = 16.0;
		DYN_KNEE = 6.0;
		DYN_AUTO_OFS = 3.0;
		DYN_AUTO_K = (1.0 - exp (((-DYN_STEP) / (2.0 * srate))));
		Dyn_Listen = (-1.0);
		ui_kd = (-1.0);
		ui_sv_id = (ui_sv_click = (-1.0));
		ui_dyn_mb = (-1.0);
		Ghost_Band = (-1.0);
		ui_dial_hx = 1000000.0;
		Band_Update = alloc_memory (MEMORY, NUM_BANDS);
		Band_GfxUpdate = alloc_memory (MEMORY, NUM_BANDS);
		Band_GfxGain = alloc_memory (MEMORY, NUM_BANDS);
		Band_Enabled = alloc_memory (MEMORY, NUM_BANDS);
		Band_Group = alloc_memory (MEMORY, NUM_BANDS);
		Band_Type = alloc_memory (MEMORY, NUM_BANDS);
		Band_Frequency = alloc_memory (MEMORY, NUM_BANDS);
		Band_Gain = alloc_memory (MEMORY, NUM_BANDS);
		Band_Q = alloc_memory (MEMORY, NUM_BANDS);
		Band_Slope = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dynamic_Range = alloc_memory (MEMORY, NUM_BANDS);
		Band_Red = alloc_memory (MEMORY, NUM_BANDS);
		Band_Green = alloc_memory (MEMORY, NUM_BANDS);
		Band_Blue = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_On = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Thresh = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Ratio = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Attack = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Release = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Auto = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Source = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Link = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_DetFreq = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_DetWidth = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Gain = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_Level = alloc_memory (MEMORY, NUM_BANDS);
		Band_GainQ = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_AutoThr = alloc_memory (MEMORY, NUM_BANDS);
		Band_Spectral = alloc_memory (MEMORY, NUM_BANDS);
		Band_SpecDensity = alloc_memory (MEMORY, NUM_BANDS);
		Band_SpecTilt = alloc_memory (MEMORY, NUM_BANDS);
		Band_SpecMode = alloc_memory (MEMORY, NUM_BANDS);
		Band_SpecSkew = alloc_memory (MEMORY, NUM_BANDS);
		Band_Char = alloc_memory (MEMORY, NUM_BANDS);
		Band_Ofs = alloc_memory (MEMORY, NUM_BANDS);
		OFS_N = 8192.0;
		Band_OfsBuf = alloc_memory (MEMORY, (NUM_BANDS * OFS_N));
		MSO_Buf = alloc_memory (MEMORY, OFS_N);
		OFS_W = 0.0;
		Band_OfsM = alloc_memory (MEMORY, (NUM_BANDS * OFS_N));
		Band_OfsS = alloc_memory (MEMORY, (NUM_BANDS * OFS_N));
		Band_OfsL = alloc_memory (MEMORY, (NUM_BANDS * OFS_N));
		Band_OfsR = alloc_memory (MEMORY, (NUM_BANDS * OFS_N));
		Band_OfsH = alloc_memory (MEMORY, (NUM_BANDS * 128.0));
		Band_OfsMu = alloc_memory (MEMORY, NUM_BANDS);
		memset (Band_OfsMu, (-1.0), NUM_BANDS);
		Band_OfsOn = alloc_memory (MEMORY, NUM_BANDS);
		Band_OfsD = alloc_memory (MEMORY, NUM_BANDS);
		OFS_LatTot = 0.0;
		OFS_LSN = 4096.0;
		OFS_LsL = alloc_memory (MEMORY, OFS_LSN);
		OFS_LsR = alloc_memory (MEMORY, OFS_LSN);
		OFS_LsW = 0.0;
		Band_Post = alloc_memory (MEMORY, NUM_BANDS);
		Band_Lin = alloc_memory (MEMORY, NUM_BANDS);
		Band_Brick = alloc_memory (MEMORY, NUM_BANDS);
		Band_Dyn_AutoLvl = alloc_memory (MEMORY, NUM_BANDS);
		if (!yes (dyn_defaults_done)) {
			band_ = 0.0;
			for (int t_155 = times (NUM_BANDS); t_155 > 0; --t_155) {
				band_dyn_defaults (band_);
				band_ += 1.0;
			}
			dyn_defaults_done = 1.0;
		}
		Band_Selected = alloc_memory (MEMORY, NUM_BANDS);
		Band_Drag_OffsetX = alloc_memory (MEMORY, NUM_BANDS);
		Band_Drag_OffsetY = alloc_memory (MEMORY, NUM_BANDS);
		Band_Invert_dB = alloc_memory (MEMORY, NUM_BANDS);
		Band_Selected_States = alloc_memory (MEMORY, NUM_BANDS);
		Pal = alloc_memory (MEMORY, (PAL_N * 4.0));
		pal_defaults ();
		apply_palette ();
		AG_POINTS = 61.0;
		AG_MID_SHARE = 0.8;
		AG_MIN = power (10.0, ((-24.0) / 20.0));
		AG_MAX = power (10.0, (24.0 / 20.0));
		AG_SMOOTH = (1.0 - exp (((-1.0) / (0.03 * srate))));
		ag_kw_shelf (agds0, srate);
		ag_kw_shelf (agds1, srate);
		ag_kw_shelf (agws0, srate);
		ag_kw_shelf (agws1, srate);
		ag_kw_hp (agdh0, srate);
		ag_kw_hp (agdh1, srate);
		ag_kw_hp (agwh0, srate);
		ag_kw_hp (agwh1, srate);
		AG_Ed = (AG_Ew = (AG_En = 0.0));
		AG_SETTLE = 0.12;
		AG_FIRST = 0.1;
		AG_LEN = 4.0;
		AG_GATE = 1e-06;
		AG_Meas = 0.0;
		ag_lgain = (ag_ltarget = power (10.0, (AG_LdB / 20.0)));
		AG_Freq = alloc_memory (MEMORY, AG_POINTS);
		AG_Weight = alloc_memory (MEMORY, AG_POINTS);
		AG_Power = alloc_memory (MEMORY, (NUM_BANDS * AG_POINTS));
		AG_Group = alloc_memory (MEMORY, NUM_BANDS);
		AG_Enabled = alloc_memory (MEMORY, NUM_BANDS);
		Band_AgUpdate = alloc_memory (MEMORY, NUM_BANDS);
		LA_MAX = 8192.0;
		Dyn_LaBuf = alloc_memory (MEMORY, (4.0 * LA_MAX));
		la_len = (-1.0);
		memset (AG_Group, (-1.0), NUM_BANDS);
		memset (Band_AgUpdate, 1.0, NUM_BANDS);
		ag_init_weights ();
		AG_Target = 1.0;
		ag_gain = 1.0;
		band_ = 0.0;
		for (int t_156 = LOOPS; t_156 > 0; --t_156) {
			if (!(band_ < NUM_BANDS)) { break; }
			m (Band_Selected + band_) = 0.0;
			m (Band_Drag_OffsetX + band_) = 0.0;
			m (Band_Drag_OffsetY + band_) = 0.0;
			m (Band_Invert_dB + band_) = 0.0;
			m (Band_Selected_States + band_) = 0.0;
			band_ += 1.0;
		}
		band_selected_circle_last_time = time_precise ();
		band_selected_circle_phase = 0.0;
		band_selected_circle_alpha = 0.8;
		band_init (band1);
		band_init (band2);
		band_init (band3);
		band_init (band4);
		band_init (band5);
		band_init (band6);
		band_init (band7);
		band_init (band8);
		band_init (band9);
		band_init (band10);
		band_init (band11);
		band_init (band12);
		band_init (band13);
		band_init (band14);
		band_init (band15);
		band_init (band16);
		band_init (gfx_band1);
		band_init (gfx_band2);
		band_init (gfx_band3);
		band_init (gfx_band4);
		band_init (gfx_band5);
		band_init (gfx_band6);
		band_init (gfx_band7);
		band_init (gfx_band8);
		band_init (gfx_band9);
		band_init (gfx_band10);
		band_init (gfx_band11);
		band_init (gfx_band12);
		band_init (gfx_band13);
		band_init (gfx_band14);
		band_init (gfx_band15);
		band_init (gfx_band16);
		band_init (dyn_curve);
		ivf_init (ghost_det, srate);
		band_init (ag_band1);
		band_init (ag_band2);
		band_init (ag_band3);
		band_init (ag_band4);
		band_init (ag_band5);
		band_init (ag_band6);
		band_init (ag_band7);
		band_init (ag_band8);
		band_init (ag_band9);
		band_init (ag_band10);
		band_init (ag_band11);
		band_init (ag_band12);
		band_init (ag_band13);
		band_init (ag_band14);
		band_init (ag_band15);
		band_init (ag_band16);
		create_color (color_band0, 231.0, 33.0, 75.0);
		create_color (color_band1, 241.0, 111.0, 50.0);
		create_color (color_band2, 253.0, 199.0, 50.0);
		create_color (color_band3, 126.0, 188.0, 111.0);
		create_color (color_band4, 20.0, 146.0, 104.0);
		create_color (color_band5, 19.0, 124.0, 168.0);
		create_color (color_band6, 48.0, 57.0, 142.0);
		create_color (color_band7, 135.0, 45.0, 138.0);
		create_color (color_band8, 231.0, 33.0, 75.0);
		create_color (color_band9, 241.0, 111.0, 50.0);
		create_color (color_band10, 253.0, 199.0, 50.0);
		create_color (color_band11, 126.0, 188.0, 111.0);
		create_color (color_band12, 20.0, 146.0, 104.0);
		create_color (color_band13, 19.0, 124.0, 168.0);
		create_color (color_band14, 48.0, 57.0, 142.0);
		create_color (color_band15, 135.0, 45.0, 138.0);
		max_freq = 30000.0;
		min_freq = 10.0;
		freq_log_max = log ((max_freq / min_freq));
		SLIDER_FREQ_LOG_MAX = log ((22050.0 / min_freq));
		MAX_Q = 40.0;
		MIN_Q = 0.1;
		Q_LOG_MAX = log ((MAX_Q / MIN_Q));
		BAND_GAIN_MAX = 30.0;
		DYN_THRESH_MIN = (-60.0);
		DYN_RATIO_MAX = 20.0;
		DYN_RANGE_MAX = 24.0;
		DYN_ATK_MIN = 0.1;
		DYN_ATK_MAX = 200.0;
		DYN_REL_MIN = 5.0;
		DYN_REL_MAX = 2000.0;
		FIELD_DB_MIN = (-130.0);
		FIELD_DB_MAX = 30.0;
		SCALE_MAX = 200.0;
		SV_FREQ = 0.0;
		SV_GAIN = 1.0;
		SV_Q = 2.0;
		SV_THRESH = 3.0;
		SV_RATIO = 4.0;
		SV_RANGE = 5.0;
		SV_ATTACK = 6.0;
		SV_RELEASE = 7.0;
		SV_IN = 8.0;
		SV_SCALE = 9.0;
		SV_MID = 10.0;
		SV_SIDE = 11.0;
		SV_OUT = 12.0;
		SV_PAN = 13.0;
		SV_TX = 14.0;
		SV_MIX = 15.0;
		SV_MSD = 16.0;
		SV_MSRM = 17.0;
		SV_MSRS = 18.0;
		SV_MSRF = 19.0;
		DB_EQ_RANGE = 18.0;
		DB_EQ_RANGE_STEPS = 6.0;
		OLD_WIDTH = 0.0;
		button_focus = (-1.0);
		gfx_mode = 1.0;
		gfx_clear = 0.0;
		read_freq = 0.0;
		click_up = 0.0;
		click_time = 0.0;
		selected_node = (-1.0);
		selected_node_group = 0.0;
		node_drag_mode = 0.0;
		node_drag = 0.0;
		node_drag_offx = 0.0;
		node_drag_offy = 0.0;
		node_drag_stablex = 0.0;
		node_drag_stabley = 0.0;
		node_drag_mouse_speed = 6.0;
		node_drag_lock = 0.0;
		gainDb = 1.0;
		gainIn = 1.0;
		gainML = 1.0;
		gainSR = 1.0;
		initialise_gfx = 0.0;
		do_listen = 0.0;
		listen_width = 0.1;
		listen_q = 0.7071;
		listen_group = 0.0;
		listen_gain = db_to_gain (0.0);
		ivf_init (listen_filter, srate);
		listen_node = (-1.0);
		FILTER_PEAK = 0.0;
		FILTER_LOW_CUT = 1.0;
		FILTER_LOW_CUT_BUTTERWORTH = 2.0;
		FILTER_LOW_SHELF = 3.0;
		FILTER_HIGH_SHELF = 4.0;
		FILTER_HIGH_CUT = 5.0;
		FILTER_HIGH_CUT_BUTTERWORTH = 6.0;
		FILTER_NOTCH = 7.0;
		FILTER_BAND_PASS = 8.0;
		FILTER_TILT_SHELF = 9.0;
		FILTER_PULTEC_LOW_SHELF = 10.0;
		FILTER_ALL_PASS = 11.0;
		FILTER_LOW_CUT_ANALOG = 12.0;
		FILTER_HIGH_CUT_ANALOG = 13.0;
		FILTER_FLAT_TILT = 14.0;
		FILTER_PHASE_ROT = 15.0;
		PR_DEG = 6.0;
		FilterTypes = alloc_memory (MEMORY, 16.0);
		m (FilterTypes + 0.0) = 0.0;
		m (FilterTypes + 1.0) = 0.0;
		m (FilterTypes + 2.0) = 0.0;
		m (FilterTypes + 3.0) = 0.0;
		m (FilterTypes + 4.0) = 0.0;
		m (FilterTypes + 5.0) = 0.0;
		m (FilterTypes + 6.0) = 0.0;
		m (FilterTypes + 7.0) = 0.0;
		m (FilterTypes + 8.0) = 0.0;
		m (FilterTypes + 9.0) = 0.0;
		m (FilterTypes + 10.0) = 0.0;
		m (FilterTypes + 11.0) = 0.0;
		m (FilterTypes + 12.0) = 0.0;
		m (FilterTypes + 13.0) = 0.0;
		m (FilterTypes + 14.0) = 0.0;
		m (FilterTypes + 15.0) = 0.0;
		FilterMappingTo = alloc_memory (MEMORY, 16.0);
		m (FilterMappingTo + 0.0) = 0.0;
		m (FilterMappingTo + 1.0) = 1.0;
		m (FilterMappingTo + 2.0) = 2.0;
		m (FilterMappingTo + 3.0) = 12.0;
		m (FilterMappingTo + 4.0) = 3.0;
		m (FilterMappingTo + 5.0) = 4.0;
		m (FilterMappingTo + 6.0) = 5.0;
		m (FilterMappingTo + 7.0) = 6.0;
		m (FilterMappingTo + 8.0) = 13.0;
		m (FilterMappingTo + 9.0) = 7.0;
		m (FilterMappingTo + 10.0) = 8.0;
		m (FilterMappingTo + 11.0) = 9.0;
		m (FilterMappingTo + 12.0) = 10.0;
		m (FilterMappingTo + 13.0) = 11.0;
		m (FilterMappingTo + 14.0) = 14.0;
		m (FilterMappingTo + 15.0) = 15.0;
		FilterMappingFrom = alloc_memory (MEMORY, 16.0);
		m (FilterMappingFrom + 0.0) = 0.0;
		m (FilterMappingFrom + 1.0) = 1.0;
		m (FilterMappingFrom + 2.0) = 2.0;
		m (FilterMappingFrom + 3.0) = 4.0;
		m (FilterMappingFrom + 4.0) = 5.0;
		m (FilterMappingFrom + 5.0) = 6.0;
		m (FilterMappingFrom + 6.0) = 7.0;
		m (FilterMappingFrom + 7.0) = 9.0;
		m (FilterMappingFrom + 8.0) = 10.0;
		m (FilterMappingFrom + 9.0) = 11.0;
		m (FilterMappingFrom + 10.0) = 12.0;
		m (FilterMappingFrom + 11.0) = 13.0;
		m (FilterMappingFrom + 12.0) = 3.0;
		m (FilterMappingFrom + 13.0) = 8.0;
		m (FilterMappingFrom + 14.0) = 14.0;
		m (FilterMappingFrom + 15.0) = 15.0;
		NumFilterSlopes = 10.0;
		FilterSlopes = alloc_memory (MEMORY, 10.0);
		m (FilterSlopes + 0.0) = 0.0;
		m (FilterSlopes + 1.0) = 0.0;
		m (FilterSlopes + 2.0) = 0.0;
		m (FilterSlopes + 3.0) = 0.0;
		m (FilterSlopes + 4.0) = 0.0;
		m (FilterSlopes + 5.0) = 0.0;
		m (FilterSlopes + 6.0) = 0.0;
		m (FilterSlopes + 7.0) = 0.0;
		m (FilterSlopes + 8.0) = 0.0;
		m (FilterSlopes + 9.0) = 0.0;
		StereoModes = alloc_memory (MEMORY, 5.0);
		m (StereoModes + 0.0) = 0.0;
		m (StereoModes + 1.0) = 0.0;
		m (StereoModes + 2.0) = 0.0;
		m (StereoModes + 3.0) = 0.0;
		m (StereoModes + 4.0) = 0.0;
		compact_width = 0.0;
		compact_height = 0.0;
		very_compact_width = 0.0;
		very_compact_height = 0.0;
		AF_Bank = alloc_memory (MEMORY, 143687.0);
		AF_Notch = alloc_memory (MEMORY, 28950.0);
		AF_Anchor = alloc_memory (MEMORY, 1951.0);
		AF_Wide = alloc_memory (MEMORY, 45549.0);
		AF_Requests = alloc_memory (MEMORY, (16.0 * 8.0));
		AF_CurveSlots = ((8.0 + (512.0 * 40.0)) + 801.0);
		AF_Curves = alloc_memory (MEMORY, (16.0 * AF_CurveSlots));
		AF_Scratch = alloc_memory (MEMORY, 512.0);
		AF_Due = alloc_memory (MEMORY, 16.0);
		memset (AF_Due, 0.0, 16.0);
		AF_Clock = 0.0;
		memset (AF_Requests, 0.0, (16.0 * 8.0));
		AF_Job = (-1.0);
		AF_Next = (AF_Pending = 0.0);
		af_i = 0.0;
		for (int t_157 = times (16.0); t_157 > 0; --t_157) {
			m (AF_Curves + (af_i * AF_CurveSlots)) = 0.0;
			af_i += 1.0;
		}
		ef_tables_init (AF_Bank, AF_Notch);
		wf_tables_init (AF_Wide);
		(void) ({ double t_158 = alloc_memory (MEMORY, 508.0); double t_159 = (AF_Curves + (0.0 * AF_CurveSlots)); ri_bind (band1.filter, t_158, t_159, 0.0, 1.0); });
		(void) ({ double t_160 = alloc_memory (MEMORY, 508.0); double t_161 = (-1.0); ri_bind (band1.pfilt, t_160, t_161, 0.0, 1.0); });
		(void) ({ double t_162 = alloc_memory (MEMORY, 508.0); double t_163 = (-1.0); ri_bind (gfx_band1.filter, t_162, t_163, 0.0, 2.0); });
		(void) ({ double t_164 = alloc_memory (MEMORY, 508.0); double t_165 = (-1.0); ri_bind (ag_band1.filter, t_164, t_165, 0.0, 0.0); });
		(void) ({ double t_166 = alloc_memory (MEMORY, 508.0); double t_167 = (AF_Curves + (1.0 * AF_CurveSlots)); ri_bind (band2.filter, t_166, t_167, 1.0, 1.0); });
		(void) ({ double t_168 = alloc_memory (MEMORY, 508.0); double t_169 = (-1.0); ri_bind (band2.pfilt, t_168, t_169, 1.0, 1.0); });
		(void) ({ double t_170 = alloc_memory (MEMORY, 508.0); double t_171 = (-1.0); ri_bind (gfx_band2.filter, t_170, t_171, 1.0, 2.0); });
		(void) ({ double t_172 = alloc_memory (MEMORY, 508.0); double t_173 = (-1.0); ri_bind (ag_band2.filter, t_172, t_173, 1.0, 0.0); });
		(void) ({ double t_174 = alloc_memory (MEMORY, 508.0); double t_175 = (AF_Curves + (2.0 * AF_CurveSlots)); ri_bind (band3.filter, t_174, t_175, 2.0, 1.0); });
		(void) ({ double t_176 = alloc_memory (MEMORY, 508.0); double t_177 = (-1.0); ri_bind (band3.pfilt, t_176, t_177, 2.0, 1.0); });
		(void) ({ double t_178 = alloc_memory (MEMORY, 508.0); double t_179 = (-1.0); ri_bind (gfx_band3.filter, t_178, t_179, 2.0, 2.0); });
		(void) ({ double t_180 = alloc_memory (MEMORY, 508.0); double t_181 = (-1.0); ri_bind (ag_band3.filter, t_180, t_181, 2.0, 0.0); });
		(void) ({ double t_182 = alloc_memory (MEMORY, 508.0); double t_183 = (AF_Curves + (3.0 * AF_CurveSlots)); ri_bind (band4.filter, t_182, t_183, 3.0, 1.0); });
		(void) ({ double t_184 = alloc_memory (MEMORY, 508.0); double t_185 = (-1.0); ri_bind (band4.pfilt, t_184, t_185, 3.0, 1.0); });
		(void) ({ double t_186 = alloc_memory (MEMORY, 508.0); double t_187 = (-1.0); ri_bind (gfx_band4.filter, t_186, t_187, 3.0, 2.0); });
		(void) ({ double t_188 = alloc_memory (MEMORY, 508.0); double t_189 = (-1.0); ri_bind (ag_band4.filter, t_188, t_189, 3.0, 0.0); });
		(void) ({ double t_190 = alloc_memory (MEMORY, 508.0); double t_191 = (AF_Curves + (4.0 * AF_CurveSlots)); ri_bind (band5.filter, t_190, t_191, 4.0, 1.0); });
		(void) ({ double t_192 = alloc_memory (MEMORY, 508.0); double t_193 = (-1.0); ri_bind (band5.pfilt, t_192, t_193, 4.0, 1.0); });
		(void) ({ double t_194 = alloc_memory (MEMORY, 508.0); double t_195 = (-1.0); ri_bind (gfx_band5.filter, t_194, t_195, 4.0, 2.0); });
		(void) ({ double t_196 = alloc_memory (MEMORY, 508.0); double t_197 = (-1.0); ri_bind (ag_band5.filter, t_196, t_197, 4.0, 0.0); });
		(void) ({ double t_198 = alloc_memory (MEMORY, 508.0); double t_199 = (AF_Curves + (5.0 * AF_CurveSlots)); ri_bind (band6.filter, t_198, t_199, 5.0, 1.0); });
		(void) ({ double t_200 = alloc_memory (MEMORY, 508.0); double t_201 = (-1.0); ri_bind (band6.pfilt, t_200, t_201, 5.0, 1.0); });
		(void) ({ double t_202 = alloc_memory (MEMORY, 508.0); double t_203 = (-1.0); ri_bind (gfx_band6.filter, t_202, t_203, 5.0, 2.0); });
		(void) ({ double t_204 = alloc_memory (MEMORY, 508.0); double t_205 = (-1.0); ri_bind (ag_band6.filter, t_204, t_205, 5.0, 0.0); });
		(void) ({ double t_206 = alloc_memory (MEMORY, 508.0); double t_207 = (AF_Curves + (6.0 * AF_CurveSlots)); ri_bind (band7.filter, t_206, t_207, 6.0, 1.0); });
		(void) ({ double t_208 = alloc_memory (MEMORY, 508.0); double t_209 = (-1.0); ri_bind (band7.pfilt, t_208, t_209, 6.0, 1.0); });
		(void) ({ double t_210 = alloc_memory (MEMORY, 508.0); double t_211 = (-1.0); ri_bind (gfx_band7.filter, t_210, t_211, 6.0, 2.0); });
		(void) ({ double t_212 = alloc_memory (MEMORY, 508.0); double t_213 = (-1.0); ri_bind (ag_band7.filter, t_212, t_213, 6.0, 0.0); });
		(void) ({ double t_214 = alloc_memory (MEMORY, 508.0); double t_215 = (AF_Curves + (7.0 * AF_CurveSlots)); ri_bind (band8.filter, t_214, t_215, 7.0, 1.0); });
		(void) ({ double t_216 = alloc_memory (MEMORY, 508.0); double t_217 = (-1.0); ri_bind (band8.pfilt, t_216, t_217, 7.0, 1.0); });
		(void) ({ double t_218 = alloc_memory (MEMORY, 508.0); double t_219 = (-1.0); ri_bind (gfx_band8.filter, t_218, t_219, 7.0, 2.0); });
		(void) ({ double t_220 = alloc_memory (MEMORY, 508.0); double t_221 = (-1.0); ri_bind (ag_band8.filter, t_220, t_221, 7.0, 0.0); });
		(void) ({ double t_222 = alloc_memory (MEMORY, 508.0); double t_223 = (AF_Curves + (8.0 * AF_CurveSlots)); ri_bind (band9.filter, t_222, t_223, 8.0, 1.0); });
		(void) ({ double t_224 = alloc_memory (MEMORY, 508.0); double t_225 = (-1.0); ri_bind (band9.pfilt, t_224, t_225, 8.0, 1.0); });
		(void) ({ double t_226 = alloc_memory (MEMORY, 508.0); double t_227 = (-1.0); ri_bind (gfx_band9.filter, t_226, t_227, 8.0, 2.0); });
		(void) ({ double t_228 = alloc_memory (MEMORY, 508.0); double t_229 = (-1.0); ri_bind (ag_band9.filter, t_228, t_229, 8.0, 0.0); });
		(void) ({ double t_230 = alloc_memory (MEMORY, 508.0); double t_231 = (AF_Curves + (9.0 * AF_CurveSlots)); ri_bind (band10.filter, t_230, t_231, 9.0, 1.0); });
		(void) ({ double t_232 = alloc_memory (MEMORY, 508.0); double t_233 = (-1.0); ri_bind (band10.pfilt, t_232, t_233, 9.0, 1.0); });
		(void) ({ double t_234 = alloc_memory (MEMORY, 508.0); double t_235 = (-1.0); ri_bind (gfx_band10.filter, t_234, t_235, 9.0, 2.0); });
		(void) ({ double t_236 = alloc_memory (MEMORY, 508.0); double t_237 = (-1.0); ri_bind (ag_band10.filter, t_236, t_237, 9.0, 0.0); });
		(void) ({ double t_238 = alloc_memory (MEMORY, 508.0); double t_239 = (AF_Curves + (10.0 * AF_CurveSlots)); ri_bind (band11.filter, t_238, t_239, 10.0, 1.0); });
		(void) ({ double t_240 = alloc_memory (MEMORY, 508.0); double t_241 = (-1.0); ri_bind (band11.pfilt, t_240, t_241, 10.0, 1.0); });
		(void) ({ double t_242 = alloc_memory (MEMORY, 508.0); double t_243 = (-1.0); ri_bind (gfx_band11.filter, t_242, t_243, 10.0, 2.0); });
		(void) ({ double t_244 = alloc_memory (MEMORY, 508.0); double t_245 = (-1.0); ri_bind (ag_band11.filter, t_244, t_245, 10.0, 0.0); });
		(void) ({ double t_246 = alloc_memory (MEMORY, 508.0); double t_247 = (AF_Curves + (11.0 * AF_CurveSlots)); ri_bind (band12.filter, t_246, t_247, 11.0, 1.0); });
		(void) ({ double t_248 = alloc_memory (MEMORY, 508.0); double t_249 = (-1.0); ri_bind (band12.pfilt, t_248, t_249, 11.0, 1.0); });
		(void) ({ double t_250 = alloc_memory (MEMORY, 508.0); double t_251 = (-1.0); ri_bind (gfx_band12.filter, t_250, t_251, 11.0, 2.0); });
		(void) ({ double t_252 = alloc_memory (MEMORY, 508.0); double t_253 = (-1.0); ri_bind (ag_band12.filter, t_252, t_253, 11.0, 0.0); });
		(void) ({ double t_254 = alloc_memory (MEMORY, 508.0); double t_255 = (AF_Curves + (12.0 * AF_CurveSlots)); ri_bind (band13.filter, t_254, t_255, 12.0, 1.0); });
		(void) ({ double t_256 = alloc_memory (MEMORY, 508.0); double t_257 = (-1.0); ri_bind (band13.pfilt, t_256, t_257, 12.0, 1.0); });
		(void) ({ double t_258 = alloc_memory (MEMORY, 508.0); double t_259 = (-1.0); ri_bind (gfx_band13.filter, t_258, t_259, 12.0, 2.0); });
		(void) ({ double t_260 = alloc_memory (MEMORY, 508.0); double t_261 = (-1.0); ri_bind (ag_band13.filter, t_260, t_261, 12.0, 0.0); });
		(void) ({ double t_262 = alloc_memory (MEMORY, 508.0); double t_263 = (AF_Curves + (13.0 * AF_CurveSlots)); ri_bind (band14.filter, t_262, t_263, 13.0, 1.0); });
		(void) ({ double t_264 = alloc_memory (MEMORY, 508.0); double t_265 = (-1.0); ri_bind (band14.pfilt, t_264, t_265, 13.0, 1.0); });
		(void) ({ double t_266 = alloc_memory (MEMORY, 508.0); double t_267 = (-1.0); ri_bind (gfx_band14.filter, t_266, t_267, 13.0, 2.0); });
		(void) ({ double t_268 = alloc_memory (MEMORY, 508.0); double t_269 = (-1.0); ri_bind (ag_band14.filter, t_268, t_269, 13.0, 0.0); });
		(void) ({ double t_270 = alloc_memory (MEMORY, 508.0); double t_271 = (AF_Curves + (14.0 * AF_CurveSlots)); ri_bind (band15.filter, t_270, t_271, 14.0, 1.0); });
		(void) ({ double t_272 = alloc_memory (MEMORY, 508.0); double t_273 = (-1.0); ri_bind (band15.pfilt, t_272, t_273, 14.0, 1.0); });
		(void) ({ double t_274 = alloc_memory (MEMORY, 508.0); double t_275 = (-1.0); ri_bind (gfx_band15.filter, t_274, t_275, 14.0, 2.0); });
		(void) ({ double t_276 = alloc_memory (MEMORY, 508.0); double t_277 = (-1.0); ri_bind (ag_band15.filter, t_276, t_277, 14.0, 0.0); });
		(void) ({ double t_278 = alloc_memory (MEMORY, 508.0); double t_279 = (AF_Curves + (15.0 * AF_CurveSlots)); ri_bind (band16.filter, t_278, t_279, 15.0, 1.0); });
		(void) ({ double t_280 = alloc_memory (MEMORY, 508.0); double t_281 = (-1.0); ri_bind (band16.pfilt, t_280, t_281, 15.0, 1.0); });
		(void) ({ double t_282 = alloc_memory (MEMORY, 508.0); double t_283 = (-1.0); ri_bind (gfx_band16.filter, t_282, t_283, 15.0, 2.0); });
		(void) ({ double t_284 = alloc_memory (MEMORY, 508.0); double t_285 = (-1.0); ri_bind (ag_band16.filter, t_284, t_285, 15.0, 0.0); });
		(void) ({ double t_286 = alloc_memory (MEMORY, 508.0); double t_287 = (-1.0); ri_bind (dyn_curve.filter, t_286, t_287, 0.0, 2.0); });
		ShowPanel = PanelEnabled;
		(void) ({ double t_288 = alloc_memory (MEMORY, 508.0); double t_289 = (-1.0); ri_bind (lpb1.filter, t_288, t_289, 0.0, 2.0); });
		(void) ({ double t_290 = alloc_memory (MEMORY, 508.0); double t_291 = (-1.0); ri_bind (lpb2.filter, t_290, t_291, 1.0, 2.0); });
		(void) ({ double t_292 = alloc_memory (MEMORY, 508.0); double t_293 = (-1.0); ri_bind (lpb3.filter, t_292, t_293, 2.0, 2.0); });
		(void) ({ double t_294 = alloc_memory (MEMORY, 508.0); double t_295 = (-1.0); ri_bind (lpb4.filter, t_294, t_295, 3.0, 2.0); });
		(void) ({ double t_296 = alloc_memory (MEMORY, 508.0); double t_297 = (-1.0); ri_bind (lpb5.filter, t_296, t_297, 4.0, 2.0); });
		(void) ({ double t_298 = alloc_memory (MEMORY, 508.0); double t_299 = (-1.0); ri_bind (lpb6.filter, t_298, t_299, 5.0, 2.0); });
		(void) ({ double t_300 = alloc_memory (MEMORY, 508.0); double t_301 = (-1.0); ri_bind (lpb7.filter, t_300, t_301, 6.0, 2.0); });
		(void) ({ double t_302 = alloc_memory (MEMORY, 508.0); double t_303 = (-1.0); ri_bind (lpb8.filter, t_302, t_303, 7.0, 2.0); });
		(void) ({ double t_304 = alloc_memory (MEMORY, 508.0); double t_305 = (-1.0); ri_bind (lpb9.filter, t_304, t_305, 8.0, 2.0); });
		(void) ({ double t_306 = alloc_memory (MEMORY, 508.0); double t_307 = (-1.0); ri_bind (lpb10.filter, t_306, t_307, 9.0, 2.0); });
		(void) ({ double t_308 = alloc_memory (MEMORY, 508.0); double t_309 = (-1.0); ri_bind (lpb11.filter, t_308, t_309, 10.0, 2.0); });
		(void) ({ double t_310 = alloc_memory (MEMORY, 508.0); double t_311 = (-1.0); ri_bind (lpb12.filter, t_310, t_311, 11.0, 2.0); });
		(void) ({ double t_312 = alloc_memory (MEMORY, 508.0); double t_313 = (-1.0); ri_bind (lpb13.filter, t_312, t_313, 12.0, 2.0); });
		(void) ({ double t_314 = alloc_memory (MEMORY, 508.0); double t_315 = (-1.0); ri_bind (lpb14.filter, t_314, t_315, 13.0, 2.0); });
		(void) ({ double t_316 = alloc_memory (MEMORY, 508.0); double t_317 = (-1.0); ri_bind (lpb15.filter, t_316, t_317, 14.0, 2.0); });
		(void) ({ double t_318 = alloc_memory (MEMORY, 508.0); double t_319 = (-1.0); ri_bind (lpb16.filter, t_318, t_319, 15.0, 2.0); });
		(void) ({ double t_320 = alloc_memory (MEMORY, 508.0); double t_321 = (-1.0); ri_bind (nat1.filter, t_320, t_321, 0.0, 0.0); });
		(void) ({ double t_322 = alloc_memory (MEMORY, 508.0); double t_323 = (-1.0); ri_bind (nat2.filter, t_322, t_323, 1.0, 0.0); });
		(void) ({ double t_324 = alloc_memory (MEMORY, 508.0); double t_325 = (-1.0); ri_bind (nat3.filter, t_324, t_325, 2.0, 0.0); });
		(void) ({ double t_326 = alloc_memory (MEMORY, 508.0); double t_327 = (-1.0); ri_bind (nat4.filter, t_326, t_327, 3.0, 0.0); });
		(void) ({ double t_328 = alloc_memory (MEMORY, 508.0); double t_329 = (-1.0); ri_bind (nat5.filter, t_328, t_329, 4.0, 0.0); });
		(void) ({ double t_330 = alloc_memory (MEMORY, 508.0); double t_331 = (-1.0); ri_bind (nat6.filter, t_330, t_331, 5.0, 0.0); });
		(void) ({ double t_332 = alloc_memory (MEMORY, 508.0); double t_333 = (-1.0); ri_bind (nat7.filter, t_332, t_333, 6.0, 0.0); });
		(void) ({ double t_334 = alloc_memory (MEMORY, 508.0); double t_335 = (-1.0); ri_bind (nat8.filter, t_334, t_335, 7.0, 0.0); });
		(void) ({ double t_336 = alloc_memory (MEMORY, 508.0); double t_337 = (-1.0); ri_bind (nat9.filter, t_336, t_337, 8.0, 0.0); });
		(void) ({ double t_338 = alloc_memory (MEMORY, 508.0); double t_339 = (-1.0); ri_bind (nat10.filter, t_338, t_339, 9.0, 0.0); });
		(void) ({ double t_340 = alloc_memory (MEMORY, 508.0); double t_341 = (-1.0); ri_bind (nat11.filter, t_340, t_341, 10.0, 0.0); });
		(void) ({ double t_342 = alloc_memory (MEMORY, 508.0); double t_343 = (-1.0); ri_bind (nat12.filter, t_342, t_343, 11.0, 0.0); });
		(void) ({ double t_344 = alloc_memory (MEMORY, 508.0); double t_345 = (-1.0); ri_bind (nat13.filter, t_344, t_345, 12.0, 0.0); });
		(void) ({ double t_346 = alloc_memory (MEMORY, 508.0); double t_347 = (-1.0); ri_bind (nat14.filter, t_346, t_347, 13.0, 0.0); });
		(void) ({ double t_348 = alloc_memory (MEMORY, 508.0); double t_349 = (-1.0); ri_bind (nat15.filter, t_348, t_349, 14.0, 0.0); });
		(void) ({ double t_350 = alloc_memory (MEMORY, 508.0); double t_351 = (-1.0); ri_bind (nat16.filter, t_350, t_351, 15.0, 0.0); });
		LP_Band = alloc_memory (MEMORY, NUM_BANDS);
		memset (LP_Band, 0.0, NUM_BANDS);
		LP_Spec = alloc_memory (MEMORY, NUM_BANDS);
		memset (LP_Spec, 0.0, NUM_BANDS);
		LP_DynB = alloc_memory (MEMORY, NUM_BANDS);
		memset (LP_DynB, 0.0, NUM_BANDS);
		LP_Dirty = alloc_memory (MEMORY, NUM_BANDS);
		memset (LP_Dirty, 1.0, NUM_BANDS);
		LP_LastG = alloc_memory (MEMORY, NUM_BANDS);
		Band_Spec_Level = alloc_memory (MEMORY, NUM_BANDS);
		memset (Band_Spec_Level, (-150.0), NUM_BANDS);
		CHR_FIR = alloc_memory (MEMORY, 64.0);
		CHR_HIST = alloc_memory (MEMORY, (4.0 * 64.0));
		chr_init ();
		LP_LMAX = 16384.0;
		LP_ROW = (LP_LMAX + 1.0);
		MEMORY.index_ = lp_alloc (MEMORY.index_, LP_LMAX);
		nat_alloc ();
		NAT_SIGN = 1.0;
		LP_BMAG = alloc_memory (MEMORY, (NUM_BANDS * LP_ROW));
		LP_BSHAPE = alloc_memory (MEMORY, (NUM_BANDS * LP_ROW));
		LP_SPG = alloc_memory (MEMORY, (NUM_BANDS * LP_ROW));
		memset (LP_SPG, 0.0, (NUM_BANDS * LP_ROW));
		LP_TMP = alloc_memory (MEMORY, LP_ROW);
		LP_RPS = alloc_memory (MEMORY, (LP_ROW + 1.0));
		MSR_CM = alloc_memory (MEMORY, LP_ROW);
		MSR_SM = alloc_memory (MEMORY, LP_ROW);
		MSR_CS = alloc_memory (MEMORY, LP_ROW);
		MSR_SS = alloc_memory (MEMORY, LP_ROW);
		MSR_KeyM = (MSR_KeyS = (MSR_KeyF = (MSR_KeyN = (-1.0))));
		MSR_Live = 0.0;
		LP_ROT = 0.0;
		ROT_N = 8192.0;
		ROT_SUM = 0.0;
		CR_N = 16384.0;
		CR_NF = 16384.0;
		CR_L = alloc_memory (MEMORY, CR_N);
		CR_R = alloc_memory (MEMORY, CR_N);
		CR_FB = alloc_memory (MEMORY, (2.0 * 65536.0));
		CR_FB = (ceil ((CR_FB / 65536.0)) * 65536.0);
		CR_SLL = alloc_memory (MEMORY, ((CR_NF / 2.0) + 1.0));
		CR_SRR = alloc_memory (MEMORY, ((CR_NF / 2.0) + 1.0));
		CR_SLR = alloc_memory (MEMORY, ((CR_NF / 2.0) + 1.0));
		CR_WIN = alloc_memory (MEMORY, CR_NF);
		CR_Band = alloc_memory (MEMORY, NUM_BANDS);
		memset (CR_Band, (-2.0), NUM_BANDS);
		CR_POS = 0.0;
		CR_F = 0.0;
		CR_T = 0.0;
		LP_SKA = alloc_memory (MEMORY, LP_ROW);
		LP_SKR = alloc_memory (MEMORY, LP_ROW);
		LP_SK_N = 0.0;
		LP_DEN = alloc_memory (MEMORY, (NUM_BANDS * LP_ROW));
		LP_ATR = alloc_memory (MEMORY, (NUM_BANDS * LP_ROW));
		LP_RLR = alloc_memory (MEMORY, (NUM_BANDS * LP_ROW));
		LP_TLT = alloc_memory (MEMORY, LP_ROW);
		LP_TLT_N = 0.0;
		LP_KEYS = alloc_memory (MEMORY, (NUM_BANDS * 2.0));
		memset (LP_KEYS, (-1.0), (NUM_BANDS * 2.0));
		LP_On = 0.0;
		LP_L_Live = 0.0;
		MEMORY.index_ = (ceil ((MEMORY.index_ / 65536.0)) * 65536.0);
		PUB_FFT = alloc_memory (MEMORY, (PUB_N * 2.0));
		PUB_RPOST = alloc_memory (MEMORY, PUB_N);
		PUB_RPRE = alloc_memory (MEMORY, PUB_N);
		PUB_RSC = alloc_memory (MEMORY, PUB_N);
		PUB_POST_DB = alloc_memory (MEMORY, PUB_PTS);
		PUB_PRE_DB = alloc_memory (MEMORY, PUB_PTS);
		PUB_SC_DB = alloc_memory (MEMORY, PUB_PTS);
		memset (PUB_POST_DB, (-120.0), PUB_PTS);
		memset (PUB_PRE_DB, (-120.0), PUB_PTS);
		memset (PUB_SC_DB, (-120.0), PUB_PTS);
		PUB_POS = 0.0;
		Pub_Count = 0.0;
		Pub_Slot = (-1.0);
		EQM_SUM_IN = alloc_memory (MEMORY, PUB_PTS);
		EQM_SUM_REF = alloc_memory (MEMORY, PUB_PTS);
		EQM_CAPSUM = alloc_memory (MEMORY, PUB_PTS);
		EQM_DIFF = alloc_memory (MEMORY, PUB_PTS);
		EQM_RES = alloc_memory (MEMORY, PUB_PTS);
		EQM_FIT = alloc_memory (MEMORY, PUB_PTS);
		EQM_FF = alloc_memory (MEMORY, 16.0);
		EQM_FG = alloc_memory (MEMORY, 16.0);
		EQM_FQ = alloc_memory (MEMORY, 16.0);
		SK_D = alloc_memory (MEMORY, PUB_PTS);
		SK_SET = alloc_memory (MEMORY, PUB_PTS);
		SK_N = 6.0;
		ui_sketch = 0.0;
		EQM_Run = 0.0;
		EQM_Capturing = 0.0;
		if (!yes (EQM_Src)) {
			EQM_Src = 1.0;
		}
		INST_ROWS = alloc_memory (MEMORY, GM_SLOTS);
		COLL = alloc_memory (MEMORY, PUB_PTS);
		MEMORY.index_ = os_alloc (MEMORY.index_);
		os_bind (ocu1L, 0.0, OS_F1, OS_T1);
		os_bind (ocu1R, 1.0, OS_F1, OS_T1);
		os_bind (ocu2L, 2.0, OS_F2, OS_T2);
		os_bind (ocu2R, 3.0, OS_F2, OS_T2);
		os_bind (ocd2L, 4.0, OS_F2, OS_T2);
		os_bind (ocd2R, 5.0, OS_F2, OS_T2);
		os_bind (ocd1L, 6.0, OS_F1, OS_T1);
		os_bind (ocd1R, 7.0, OS_F1, OS_T1);
		os_bind (otu1L, 8.0, OS_F1, OS_T1);
		os_bind (otu1R, 9.0, OS_F1, OS_T1);
		os_bind (otu2L, 10.0, OS_F2, OS_T2);
		os_bind (otu2R, 11.0, OS_F2, OS_T2);
		os_bind (otd2L, 12.0, OS_F2, OS_T2);
		os_bind (otd2R, 13.0, OS_F2, OS_T2);
		os_bind (otd1L, 14.0, OS_F1, OS_T1);
		os_bind (otd1R, 15.0, OS_F1, OS_T1);
		MX_N = 64.0;
		MX_CL = alloc_memory (MEMORY, MX_N);
		MX_CR = alloc_memory (MEMORY, MX_N);
		MX_TL = alloc_memory (MEMORY, MX_N);
		MX_TR = alloc_memory (MEMORY, MX_N);
		memset (MX_CL, 0.0, MX_N);
		memset (MX_CR, 0.0, MX_N);
		memset (MX_TL, 0.0, MX_N);
		memset (MX_TR, 0.0, MX_N);
		MX_P = 0.0;
		MEMORY.index_ = (ceil ((MEMORY.index_ / 65536.0)) * 65536.0);
		BP_N = 65536.0;
		BP_L = alloc_memory (MEMORY, BP_N);
		BP_R = alloc_memory (MEMORY, BP_N);
		memset (BP_L, 0.0, BP_N);
		memset (BP_R, 0.0, BP_N);
		BP_POS = 0.0;
		bp_g = (yes (Bypass_Value) ? 1.0 : 0.0);
		bp_k = (1.0 / (0.02 * srate));
		OS_Live = (-1.0);
		MixK = (least (most (Mix_Value, 0.0), 100.0) / 100.0);
		NE_AAG = alloc_memory (MEMORY, 16384.0);
		NE_AAF = alloc_memory (MEMORY, 16384.0);
		ne_aa_setup ();
		NE_ATN = 32768.0;
		NE_AT = alloc_memory (MEMORY, NE_ATN);
		NE_ATI = ((NE_ATN - 1.0) / (2.0 * NE_AAV));
		ne_at_i = 0.0;
		for (int t_352 = times (NE_ATN); t_352 > 0; --t_352) {
			m (NE_AT + ne_at_i) = ne_amp (((ne_at_i / NE_ATI) - NE_AAV));
			ne_at_i += 1.0;
		}
		CH2_D = alloc_memory (MEMORY, 3.0);
		CH2_B = alloc_memory (MEMORY, 3.0);
		CH2_T = alloc_memory (MEMORY, 3.0);
		CH2_K = alloc_memory (MEMORY, 3.0);
		chr2_set ();
		CH2_HP = (1.0 - exp ((((-2.0) * 3.141592653589793) * (5.0 / srate))));
		OFS_K = (1.0 - exp (((-1.0) / (0.03 * srate))));
		MSD_NT = 128.0;
		MSD_C = 63.0;
		MSD_RN = 32768.0;
		MSD_BETA = 12.0;
		MSD_IHALF = (1.0 / 64.0);
		MSD_WN = 16384.0;
		MSD_BM = alloc_memory (MEMORY, MSD_RN);
		MSD_BS = alloc_memory (MEMORY, MSD_RN);
		MSD_H = alloc_memory (MEMORY, MSD_NT);
		MSD_WT = alloc_memory (MEMORY, (MSD_WN + 2.0));
		msd_window_table ();
		msd_clear ();
		MSD_Live = MSD_On;
		ADAA_On = 1.0;
		Dyn_Par = 1.0;
		tx_setup (srate);
		ne_setup (srate);
		tx_reset (tx0);
		tx_reset (tx1);
		ne_reset (ne0);
		ne_reset (ne1);
		nemk.eu = (nemk.ec = 0.0);
		nemk.gm_ = 1.0;
		MEMORY.index_ = (ceil ((MEMORY.index_ / 65536.0)) * 65536.0);
		HD_FFT = alloc_memory (MEMORY, HD_NMAX);
		HD_RING = alloc_memory (MEMORY, HD_NMAX);
		HD_WIN = alloc_memory (MEMORY, HD_NMAX);
		memset (HD_RING, 0.0, HD_NMAX);
		HD_POS = 0.0;
		HD_Count = 0.0;
		HD_WinN = 0.0;
		EXT_LEV = alloc_memory (MEMORY, 16384.0);
		EXT_TMP = alloc_memory (MEMORY, 16384.0);
		EXT_YB = alloc_memory (MEMORY, ((EXT_MAX + 1.0) * 16384.0));
		EXT_T = alloc_memory (MEMORY, (EXT_MAX + 1.0));
		memset (EXT_T, 0.0, (EXT_MAX + 1.0));
		EXT_CC = alloc_memory (MEMORY, 16384.0);
		EXT_CT = alloc_memory (MEMORY, 16384.0);
		EXT_LAST = alloc_memory (MEMORY, EXT_MAX);
		PH_BUF = alloc_memory (MEMORY, (6.0 * 8192.0));
		GC_ROWS = alloc_memory (MEMORY, (16.0 * 16384.0));
		SC_N = 4096.0;
		SC_L = alloc_memory (MEMORY, SC_N);
		SC_R = alloc_memory (MEMORY, SC_N);
		memset (SC_L, 0.0, SC_N);
		memset (SC_R, 0.0, SC_N);
		SC_POS = 0.0;
		sc_lr = (sc_ll = (sc_rr = 0.0));
		sc_k = (1.0 - exp (((-1.0) / (0.3 * srate))));
		DL_N = 65536.0;
		DL_L = alloc_memory (MEMORY, DL_N);
		DL_R = alloc_memory (MEMORY, DL_N);
		memset (DL_L, 0.0, DL_N);
		memset (DL_R, 0.0, DL_N);
		DL_POS = 0.0;
		AB_NARR = 23.0;
		AB_SZ = ((AB_NARR * NUM_BANDS) + 8.0);
		AB_MEM = alloc_memory (MEMORY, (2.0 * AB_SZ));
		AB_HAS = alloc_memory (MEMORY, 2.0);
		AB_R = alloc_memory (MEMORY, 2.0);
		EQM_AB = alloc_memory (MEMORY, 16.0);
		EQM_AF = alloc_memory (MEMORY, 16.0);
		EQM_AG = alloc_memory (MEMORY, 16.0);
		EQM_ApN = 0.0;
		Hd_AnOfs = 0.0;
	}
	if (!yes (reeq3_once)) {
		reeq3_once = 1.0;
		EQM_CAP = 15000000.0;
		memset (EQM_CAP, (-120.0), PUB_PTS);
		SKIP_MEM = 15010000.0;
		EQM_Bands = 8.0;
		EQM_Amount = 100.0;
		Ext_Src = 0.0;
		Collisions_On = 1.0;
		Grab_On = 1.0;
		s_instance_name = "", 0.0;
	}
	if (!yes (Instance_Tag)) {
		Instance_Tag = (floor (random (1000000000.0)) + 1.0);
	}
	if (!yes (Pub_RT)) {
		Pub_RT = (floor (random (1000000000.0)) + 1.0);
	}
	Grab_Band = (-1.0);
	SM_N = most (floor (((0.02 * srate) + 0.5)), 1.0);
	SM_Snap = 1.0;
}

void run_slider ()
{
	Gfx_PV += 1.0;
	if (!same (srate, slider_last_rate)) {
		slider_last_rate = srate;
		flag_filter_update_all ();
	}
	button_stereo_mode.select = Stereo_Mode;
	gainDb = power (2.0, (Gain / 6.0));
	gainIn = power (2.0, (InGain / 6.0));
	gainML = power (2.0, (MLGain / 6.0));
	gainSR = power (2.0, (SRGain / 6.0));
	if (((((((!same (m (Band_Enabled + 0.0), Node1_Enabled) || !same (m (Band_Group + 0.0), Node1_Group)) || !same (m (Band_Type + 0.0), Node1_Type)) || !same (m (Band_Gain + 0.0), Node1_Gain)) || !same (m (Band_Frequency + 0.0), slider_to_freq (Node1_Frequency))) || !same (m (Band_Q + 0.0), per_to_q (Node1_Q, 100.0))) || !same (m (Band_Slope + 0.0), Node1_Slope)) || !same (m (Band_Dyn_On + 0.0), Node1_DynOn)) {
		flag_filter_update (0.0);
	}
	if (((((((!same (m (Band_Enabled + 1.0), Node2_Enabled) || !same (m (Band_Group + 1.0), Node2_Group)) || !same (m (Band_Type + 1.0), Node2_Type)) || !same (m (Band_Gain + 1.0), Node2_Gain)) || !same (m (Band_Frequency + 1.0), slider_to_freq (Node2_Frequency))) || !same (m (Band_Q + 1.0), per_to_q (Node2_Q, 100.0))) || !same (m (Band_Slope + 1.0), Node2_Slope)) || !same (m (Band_Dyn_On + 1.0), Node2_DynOn)) {
		flag_filter_update (1.0);
	}
	if (((((((!same (m (Band_Enabled + 2.0), Node3_Enabled) || !same (m (Band_Group + 2.0), Node3_Group)) || !same (m (Band_Type + 2.0), Node3_Type)) || !same (m (Band_Gain + 2.0), Node3_Gain)) || !same (m (Band_Frequency + 2.0), slider_to_freq (Node3_Frequency))) || !same (m (Band_Q + 2.0), per_to_q (Node3_Q, 100.0))) || !same (m (Band_Slope + 2.0), Node3_Slope)) || !same (m (Band_Dyn_On + 2.0), Node3_DynOn)) {
		flag_filter_update (2.0);
	}
	if (((((((!same (m (Band_Enabled + 3.0), Node4_Enabled) || !same (m (Band_Group + 3.0), Node4_Group)) || !same (m (Band_Type + 3.0), Node4_Type)) || !same (m (Band_Gain + 3.0), Node4_Gain)) || !same (m (Band_Frequency + 3.0), slider_to_freq (Node4_Frequency))) || !same (m (Band_Q + 3.0), per_to_q (Node4_Q, 100.0))) || !same (m (Band_Slope + 3.0), Node4_Slope)) || !same (m (Band_Dyn_On + 3.0), Node4_DynOn)) {
		flag_filter_update (3.0);
	}
	if (((((((!same (m (Band_Enabled + 4.0), Node5_Enabled) || !same (m (Band_Group + 4.0), Node5_Group)) || !same (m (Band_Type + 4.0), Node5_Type)) || !same (m (Band_Gain + 4.0), Node5_Gain)) || !same (m (Band_Frequency + 4.0), slider_to_freq (Node5_Frequency))) || !same (m (Band_Q + 4.0), per_to_q (Node5_Q, 100.0))) || !same (m (Band_Slope + 4.0), Node5_Slope)) || !same (m (Band_Dyn_On + 4.0), Node5_DynOn)) {
		flag_filter_update (4.0);
	}
	if (((((((!same (m (Band_Enabled + 5.0), Node6_Enabled) || !same (m (Band_Group + 5.0), Node6_Group)) || !same (m (Band_Type + 5.0), Node6_Type)) || !same (m (Band_Gain + 5.0), Node6_Gain)) || !same (m (Band_Frequency + 5.0), slider_to_freq (Node6_Frequency))) || !same (m (Band_Q + 5.0), per_to_q (Node6_Q, 100.0))) || !same (m (Band_Slope + 5.0), Node6_Slope)) || !same (m (Band_Dyn_On + 5.0), Node6_DynOn)) {
		flag_filter_update (5.0);
	}
	if (((((((!same (m (Band_Enabled + 6.0), Node7_Enabled) || !same (m (Band_Group + 6.0), Node7_Group)) || !same (m (Band_Type + 6.0), Node7_Type)) || !same (m (Band_Gain + 6.0), Node7_Gain)) || !same (m (Band_Frequency + 6.0), slider_to_freq (Node7_Frequency))) || !same (m (Band_Q + 6.0), per_to_q (Node7_Q, 100.0))) || !same (m (Band_Slope + 6.0), Node7_Slope)) || !same (m (Band_Dyn_On + 6.0), Node7_DynOn)) {
		flag_filter_update (6.0);
	}
	if (((((((!same (m (Band_Enabled + 7.0), Node8_Enabled) || !same (m (Band_Group + 7.0), Node8_Group)) || !same (m (Band_Type + 7.0), Node8_Type)) || !same (m (Band_Gain + 7.0), Node8_Gain)) || !same (m (Band_Frequency + 7.0), slider_to_freq (Node8_Frequency))) || !same (m (Band_Q + 7.0), per_to_q (Node8_Q, 100.0))) || !same (m (Band_Slope + 7.0), Node8_Slope)) || !same (m (Band_Dyn_On + 7.0), Node8_DynOn)) {
		flag_filter_update (7.0);
	}
	if (((((((!same (m (Band_Enabled + 8.0), Node9_Enabled) || !same (m (Band_Group + 8.0), Node9_Group)) || !same (m (Band_Type + 8.0), Node9_Type)) || !same (m (Band_Gain + 8.0), Node9_Gain)) || !same (m (Band_Frequency + 8.0), slider_to_freq (Node9_Frequency))) || !same (m (Band_Q + 8.0), per_to_q (Node9_Q, 100.0))) || !same (m (Band_Slope + 8.0), Node9_Slope)) || !same (m (Band_Dyn_On + 8.0), Node9_DynOn)) {
		flag_filter_update (8.0);
	}
	if (((((((!same (m (Band_Enabled + 9.0), Node10_Enabled) || !same (m (Band_Group + 9.0), Node10_Group)) || !same (m (Band_Type + 9.0), Node10_Type)) || !same (m (Band_Gain + 9.0), Node10_Gain)) || !same (m (Band_Frequency + 9.0), slider_to_freq (Node10_Frequency))) || !same (m (Band_Q + 9.0), per_to_q (Node10_Q, 100.0))) || !same (m (Band_Slope + 9.0), Node10_Slope)) || !same (m (Band_Dyn_On + 9.0), Node10_DynOn)) {
		flag_filter_update (9.0);
	}
	if (((((((!same (m (Band_Enabled + 10.0), Node11_Enabled) || !same (m (Band_Group + 10.0), Node11_Group)) || !same (m (Band_Type + 10.0), Node11_Type)) || !same (m (Band_Gain + 10.0), Node11_Gain)) || !same (m (Band_Frequency + 10.0), slider_to_freq (Node11_Frequency))) || !same (m (Band_Q + 10.0), per_to_q (Node11_Q, 100.0))) || !same (m (Band_Slope + 10.0), Node11_Slope)) || !same (m (Band_Dyn_On + 10.0), Node11_DynOn)) {
		flag_filter_update (10.0);
	}
	if (((((((!same (m (Band_Enabled + 11.0), Node12_Enabled) || !same (m (Band_Group + 11.0), Node12_Group)) || !same (m (Band_Type + 11.0), Node12_Type)) || !same (m (Band_Gain + 11.0), Node12_Gain)) || !same (m (Band_Frequency + 11.0), slider_to_freq (Node12_Frequency))) || !same (m (Band_Q + 11.0), per_to_q (Node12_Q, 100.0))) || !same (m (Band_Slope + 11.0), Node12_Slope)) || !same (m (Band_Dyn_On + 11.0), Node12_DynOn)) {
		flag_filter_update (11.0);
	}
	if (((((((!same (m (Band_Enabled + 12.0), Node13_Enabled) || !same (m (Band_Group + 12.0), Node13_Group)) || !same (m (Band_Type + 12.0), Node13_Type)) || !same (m (Band_Gain + 12.0), Node13_Gain)) || !same (m (Band_Frequency + 12.0), slider_to_freq (Node13_Frequency))) || !same (m (Band_Q + 12.0), per_to_q (Node13_Q, 100.0))) || !same (m (Band_Slope + 12.0), Node13_Slope)) || !same (m (Band_Dyn_On + 12.0), Node13_DynOn)) {
		flag_filter_update (12.0);
	}
	if (((((((!same (m (Band_Enabled + 13.0), Node14_Enabled) || !same (m (Band_Group + 13.0), Node14_Group)) || !same (m (Band_Type + 13.0), Node14_Type)) || !same (m (Band_Gain + 13.0), Node14_Gain)) || !same (m (Band_Frequency + 13.0), slider_to_freq (Node14_Frequency))) || !same (m (Band_Q + 13.0), per_to_q (Node14_Q, 100.0))) || !same (m (Band_Slope + 13.0), Node14_Slope)) || !same (m (Band_Dyn_On + 13.0), Node14_DynOn)) {
		flag_filter_update (13.0);
	}
	if (((((((!same (m (Band_Enabled + 14.0), Node15_Enabled) || !same (m (Band_Group + 14.0), Node15_Group)) || !same (m (Band_Type + 14.0), Node15_Type)) || !same (m (Band_Gain + 14.0), Node15_Gain)) || !same (m (Band_Frequency + 14.0), slider_to_freq (Node15_Frequency))) || !same (m (Band_Q + 14.0), per_to_q (Node15_Q, 100.0))) || !same (m (Band_Slope + 14.0), Node15_Slope)) || !same (m (Band_Dyn_On + 14.0), Node15_DynOn)) {
		flag_filter_update (14.0);
	}
	if (((((((!same (m (Band_Enabled + 15.0), Node16_Enabled) || !same (m (Band_Group + 15.0), Node16_Group)) || !same (m (Band_Type + 15.0), Node16_Type)) || !same (m (Band_Gain + 15.0), Node16_Gain)) || !same (m (Band_Frequency + 15.0), slider_to_freq (Node16_Frequency))) || !same (m (Band_Q + 15.0), per_to_q (Node16_Q, 100.0))) || !same (m (Band_Slope + 15.0), Node16_Slope)) || !same (m (Band_Dyn_On + 15.0), Node16_DynOn)) {
		flag_filter_update (15.0);
	}
	if (!same (Scale, slider_last_scale)) {
		slider_last_scale = Scale;
		flag_filter_update_all ();
	}
	MixK = (least (most (Mix_Value, 0.0), 100.0) / 100.0);
	if (!same (MixK, mix_last)) {
		mix_last = MixK;
		mix_b = 0.0;
		for (int t_353 = times (NUM_BANDS); t_353 > 0; --t_353) {
			flag_filter_update (mix_b);
			mix_b += 1.0;
		}
	}
	sliders_to_filters ();
	update_state ();
}

void run_serialize ()
{
	Gfx_PV += 1.0;
	SER_Read = ((file_avail () >= 0.0) ? 1.0 : 0.0);
	if (yes (SER_Read)) {
		file_var (version);
		if (version < 123.0) {
			Ceiling_Value = least (most (floor ((Mix_Value + 0.5)), 0.0), 2.0);
			Floor_Value = least (most (floor ((Bypass_Value + 0.5)), 0.0), 2.0);
			Mix_Value = 100.0;
			Bypass_Value = 0.0;
			MixK = 1.0;
			bp_g = 0.0;
		}
		UI_Size = 0.0;
		if (version >= 100.0) {
			file_var (numBands);
			file_mem (Band_Enabled, numBands);
			file_mem (Band_Group, numBands);
			file_mem (Band_Type, numBands);
			file_mem (Band_Frequency, numBands);
			file_mem (Band_Gain, numBands);
			file_mem (Band_Q, numBands);
			file_mem (Band_Slope, numBands);
			file_mem (Band_Dynamic_Range, numBands);
			file_mem (Band_Red, numBands);
			file_mem (Band_Green, numBands);
			file_mem (Band_Blue, numBands);
			if (version >= 110.0) {
				file_mem (Band_Dyn_On, numBands);
				file_mem (Band_Dyn_Thresh, numBands);
				file_mem (Band_Dyn_Ratio, numBands);
				file_mem (Band_Dyn_Attack, numBands);
				file_mem (Band_Dyn_Release, numBands);
				file_mem (Band_Dyn_Auto, numBands);
				file_mem (Band_Dyn_Source, numBands);
				file_mem (Band_Dyn_Link, numBands);
				file_mem (Band_Dyn_DetFreq, numBands);
				file_mem (Band_Dyn_DetWidth, numBands);
				if (version < 111.0) {
					band_ = 0.0;
					for (int t_354 = times (NUM_BANDS); t_354 > 0; --t_354) {
						if (yes (m (Band_Dyn_Link + band_))) {
							m (Band_Dyn_DetWidth + band_) = 0.0;
						}
						band_ += 1.0;
					}
				}
			} else {
				band_ = 0.0;
				for (int t_355 = times (NUM_BANDS); t_355 > 0; --t_355) {
					band_dyn_defaults (band_);
					band_ += 1.0;
				}
			}
			if (version >= 112.0) {
				file_var (UI_Size);
				if (!yes (ui_size_valid (UI_Size))) {
					UI_Size = 0.0;
				}
			}
			if (version >= 113.0) {
				file_mem (Band_GainQ, numBands);
				file_mem (Band_Dyn_AutoThr, numBands);
				file_mem (Band_Spectral, numBands);
				file_mem (Band_SpecDensity, numBands);
				file_mem (Band_SpecTilt, numBands);
				reeq3_serialize_extra (0.0);
				if ((version >= 114.0) && (version < 127.0)) {
					skip_tb_state ();
				}
				if (version >= 115.0) {
					ext_serialize ();
				} else {
					Ext_Tag2 = (Ext_Tag3 = (Ext_Tag4 = 0.0));
				}
				if (version >= 116.0) {
					file_var (Ext_Style);
				} else {
					Ext_Style = 0.0;
				}
				if (version >= 117.0) {
					file_var (An_Bars);
				} else {
					An_Bars = 0.0;
				}
				if ((!same (An_Bars, 3.0) && !same (An_Bars, 6.0)) && !same (An_Bars, 12.0)) {
					An_Bars = 0.0;
				}
				if (version >= 118.0) {
					file_var (Phase_On);
				} else {
					Phase_On = 0.0;
				}
				if (version >= 119.0) {
					file_var (Scope_On);
				} else {
					Scope_On = 0.0;
				}
				if (version >= 120.0) {
					file_var (AB_Cur);
					file_mem (AB_HAS, 2.0);
					file_mem (AB_MEM, (2.0 * AB_SZ));
				} else {
					AB_Cur = 0.0;
					{ double& t_356 = m (AB_HAS + 0.0); t_356 = (m (AB_HAS + 1.0) = 0.0); };
				}
				AB_Cur = (yes (AB_Cur) ? 1.0 : 0.0);
				{ double& t_357 = m (AB_R + 0.0); t_357 = (m (AB_R + 1.0) = 0.0); };
				ab_t = 0.0;
				if (version >= 121.0) {
					file_var (EQM_Amount);
				} else {
					EQM_Amount = 100.0;
				}
				EQM_Amount = least (most (EQM_Amount, 0.0), 100.0);
				EQM_ApN = 0.0;
				if ((version >= 122.0) && (version < 127.0)) {
					skip_cl_state ();
				}
				if (version >= 123.0) {
					file_var (Ceiling_Value);
					file_var (Floor_Value);
					if (version < 127.0) {
						file_var (skip_v);
					}
				}
				if (version >= 124.0) {
					file_mem (Band_SpecMode, NUM_BANDS);
					file_mem (Band_Lin, NUM_BANDS);
					file_mem (Band_Brick, NUM_BANDS);
					file_var (AG_Mode);
					file_var (ADAA_On);
				} else {
					memset (Band_SpecMode, 0.0, NUM_BANDS);
					memset (Band_Lin, 0.0, NUM_BANDS);
					memset (Band_Brick, 0.0, NUM_BANDS);
					AG_Mode = 0.0;
					ADAA_On = 0.0;
				}
				if (version >= 125.0) {
					file_mem (Band_SpecSkew, NUM_BANDS);
				} else {
					memset (Band_SpecSkew, 0.0, NUM_BANDS);
				}
				if (version >= 126.0) {
					file_mem (Band_Char, NUM_BANDS);
					file_mem (Band_Ofs, NUM_BANDS);
					file_var (MS_Offset);
				} else {
					memset (Band_Char, 0.0, NUM_BANDS);
					memset (Band_Ofs, 0.0, NUM_BANDS);
				}
				MS_Offset = 0.0;
				if (version >= 128.0) {
					file_var (AG_LdB);
					file_var (AG_Held);
				} else {
					AG_LdB = (AG_Held = 0.0);
				}
				AG_LdB = least (most (AG_LdB, (-24.0)), 24.0);
				SM_Snap = 1.0;
				AG_Req = (AG_Meas = 0.0);
				ag_lgain = (ag_ltarget = ((yes (AutoGainEnabled) && yes (AG_Mode)) ? power (10.0, (AG_LdB / 20.0)) : 1.0));
			} else {
				band_ = 0.0;
				for (int t_358 = times (numBands); t_358 > 0; --t_358) {
					if (((same (m (Band_Type + band_), FILTER_PEAK) || same (m (Band_Type + band_), FILTER_LOW_SHELF)) || same (m (Band_Type + band_), FILTER_HIGH_SHELF)) || same (m (Band_Type + band_), FILTER_TILT_SHELF)) {
						m (Band_Slope + band_) = 1.0;
					}
					{ double& t_359 = m (Band_GainQ + band_); t_359 = ({ double& t_360 = m (Band_Dyn_AutoThr + band_); t_360 = (m (Band_Spectral + band_) = 0.0); }); };
					m (Band_SpecDensity + band_) = 50.0;
					m (Band_SpecTilt + band_) = 1.0;
					band_ += 1.0;
				}
			}
		} else {
			m (Band_Enabled + 0.0) = version;
			file_mem ((Band_Enabled + 1.0), 7.0);
			file_mem (Band_Group, 8.0);
			file_mem (Band_Type, 8.0);
			file_mem (Band_Frequency, 8.0);
			file_mem (Band_Gain, 8.0);
			file_mem (Band_Q, 8.0);
			file_mem (Band_Slope, 8.0);
			file_mem (Band_Dynamic_Range, 8.0);
			file_mem (Band_Red, 8.0);
			file_mem (Band_Green, 8.0);
			file_mem (Band_Blue, 8.0);
			band_ = 0.0;
			for (int t_361 = times (NUM_BANDS); t_361 > 0; --t_361) {
				band_dyn_defaults (band_);
				band_ += 1.0;
			}
		}
	} else {
		version = 128.0;
		file_var (version);
		file_var (NUM_BANDS);
		file_mem (Band_Enabled, NUM_BANDS);
		file_mem (Band_Group, NUM_BANDS);
		file_mem (Band_Type, NUM_BANDS);
		file_mem (Band_Frequency, NUM_BANDS);
		file_mem (Band_Gain, NUM_BANDS);
		file_mem (Band_Q, NUM_BANDS);
		file_mem (Band_Slope, NUM_BANDS);
		file_mem (Band_Dynamic_Range, NUM_BANDS);
		file_mem (Band_Red, NUM_BANDS);
		file_mem (Band_Green, NUM_BANDS);
		file_mem (Band_Blue, NUM_BANDS);
		file_mem (Band_Dyn_On, NUM_BANDS);
		file_mem (Band_Dyn_Thresh, NUM_BANDS);
		file_mem (Band_Dyn_Ratio, NUM_BANDS);
		file_mem (Band_Dyn_Attack, NUM_BANDS);
		file_mem (Band_Dyn_Release, NUM_BANDS);
		file_mem (Band_Dyn_Auto, NUM_BANDS);
		file_mem (Band_Dyn_Source, NUM_BANDS);
		file_mem (Band_Dyn_Link, NUM_BANDS);
		file_mem (Band_Dyn_DetFreq, NUM_BANDS);
		file_mem (Band_Dyn_DetWidth, NUM_BANDS);
		file_var (UI_Size);
		file_mem (Band_GainQ, NUM_BANDS);
		file_mem (Band_Dyn_AutoThr, NUM_BANDS);
		file_mem (Band_Spectral, NUM_BANDS);
		file_mem (Band_SpecDensity, NUM_BANDS);
		file_mem (Band_SpecTilt, NUM_BANDS);
		reeq3_serialize_extra (1.0);
		ext_serialize ();
		file_var (Ext_Style);
		file_var (An_Bars);
		file_var (Phase_On);
		file_var (Scope_On);
		file_var (AB_Cur);
		file_mem (AB_HAS, 2.0);
		file_mem (AB_MEM, (2.0 * AB_SZ));
		file_var (EQM_Amount);
		file_var (Ceiling_Value);
		file_var (Floor_Value);
		file_mem (Band_SpecMode, NUM_BANDS);
		file_mem (Band_Lin, NUM_BANDS);
		file_mem (Band_Brick, NUM_BANDS);
		file_var (AG_Mode);
		file_var (ADAA_On);
		file_mem (Band_SpecSkew, NUM_BANDS);
		file_mem (Band_Char, NUM_BANDS);
		file_mem (Band_Ofs, NUM_BANDS);
		file_var (MS_Offset);
		file_var (AG_LdB);
		file_var (AG_Held);
	}
	if (yes (SER_Read)) {
		flag_filter_update_all ();
		MixK = (least (most (Mix_Value, 0.0), 100.0) / 100.0);
		mix_last = (-1.0);
		update_state ();
		filters_to_sliders ();
	}
}

void run_block ()
{
	if (most (most (in_pk0, in_pk1), most (out_pk0, out_pk1)) > 3e-05) {
		Gfx_SigT = time_precise ();
	}
	AF_Clock += samplesblock;
	update_audio_filters ();
	if (yes (AF_Pending) || (AF_Job >= 0.0)) {
		ri_block_work ();
	}
	update_auto_gain ();
	pub_block ();
	if (ab_n > 0.0) {
		ab_bi = (ab_in / ab_n);
		ab_bo = (ab_out / ab_n);
		if (((ab_bi > 1e-07) && !yes (Delta_On)) && !yes (Listen_Process)) {
			ab_t = least ((ab_t + (ab_n / srate)), 3.0);
			ab_k = least (((ab_n / srate) / ab_t), 1.0);
			ab_si += (ab_k * (ab_bi - ab_si));
			ab_so += (ab_k * (ab_bo - ab_so));
			if ((ab_t >= 0.5) && (ab_si > 0.0)) {
				m (AB_R + AB_Cur) = (ab_so / ab_si);
			}
		}
		ab_in = (ab_out = (ab_n = 0.0));
	}
	Dyn_Active0 = (((yes (m (Band_Dyn_On + 0.0)) && same (m (Band_Enabled + 0.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 0.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active0)) {
		band_dyn_block (band1, 0.0);
	} else {
		m (Band_Dyn_Gain + 0.0) = 0.0;
		m (Band_Dyn_Level + 0.0) = (-150.0);
	}
	Dyn_Active1 = (((yes (m (Band_Dyn_On + 1.0)) && same (m (Band_Enabled + 1.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 1.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active1)) {
		band_dyn_block (band2, 1.0);
	} else {
		m (Band_Dyn_Gain + 1.0) = 0.0;
		m (Band_Dyn_Level + 1.0) = (-150.0);
	}
	Dyn_Active2 = (((yes (m (Band_Dyn_On + 2.0)) && same (m (Band_Enabled + 2.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 2.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active2)) {
		band_dyn_block (band3, 2.0);
	} else {
		m (Band_Dyn_Gain + 2.0) = 0.0;
		m (Band_Dyn_Level + 2.0) = (-150.0);
	}
	Dyn_Active3 = (((yes (m (Band_Dyn_On + 3.0)) && same (m (Band_Enabled + 3.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 3.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active3)) {
		band_dyn_block (band4, 3.0);
	} else {
		m (Band_Dyn_Gain + 3.0) = 0.0;
		m (Band_Dyn_Level + 3.0) = (-150.0);
	}
	Dyn_Active4 = (((yes (m (Band_Dyn_On + 4.0)) && same (m (Band_Enabled + 4.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 4.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active4)) {
		band_dyn_block (band5, 4.0);
	} else {
		m (Band_Dyn_Gain + 4.0) = 0.0;
		m (Band_Dyn_Level + 4.0) = (-150.0);
	}
	Dyn_Active5 = (((yes (m (Band_Dyn_On + 5.0)) && same (m (Band_Enabled + 5.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 5.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active5)) {
		band_dyn_block (band6, 5.0);
	} else {
		m (Band_Dyn_Gain + 5.0) = 0.0;
		m (Band_Dyn_Level + 5.0) = (-150.0);
	}
	Dyn_Active6 = (((yes (m (Band_Dyn_On + 6.0)) && same (m (Band_Enabled + 6.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 6.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active6)) {
		band_dyn_block (band7, 6.0);
	} else {
		m (Band_Dyn_Gain + 6.0) = 0.0;
		m (Band_Dyn_Level + 6.0) = (-150.0);
	}
	Dyn_Active7 = (((yes (m (Band_Dyn_On + 7.0)) && same (m (Band_Enabled + 7.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 7.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active7)) {
		band_dyn_block (band8, 7.0);
	} else {
		m (Band_Dyn_Gain + 7.0) = 0.0;
		m (Band_Dyn_Level + 7.0) = (-150.0);
	}
	Dyn_Active8 = (((yes (m (Band_Dyn_On + 8.0)) && same (m (Band_Enabled + 8.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 8.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active8)) {
		band_dyn_block (band9, 8.0);
	} else {
		m (Band_Dyn_Gain + 8.0) = 0.0;
		m (Band_Dyn_Level + 8.0) = (-150.0);
	}
	Dyn_Active9 = (((yes (m (Band_Dyn_On + 9.0)) && same (m (Band_Enabled + 9.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 9.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active9)) {
		band_dyn_block (band10, 9.0);
	} else {
		m (Band_Dyn_Gain + 9.0) = 0.0;
		m (Band_Dyn_Level + 9.0) = (-150.0);
	}
	Dyn_Active10 = (((yes (m (Band_Dyn_On + 10.0)) && same (m (Band_Enabled + 10.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 10.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active10)) {
		band_dyn_block (band11, 10.0);
	} else {
		m (Band_Dyn_Gain + 10.0) = 0.0;
		m (Band_Dyn_Level + 10.0) = (-150.0);
	}
	Dyn_Active11 = (((yes (m (Band_Dyn_On + 11.0)) && same (m (Band_Enabled + 11.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 11.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active11)) {
		band_dyn_block (band12, 11.0);
	} else {
		m (Band_Dyn_Gain + 11.0) = 0.0;
		m (Band_Dyn_Level + 11.0) = (-150.0);
	}
	Dyn_Active12 = (((yes (m (Band_Dyn_On + 12.0)) && same (m (Band_Enabled + 12.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 12.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active12)) {
		band_dyn_block (band13, 12.0);
	} else {
		m (Band_Dyn_Gain + 12.0) = 0.0;
		m (Band_Dyn_Level + 12.0) = (-150.0);
	}
	Dyn_Active13 = (((yes (m (Band_Dyn_On + 13.0)) && same (m (Band_Enabled + 13.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 13.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active13)) {
		band_dyn_block (band14, 13.0);
	} else {
		m (Band_Dyn_Gain + 13.0) = 0.0;
		m (Band_Dyn_Level + 13.0) = (-150.0);
	}
	Dyn_Active14 = (((yes (m (Band_Dyn_On + 14.0)) && same (m (Band_Enabled + 14.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 14.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active14)) {
		band_dyn_block (band15, 14.0);
	} else {
		m (Band_Dyn_Gain + 14.0) = 0.0;
		m (Band_Dyn_Level + 14.0) = (-150.0);
	}
	Dyn_Active15 = (((yes (m (Band_Dyn_On + 15.0)) && same (m (Band_Enabled + 15.0), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + 15.0)))) ? 1.0 : 0.0);
	if (yes (Dyn_Active15)) {
		band_dyn_block (band16, 15.0);
	} else {
		m (Band_Dyn_Gain + 15.0) = 0.0;
		m (Band_Dyn_Level + 15.0) = (-150.0);
	}
	LP_All = (same (Proc_Mode, 1.0) ? 1.0 : 0.0);
	LP_Mixed = (same (Proc_Mode, 2.0) ? 1.0 : 0.0);
	LP_Nat = (same (Proc_Mode, 3.0) ? 1.0 : 0.0);
	if (!same (LP_Nat, LP_NatLive)) {
		LP_NatLive = LP_Nat;
		NAT_Changed = 1.0;
		LP_Changed = 1.0;
	}
	lp_any = 0.0;
	LP_WANT_LEVELS = 0.0;
	LP_WANT_SC = 0.0;
	LP_DynAny = 0.0;
	MSR_Live = MSR_On;
	LP_ROT = MSR_Live;
	lp_b = 0.0;
	for (int t_362 = times (NUM_BANDS); t_362 > 0; --t_362) {
		lp_live = (same (m (Band_Enabled + lp_b), BAND_STATE_ENABLED) ? 1.0 : 0.0);
		lp_dyn = (((yes (lp_live) && yes (m (Band_Dyn_On + lp_b))) && yes (band_dyn_capable (m (Band_Type + lp_b)))) ? 1.0 : 0.0);
		lp_isspec = ((yes (lp_dyn) && yes (m (Band_Spectral + lp_b))) ? 1.0 : 0.0);
		lp_in = (yes (LP_All) ? lp_live : ((yes (lp_isspec) || ((yes (LP_Mixed) && yes (lp_live)) && yes (m (Band_Lin + lp_b)))) ? 1.0 : 0.0));
		if (yes (lp_live) && same (m (Band_Type + lp_b), FILTER_PHASE_ROT)) {
			lp_in = 1.0;
			LP_ROT = 1.0;
		}
		if (!same (lp_in, m (LP_Band + lp_b)) || !same (lp_isspec, m (LP_Spec + lp_b))) {
			m (LP_Band + lp_b) = lp_in;
			m (LP_Spec + lp_b) = lp_isspec;
			m (LP_Dirty + lp_b) = 1.0;
			LP_Changed = 1.0;
		}
		m (LP_DynB + lp_b) = ((yes (lp_in) && yes (lp_dyn)) ? 1.0 : 0.0);
		if (yes (lp_in)) {
			lp_any = 1.0;
			if (yes (lp_dyn)) {
				LP_DynAny = 1.0;
			}
			if (yes (lp_isspec)) {
				LP_WANT_LEVELS = 1.0;
				if (m (Band_Dyn_Source + lp_b) > 0.0) {
					LP_WANT_SC = 1.0;
					LP_SC_SRC = m (Band_Dyn_Source + lp_b);
				}
			}
		}
		lp_b += 1.0;
	}
	if (yes (MSR_Live)) {
		lp_any = 1.0;
	}
	if (!same (LP_ROT, LP_ROT)) {
		LP_ROT = LP_ROT;
		LP_Changed = 1.0;
	}
	ROT_SUM = (yes (MSR_On) ? (fabs (MSR_Mid) + fabs (MSR_Side)) : 0.0);
	lp_b = 0.0;
	for (int t_363 = times (NUM_BANDS); t_363 > 0; --t_363) {
		if (same (m (Band_Enabled + lp_b), BAND_STATE_ENABLED) && same (m (Band_Type + lp_b), FILTER_PHASE_ROT)) {
			ROT_SUM += fabs (rot_band_deg (lp_b));
		}
		lp_b += 1.0;
	}
	if (!same (ROT_SUM, ROT_SUM)) {
		ROT_SUM = ROT_SUM;
		MSR_KeyN = (-1.0);
		lp_b = 0.0;
		for (int t_364 = times (NUM_BANDS); t_364 > 0; --t_364) {
			if (same (m (Band_Type + lp_b), FILTER_PHASE_ROT)) {
				m (LP_Dirty + lp_b) = 1.0;
			}
			lp_b += 1.0;
		}
	}
	lp_want_l = least (((2048.0 * power (2.0, LP_Res)) * ((srate > 64000.0) ? 2.0 : 1.0)), LP_LMAX);
	ROT_N = (2.0 * lp_want_l);
	if (yes (LP_Nat) && !yes (lp_any)) {
		lp_want_l = ((512.0 * ((srate > 50000.0) ? 2.0 : 1.0)) * ((srate > 100000.0) ? 2.0 : 1.0));
	}
	if (yes (LP_Nat)) {
		lp_any = 1.0;
	}
	LP_On_New = lp_any;
	if (yes (LP_On_New) && (!yes (LP_On) || !same (lp_want_l, LP_L_Live))) {
		LP_L_Live = lp_want_l;
		lp_setup (lp_want_l);
		memset (LP_Dirty, 1.0, NUM_BANDS);
		memset (LP_SPG, 0.0, (NUM_BANDS * LP_ROW));
		LP_Changed = 1.0;
	}
	LP_On = LP_On_New;
	if (yes (LP_On)) {
		lp_b = 0.0;
		for (int t_365 = times (NUM_BANDS); t_365 > 0; --t_365) {
			if (yes (m (LP_Band + lp_b)) && yes (m (LP_Dirty + lp_b))) {
				m (LP_Dirty + lp_b) = 0.0;
				lp_fill_band (lp_b, lp_band_gain (lp_b));
				LP_Changed = 1.0;
			}
			lp_b += 1.0;
		}
		if (yes (LP_Nat)) {
			nat_update ();
		}
		if (yes (MSR_Live)) {
			msr_rows ();
		}
		if (yes (LP_Changed)) {
			LP_Changed = 0.0;
			lp_build ();
			nat_apply ();
			lp_design_full ();
		}
	}
	la_want = (yes (LP_On) ? 0.0 : (same (Lookahead_Value, 0.0) ? 0.0 : least (floor (((srate * (same (Lookahead_Value, 1.0) ? 0.001 : (same (Lookahead_Value, 2.0) ? 0.005 : 0.01))) + 0.5)), LA_MAX)));
	if (!same (la_want, la_len)) {
		la_len = la_want;
		la_pos = 0.0;
		memset (Dyn_LaBuf, 0.0, (4.0 * LA_MAX));
	}
	ofs_b = 0.0;
	OFS_LatTot = 0.0;
	for (int t_366 = times (NUM_BANDS); t_366 > 0; --t_366) {
		ofs_on = ((same (m (Band_Enabled + ofs_b), BAND_STATE_ENABLED) && (!same (m (Band_Ofs + ofs_b), 0.0) || (fabs (m (Band_OfsD + ofs_b)) > 0.0001))) ? 1.0 : 0.0);
		if (yes (ofs_on) && !yes (m (Band_OfsOn + ofs_b))) {
			memset ((Band_OfsM + (ofs_b * OFS_N)), 0.0, OFS_N);
			memset ((Band_OfsS + (ofs_b * OFS_N)), 0.0, OFS_N);
			memset ((Band_OfsL + (ofs_b * OFS_N)), 0.0, OFS_N);
			memset ((Band_OfsR + (ofs_b * OFS_N)), 0.0, OFS_N);
			m (Band_OfsMu + ofs_b) = (-1.0);
		}
		if (!yes (ofs_on)) {
			m (Band_OfsD + ofs_b) = 0.0;
		}
		m (Band_OfsOn + ofs_b) = ofs_on;
		if (yes (ofs_on)) {
			OFS_LatTot += MSD_C;
		}
		ofs_b += 1.0;
	}
	lp_pdc = (((((OFS_LatTot + la_len) + (yes (LP_On) ? LP_LAT : 0.0)) + ((Character > 0.0) ? OS_LAT : 0.0)) + ((Tx_Model > 0.0) ? OS_LAT : 0.0)) + (yes (MSD_On) ? MSD_C : 0.0));
	DL_LAT = (lp_pdc - ((Tx_Model > 0.0) ? OS_LAT : 0.0));
	if (!same (lp_pdc, pdc_delay)) {
		pdc_delay = lp_pdc;
		pdc_bot_ch = 0.0;
		pdc_top_ch = 2.0;
	}
	if (!same (play_state, la_play)) {
		la_play = play_state;
		if (la_len > 0.0) {
			memset (Dyn_LaBuf, 0.0, (4.0 * LA_MAX));
		}
	}
	Dyn_Any = ((((((((((((((((yes (Dyn_Active0) || yes (Dyn_Active1)) || yes (Dyn_Active2)) || yes (Dyn_Active3)) || yes (Dyn_Active4)) || yes (Dyn_Active5)) || yes (Dyn_Active6)) || yes (Dyn_Active7)) || yes (Dyn_Active8)) || yes (Dyn_Active9)) || yes (Dyn_Active10)) || yes (Dyn_Active11)) || yes (Dyn_Active12)) || yes (Dyn_Active13)) || yes (Dyn_Active14)) || yes (Dyn_Active15)) ? 1.0 : 0.0);
	Dyn_Active_Listen = (((((Dyn_Listen >= 0.0) && yes (m (Band_Dyn_On + Dyn_Listen))) && same (m (Band_Enabled + Dyn_Listen), BAND_STATE_ENABLED)) && yes (band_dyn_capable (m (Band_Type + Dyn_Listen)))) ? 1.0 : 0.0);
	Band_Process0 = (((band1.filter.nrun > 0.0) || !yes (ri_resting (band1.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 0.0))) {
		Band_Process0 = 0.0;
	}
	AF_Quick0 = ((m (Band_Group + 0.0) == 0.0) ? ri_fast_kind (band1.filter) : 0.0);
	Dyn_Par0 = ((((yes (Dyn_Active0) && !yes (m (LP_Band + 0.0))) && yes (band1.dpar)) && ((band1.pfilt.nrun > 0.0) || !yes (ri_resting (band1.pfilt)))) ? 1.0 : 0.0);
	Band_Process1 = (((band2.filter.nrun > 0.0) || !yes (ri_resting (band2.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 1.0))) {
		Band_Process1 = 0.0;
	}
	AF_Quick1 = ((m (Band_Group + 1.0) == 0.0) ? ri_fast_kind (band2.filter) : 0.0);
	Dyn_Par1 = ((((yes (Dyn_Active1) && !yes (m (LP_Band + 1.0))) && yes (band2.dpar)) && ((band2.pfilt.nrun > 0.0) || !yes (ri_resting (band2.pfilt)))) ? 1.0 : 0.0);
	Band_Process2 = (((band3.filter.nrun > 0.0) || !yes (ri_resting (band3.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 2.0))) {
		Band_Process2 = 0.0;
	}
	AF_Quick2 = ((m (Band_Group + 2.0) == 0.0) ? ri_fast_kind (band3.filter) : 0.0);
	Dyn_Par2 = ((((yes (Dyn_Active2) && !yes (m (LP_Band + 2.0))) && yes (band3.dpar)) && ((band3.pfilt.nrun > 0.0) || !yes (ri_resting (band3.pfilt)))) ? 1.0 : 0.0);
	Band_Process3 = (((band4.filter.nrun > 0.0) || !yes (ri_resting (band4.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 3.0))) {
		Band_Process3 = 0.0;
	}
	AF_Quick3 = ((m (Band_Group + 3.0) == 0.0) ? ri_fast_kind (band4.filter) : 0.0);
	Dyn_Par3 = ((((yes (Dyn_Active3) && !yes (m (LP_Band + 3.0))) && yes (band4.dpar)) && ((band4.pfilt.nrun > 0.0) || !yes (ri_resting (band4.pfilt)))) ? 1.0 : 0.0);
	Band_Process4 = (((band5.filter.nrun > 0.0) || !yes (ri_resting (band5.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 4.0))) {
		Band_Process4 = 0.0;
	}
	AF_Quick4 = ((m (Band_Group + 4.0) == 0.0) ? ri_fast_kind (band5.filter) : 0.0);
	Dyn_Par4 = ((((yes (Dyn_Active4) && !yes (m (LP_Band + 4.0))) && yes (band5.dpar)) && ((band5.pfilt.nrun > 0.0) || !yes (ri_resting (band5.pfilt)))) ? 1.0 : 0.0);
	Band_Process5 = (((band6.filter.nrun > 0.0) || !yes (ri_resting (band6.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 5.0))) {
		Band_Process5 = 0.0;
	}
	AF_Quick5 = ((m (Band_Group + 5.0) == 0.0) ? ri_fast_kind (band6.filter) : 0.0);
	Dyn_Par5 = ((((yes (Dyn_Active5) && !yes (m (LP_Band + 5.0))) && yes (band6.dpar)) && ((band6.pfilt.nrun > 0.0) || !yes (ri_resting (band6.pfilt)))) ? 1.0 : 0.0);
	Band_Process6 = (((band7.filter.nrun > 0.0) || !yes (ri_resting (band7.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 6.0))) {
		Band_Process6 = 0.0;
	}
	AF_Quick6 = ((m (Band_Group + 6.0) == 0.0) ? ri_fast_kind (band7.filter) : 0.0);
	Dyn_Par6 = ((((yes (Dyn_Active6) && !yes (m (LP_Band + 6.0))) && yes (band7.dpar)) && ((band7.pfilt.nrun > 0.0) || !yes (ri_resting (band7.pfilt)))) ? 1.0 : 0.0);
	Band_Process7 = (((band8.filter.nrun > 0.0) || !yes (ri_resting (band8.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 7.0))) {
		Band_Process7 = 0.0;
	}
	AF_Quick7 = ((m (Band_Group + 7.0) == 0.0) ? ri_fast_kind (band8.filter) : 0.0);
	Dyn_Par7 = ((((yes (Dyn_Active7) && !yes (m (LP_Band + 7.0))) && yes (band8.dpar)) && ((band8.pfilt.nrun > 0.0) || !yes (ri_resting (band8.pfilt)))) ? 1.0 : 0.0);
	Band_Process8 = (((band9.filter.nrun > 0.0) || !yes (ri_resting (band9.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 8.0))) {
		Band_Process8 = 0.0;
	}
	AF_Quick8 = ((m (Band_Group + 8.0) == 0.0) ? ri_fast_kind (band9.filter) : 0.0);
	Dyn_Par8 = ((((yes (Dyn_Active8) && !yes (m (LP_Band + 8.0))) && yes (band9.dpar)) && ((band9.pfilt.nrun > 0.0) || !yes (ri_resting (band9.pfilt)))) ? 1.0 : 0.0);
	Band_Process9 = (((band10.filter.nrun > 0.0) || !yes (ri_resting (band10.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 9.0))) {
		Band_Process9 = 0.0;
	}
	AF_Quick9 = ((m (Band_Group + 9.0) == 0.0) ? ri_fast_kind (band10.filter) : 0.0);
	Dyn_Par9 = ((((yes (Dyn_Active9) && !yes (m (LP_Band + 9.0))) && yes (band10.dpar)) && ((band10.pfilt.nrun > 0.0) || !yes (ri_resting (band10.pfilt)))) ? 1.0 : 0.0);
	Band_Process10 = (((band11.filter.nrun > 0.0) || !yes (ri_resting (band11.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 10.0))) {
		Band_Process10 = 0.0;
	}
	AF_Quick10 = ((m (Band_Group + 10.0) == 0.0) ? ri_fast_kind (band11.filter) : 0.0);
	Dyn_Par10 = ((((yes (Dyn_Active10) && !yes (m (LP_Band + 10.0))) && yes (band11.dpar)) && ((band11.pfilt.nrun > 0.0) || !yes (ri_resting (band11.pfilt)))) ? 1.0 : 0.0);
	Band_Process11 = (((band12.filter.nrun > 0.0) || !yes (ri_resting (band12.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 11.0))) {
		Band_Process11 = 0.0;
	}
	AF_Quick11 = ((m (Band_Group + 11.0) == 0.0) ? ri_fast_kind (band12.filter) : 0.0);
	Dyn_Par11 = ((((yes (Dyn_Active11) && !yes (m (LP_Band + 11.0))) && yes (band12.dpar)) && ((band12.pfilt.nrun > 0.0) || !yes (ri_resting (band12.pfilt)))) ? 1.0 : 0.0);
	Band_Process12 = (((band13.filter.nrun > 0.0) || !yes (ri_resting (band13.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 12.0))) {
		Band_Process12 = 0.0;
	}
	AF_Quick12 = ((m (Band_Group + 12.0) == 0.0) ? ri_fast_kind (band13.filter) : 0.0);
	Dyn_Par12 = ((((yes (Dyn_Active12) && !yes (m (LP_Band + 12.0))) && yes (band13.dpar)) && ((band13.pfilt.nrun > 0.0) || !yes (ri_resting (band13.pfilt)))) ? 1.0 : 0.0);
	Band_Process13 = (((band14.filter.nrun > 0.0) || !yes (ri_resting (band14.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 13.0))) {
		Band_Process13 = 0.0;
	}
	AF_Quick13 = ((m (Band_Group + 13.0) == 0.0) ? ri_fast_kind (band14.filter) : 0.0);
	Dyn_Par13 = ((((yes (Dyn_Active13) && !yes (m (LP_Band + 13.0))) && yes (band14.dpar)) && ((band14.pfilt.nrun > 0.0) || !yes (ri_resting (band14.pfilt)))) ? 1.0 : 0.0);
	Band_Process14 = (((band15.filter.nrun > 0.0) || !yes (ri_resting (band15.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 14.0))) {
		Band_Process14 = 0.0;
	}
	AF_Quick14 = ((m (Band_Group + 14.0) == 0.0) ? ri_fast_kind (band15.filter) : 0.0);
	Dyn_Par14 = ((((yes (Dyn_Active14) && !yes (m (LP_Band + 14.0))) && yes (band15.dpar)) && ((band15.pfilt.nrun > 0.0) || !yes (ri_resting (band15.pfilt)))) ? 1.0 : 0.0);
	Band_Process15 = (((band16.filter.nrun > 0.0) || !yes (ri_resting (band16.filter))) ? 1.0 : 0.0);
	if (yes (m (LP_Band + 15.0))) {
		Band_Process15 = 0.0;
	}
	AF_Quick15 = ((m (Band_Group + 15.0) == 0.0) ? ri_fast_kind (band16.filter) : 0.0);
	Dyn_Par15 = ((((yes (Dyn_Active15) && !yes (m (LP_Band + 15.0))) && yes (band16.dpar)) && ((band16.pfilt.nrun > 0.0) || !yes (ri_resting (band16.pfilt)))) ? 1.0 : 0.0);
	m (Band_Post + 0.0) = ((same (m (Band_Enabled + 0.0), BAND_STATE_ENABLED) && (((m (Band_Char + 0.0) > 0.0) || !same (m (Band_Ofs + 0.0), 0.0)) || (fabs (band1.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 0.0))) {
		band_post_set (band1, 0.0);
	}
	m (Band_Post + 1.0) = ((same (m (Band_Enabled + 1.0), BAND_STATE_ENABLED) && (((m (Band_Char + 1.0) > 0.0) || !same (m (Band_Ofs + 1.0), 0.0)) || (fabs (band2.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 1.0))) {
		band_post_set (band2, 1.0);
	}
	m (Band_Post + 2.0) = ((same (m (Band_Enabled + 2.0), BAND_STATE_ENABLED) && (((m (Band_Char + 2.0) > 0.0) || !same (m (Band_Ofs + 2.0), 0.0)) || (fabs (band3.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 2.0))) {
		band_post_set (band3, 2.0);
	}
	m (Band_Post + 3.0) = ((same (m (Band_Enabled + 3.0), BAND_STATE_ENABLED) && (((m (Band_Char + 3.0) > 0.0) || !same (m (Band_Ofs + 3.0), 0.0)) || (fabs (band4.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 3.0))) {
		band_post_set (band4, 3.0);
	}
	m (Band_Post + 4.0) = ((same (m (Band_Enabled + 4.0), BAND_STATE_ENABLED) && (((m (Band_Char + 4.0) > 0.0) || !same (m (Band_Ofs + 4.0), 0.0)) || (fabs (band5.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 4.0))) {
		band_post_set (band5, 4.0);
	}
	m (Band_Post + 5.0) = ((same (m (Band_Enabled + 5.0), BAND_STATE_ENABLED) && (((m (Band_Char + 5.0) > 0.0) || !same (m (Band_Ofs + 5.0), 0.0)) || (fabs (band6.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 5.0))) {
		band_post_set (band6, 5.0);
	}
	m (Band_Post + 6.0) = ((same (m (Band_Enabled + 6.0), BAND_STATE_ENABLED) && (((m (Band_Char + 6.0) > 0.0) || !same (m (Band_Ofs + 6.0), 0.0)) || (fabs (band7.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 6.0))) {
		band_post_set (band7, 6.0);
	}
	m (Band_Post + 7.0) = ((same (m (Band_Enabled + 7.0), BAND_STATE_ENABLED) && (((m (Band_Char + 7.0) > 0.0) || !same (m (Band_Ofs + 7.0), 0.0)) || (fabs (band8.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 7.0))) {
		band_post_set (band8, 7.0);
	}
	m (Band_Post + 8.0) = ((same (m (Band_Enabled + 8.0), BAND_STATE_ENABLED) && (((m (Band_Char + 8.0) > 0.0) || !same (m (Band_Ofs + 8.0), 0.0)) || (fabs (band9.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 8.0))) {
		band_post_set (band9, 8.0);
	}
	m (Band_Post + 9.0) = ((same (m (Band_Enabled + 9.0), BAND_STATE_ENABLED) && (((m (Band_Char + 9.0) > 0.0) || !same (m (Band_Ofs + 9.0), 0.0)) || (fabs (band10.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 9.0))) {
		band_post_set (band10, 9.0);
	}
	m (Band_Post + 10.0) = ((same (m (Band_Enabled + 10.0), BAND_STATE_ENABLED) && (((m (Band_Char + 10.0) > 0.0) || !same (m (Band_Ofs + 10.0), 0.0)) || (fabs (band11.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 10.0))) {
		band_post_set (band11, 10.0);
	}
	m (Band_Post + 11.0) = ((same (m (Band_Enabled + 11.0), BAND_STATE_ENABLED) && (((m (Band_Char + 11.0) > 0.0) || !same (m (Band_Ofs + 11.0), 0.0)) || (fabs (band12.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 11.0))) {
		band_post_set (band12, 11.0);
	}
	m (Band_Post + 12.0) = ((same (m (Band_Enabled + 12.0), BAND_STATE_ENABLED) && (((m (Band_Char + 12.0) > 0.0) || !same (m (Band_Ofs + 12.0), 0.0)) || (fabs (band13.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 12.0))) {
		band_post_set (band13, 12.0);
	}
	m (Band_Post + 13.0) = ((same (m (Band_Enabled + 13.0), BAND_STATE_ENABLED) && (((m (Band_Char + 13.0) > 0.0) || !same (m (Band_Ofs + 13.0), 0.0)) || (fabs (band14.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 13.0))) {
		band_post_set (band14, 13.0);
	}
	m (Band_Post + 14.0) = ((same (m (Band_Enabled + 14.0), BAND_STATE_ENABLED) && (((m (Band_Char + 14.0) > 0.0) || !same (m (Band_Ofs + 14.0), 0.0)) || (fabs (band15.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 14.0))) {
		band_post_set (band15, 14.0);
	}
	m (Band_Post + 15.0) = ((same (m (Band_Enabled + 15.0), BAND_STATE_ENABLED) && (((m (Band_Char + 15.0) > 0.0) || !same (m (Band_Ofs + 15.0), 0.0)) || (fabs (band16.ofd) > 0.0001))) ? 1.0 : 0.0);
	if (yes (m (Band_Post + 15.0))) {
		band_post_set (band16, 15.0);
	}
	Band_Group0 = m (Band_Group + 0.0);
	Band_Group1 = m (Band_Group + 1.0);
	Band_Group2 = m (Band_Group + 2.0);
	Band_Group3 = m (Band_Group + 3.0);
	Band_Group4 = m (Band_Group + 4.0);
	Band_Group5 = m (Band_Group + 5.0);
	Band_Group6 = m (Band_Group + 6.0);
	Band_Group7 = m (Band_Group + 7.0);
	Band_Group8 = m (Band_Group + 8.0);
	Band_Group9 = m (Band_Group + 9.0);
	Band_Group10 = m (Band_Group + 10.0);
	Band_Group11 = m (Band_Group + 11.0);
	Band_Group12 = m (Band_Group + 12.0);
	Band_Group13 = m (Band_Group + 13.0);
	Band_Group14 = m (Band_Group + 14.0);
	Band_Group15 = m (Band_Group + 15.0);
	Listen_Process = (((yes (do_listen) || !same (listen_node, (-1.0))) || !yes (ivf_is_resting (listen_filter))) ? 1.0 : 0.0);
	ag_block_target = ((yes (AutoGainEnabled) && !yes (AG_Mode)) ? AG_Target : 1.0);
	if (yes (AutoGainEnabled) && yes (AG_Mode)) {
		if (!yes (AG_Held) && !yes (AG_Meas)) {
			AG_Req = 1.0;
		}
		if (yes (AG_Req)) {
			AG_Req = 0.0;
			AG_Meas = 1.0;
			AG_Held = 0.0;
			AG_T = (AG_Si = (AG_So = 0.0));
			AG_Ed = (AG_Ew = (AG_En = 0.0));
			AG_Wait = ((AG_SETTLE * srate) + pdc_delay);
		} else if (yes (AG_Meas) && (AG_En > 0.0)) {
			if (AG_Wait > 0.0) {
				AG_Wait -= AG_En;
			} else if (((AG_Ed > (AG_GATE * AG_En)) && (AG_Ew > (1e-10 * AG_En))) && !yes (Delta_On)) {
				AG_Si += AG_Ed;
				AG_So += AG_Ew;
				AG_T += (AG_En / srate);
				if (AG_T >= AG_FIRST) {
					AG_LdB = least (most ((10.0 * log10 ((AG_Si / AG_So))), (-24.0)), 24.0);
				}
				if (AG_T >= AG_LEN) {
					AG_Meas = 0.0;
					AG_Held = 1.0;
				}
			}
			AG_Ed = (AG_Ew = (AG_En = 0.0));
		}
		ag_ltarget = power (10.0, (AG_LdB / 20.0));
	} else {
		AG_Meas = 0.0;
		ag_ltarget = 1.0;
	}
	if (!same (play_state, sm_play)) {
		sm_play = play_state;
		SM_Snap = 1.0;
	}
	om_ml = gainML;
	om_sr = gainSR;
	om_pm = MidPolarity;
	om_ps = SidePolarity;
	om_ms = (same (Stereo_Mode, 0.0) ? 1.0 : 0.0);
	om_db = gainDb;
	Out_MS = ((((!same (om_ml, 1.0) || !same (om_sr, 1.0)) || yes (om_pm)) || yes (om_ps)) ? 1.0 : 0.0);
	om_in = gainIn;
	sm_to (smIn, om_in);
	mx_pair (mxOut, om_ms, (yes (om_pm) ? (-om_ml) : om_ml), (yes (om_ps) ? (-om_sr) : om_sr), om_db);
	sm_to (smMix, MixK);
	sm_to (smDelta, (yes (Delta_On) ? 1.0 : 0.0));
	sm_to (smDrive, power (10.0, (least (most (Tx_Drive, 0.0), 36.0) / 20.0)));
	Tx_DriveGain = smDrive.v;
	Tx_Model = (yes (Tx_On) ? ((Tx_Type >= 0.5) ? 2.0 : 1.0) : 0.0);
	if (!same (Tx_Model, Tx_Live) && ((yes (SM_Snap) || same (Tx_Live, 0.0)) || same (smTx.v, 0.0))) {
		Tx_Live = Tx_Model;
		if (Tx_Live > 0.0) {
			tx_reset (tx0);
			tx_reset (tx1);
			ne_reset (ne0);
			ne_reset (ne1);
		}
	}
	sm_to (smTx, (((Tx_Model > 0.0) && same (Tx_Model, Tx_Live)) ? 1.0 : 0.0));
	op_p = least (most ((Out_Pan / 100.0), (-1.0)), 1.0);
	Out_PanG0 = ((op_p > 0.0) ? (1.0 - op_p) : 1.0);
	Out_PanG1 = ((op_p < 0.0) ? (1.0 + op_p) : 1.0);
	Out_PanOn = (!same (op_p, 0.0) ? 1.0 : 0.0);
	om_pan = Out_PanMode;
	mx_pair (mxPan, om_pan, Out_PanG0, Out_PanG1, 1.0);
	if (!same (Character, chr_mode_live) && ((yes (SM_Snap) || (chr_mode_live <= 0.0)) || same (smChr.v, 0.0))) {
		chr_mode_live = Character;
		if (Character > 0.0) {
			chr_set (Character);
		}
		chr_init ();
		chr_dc0 = (chr_dc1 = (chr_dx0 = (chr_dx1 = 0.0)));
	}
	sm_to (smChr, (((Character > 0.0) && same (Character, chr_mode_live)) ? 1.0 : 0.0));
	SM_Snap = 0.0;
	if (!same (CHR_HQ, Quality)) {
		CHR_HQ = Quality;
		chr_init ();
	}
	OS_Q = least (most (floor ((Quality + 0.5)), 0.0), 2.0);
	if (!same (OS_Q, OS_Live)) {
		OS_Live = OS_Q;
		OS_FAC = (same (OS_Q, 0.0) ? 1.0 : (same (OS_Q, 1.0) ? 2.0 : 4.0));
		OS_LAT = os_latency (OS_Q);
		os_clear (ocu1L);
		os_clear (ocu1R);
		os_clear (ocu2L);
		os_clear (ocu2R);
		os_clear (ocd2L);
		os_clear (ocd2R);
		os_clear (ocd1L);
		os_clear (ocd1R);
		os_clear (otu1L);
		os_clear (otu1R);
		os_clear (otu2L);
		os_clear (otu2R);
		os_clear (otd2L);
		os_clear (otd2R);
		os_clear (otd1L);
		os_clear (otd1R);
		tx_setup ((srate * OS_FAC));
		ne_setup ((srate * OS_FAC));
		tx_reset (tx0);
		tx_reset (tx1);
		ne_reset (ne0);
		ne_reset (ne1);
		chr_aa_reset (caL);
		chr_aa_reset (caR);
		frac_set (cfdL, (0.5 / OS_FAC));
		frac_set (cfdR, (0.5 / OS_FAC));
		frac_set (tfdL, (0.5 / OS_FAC));
		frac_set (tfdR, (0.5 / OS_FAC));
		frac_set (dfdL, (0.5 / OS_FAC));
		frac_set (dfdR, (0.5 / OS_FAC));
	}
	if (!same (Bypass_Value, bp_last)) {
		bp_last = Bypass_Value;
	}
	if (!same (MSD_On, MSD_Live)) {
		MSD_Live = MSD_On;
		if (yes (MSD_On)) {
			msd_clear ();
		}
	}
	chr_hp = (1.0 - exp ((((-2.0) * 3.141592653589793) * (5.0 / srate))));
}

void run_sample ()
{
	bp_in0 = spl[0];
	bp_in1 = spl[1];
	spl[0] += 1e-10;
	spl[1] += 1e-10;
	if (smIn.n > 0.0) {
		om_in = sm_step (smIn);
	}
	spl[0] *= om_in;
	spl[1] *= om_in;
	in_pk0 = most (in_pk0, fabs (spl[0]));
	in_pk1 = most (in_pk1, fabs (spl[1]));
	pub_in = ((spl[0] + spl[1]) * 0.5);
	m (DL_L + DL_POS) = spl[0];
	m (DL_R + DL_POS) = spl[1];
	ab_in += ((spl[0] * spl[0]) + (spl[1] * spl[1]));
	if (yes (Dyn_Any)) {
		if (yes (Dyn_Active0)) {
			band_dyn_tick (band1, 0.0, Band_Group0, m (Band_Dyn_Source + 0.0));
		}
		if (yes (Dyn_Active1)) {
			band_dyn_tick (band2, 1.0, Band_Group1, m (Band_Dyn_Source + 1.0));
		}
		if (yes (Dyn_Active2)) {
			band_dyn_tick (band3, 2.0, Band_Group2, m (Band_Dyn_Source + 2.0));
		}
		if (yes (Dyn_Active3)) {
			band_dyn_tick (band4, 3.0, Band_Group3, m (Band_Dyn_Source + 3.0));
		}
		if (yes (Dyn_Active4)) {
			band_dyn_tick (band5, 4.0, Band_Group4, m (Band_Dyn_Source + 4.0));
		}
		if (yes (Dyn_Active5)) {
			band_dyn_tick (band6, 5.0, Band_Group5, m (Band_Dyn_Source + 5.0));
		}
		if (yes (Dyn_Active6)) {
			band_dyn_tick (band7, 6.0, Band_Group6, m (Band_Dyn_Source + 6.0));
		}
		if (yes (Dyn_Active7)) {
			band_dyn_tick (band8, 7.0, Band_Group7, m (Band_Dyn_Source + 7.0));
		}
		if (yes (Dyn_Active8)) {
			band_dyn_tick (band9, 8.0, Band_Group8, m (Band_Dyn_Source + 8.0));
		}
		if (yes (Dyn_Active9)) {
			band_dyn_tick (band10, 9.0, Band_Group9, m (Band_Dyn_Source + 9.0));
		}
		if (yes (Dyn_Active10)) {
			band_dyn_tick (band11, 10.0, Band_Group10, m (Band_Dyn_Source + 10.0));
		}
		if (yes (Dyn_Active11)) {
			band_dyn_tick (band12, 11.0, Band_Group11, m (Band_Dyn_Source + 11.0));
		}
		if (yes (Dyn_Active12)) {
			band_dyn_tick (band13, 12.0, Band_Group12, m (Band_Dyn_Source + 12.0));
		}
		if (yes (Dyn_Active13)) {
			band_dyn_tick (band14, 13.0, Band_Group13, m (Band_Dyn_Source + 13.0));
		}
		if (yes (Dyn_Active14)) {
			band_dyn_tick (band15, 14.0, Band_Group14, m (Band_Dyn_Source + 14.0));
		}
		if (yes (Dyn_Active15)) {
			band_dyn_tick (band16, 15.0, Band_Group15, m (Band_Dyn_Source + 15.0));
		}
	}
	if (Ghost_Band >= 0.0) {
		gs_src = m (Band_Dyn_Source + Ghost_Band);
		gs_grp = m (Band_Group + Ghost_Band);
		if (gs_src > 0.0) {
			gs_l = spl_at ((2.0 * gs_src));
			gs_r = spl_at (((2.0 * gs_src) + 1.0));
		} else {
			gs_l = spl[0];
			gs_r = spl[1];
		}
		spectrum_sample6 (((gs_grp <= 1.0) ? ((gs_l + gs_r) * 0.5) : (same (gs_grp, 2.0) ? ((gs_l - gs_r) * 0.5) : (same (gs_grp, 3.0) ? gs_l : gs_r))));
	}
	if (la_len > 0.0) {
		la_i = (Dyn_LaBuf + (4.0 * la_pos));
		la_t = m (la_i + 0.0);
		m (la_i + 0.0) = spl[0];
		spl[0] = la_t;
		la_t = m (la_i + 1.0);
		m (la_i + 1.0) = spl[1];
		spl[1] = la_t;
		if (Dyn_Listen >= 0.0) {
			la_t = m (la_i + 2.0);
			m (la_i + 2.0) = Dyn_ListenL;
			Dyn_ListenL = la_t;
			la_t = m (la_i + 3.0);
			m (la_i + 3.0) = Dyn_ListenR;
			Dyn_ListenR = la_t;
		}
		if (({ double t_367 = (la_pos += 1.0); (t_367 >= la_len); })) {
			la_pos = 0.0;
		}
	}
	if (yes (Show_PreEQ)) {
		if (same (SPEC_MODE, 0.0)) {
			spectrum_sample2 ((spl[0] + spl[1]));
		} else if (same (SPEC_MODE, 1.0)) {
			spectrum_sample2 (((spl[0] + spl[1]) * 0.5));
		} else if (same (SPEC_MODE, 2.0)) {
			spectrum_sample2 (((spl[0] - spl[1]) * 0.5));
		} else if (same (SPEC_MODE, 3.0)) {
			spectrum_sample2 (((spl[0] + spl[1]) * 0.5));
			spectrum_sample3 (((spl[0] - spl[1]) * 0.5));
		} else if (same (SPEC_MODE, 4.0)) {
			spectrum_sample2 (spl[0]);
		}
		if (same (SPEC_MODE, 5.0)) {
			spectrum_sample2 (spl[1]);
		} else if (same (SPEC_MODE, 6.0)) {
			spectrum_sample2 (spl[0]);
			spectrum_sample3 (spl[1]);
		}
	}
	if (yes (Listen_Process)) {
		ivf_tick (listen_filter);
	}
	if (!yes (Listen_Process)) {
		if (yes (Band_Process0)) {
			if (yes (AF_Quick0)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick0 == 1.0) {
					ip_unity3 (band1.filter.s1, af_io);
				} else if (AF_Quick0 == 2.0) {
					ip_zero3 (band1.filter.s1, af_io);
				} else if (AF_Quick0 == 3.0) {
					ip_gain3 (band1.filter.s1, af_io);
				} else if (AF_Quick0 == 4.0) {
					ip_allpass2 (band1.filter.s1, af_io);
				} else if (AF_Quick0 == 5.0) {
					ip_zero2 (band1.filter.s1, af_io);
				} else if (AF_Quick0 == 6.0) {
					ip_unity2 (band1.filter.s1, af_io);
				} else {
					ip_notch_parallel (band1.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group0;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band1.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band1.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par0)) {
			band_par (band1, Band_Group0);
		}
		if (yes (m (Band_Post + 0.0))) {
			band_post (band1, 0.0, Band_Group0);
		}
		if (yes (Band_Process1)) {
			if (yes (AF_Quick1)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick1 == 1.0) {
					ip_unity3 (band2.filter.s1, af_io);
				} else if (AF_Quick1 == 2.0) {
					ip_zero3 (band2.filter.s1, af_io);
				} else if (AF_Quick1 == 3.0) {
					ip_gain3 (band2.filter.s1, af_io);
				} else if (AF_Quick1 == 4.0) {
					ip_allpass2 (band2.filter.s1, af_io);
				} else if (AF_Quick1 == 5.0) {
					ip_zero2 (band2.filter.s1, af_io);
				} else if (AF_Quick1 == 6.0) {
					ip_unity2 (band2.filter.s1, af_io);
				} else {
					ip_notch_parallel (band2.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group1;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band2.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band2.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par1)) {
			band_par (band2, Band_Group1);
		}
		if (yes (m (Band_Post + 1.0))) {
			band_post (band2, 1.0, Band_Group1);
		}
		if (yes (Band_Process2)) {
			if (yes (AF_Quick2)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick2 == 1.0) {
					ip_unity3 (band3.filter.s1, af_io);
				} else if (AF_Quick2 == 2.0) {
					ip_zero3 (band3.filter.s1, af_io);
				} else if (AF_Quick2 == 3.0) {
					ip_gain3 (band3.filter.s1, af_io);
				} else if (AF_Quick2 == 4.0) {
					ip_allpass2 (band3.filter.s1, af_io);
				} else if (AF_Quick2 == 5.0) {
					ip_zero2 (band3.filter.s1, af_io);
				} else if (AF_Quick2 == 6.0) {
					ip_unity2 (band3.filter.s1, af_io);
				} else {
					ip_notch_parallel (band3.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group2;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band3.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band3.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par2)) {
			band_par (band3, Band_Group2);
		}
		if (yes (m (Band_Post + 2.0))) {
			band_post (band3, 2.0, Band_Group2);
		}
		if (yes (Band_Process3)) {
			if (yes (AF_Quick3)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick3 == 1.0) {
					ip_unity3 (band4.filter.s1, af_io);
				} else if (AF_Quick3 == 2.0) {
					ip_zero3 (band4.filter.s1, af_io);
				} else if (AF_Quick3 == 3.0) {
					ip_gain3 (band4.filter.s1, af_io);
				} else if (AF_Quick3 == 4.0) {
					ip_allpass2 (band4.filter.s1, af_io);
				} else if (AF_Quick3 == 5.0) {
					ip_zero2 (band4.filter.s1, af_io);
				} else if (AF_Quick3 == 6.0) {
					ip_unity2 (band4.filter.s1, af_io);
				} else {
					ip_notch_parallel (band4.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group3;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band4.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band4.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par3)) {
			band_par (band4, Band_Group3);
		}
		if (yes (m (Band_Post + 3.0))) {
			band_post (band4, 3.0, Band_Group3);
		}
		if (yes (Band_Process4)) {
			if (yes (AF_Quick4)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick4 == 1.0) {
					ip_unity3 (band5.filter.s1, af_io);
				} else if (AF_Quick4 == 2.0) {
					ip_zero3 (band5.filter.s1, af_io);
				} else if (AF_Quick4 == 3.0) {
					ip_gain3 (band5.filter.s1, af_io);
				} else if (AF_Quick4 == 4.0) {
					ip_allpass2 (band5.filter.s1, af_io);
				} else if (AF_Quick4 == 5.0) {
					ip_zero2 (band5.filter.s1, af_io);
				} else if (AF_Quick4 == 6.0) {
					ip_unity2 (band5.filter.s1, af_io);
				} else {
					ip_notch_parallel (band5.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group4;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band5.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band5.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par4)) {
			band_par (band5, Band_Group4);
		}
		if (yes (m (Band_Post + 4.0))) {
			band_post (band5, 4.0, Band_Group4);
		}
		if (yes (Band_Process5)) {
			if (yes (AF_Quick5)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick5 == 1.0) {
					ip_unity3 (band6.filter.s1, af_io);
				} else if (AF_Quick5 == 2.0) {
					ip_zero3 (band6.filter.s1, af_io);
				} else if (AF_Quick5 == 3.0) {
					ip_gain3 (band6.filter.s1, af_io);
				} else if (AF_Quick5 == 4.0) {
					ip_allpass2 (band6.filter.s1, af_io);
				} else if (AF_Quick5 == 5.0) {
					ip_zero2 (band6.filter.s1, af_io);
				} else if (AF_Quick5 == 6.0) {
					ip_unity2 (band6.filter.s1, af_io);
				} else {
					ip_notch_parallel (band6.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group5;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band6.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band6.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par5)) {
			band_par (band6, Band_Group5);
		}
		if (yes (m (Band_Post + 5.0))) {
			band_post (band6, 5.0, Band_Group5);
		}
		if (yes (Band_Process6)) {
			if (yes (AF_Quick6)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick6 == 1.0) {
					ip_unity3 (band7.filter.s1, af_io);
				} else if (AF_Quick6 == 2.0) {
					ip_zero3 (band7.filter.s1, af_io);
				} else if (AF_Quick6 == 3.0) {
					ip_gain3 (band7.filter.s1, af_io);
				} else if (AF_Quick6 == 4.0) {
					ip_allpass2 (band7.filter.s1, af_io);
				} else if (AF_Quick6 == 5.0) {
					ip_zero2 (band7.filter.s1, af_io);
				} else if (AF_Quick6 == 6.0) {
					ip_unity2 (band7.filter.s1, af_io);
				} else {
					ip_notch_parallel (band7.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group6;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band7.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band7.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par6)) {
			band_par (band7, Band_Group6);
		}
		if (yes (m (Band_Post + 6.0))) {
			band_post (band7, 6.0, Band_Group6);
		}
		if (yes (Band_Process7)) {
			if (yes (AF_Quick7)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick7 == 1.0) {
					ip_unity3 (band8.filter.s1, af_io);
				} else if (AF_Quick7 == 2.0) {
					ip_zero3 (band8.filter.s1, af_io);
				} else if (AF_Quick7 == 3.0) {
					ip_gain3 (band8.filter.s1, af_io);
				} else if (AF_Quick7 == 4.0) {
					ip_allpass2 (band8.filter.s1, af_io);
				} else if (AF_Quick7 == 5.0) {
					ip_zero2 (band8.filter.s1, af_io);
				} else if (AF_Quick7 == 6.0) {
					ip_unity2 (band8.filter.s1, af_io);
				} else {
					ip_notch_parallel (band8.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group7;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band8.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band8.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par7)) {
			band_par (band8, Band_Group7);
		}
		if (yes (m (Band_Post + 7.0))) {
			band_post (band8, 7.0, Band_Group7);
		}
		if (yes (Band_Process8)) {
			if (yes (AF_Quick8)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick8 == 1.0) {
					ip_unity3 (band9.filter.s1, af_io);
				} else if (AF_Quick8 == 2.0) {
					ip_zero3 (band9.filter.s1, af_io);
				} else if (AF_Quick8 == 3.0) {
					ip_gain3 (band9.filter.s1, af_io);
				} else if (AF_Quick8 == 4.0) {
					ip_allpass2 (band9.filter.s1, af_io);
				} else if (AF_Quick8 == 5.0) {
					ip_zero2 (band9.filter.s1, af_io);
				} else if (AF_Quick8 == 6.0) {
					ip_unity2 (band9.filter.s1, af_io);
				} else {
					ip_notch_parallel (band9.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group8;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band9.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band9.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par8)) {
			band_par (band9, Band_Group8);
		}
		if (yes (m (Band_Post + 8.0))) {
			band_post (band9, 8.0, Band_Group8);
		}
		if (yes (Band_Process9)) {
			if (yes (AF_Quick9)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick9 == 1.0) {
					ip_unity3 (band10.filter.s1, af_io);
				} else if (AF_Quick9 == 2.0) {
					ip_zero3 (band10.filter.s1, af_io);
				} else if (AF_Quick9 == 3.0) {
					ip_gain3 (band10.filter.s1, af_io);
				} else if (AF_Quick9 == 4.0) {
					ip_allpass2 (band10.filter.s1, af_io);
				} else if (AF_Quick9 == 5.0) {
					ip_zero2 (band10.filter.s1, af_io);
				} else if (AF_Quick9 == 6.0) {
					ip_unity2 (band10.filter.s1, af_io);
				} else {
					ip_notch_parallel (band10.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group9;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band10.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band10.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par9)) {
			band_par (band10, Band_Group9);
		}
		if (yes (m (Band_Post + 9.0))) {
			band_post (band10, 9.0, Band_Group9);
		}
		if (yes (Band_Process10)) {
			if (yes (AF_Quick10)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick10 == 1.0) {
					ip_unity3 (band11.filter.s1, af_io);
				} else if (AF_Quick10 == 2.0) {
					ip_zero3 (band11.filter.s1, af_io);
				} else if (AF_Quick10 == 3.0) {
					ip_gain3 (band11.filter.s1, af_io);
				} else if (AF_Quick10 == 4.0) {
					ip_allpass2 (band11.filter.s1, af_io);
				} else if (AF_Quick10 == 5.0) {
					ip_zero2 (band11.filter.s1, af_io);
				} else if (AF_Quick10 == 6.0) {
					ip_unity2 (band11.filter.s1, af_io);
				} else {
					ip_notch_parallel (band11.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group10;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band11.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band11.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par10)) {
			band_par (band11, Band_Group10);
		}
		if (yes (m (Band_Post + 10.0))) {
			band_post (band11, 10.0, Band_Group10);
		}
		if (yes (Band_Process11)) {
			if (yes (AF_Quick11)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick11 == 1.0) {
					ip_unity3 (band12.filter.s1, af_io);
				} else if (AF_Quick11 == 2.0) {
					ip_zero3 (band12.filter.s1, af_io);
				} else if (AF_Quick11 == 3.0) {
					ip_gain3 (band12.filter.s1, af_io);
				} else if (AF_Quick11 == 4.0) {
					ip_allpass2 (band12.filter.s1, af_io);
				} else if (AF_Quick11 == 5.0) {
					ip_zero2 (band12.filter.s1, af_io);
				} else if (AF_Quick11 == 6.0) {
					ip_unity2 (band12.filter.s1, af_io);
				} else {
					ip_notch_parallel (band12.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group11;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band12.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band12.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par11)) {
			band_par (band12, Band_Group11);
		}
		if (yes (m (Band_Post + 11.0))) {
			band_post (band12, 11.0, Band_Group11);
		}
		if (yes (Band_Process12)) {
			if (yes (AF_Quick12)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick12 == 1.0) {
					ip_unity3 (band13.filter.s1, af_io);
				} else if (AF_Quick12 == 2.0) {
					ip_zero3 (band13.filter.s1, af_io);
				} else if (AF_Quick12 == 3.0) {
					ip_gain3 (band13.filter.s1, af_io);
				} else if (AF_Quick12 == 4.0) {
					ip_allpass2 (band13.filter.s1, af_io);
				} else if (AF_Quick12 == 5.0) {
					ip_zero2 (band13.filter.s1, af_io);
				} else if (AF_Quick12 == 6.0) {
					ip_unity2 (band13.filter.s1, af_io);
				} else {
					ip_notch_parallel (band13.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group12;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band13.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band13.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par12)) {
			band_par (band13, Band_Group12);
		}
		if (yes (m (Band_Post + 12.0))) {
			band_post (band13, 12.0, Band_Group12);
		}
		if (yes (Band_Process13)) {
			if (yes (AF_Quick13)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick13 == 1.0) {
					ip_unity3 (band14.filter.s1, af_io);
				} else if (AF_Quick13 == 2.0) {
					ip_zero3 (band14.filter.s1, af_io);
				} else if (AF_Quick13 == 3.0) {
					ip_gain3 (band14.filter.s1, af_io);
				} else if (AF_Quick13 == 4.0) {
					ip_allpass2 (band14.filter.s1, af_io);
				} else if (AF_Quick13 == 5.0) {
					ip_zero2 (band14.filter.s1, af_io);
				} else if (AF_Quick13 == 6.0) {
					ip_unity2 (band14.filter.s1, af_io);
				} else {
					ip_notch_parallel (band14.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group13;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band14.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band14.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par13)) {
			band_par (band14, Band_Group13);
		}
		if (yes (m (Band_Post + 13.0))) {
			band_post (band14, 13.0, Band_Group13);
		}
		if (yes (Band_Process14)) {
			if (yes (AF_Quick14)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick14 == 1.0) {
					ip_unity3 (band15.filter.s1, af_io);
				} else if (AF_Quick14 == 2.0) {
					ip_zero3 (band15.filter.s1, af_io);
				} else if (AF_Quick14 == 3.0) {
					ip_gain3 (band15.filter.s1, af_io);
				} else if (AF_Quick14 == 4.0) {
					ip_allpass2 (band15.filter.s1, af_io);
				} else if (AF_Quick14 == 5.0) {
					ip_zero2 (band15.filter.s1, af_io);
				} else if (AF_Quick14 == 6.0) {
					ip_unity2 (band15.filter.s1, af_io);
				} else {
					ip_notch_parallel (band15.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group14;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band15.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band15.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par14)) {
			band_par (band15, Band_Group14);
		}
		if (yes (m (Band_Post + 14.0))) {
			band_post (band15, 14.0, Band_Group14);
		}
		if (yes (Band_Process15)) {
			if (yes (AF_Quick15)) {
				af_io.l = spl[0];
				af_io.r = spl[1];
				if (AF_Quick15 == 1.0) {
					ip_unity3 (band16.filter.s1, af_io);
				} else if (AF_Quick15 == 2.0) {
					ip_zero3 (band16.filter.s1, af_io);
				} else if (AF_Quick15 == 3.0) {
					ip_gain3 (band16.filter.s1, af_io);
				} else if (AF_Quick15 == 4.0) {
					ip_allpass2 (band16.filter.s1, af_io);
				} else if (AF_Quick15 == 5.0) {
					ip_zero2 (band16.filter.s1, af_io);
				} else if (AF_Quick15 == 6.0) {
					ip_unity2 (band16.filter.s1, af_io);
				} else {
					ip_notch_parallel (band16.filter.s1, af_io);
				}
				spl[0] = af_io.l;
				spl[1] = af_io.r;
			} else {
				group = Band_Group15;
				if ((group == 1.0) || (group == 2.0)) {
					encodeMS (spl[0], spl[1], mid0, side0);
					af_io.l = ((group == 1.0) ? mid0 : 0.0);
					af_io.r = ((group == 2.0) ? side0 : 0.0);
					ri_process (band16.filter, af_io);
					if (group == 1.0) {
						mid0 = af_io.l;
					} else {
						side0 = af_io.r;
					}
					decodeMS (mid0, side0, spl[0], spl[1]);
				} else {
					af_io.l = ((group == 4.0) ? 0.0 : spl[0]);
					af_io.r = ((group == 3.0) ? 0.0 : spl[1]);
					ri_process (band16.filter, af_io);
					if (group != 4.0) {
						spl[0] = af_io.l;
					}
					if (group != 3.0) {
						spl[1] = af_io.r;
					}
				}
			}
		}
		if (yes (Dyn_Par15)) {
			band_par (band16, Band_Group15);
		}
		if (yes (m (Band_Post + 15.0))) {
			band_post (band16, 15.0, Band_Group15);
		}
	} else {
		spl0list = spl[0];
		spl1list = spl[1];
		if (same (listen_group, 1.0) || same (listen_group, 2.0)) {
			encodeMS (spl0list, spl1list, mid0, side0);
			if (same (listen_group, 1.0)) {
				mid0 = ivf_process0 (listen_filter, mid0);
			} else {
				side0 = ivf_process1 (listen_filter, side0);
			}
			if (same (listen_group, 1.0)) {
				side0 = 0.0;
			} else {
				mid0 = 0.0;
			}
			decodeMS (mid0, side0, spl0list, spl1list);
		} else {
			if (same (listen_group, 0.0) || same (listen_group, 3.0)) {
				spl0list = ivf_process0 (listen_filter, spl0list);
			}
			if (same (listen_group, 0.0) || same (listen_group, 4.0)) {
				spl1list = ivf_process1 (listen_filter, spl1list);
			}
			if (same (listen_group, 3.0)) {
				spl1list = 0.0;
			}
			if (same (listen_group, 4.0)) {
				spl0list = 0.0;
			}
		}
		spl0list *= listen_gain;
		spl1list *= listen_gain;
		if (OFS_LatTot > 0.0) {
			m (OFS_LsL + OFS_LsW) = spl0list;
			m (OFS_LsR + OFS_LsW) = spl1list;
			spl0list = m (OFS_LsL + band ((OFS_LsW - OFS_LatTot), (OFS_LSN - 1.0)));
			spl1list = m (OFS_LsR + band ((OFS_LsW - OFS_LatTot), (OFS_LSN - 1.0)));
			OFS_LsW = band ((OFS_LsW + 1.0), (OFS_LSN - 1.0));
		}
	}
	if (yes (LP_On)) {
		lp_sc = (yes (LP_WANT_SC) ? LP_SC_SRC : 0.0);
		if (yes (lp_tick (spl[0], spl[1], ((lp_sc > 0.0) ? spl_at ((2.0 * lp_sc)) : 0.0), ((lp_sc > 0.0) ? spl_at (((2.0 * lp_sc) + 1.0)) : 0.0)))) {
			lp_frame_in ();
			if (yes (LP_DynAny)) {
				lp_frame_dynamics ();
			}
			lp_frame_out ();
		}
		if (yes (Listen_Process)) {
			lp_delay (spl0list, spl1list);
			spl0list = lp_dl;
			spl1list = lp_dr;
		} else {
			spl[0] = lp_ol;
			spl[1] = lp_or;
		}
	}
	sm_step (smMix);
	sm_step (smChr);
	if (((chr_mode_live > 0.0) && ((smChr.v > 0.0) || (smChr.n > 0.0))) && !yes (Listen_Process)) {
		ch_x0 = (mx_a = spl[0]);
		ch_x1 = (mx_b = spl[1]);
		if (same (OS_Q, 0.0)) {
			spl[0] = chr_aa (caL, spl[0]);
			spl[1] = chr_aa (caR, spl[1]);
		} else if (same (OS_Q, 1.0)) {
			os_up (ocu1L, spl[0]);
			os_up (ocu1R, spl[1]);
			spl[0] = ({ double t_368 = chr_aa (caL, ocu1L.y0_); double t_369 = chr_aa (caL, ocu1L.y1_); os_down (ocd1L, t_368, t_369); });
			spl[1] = ({ double t_370 = chr_aa (caR, ocu1R.y0_); double t_371 = chr_aa (caR, ocu1R.y1_); os_down (ocd1R, t_370, t_371); });
		} else {
			os_up (ocu1L, spl[0]);
			os_up (ocu1R, spl[1]);
			os_up (ocu2L, ocu1L.y0_);
			os_a0 = chr_aa (caL, ocu2L.y0_);
			os_a1 = chr_aa (caL, ocu2L.y1_);
			os_up (ocu2L, ocu1L.y1_);
			os_a2 = chr_aa (caL, ocu2L.y0_);
			os_a3 = chr_aa (caL, ocu2L.y1_);
			spl[0] = ({ double t_372 = os_down (ocd2L, os_a0, os_a1); double t_373 = os_down (ocd2L, os_a2, os_a3); os_down (ocd1L, t_372, t_373); });
			os_up (ocu2R, ocu1R.y0_);
			os_a0 = chr_aa (caR, ocu2R.y0_);
			os_a1 = chr_aa (caR, ocu2R.y1_);
			os_up (ocu2R, ocu1R.y1_);
			os_a2 = chr_aa (caR, ocu2R.y0_);
			os_a3 = chr_aa (caR, ocu2R.y1_);
			spl[1] = ({ double t_374 = os_down (ocd2R, os_a0, os_a1); double t_375 = os_down (ocd2R, os_a2, os_a3); os_down (ocd1R, t_374, t_375); });
		}
		m (MX_CL + MX_P) = mx_a;
		m (MX_CR + MX_P) = mx_b;
		if (smMix.v < 1.0) {
			mx_i = band ((MX_P - OS_LAT), (MX_N - 1.0));
			mx_a = ((yes (ADAA_On) && same (OS_Q, 0.0)) ? frac_tick (cfdL, m (MX_CL + mx_i)) : m (MX_CL + mx_i));
			mx_b = ((yes (ADAA_On) && same (OS_Q, 0.0)) ? frac_tick (cfdR, m (MX_CR + mx_i)) : m (MX_CR + mx_i));
			spl[0] = (mx_a + (smMix.v * (spl[0] - mx_a)));
			spl[1] = (mx_b + (smMix.v * (spl[1] - mx_b)));
		}
		chr_dc0 += (chr_hp * (spl[0] - chr_dc0));
		spl[0] -= chr_dc0;
		chr_dc1 += (chr_hp * (spl[1] - chr_dc1));
		spl[1] -= chr_dc1;
		if (smChr.v < 1.0) {
			ch_w = (smChr.v * smChr.v);
			spl[0] = (ch_x0 + (ch_w * (spl[0] - ch_x0)));
			spl[1] = (ch_x1 + (ch_w * (spl[1] - ch_x1)));
		}
	}
	if (yes (MSD_On)) {
		if (yes (Listen_Process)) {
			msd_tick (spl0list, spl1list);
			spl0list = MSD_OL;
			spl1list = MSD_OR;
		} else {
			msd_tick (spl[0], spl[1]);
			spl[0] = MSD_OL;
			spl[1] = MSD_OR;
		}
	}
	OFS_W = band ((OFS_W + 1.0), (OFS_N - 1.0));
	sm_step (smDelta);
	if ((smDelta.v > 0.0) && !yes (Listen_Process)) {
		dl_i = band ((DL_POS - DL_LAT), (DL_N - 1.0));
		if (((Character > 0.0) && yes (ADAA_On)) && same (OS_Q, 0.0)) {
			(void) ({ double t_377 = ({ double t_376 = frac_tick (dfdL, m (DL_L + dl_i)); (smDelta.v * t_376); }); spl[0] -= t_377; });
			(void) ({ double t_379 = ({ double t_378 = frac_tick (dfdR, m (DL_R + dl_i)); (smDelta.v * t_378); }); spl[1] -= t_379; });
		} else {
			spl[0] -= (smDelta.v * m (DL_L + dl_i));
			spl[1] -= (smDelta.v * m (DL_R + dl_i));
		}
	}
	DL_POS = band ((DL_POS + 1.0), (DL_N - 1.0));
	om_mv = ((mxOut.n > 0.0) ? 1.0 : 0.0);
	if (yes (om_mv)) {
		mx_step (mxOut);
		mid0 = spl[0];
		spl[0] = ((mxOut.v0 * mid0) + (mxOut.v1 * spl[1]));
		spl[1] = ((mxOut.v2 * mid0) + (mxOut.v3 * spl[1]));
	} else if (yes (Out_MS)) {
		if (yes (om_ms)) {
			encodeMS (spl[0], spl[1], mid0, side0);
			spl[0] = mid0;
			spl[1] = side0;
		}
		spl[0] *= om_ml;
		spl[1] *= om_sr;
		if (yes (om_pm)) {
			spl[0] = (-spl[0]);
		}
		if (yes (om_ps)) {
			spl[1] = (-spl[1]);
		}
		if (yes (om_ms)) {
			mid0 = spl[0];
			side0 = spl[1];
			decodeMS (mid0, side0, spl[0], spl[1]);
		}
	}
	if (!yes (om_mv)) {
		spl[0] *= om_db;
		spl[1] *= om_db;
	}
	if (yes (Listen_Process) && yes (om_mv)) {
		mid0 = spl0list;
		spl0list = ((mxOut.v0 * mid0) + (mxOut.v1 * spl1list));
		spl1list = ((mxOut.v2 * mid0) + (mxOut.v3 * spl1list));
	} else if (yes (Listen_Process)) {
		if (yes (om_ms)) {
			encodeMS (spl0list, spl1list, mid0, side0);
			spl0list = mid0;
			spl1list = side0;
		}
		spl0list *= om_ml;
		spl1list *= om_sr;
		if (yes (om_pm)) {
			spl0list = (-spl0list);
		}
		if (yes (om_ps)) {
			spl1list = (-spl1list);
		}
		if (yes (om_ms)) {
			mid0 = spl0list;
			side0 = spl1list;
			decodeMS (mid0, side0, spl0list, spl1list);
		}
		spl0list *= om_db;
		spl1list *= om_db;
	}
	if (same (SPEC_MODE, 0.0)) {
		spectrum_sample0 ((spl[0] + spl[1]));
	} else if (same (SPEC_MODE, 1.0)) {
		spectrum_sample0 (((spl[0] + spl[1]) * 0.5));
	} else if (same (SPEC_MODE, 2.0)) {
		spectrum_sample0 (((spl[0] - spl[1]) * 0.5));
	} else if (same (SPEC_MODE, 3.0)) {
		spectrum_sample0 (((spl[0] + spl[1]) * 0.5));
		spectrum_sample1 (((spl[0] - spl[1]) * 0.5));
	} else if (same (SPEC_MODE, 4.0)) {
		spectrum_sample0 (spl[0]);
	}
	if (same (SPEC_MODE, 5.0)) {
		spectrum_sample0 (spl[1]);
	} else if (same (SPEC_MODE, 6.0)) {
		spectrum_sample0 (spl[0]);
		spectrum_sample1 (spl[1]);
	}
	if (yes (Listen_Process)) {
		if (same (SPEC_MODE, 0.0)) {
			spectrum_sample4 ((spl0list + spl1list));
		} else if (same (SPEC_MODE, 1.0)) {
			spectrum_sample4 (((spl0list + spl1list) * 0.5));
		} else if (same (SPEC_MODE, 2.0)) {
			spectrum_sample4 (((spl0list - spl1list) * 0.5));
		} else if (same (SPEC_MODE, 3.0)) {
			spectrum_sample4 (((spl0list + spl1list) * 0.5));
			spectrum_sample5 (((spl0list - spl1list) * 0.5));
		} else if (same (SPEC_MODE, 4.0)) {
			spectrum_sample4 (spl0list);
		}
		if (same (SPEC_MODE, 5.0)) {
			spectrum_sample4 (spl1list);
		} else if (same (SPEC_MODE, 6.0)) {
			spectrum_sample4 (spl0list);
			spectrum_sample5 (spl1list);
		}
		spl[0] = spl0list;
		spl[1] = spl1list;
	}
	ag_gain += ((ag_block_target - ag_gain) * AG_SMOOTH);
	spl[0] *= ag_gain;
	spl[1] *= ag_gain;
	if (mxPan.n > 0.0) {
		mx_step (mxPan);
		mid0 = spl[0];
		spl[0] = ((mxPan.v0 * mid0) + (mxPan.v1 * spl[1]));
		spl[1] = ((mxPan.v2 * mid0) + (mxPan.v3 * spl[1]));
	} else if (yes (Out_PanOn)) {
		if (yes (om_pan)) {
			encodeMS (spl[0], spl[1], mid0, side0);
			mid0 *= Out_PanG0;
			side0 *= Out_PanG1;
			decodeMS (mid0, side0, spl[0], spl[1]);
		} else {
			spl[0] *= Out_PanG0;
			spl[1] *= Out_PanG1;
		}
	}
	sm_step (smTx);
	if (smDrive.n > 0.0) {
		Tx_DriveGain = sm_step (smDrive);
	}
	if ((Tx_Live > 0.0) && ((smTx.v > 0.0) || (smTx.n > 0.0))) {
		ch_x0 = (mx_a = spl[0]);
		ch_x1 = (mx_b = spl[1]);
		if (same (OS_Q, 0.0)) {
			spl[0] = tx_os (spl[0], 0.0);
			spl[1] = tx_os (spl[1], 1.0);
		} else if (same (OS_Q, 1.0)) {
			os_up (otu1L, spl[0]);
			os_up (otu1R, spl[1]);
			spl[0] = ({ double t_380 = tx_os (otu1L.y0_, 0.0); double t_381 = tx_os (otu1L.y1_, 0.0); os_down (otd1L, t_380, t_381); });
			spl[1] = ({ double t_382 = tx_os (otu1R.y0_, 1.0); double t_383 = tx_os (otu1R.y1_, 1.0); os_down (otd1R, t_382, t_383); });
		} else {
			os_up (otu1L, spl[0]);
			os_up (otu1R, spl[1]);
			os_up (otu2L, otu1L.y0_);
			os_a0 = tx_os (otu2L.y0_, 0.0);
			os_a1 = tx_os (otu2L.y1_, 0.0);
			os_up (otu2L, otu1L.y1_);
			os_a2 = tx_os (otu2L.y0_, 0.0);
			os_a3 = tx_os (otu2L.y1_, 0.0);
			spl[0] = ({ double t_384 = os_down (otd2L, os_a0, os_a1); double t_385 = os_down (otd2L, os_a2, os_a3); os_down (otd1L, t_384, t_385); });
			os_up (otu2R, otu1R.y0_);
			os_a0 = tx_os (otu2R.y0_, 1.0);
			os_a1 = tx_os (otu2R.y1_, 1.0);
			os_up (otu2R, otu1R.y1_);
			os_a2 = tx_os (otu2R.y0_, 1.0);
			os_a3 = tx_os (otu2R.y1_, 1.0);
			spl[1] = ({ double t_386 = os_down (otd2R, os_a0, os_a1); double t_387 = os_down (otd2R, os_a2, os_a3); os_down (otd1R, t_386, t_387); });
		}
		m (MX_TL + MX_P) = mx_a;
		m (MX_TR + MX_P) = mx_b;
		if (smMix.v < 1.0) {
			mx_i = band ((MX_P - OS_LAT), (MX_N - 1.0));
			mx_a = (((yes (ADAA_On) && same (OS_Q, 0.0)) && same (Tx_Live, 2.0)) ? frac_tick (tfdL, m (MX_TL + mx_i)) : m (MX_TL + mx_i));
			mx_b = (((yes (ADAA_On) && same (OS_Q, 0.0)) && same (Tx_Live, 2.0)) ? frac_tick (tfdR, m (MX_TR + mx_i)) : m (MX_TR + mx_i));
			spl[0] = (mx_a + (smMix.v * (spl[0] - mx_a)));
			spl[1] = (mx_b + (smMix.v * (spl[1] - mx_b)));
		}
		if (smTx.v < 1.0) {
			ch_w = (smTx.v * smTx.v);
			spl[0] = (ch_x0 + (ch_w * (spl[0] - ch_x0)));
			spl[1] = (ch_x1 + (ch_w * (spl[1] - ch_x1)));
		}
	}
	MX_P = band ((MX_P + 1.0), (MX_N - 1.0));
	if (((yes (AutoGainEnabled) && yes (AG_Mode)) && yes (AG_Meas)) && !yes (Listen_Process)) {
		ag_di = band ((BP_POS - pdc_delay), (BP_N - 1.0));
		ag_d0 = ((pdc_delay > 0.0) ? m (BP_L + ag_di) : bp_in0);
		ag_d1 = ((pdc_delay > 0.0) ? m (BP_R + ag_di) : bp_in1);
		ag_x = ag_kw (agds0, ag_kw (agdh0, ag_d0));
		ag_y = ag_kw (agds1, ag_kw (agdh1, ag_d1));
		AG_Ed += ((ag_x * ag_x) + (ag_y * ag_y));
		ag_x = ag_kw (agws0, ag_kw (agwh0, spl[0]));
		ag_y = ag_kw (agws1, ag_kw (agwh1, spl[1]));
		AG_Ew += ((ag_x * ag_x) + (ag_y * ag_y));
		AG_En += 1.0;
	}
	ag_lgain += ((ag_ltarget - ag_lgain) * AG_SMOOTH);
	if (fabs ((ag_lgain - 1.0)) > 1e-07) {
		spl[0] *= ag_lgain;
		spl[1] *= ag_lgain;
	}
	if (yes (LimitOutput)) {
		spl[0] = least (most (spl[0], (-1.0)), 1.0);
		spl[1] = least (most (spl[1], (-1.0)), 1.0);
	}
	if ((Dyn_Listen >= 0.0) && yes (Dyn_Active_Listen)) {
		spl[0] = Dyn_ListenL;
		spl[1] = Dyn_ListenR;
	}
	m (PUB_RPOST + PUB_POS) = ((spl[0] + spl[1]) * 0.5);
	m (PUB_RPRE + PUB_POS) = pub_in;
	m (PUB_RSC + PUB_POS) = ((spl[2] + spl[3]) * 0.5);
	if (({ double t_388 = (PUB_POS += 1.0); (t_388 >= PUB_N); })) {
		PUB_POS = 0.0;
	}
	m (HD_RING + HD_POS) = ((spl[0] + spl[1]) * 0.5);
	if (({ double t_389 = (HD_POS += 1.0); (t_389 >= HD_NMAX); })) {
		HD_POS = 0.0;
	}
	m (BP_L + BP_POS) = bp_in0;
	m (BP_R + BP_POS) = bp_in1;
	bp_g += (yes (Bypass_Value) ? least (bp_k, (1.0 - bp_g)) : (-least (bp_k, bp_g)));
	if (bp_g > 0.0) {
		bp_i = band ((BP_POS - pdc_delay), (BP_N - 1.0));
		spl[0] += (bp_g * (m (BP_L + bp_i) - spl[0]));
		spl[1] += (bp_g * (m (BP_R + bp_i) - spl[1]));
	}
	BP_POS = band ((BP_POS + 1.0), (BP_N - 1.0));
	out_pk0 = most (out_pk0, fabs (spl[0]));
	out_pk1 = most (out_pk1, fabs (spl[1]));
	if (yes (Scope_On)) {
		m (SC_L + SC_POS) = spl[0];
		m (SC_R + SC_POS) = spl[1];
		SC_POS = band ((SC_POS + 1.0), (SC_N - 1.0));
		sc_lr += (sc_k * ((spl[0] * spl[1]) - sc_lr));
		sc_ll += (sc_k * ((spl[0] * spl[0]) + (1e-24 - sc_ll)));
		sc_rr += (sc_k * ((spl[1] * spl[1]) + (1e-24 - sc_rr)));
		if (fabs (sc_lr) < 1e-30) {
			sc_lr = 0.0;
		}
	}
	ab_out += ((spl[0] * spl[0]) + (spl[1] * spl[1]));
	ab_n += 1.0;
	if (yes (Corr_On)) {
		m (CR_L + CR_POS) = spl[0];
		m (CR_R + CR_POS) = spl[1];
		CR_POS = band ((CR_POS + 1.0), (CR_N - 1.0));
	}
}
