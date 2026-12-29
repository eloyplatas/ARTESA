// Made by tools/cincel/jsfx2cpp.py from Cincel.jsfx 1.2.3. Don't change it here: change the JSFX and run it again.

struct Spectrum_t {
	double Show_Peaks = 0, alpha = 0, bars = 0, bin_freq = 0, bin_freq0 = 0, bin_freq1 = 0, bin_freq2 = 0, bin_freq3 = 0;
	double bin_freq4 = 0, bin_freq5 = 0, bin_freq6 = 0, bin_mag = 0, bin_mag0 = 0, bin_mag1 = 0, bin_mag2 = 0, bin_mag3 = 0;
	double bin_mag4 = 0, bin_mag5 = 0, bin_mag6 = 0, bin_peakfreq = 0, bin_peakfreq0 = 0, bin_peakfreq1 = 0, bin_peakfreq2 = 0, bin_peakfreq3 = 0;
	double bin_peakfreq4 = 0, bin_peakfreq5 = 0, bin_peakfreq6 = 0, bin_peakmag = 0, bin_peakmag0 = 0, bin_peakmag1 = 0, bin_peakmag2 = 0, bin_peakmag3 = 0;
	double bin_peakmag4 = 0, bin_peakmag5 = 0, bin_peakmag6 = 0, bin_y = 0, bin_y0 = 0, bin_y1 = 0, bin_y2 = 0, bin_y3 = 0;
	double bin_y4 = 0, bin_y5 = 0, bin_y6 = 0, blue = 0, bottom_margin = 0, ceiling = 0, default_a = 0, default_b = 0;
	double default_g = 0, default_r = 0, end = 0, end0 = 0, end1 = 0, end2 = 0, end3 = 0, end4 = 0;
	double end5 = 0, end6 = 0, fftsize = 0, fftworkspace = 0, fill = 0, freq_log_max = 0, ghost_style = 0, ghost_w = 0;
	double green = 0, heat_b0 = 0, heat_g0 = 0, heat_r0 = 0, histsize = 0, last_time = 0, left_margin = 0, max_buffer = 0;
	double max_fft_size = 0, max_freq = 0, mem_index = 0, min_freq = 0, noise_floor = 0, piano_y = 0, point_x = 0, point_y = 0;
	double pos = 0, pos0 = 0, pos1 = 0, pos2 = 0, pos3 = 0, pos4 = 0, pos5 = 0, pos6 = 0;
	double red = 0, right_margin = 0, samples = 0, samples0 = 0, samples1 = 0, samples2 = 0, samples3 = 0, samples4 = 0;
	double samples5 = 0, samples6 = 0, small_mag = 0, smooth = 0, tilt = 0, top_margin = 0, window = 0, windowsize = 0;
	double windowtype = 0;
};

struct MEMORY_t {
	double index_ = 0;
};

struct Nemk_t {
	double ec = 0, eu = 0, gm_ = 0;
};

struct Button_stereo_mode_t {
	double select = 0;
};

struct Bg_eval_t {
	double cd = 0, cp = 0, md = 0, mo1 = 0, vp = 0, vq = 0;
};

struct Bg_ref_t {
	double cd = 0, co = 0, cp = 0, jp = 0, jq = 0, md = 0, mo0 = 0, mo1 = 0;
	double mp = 0, mq = 0, mr = 0, mt = 0, nv_k = 0, wd = 0, wk = 0, wnn = 0;
	double wrho = 0, wshape = 0, wu = 0;
};

struct Ap_t {
	double c = 0, edge = 0, h = 0, real_scale = 0;
};

struct B_t {
	double HN = 0, aZ = 0, amp = 0, cd = 0, cn = 0, dc = 0, edge = 0, hd = 0;
	double pof = 0, poq = 0, znf = 0, znq = 0;
	Ap_t pole;
	Ap_t zero;
};

struct Ff_t {
	double axis = 0, cell = 0, hi = 0, inv = 0, inverse = 0, lo = 0, mix = 0, n = 0;
	double valid = 0;
};

struct Fline_t {
	double a0 = 0, a1 = 0, a2 = 0, a3 = 0, a4 = 0, b0 = 0, b1 = 0, b2 = 0;
	double b3 = 0, b4 = 0;
};

struct En_table_t {
	double a0 = 0, a1 = 0, a2 = 0, a3 = 0, a4 = 0, b0 = 0, b1 = 0, b2 = 0;
	double b3 = 0, b4 = 0, c0 = 0, c1 = 0, c2 = 0, c3 = 0, c4 = 0, cellf = 0;
	double cellq = 0, d0 = 0, d1 = 0, d2 = 0, d3 = 0, d4 = 0, fa = 0, fprev = 0;
	double owner = 0, qa = 0, qb = 0, ql = 0, qprev = 0, ready = 0, v0 = 0, v1 = 0;
	double v2 = 0, v3 = 0, v4 = 0, va = 0, valid = 0;
	Ff_t ff;
	Fline_t fline;
	Ff_t fq;
	Fline_t qline;
};

struct Nl_lut_t {
	double a0 = 0, a1 = 0, a3 = 0, a4 = 0, a5 = 0, b0 = 0, b1 = 0, b3 = 0;
	double b4 = 0, b5 = 0, cf = 0, cg = 0, cq = 0, ftq = 0, fval = 0, key = 0;
	double lf = 0, lg = 0, owner = 0, pfready = 0, pgready = 0, plane = 0, qa0 = 0, qa1 = 0;
	double qa3 = 0, qa4 = 0, qa5 = 0, qb0 = 0, qb1 = 0, qb3 = 0, qb4 = 0, qb5 = 0;
	double qfi = 0, qgi = 0, qqi = 0, qready = 0, qtf = 0, qtg = 0, qval = 0, ready = 0;
	double v0 = 0, v1 = 0, v3 = 0, v4 = 0, v5 = 0, vf = 0, vg = 0, vq = 0;
	Ff_t f_ns;
	Ff_t qcoord;
};

struct Edge_t {
	double c0 = 0, ca1 = 0, en_dd = 0, en_dk = 0, en_du = 0, en_iq = 0, en_iqready = 0, en_iqvalue = 0;
	double en_logq = 0, en_nb = 0, en_nq = 0, en_nready = 0, en_nt = 0, en_scale = 0, m0 = 0, ma1 = 0;
	double ma2 = 0, na_cell = 0, na_hi = 0, na_inv = 0, na_lo = 0, na_owner = 0, na_ready = 0, nl_dr = 0;
	double nl_f = 0, nl_iq = 0, nl_logq = 0, nl_q = 0, nl_ready = 0, nl_sp = 0, nl_t2 = 0, nl_w = 0;
	double nl_x = 0, nl_z = 0;
	En_table_t en_table;
	Nl_lut_t nl_lut;
};

struct Pole_t {
	double p1 = 0, p2 = 0;
};

struct Center_t {
	double fp_a0 = 0, fp_a1 = 0, fp_a2 = 0, fp_a3 = 0, fp_a4 = 0, fp_a5 = 0, fp_b0 = 0, fp_b1 = 0;
	double fp_b2 = 0, fp_b3 = 0, fp_b4 = 0, fp_b5 = 0, fp_c0 = 0, fp_c1 = 0, fp_c2 = 0, fp_c3 = 0;
	double fp_c4 = 0, fp_c5 = 0, fp_cf = 0, fp_cg = 0, fp_cq = 0, fp_d0 = 0, fp_d1 = 0, fp_d2 = 0;
	double fp_d3 = 0, fp_d4 = 0, fp_d5 = 0, fp_data = 0, fp_index = 0, fp_nf = 0, fp_ng = 0, fp_nq = 0;
	double fp_owner = 0, fp_qready = 0, fp_qvalue = 0, fp_ready = 0, fp_slice = 0, fp_tq = 0, pa = 0, papd = 0;
	double papdc = 0, pc_a = 0, pc_g = 0, pc_gain = 0, pc_h = 0, pc_kind = 0, pc_q = 0, pc_ready = 0;
	double pd = 0, pdc = 0, pg = 0, ph = 0, piq = 0, pny = 0, pu = 0, rd = 0;
	double rn = 0, rp = 0, ru = 0, rz = 0, v0 = 0, v1 = 0, v2 = 0, v3 = 0;
	double v4 = 0, v5 = 0;
	Ff_t fp_f;
	Ff_t fp_g;
	Ff_t fp_q;
	Pole_t pole;
};

struct Cx_lut_bridge_t {
	double a0 = 0, a1 = 0, a2 = 0, a3 = 0, b0 = 0, b1 = 0, b2 = 0, b3 = 0;
	double c0 = 0, c1 = 0, c2 = 0, c3 = 0, cf = 0, cg = 0, cq = 0, d0 = 0;
	double d1 = 0, d2 = 0, d3 = 0, fa0 = 0, fa1 = 0, fa2 = 0, fa3 = 0, fb0 = 0;
	double fb1 = 0, fb2 = 0, fb3 = 0, ftq = 0, fval = 0, ga0 = 0, ga1 = 0, ga2 = 0;
	double ga3 = 0, gb0 = 0, gb1 = 0, gb2 = 0, gb3 = 0, gval = 0, key = 0, lf = 0;
	double lg = 0, owner = 0, pfready = 0, pgready = 0, plane = 0, ptf = 0, ptg = 0, qa0 = 0;
	double qa1 = 0, qa2 = 0, qa3 = 0, qb0 = 0, qb1 = 0, qb2 = 0, qb3 = 0, qfi = 0;
	double qgi = 0, qqi = 0, qready = 0, qtf = 0, qtg = 0, qval = 0, ready = 0, v0 = 0;
	double v1 = 0, v2 = 0, v3 = 0, vf = 0, vg = 0, vq = 0;
	Ff_t f_ns;
	Ff_t gc;
	Ff_t qcoord;
};

struct Cx_lut_left_t {
	double a0 = 0, a1 = 0, a3 = 0, a4 = 0, a5 = 0, b0 = 0, b1 = 0, b3 = 0;
	double b4 = 0, b5 = 0, c0 = 0, c1 = 0, c3 = 0, c4 = 0, c5 = 0, cf = 0;
	double cg = 0, cq = 0, d0 = 0, d1 = 0, d3 = 0, d4 = 0, d5 = 0, fa0 = 0;
	double fa1 = 0, fa3 = 0, fa4 = 0, fa5 = 0, fb0 = 0, fb1 = 0, fb3 = 0, fb4 = 0;
	double fb5 = 0, ftq = 0, fval = 0, ga0 = 0, ga1 = 0, ga3 = 0, ga4 = 0, ga5 = 0;
	double gb0 = 0, gb1 = 0, gb3 = 0, gb4 = 0, gb5 = 0, gval = 0, key = 0, lf = 0;
	double lg = 0, owner = 0, pfready = 0, pgready = 0, plane = 0, ptf = 0, ptg = 0, qa0 = 0;
	double qa1 = 0, qa3 = 0, qa4 = 0, qa5 = 0, qb0 = 0, qb1 = 0, qb3 = 0, qb4 = 0;
	double qb5 = 0, qfi = 0, qgi = 0, qqi = 0, qready = 0, qtf = 0, qtg = 0, qval = 0;
	double ready = 0, v0 = 0, v1 = 0, v3 = 0, v4 = 0, v5 = 0, vf = 0, vg = 0;
	double vq = 0;
	Ff_t f_ns;
	Ff_t gc;
	Ff_t qcoord;
};

struct Cx_lut_upper_t {
	double a0 = 0, a1 = 0, a2 = 0, a3 = 0, a4 = 0, b0 = 0, b1 = 0, b2 = 0;
	double b3 = 0, b4 = 0, c0 = 0, c1 = 0, c2 = 0, c3 = 0, c4 = 0, cf = 0;
	double cg = 0, cq = 0, d0 = 0, d1 = 0, d2 = 0, d3 = 0, d4 = 0, fa0 = 0;
	double fa1 = 0, fa2 = 0, fa3 = 0, fa4 = 0, fb0 = 0, fb1 = 0, fb2 = 0, fb3 = 0;
	double fb4 = 0, ftq = 0, fval = 0, ga0 = 0, ga1 = 0, ga2 = 0, ga3 = 0, ga4 = 0;
	double gb0 = 0, gb1 = 0, gb2 = 0, gb3 = 0, gb4 = 0, gval = 0, key = 0, lf = 0;
	double lg = 0, owner = 0, pfready = 0, pgready = 0, plane = 0, ptf = 0, ptg = 0, qa0 = 0;
	double qa1 = 0, qa2 = 0, qa3 = 0, qa4 = 0, qb0 = 0, qb1 = 0, qb2 = 0, qb3 = 0;
	double qb4 = 0, qfi = 0, qgi = 0, qqi = 0, qready = 0, qtf = 0, qtg = 0, qval = 0;
	double ready = 0, v0 = 0, v1 = 0, v2 = 0, v3 = 0, v4 = 0, vf = 0, vg = 0;
	double vq = 0;
	Ff_t f_ns;
	Ff_t gc;
	Ff_t qcoord;
};

struct Cx_slot_t {
	double epoch = 0, ghi = 0, glo = 0, hhi = 0, hlo = 0, l0a = 0, l0b = 0, l0c = 0;
	double l0d = 0, l1a = 0, l1b = 0, l1c = 0, l1d = 0, l3a = 0, l3b = 0, l3c = 0;
	double l3d = 0, l4a = 0, l4b = 0, l4c = 0, l4d = 0, l5a = 0, l5b = 0, l5c = 0;
	double l5d = 0, u0a = 0, u0b = 0, u0c = 0, u0d = 0, u1a = 0, u1b = 0, u1c = 0;
	double u1d = 0, u2a = 0, u2b = 0, u2c = 0, u2d = 0, u3a = 0, u3b = 0, u3c = 0;
	double u3d = 0, u4a = 0, u4b = 0, u4c = 0, u4d = 0, valid = 0;
};

struct F_t {
	double Scale = 0, axis = 0, bins = 0, cell = 0, hi = 0, inv = 0, inverse = 0, lo = 0;
	double mix = 0, n = 0, valid = 0;
};

struct Left_t {
	double c0 = 0, c1 = 0, c2 = 0, ca1 = 0, ca2 = 0, cacheindex = 0, cf = 0, cg = 0;
	double cq = 0, ed = 0, en = 0, ep = 0, er = 0, es = 0, eu = 0, ez = 0;
	double fo_const_fc = 0, fo_const_index = 0, fo_const_q = 0, fo_const_ready = 0, fo_delta = 0, fo_iq = 0, fo_spread = 0, fo_w = 0;
	double fo_wi = 0, fo_wm = 0, fo_wp = 0, fo_wr = 0, fo_x = 0, fo_xx = 0, fo_z = 0, jo_a00 = 0;
	double jo_a01 = 0, jo_a02 = 0, jo_a03 = 0, jo_a10 = 0, jo_a11 = 0, jo_a12 = 0, jo_a13 = 0, jo_a20 = 0;
	double jo_a21 = 0, jo_a22 = 0, jo_a23 = 0, jo_a30 = 0, jo_a31 = 0, jo_a32 = 0, jo_a33 = 0, jo_a40 = 0;
	double jo_a41 = 0, jo_a42 = 0, jo_a43 = 0, jo_a50 = 0, jo_a51 = 0, jo_a52 = 0, jo_a53 = 0, jo_cacheindex = 0;
	double jo_cf = 0, jo_cg = 0, jo_cq = 0, jo_field_cell = 0, jo_field_mix = 0, jo_field_ready = 0, jo_field_value = 0, jo_k0000 = 0;
	double jo_k0001 = 0, jo_k0010 = 0, jo_k0011 = 0, jo_k0100 = 0, jo_k0101 = 0, jo_k0110 = 0, jo_k0111 = 0, jo_k1000 = 0;
	double jo_k1001 = 0, jo_k1010 = 0, jo_k1011 = 0, jo_k1100 = 0, jo_k1101 = 0, jo_k1110 = 0, jo_k1111 = 0, jo_k2000 = 0;
	double jo_k2001 = 0, jo_k2010 = 0, jo_k2011 = 0, jo_k2100 = 0, jo_k2101 = 0, jo_k2110 = 0, jo_k2111 = 0, jo_k3000 = 0;
	double jo_k3001 = 0, jo_k3010 = 0, jo_k3011 = 0, jo_k3100 = 0, jo_k3101 = 0, jo_k3110 = 0, jo_k3111 = 0, jo_k4000 = 0;
	double jo_k4001 = 0, jo_k4010 = 0, jo_k4011 = 0, jo_k4100 = 0, jo_k4101 = 0, jo_k4110 = 0, jo_k4111 = 0, jo_k5000 = 0;
	double jo_k5001 = 0, jo_k5010 = 0, jo_k5011 = 0, jo_k5100 = 0, jo_k5101 = 0, jo_k5110 = 0, jo_k5111 = 0, jo_owner = 0;
	double jo_pdata = 0, jo_qready = 0, jo_qvalue = 0, jo_slice = 0, jo_tf = 0, jo_tq = 0, jo_valid = 0, k0000 = 0;
	double k0001 = 0, k0010 = 0, k0011 = 0, k0100 = 0, k0101 = 0, k0110 = 0, k0111 = 0, k1000 = 0;
	double k1001 = 0, k1010 = 0, k1011 = 0, k1100 = 0, k1101 = 0, k1110 = 0, k1111 = 0, k2000 = 0;
	double k2001 = 0, k2010 = 0, k2011 = 0, k2100 = 0, k2101 = 0, k2110 = 0, k2111 = 0, k3000 = 0;
	double k3001 = 0, k3010 = 0, k3011 = 0, k3100 = 0, k3101 = 0, k3110 = 0, k3111 = 0, k4000 = 0;
	double k4001 = 0, k4010 = 0, k4011 = 0, k4100 = 0, k4101 = 0, k4110 = 0, k4111 = 0, k5000 = 0;
	double k5001 = 0, k5010 = 0, k5011 = 0, k5100 = 0, k5101 = 0, k5110 = 0, k5111 = 0, m0 = 0;
	double m1 = 0, m2 = 0, ma1 = 0, ma2 = 0, owner = 0, pdata = 0, used = 0, v0 = 0;
	double v1 = 0, v2 = 0, v3 = 0, v4 = 0, v5 = 0, valid = 0;
	F_t f_ns;
	F_t g;
	F_t jo_f;
	F_t jo_g;
	F_t jo_q;
	Pole_t pa_ns;
	Pole_t pb;
	F_t Q_ns;
};

struct Nc_t {
	double c0 = 0, c1 = 0, c2 = 0, ca1 = 0, ca2 = 0, ed = 0, en = 0, ep = 0;
	double er = 0, es = 0, eu = 0, ez = 0, fu_a0 = 0, fu_a1 = 0, fu_a2 = 0, fu_a3 = 0;
	double fu_a4 = 0, fu_a5 = 0, fu_cf = 0, fu_cg = 0, fu_cq = 0, fu_d0 = 0, fu_d1 = 0, fu_d2 = 0;
	double fu_d3 = 0, fu_d4 = 0, fu_d5 = 0, fu_data = 0, fu_index = 0, fu_nf = 0, fu_ng = 0, fu_nq = 0;
	double fu_owner = 0, fu_qready = 0, fu_qvalue = 0, fu_ready = 0, fu_slice = 0, fu_tf = 0, fu_tq = 0, m0 = 0;
	double m1 = 0, m2 = 0, ma1 = 0, ma2 = 0, used = 0, v0 = 0, v1 = 0, v2 = 0;
	double v3 = 0, v4 = 0, v5 = 0;
	Ff_t fu_f;
	Ff_t fu_g;
	Ff_t fu_q;
	Pole_t up;
};

struct Edgecalc_t {
	double c0 = 0, c1 = 0, c2 = 0, ca1 = 0, ca2 = 0, cacheindex = 0, cf = 0, cg = 0;
	double cq = 0, cx_a = 0, cx_dbmag = 0, cx_dr = 0, cx_drr = 0, cx_e = 0, cx_epoch = 0, cx_fc = 0;
	double cx_ghi = 0, cx_glo = 0, cx_h = 0, cx_hhi = 0, cx_hlo = 0, cx_ih = 0, cx_iq = 0, cx_jl0a = 0;
	double cx_jl0b = 0, cx_jl0c = 0, cx_jl0d = 0, cx_jl1a = 0, cx_jl1b = 0, cx_jl1c = 0, cx_jl1d = 0, cx_jl3a = 0;
	double cx_jl3b = 0, cx_jl3c = 0, cx_jl3d = 0, cx_jl4a = 0, cx_jl4b = 0, cx_jl4c = 0, cx_jl4d = 0, cx_jl5a = 0;
	double cx_jl5b = 0, cx_jl5c = 0, cx_jl5d = 0, cx_ju0a = 0, cx_ju0b = 0, cx_ju0c = 0, cx_ju0d = 0, cx_ju1a = 0;
	double cx_ju1b = 0, cx_ju1c = 0, cx_ju1d = 0, cx_ju2a = 0, cx_ju2b = 0, cx_ju2c = 0, cx_ju2d = 0, cx_ju3a = 0;
	double cx_ju3b = 0, cx_ju3c = 0, cx_ju3d = 0, cx_ju4a = 0, cx_ju4b = 0, cx_ju4c = 0, cx_ju4d = 0, cx_jvalid = 0;
	double cx_key = 0, cx_linear = 0, cx_logq = 0, cx_q = 0, cx_ready = 0, cx_real = 0, cx_realb = 0, cx_slot_next = 0;
	double cx_sp = 0, cx_spb = 0, cx_t = 0, cx_v = 0, cx_vv = 0, cx_w = 0, cx_x = 0, cx_xx = 0;
	double cx_z = 0, cx_zb = 0, fb_a0 = 0, fb_a1 = 0, fb_a2 = 0, fb_a3 = 0, fb_a4 = 0, fb_a5 = 0;
	double fb_cf = 0, fb_cg = 0, fb_cq = 0, fb_d0 = 0, fb_d1 = 0, fb_d2 = 0, fb_d3 = 0, fb_d4 = 0;
	double fb_d5 = 0, fb_data = 0, fb_index = 0, fb_nf = 0, fb_ng = 0, fb_nq = 0, fb_owner = 0, fb_qready = 0;
	double fb_qvalue = 0, fb_ready = 0, fb_slice = 0, fb_tf = 0, fb_tq = 0, fo_const_fc = 0, fo_const_index = 0, fo_const_q = 0;
	double fo_const_ready = 0, fo_delta = 0, fo_iq = 0, fo_spread = 0, fo_w = 0, fo_wi = 0, fo_wm = 0, fo_wp = 0;
	double fo_wr = 0, fo_x = 0, fo_xx = 0, fo_z = 0, fu_a0 = 0, fu_a1 = 0, fu_a2 = 0, fu_a3 = 0;
	double fu_a4 = 0, fu_a5 = 0, fu_cf = 0, fu_cg = 0, fu_cq = 0, fu_d0 = 0, fu_d1 = 0, fu_d2 = 0;
	double fu_d3 = 0, fu_d4 = 0, fu_d5 = 0, fu_data = 0, fu_index = 0, fu_nf = 0, fu_ng = 0, fu_nq = 0;
	double fu_owner = 0, fu_qready = 0, fu_qvalue = 0, fu_ready = 0, fu_slice = 0, fu_tf = 0, fu_tq = 0, fx_dc_gain = 0;
	double fx_dc_ready = 0, fx_dc_value = 0, jfl_a0 = 0, jfl_a1 = 0, jfl_a2 = 0, jfl_a3 = 0, jfl_a4 = 0, jfl_a5 = 0;
	double jfl_b0 = 0, jfl_b1 = 0, jfl_b2 = 0, jfl_b3 = 0, jfl_b4 = 0, jfl_b5 = 0, jfl_qready = 0, jfl_qvalue = 0;
	double jfl_slice = 0, jfl_tq = 0, jo_a00 = 0, jo_a01 = 0, jo_a02 = 0, jo_a03 = 0, jo_a10 = 0, jo_a11 = 0;
	double jo_a12 = 0, jo_a13 = 0, jo_a20 = 0, jo_a21 = 0, jo_a22 = 0, jo_a23 = 0, jo_a30 = 0, jo_a31 = 0;
	double jo_a32 = 0, jo_a33 = 0, jo_a40 = 0, jo_a41 = 0, jo_a42 = 0, jo_a43 = 0, jo_a50 = 0, jo_a51 = 0;
	double jo_a52 = 0, jo_a53 = 0, jo_cacheindex = 0, jo_cf = 0, jo_cg = 0, jo_cq = 0, jo_field_cell = 0, jo_field_mix = 0;
	double jo_field_ready = 0, jo_field_value = 0, jo_k0000 = 0, jo_k0001 = 0, jo_k0010 = 0, jo_k0011 = 0, jo_k0100 = 0, jo_k0101 = 0;
	double jo_k0110 = 0, jo_k0111 = 0, jo_k1000 = 0, jo_k1001 = 0, jo_k1010 = 0, jo_k1011 = 0, jo_k1100 = 0, jo_k1101 = 0;
	double jo_k1110 = 0, jo_k1111 = 0, jo_k2000 = 0, jo_k2001 = 0, jo_k2010 = 0, jo_k2011 = 0, jo_k2100 = 0, jo_k2101 = 0;
	double jo_k2110 = 0, jo_k2111 = 0, jo_k3000 = 0, jo_k3001 = 0, jo_k3010 = 0, jo_k3011 = 0, jo_k3100 = 0, jo_k3101 = 0;
	double jo_k3110 = 0, jo_k3111 = 0, jo_k4000 = 0, jo_k4001 = 0, jo_k4010 = 0, jo_k4011 = 0, jo_k4100 = 0, jo_k4101 = 0;
	double jo_k4110 = 0, jo_k4111 = 0, jo_k5000 = 0, jo_k5001 = 0, jo_k5010 = 0, jo_k5011 = 0, jo_k5100 = 0, jo_k5101 = 0;
	double jo_k5110 = 0, jo_k5111 = 0, jo_owner = 0, jo_pdata = 0, jo_qready = 0, jo_qvalue = 0, jo_slice = 0, jo_tf = 0;
	double jo_tq = 0, jo_valid = 0, k0000 = 0, k0001 = 0, k0010 = 0, k0011 = 0, k0100 = 0, k0101 = 0;
	double k0110 = 0, k0111 = 0, k1000 = 0, k1001 = 0, k1010 = 0, k1011 = 0, k1100 = 0, k1101 = 0;
	double k1110 = 0, k1111 = 0, k2000 = 0, k2001 = 0, k2010 = 0, k2011 = 0, k2100 = 0, k2101 = 0;
	double k2110 = 0, k2111 = 0, k3000 = 0, k3001 = 0, k3010 = 0, k3011 = 0, k3100 = 0, k3101 = 0;
	double k3110 = 0, k3111 = 0, k4000 = 0, k4001 = 0, k4010 = 0, k4011 = 0, k4100 = 0, k4101 = 0;
	double k4110 = 0, k4111 = 0, k5000 = 0, k5001 = 0, k5010 = 0, k5011 = 0, k5100 = 0, k5101 = 0;
	double k5110 = 0, k5111 = 0, ld = 0, ln = 0, lp = 0, lu = 0, lz = 0, m0 = 0;
	double m1 = 0, m2 = 0, ma1 = 0, ma2 = 0, mc_arbitrary = 0, mc_first = 0, mc_flat = 0, mc_gain = 0;
	double mc_prepared = 0, nb = 0, nd = 0, nn = 0, np = 0, nq = 0, nready = 0, nu = 0;
	double nz = 0, owner = 0, pa = 0, papd = 0, papdc = 0, pc_a = 0, pc_g = 0, pc_gain = 0;
	double pc_h = 0, pc_kind = 0, pc_q = 0, pc_ready = 0, pd = 0, pdata = 0, pdc = 0, pg = 0;
	double ph = 0, piq = 0, pny = 0, pu = 0, rc_g = 0, rc_k = 0, rc_key = 0, rc_q = 0;
	double rc_ready = 0, rc_zg = 0, rc_zq = 0, rd = 0, rn = 0, rp = 0, rr_a0 = 0, rr_a1 = 0;
	double rr_a2 = 0, rr_a3 = 0, rr_a4 = 0, rr_a5 = 0, rr_b0 = 0, rr_b1 = 0, rr_b2 = 0, rr_b3 = 0;
	double rr_b4 = 0, rr_b5 = 0, rr_c0 = 0, rr_c1 = 0, rr_c2 = 0, rr_c3 = 0, rr_c4 = 0, rr_c5 = 0;
	double rr_cf = 0, rr_cg = 0, rr_cq = 0, rr_d0 = 0, rr_d1 = 0, rr_d2 = 0, rr_d3 = 0, rr_d4 = 0;
	double rr_d5 = 0, rr_data = 0, rr_fvalid = 0, rr_fvalue = 0, rr_gvalid = 0, rr_gvalue = 0, rr_index = 0, rr_nf = 0;
	double rr_ng = 0, rr_nq = 0, rr_owner = 0, rr_qready = 0, rr_qvalue = 0, rr_ready = 0, rr_slice = 0, rr_tq = 0;
	double rrb_a0 = 0, rrb_a1 = 0, rrb_a2 = 0, rrb_a3 = 0, rrb_a4 = 0, rrb_a5 = 0, rrb_b0 = 0, rrb_b1 = 0;
	double rrb_b2 = 0, rrb_b3 = 0, rrb_b4 = 0, rrb_b5 = 0, rrb_c0 = 0, rrb_c1 = 0, rrb_c2 = 0, rrb_c3 = 0;
	double rrb_c4 = 0, rrb_c5 = 0, rrb_cf = 0, rrb_cg = 0, rrb_cq = 0, rrb_d0 = 0, rrb_d1 = 0, rrb_d2 = 0;
	double rrb_d3 = 0, rrb_d4 = 0, rrb_d5 = 0, rrb_data = 0, rrb_fvalid = 0, rrb_fvalue = 0, rrb_gvalid = 0, rrb_gvalue = 0;
	double rrb_index = 0, rrb_nf = 0, rrb_ng = 0, rrb_nq = 0, rrb_owner = 0, rrb_qready = 0, rrb_qvalue = 0, rrb_ready = 0;
	double rrb_slice = 0, rrb_tq = 0, ru = 0, rz = 0, shelf_span = 0, used = 0, v0 = 0, v1 = 0;
	double v2 = 0, v3 = 0, v4 = 0, v5 = 0, valid = 0, zb = 0, zbr = 0, zbt = 0;
	double zr = 0, zs = 0, zt = 0;
	Center_t center;
	Cx_lut_bridge_t cx_lut_bridge;
	Cx_lut_left_t cx_lut_left;
	Cx_lut_upper_t cx_lut_upper;
	Cx_slot_t cx_slot0;
	Cx_slot_t cx_slot1;
	Cx_slot_t cx_slot2;
	Cx_slot_t cx_slot3;
	F_t f_ns;
	Ff_t fb_f;
	Ff_t fb_g;
	Ff_t fb_q;
	Ff_t fu_f;
	Ff_t fu_g;
	Ff_t fu_q;
	F_t g;
	F_t jo_f;
	F_t jo_g;
	F_t jo_q;
	Left_t left_ns;
	Nc_t nc;
	Nc_t nl;
	Pole_t pa_ns;
	Pole_t pb;
	Pole_t pole;
	F_t Q_ns;
	Nc_t right;
	Ff_t rr_f;
	Ff_t rr_g;
	Ff_t rr_q;
	Ff_t rrb_f;
	Ff_t rrb_g;
	Ff_t rrb_q;
	Pole_t up;
	Pole_t zero;
};

struct Ne_t {
	double cp = 0, md = 0, mo0 = 0, mo1 = 0, mp = 0, mq = 0, mr = 0, nv_k = 0;
	double wd = 0, wk = 0, wnn = 0, wrho = 0, wshape = 0, wu = 0;
};

struct Old_t {
	double cd = 0, co = 0, cp = 0, jp = 0, jq = 0, md = 0, mo0 = 0, mo1 = 0;
	double mp = 0, mq = 0, mr = 0, mt = 0;
};

struct P_t {
	double c_shift = 0, f_shift = 0, h_shift = 0;
};

struct SD_t {
	double c = 0, h = 0, z = 0;
};

struct Bg_work_t {
	double eaz = 0, ecd = 0, ecn = 0, ehd = 0, ehn = 0;
	Ap_t ap;
	B_t b_ns;
	Edge_t edge_ns;
	B_t edgebase;
	Edgecalc_t edgecalc;
	Edge_t n_ns;
	Ap_t nbase;
	Ne_t ne;
	Edgecalc_t normal;
	Old_t old;
	P_t P_ns;
	SD_t sD_ns;
	SD_t sn;
	P_t z_ns;
};

struct AF_builder_t {
	double Q = 0, a = 0, b = 0, bank = 0, base = 0, count = 0, di = 0, dj = 0;
	double failures = 0, fc = 0, hi = 0, kind = 0, lo = 0, notch = 0, order = 0, phase = 0;
	double root = 0, root_start = 0, root_width = 0, roots = 0, scratch_ = 0, top = 0, wide = 0;
	Bg_eval_t bg_eval;
	Bg_eval_t bg_eval3;
	Bg_ref_t bg_ref;
	Bg_work_t bg_work;
};

struct ChA_t {
	double x1 = 0;
};

struct Color_t {
	double blue = 0, green = 0, red = 0;
};

struct Op_t {
	double P = 0, b = 0, c = 0, c2 = 0, sB = 0, sC = 0, sP = 0, tB = 0;
	double tC = 0, tP = 0, z0a = 0, z0b = 0;
};

struct S_t {
	double D = 0, E = 0, E2 = 0, P = 0, Q = 0, aF = 0, aG = 0, aT = 0;
	double aZ = 0, c = 0, c2 = 0, sC = 0, sD = 0, sE = 0, sP = 0, sQ = 0;
	double tC = 0, tD = 0, tE = 0, tP = 0, tQ = 0, z0a = 0, z0b = 0, z1a = 0;
	double z1b = 0;
};

struct Det_t {
	double iter_step = 0, iter_t = 0, n_run = 0, n_target = 0, op_run = 0, op_target = 0;
	Op_t op;
	S_t s1;
	S_t s10;
	S_t s2;
	S_t s3;
	S_t s4;
	S_t s5;
	S_t s6;
	S_t s7;
	S_t s8;
	S_t s9;
};

struct Cold_t {
	double cd = 0, co = 0, cp = 0, cz0 = 0, j9_left = 0, j9_ready = 0, jg_left = 0, jg_ready = 0;
	double jo_dfchecked = 0, jo_dfpacked = 0, md = 0, mfirst = 0, mo0 = 0, mo1 = 0, mp = 0, mq = 0;
	double mr = 0, mt = 0, mz0 = 0, mz1 = 0, r_cz0 = 0, r_mz0 = 0, r_mz1 = 0, ss_outstate = 0;
	double ss_packed = 0, ss_used = 0, ss_zero = 0, step_cd = 0, step_co = 0, step_cp = 0, step_md = 0, step_mo0 = 0;
	double step_mo1 = 0, step_mp = 0, step_mq = 0, step_mr = 0, sx_fastmode = 0;
	Old_t target;
};

struct Hot_t {
	double a1 = 0, a2 = 0, a3 = 0, b0 = 0, b1 = 0, b2 = 0, b3 = 0, ea1 = 0;
	double ea2 = 0, eb0 = 0, eb1 = 0, eca = 0, ecb = 0, eco = 0, ecp = 0, ed = 0;
	double eo0 = 0, eo1 = 0, ep = 0, eq = 0, pa1 = 0, pa2 = 0, pp = 0, pu0 = 0;
	double pu1 = 0, pv = 0, r_z0 = 0, r_z1 = 0, r_z2 = 0, z0 = 0, z1 = 0, z2 = 0;
};

struct Target_t {
	double cp = 0, md = 0, mo1 = 0, mp = 0, mq = 0, mr = 0, nv_k = 0;
};

struct S2_t {
	double a1 = 0, a2 = 0, aF = 0, aG = 0, aO = 0, aT = 0, aZ = 0, active = 0;
	double bg_slim = 0, bs_ready = 0, checked = 0, condition = 0, cp = 0, degree = 0, edge_invg = 0, edge_invt = 0;
	double first = 0, flat = 0, i00 = 0, i01 = 0, i02 = 0, i10 = 0, i11 = 0, i12 = 0;
	double i20 = 0, i21 = 0, i22 = 0, kind = 0, left = 0, md = 0, mo1 = 0, mp = 0;
	double mq = 0, mr = 0, mt_dirty = 0, mz0 = 0, mz1 = 0, nc0 = 0, nc1 = 0, ni00 = 0;
	double ni01 = 0, ni10 = 0, ni11 = 0, npB0 = 0, npC0 = 0, npC1 = 0, npIcp = 0, npP = 0;
	double npPv = 0, npR = 0, ns0 = 0, nt00 = 0, nt01 = 0, nt10 = 0, nv_k = 0, nv_rv = 0;
	double nv_v = 0, nz0 = 0, nz1 = 0, packed = 0, r_mz0 = 0, r_mz1 = 0, r_xprev = 0, r_z0 = 0;
	double r_z1 = 0, ra1 = 0, ra2 = 0, rb0 = 0, rb1 = 0, rb2 = 0, rd0 = 0, rd1 = 0;
	double ready = 0, rh1 = 0, rns0 = 0, rnz0 = 0, rnz1 = 0, step_cp = 0, step_md = 0, step_mo1 = 0;
	double step_mp = 0, step_mq = 0, step_mr = 0, step_nv_k = 0, used = 0, xprev = 0, z0 = 0, z1 = 0;
	Cold_t cold;
	Hot_t hot;
	Target_t target;
};

struct Filter_t {
	double curve = 0, domain = 0, fade_left = 0, goal = 0, idx = 0, last_base = 0, last_span = 0, mix_step = 0;
	double n_run = 0, nrun = 0, op_run = 0, plan = 0, ramp_left = 0, steps = 0, tag = 0, wet = 0;
	S2_t s1;
	S2_t s10;
	S2_t s11;
	S2_t s12;
	S2_t s13;
	S2_t s14;
	S2_t s15;
	S2_t s16;
	S2_t s17;
	S2_t s18;
	S2_t s19;
	S2_t s2;
	S2_t s20;
	S2_t s3;
	S2_t s4;
	S2_t s5;
	S2_t s6;
	S2_t s7;
	S2_t s8;
	S2_t s9;
};

struct OL_t {
	double ic1 = 0, ic2 = 0;
};

struct Band_t {
	double Gain = 0, Q = 0, a1 = 0, a2 = 0, a3 = 0, datt = 0, datt2 = 0, dauto = 0;
	double dca = 0, dcb = 0, dcnt = 0, dg = 0, dg1 = 0, dg2 = 0, dgap = 0, dkrms = 0;
	double dlink = 0, dlive = 0, dms0 = 0, dms1 = 0, dnorm = 0, dpar = 0, dpar_r = 0, dpend = 0;
	double drange = 0, dratio = 0, drel = 0, drel2 = 0, dsf = 0, dsg = 0, dsl_live = 0, dslope = 0;
	double dsmooth = 0, dsq = 0, dss = 0, dstatic_glide = 0, dtf = 0, dtg = 0, dthr = 0, dtq = 0;
	double dts = 0, dtype = 0, frequency = 0, k = 0, m_ = 0, ofd = 0, pcnt = 0, pk = 0;
	double pkstep = 0, type = 0;
	ChA_t chA;
	ChA_t chB;
	Color_t color;
	Det_t det;
	Filter_t filter;
	OL_t oL;
	OL_t oR;
	Filter_t pfilt;
	OL_t ra;
	OL_t rb;
};

struct SmDrive_t {
	double D = 0, n = 0, t = 0, v = 0;
};

struct Af_io_t {
	double l = 0, r = 0;
};

struct Ocu1L_t {
	double P = 0, c = 0, dly = 0, f = 0, fe = 0, ha = 0, hb = 0, len = 0;
	double nh = 0, nz = 0, par = 0, t = 0, y0_ = 0, y1_ = 0;
};

struct MxOut_t {
	double d0 = 0, d1 = 0, d2 = 0, d3 = 0, n = 0, t0 = 0, t1 = 0, t2 = 0;
	double t3 = 0, v0 = 0, v1 = 0, v2 = 0, v3 = 0;
};

struct Aa_t {
	double ax1 = 0, ay1 = 0, v1 = 0;
};

struct Ne2_t {
	double hx = 0, hy = 0, lam = 0, pc = 0, pu = 0, vp = 0, x1 = 0, x2 = 0;
	double y1_ = 0, y2 = 0;
	Aa_t aa;
};

struct Dial_freq_t {
	double drag = 0, r = 0, v = 0, x = 0, y = 0;
};

struct Button_in_gain_t {
	double db = 0, drag = 0, height = 0, type = 0, width = 0, x = 0, y = 0;
};

struct Agds_t {
	double a1 = 0, a2 = 0, b0 = 0, b1 = 0, b2 = 0, z1 = 0, z2 = 0;
};

struct S3_t {
	double D = 0, E = 0, E2 = 0, P = 0, Q = 0, c = 0, c2 = 0, sC = 0;
	double sD = 0, sE = 0, sP = 0, sQ = 0, tC = 0, tD = 0, tE = 0, tP = 0;
	double tQ = 0, z0a = 0, z0b = 0, z1a = 0, z1b = 0;
};

struct Det2_t {
	double iter_step = 0, iter_t = 0, n_run = 0, n_target = 0, op_run = 0, op_target = 0;
	Op_t op;
	S3_t s1;
	S3_t s10;
	S3_t s2;
	S3_t s3;
	S3_t s4;
	S3_t s5;
	S3_t s6;
	S3_t s7;
	S3_t s8;
	S3_t s9;
};

struct Op2_t {
	double aF = 0, aT = 0;
};

struct S4_t {
	double aF = 0, aG = 0, aO = 0, aT = 0, aZ = 0;
};

struct Filter2_t {
	double curve = 0, domain = 0, fade_left = 0, goal = 0, idx = 0, n_run = 0, nrun = 0, op_run = 0;
	double plan = 0, ramp_left = 0, tag = 0, wet = 0;
	Op2_t op;
	S4_t s1;
	S4_t s10;
	S4_t s11;
	S4_t s12;
	S4_t s13;
	S4_t s14;
	S4_t s15;
	S4_t s16;
	S4_t s17;
	S4_t s18;
	S4_t s19;
	S4_t s2;
	S4_t s20;
	S4_t s3;
	S4_t s4;
	S4_t s5;
	S4_t s6;
	S4_t s7;
	S4_t s8;
	S4_t s9;
};

struct Gfx_band_t {
	double Gain = 0, Q = 0, dlive = 0, frequency = 0, type = 0;
	Color_t color;
	Det2_t det;
	Filter2_t filter;
};

struct Op3_t {
	double P = 0, aF = 0, aT = 0, b = 0, c = 0, c2 = 0, sB = 0, sC = 0;
	double sP = 0, tB = 0, tC = 0, tP = 0, z0a = 0, z0b = 0;
};

struct S5_t {
	double D = 0, E = 0, E2 = 0, P = 0, Q = 0, aF = 0, aG = 0, aO = 0;
	double aT = 0, aZ = 0, c = 0, c2 = 0, sC = 0, sD = 0, sE = 0, sP = 0;
	double sQ = 0, tC = 0, tD = 0, tE = 0, tP = 0, tQ = 0, z0a = 0, z0b = 0;
	double z1a = 0, z1b = 0;
};

struct Ghost_det_t {
	double iter_step = 0, iter_t = 0, n_run = 0, n_target = 0, op_run = 0, op_target = 0;
	Op3_t op;
	S5_t s1;
	S5_t s10;
	S4_t s11;
	S4_t s12;
	S4_t s13;
	S4_t s14;
	S4_t s15;
	S4_t s16;
	S4_t s17;
	S4_t s18;
	S4_t s19;
	S5_t s2;
	S4_t s20;
	S5_t s3;
	S5_t s4;
	S5_t s5;
	S5_t s6;
	S5_t s7;
	S5_t s8;
	S5_t s9;
};

struct Filter3_t {
	double curve = 0, domain = 0, fade_left = 0, goal = 0, idx = 0, n_run = 0, nrun = 0, op_run = 0;
	double plan = 0, ramp_left = 0, tag = 0, wet = 0;
};

struct Ag_band_t {
	double Gain = 0, Q = 0, dlive = 0, frequency = 0, type = 0;
	Color_t color;
	Det2_t det;
	Filter3_t filter;
};

struct Listen_filter_t {
	double iter_step = 0, iter_t = 0, n_run = 0, n_target = 0, op_run = 0, op_target = 0;
	Op3_t op;
	S_t s1;
	S_t s10;
	S_t s2;
	S_t s3;
	S_t s4;
	S_t s5;
	S_t s6;
	S_t s7;
	S_t s8;
	S_t s9;
};

struct Lpb_t {
	double Gain = 0, Q = 0, frequency = 0, type = 0;
	Filter2_t filter;
};

struct Ocd2L_t {
	double P = 0, c = 0, dly = 0, f = 0, fe = 0, ha = 0, hb = 0, len = 0;
	double nh = 0, nz = 0, par = 0, t = 0;
};

struct Tx_t {
	double lam = 0, vp = 0, x1 = 0, x2 = 0, y1_ = 0, y2 = 0;
};

struct Plot_t {
	double den_dc = 0, den_imag_mix = 0, den_ny = 0, den_real_mix = 0, num_dc = 0, num_imag_mix = 0, num_ny = 0, num_real_mix = 0;
};

struct Reader_t {
	double c00 = 0, c01 = 0, c02 = 0, c03 = 0, c04 = 0, c05 = 0, c10 = 0, c11 = 0;
	double c12 = 0, c13 = 0, c14 = 0, c15 = 0, c20 = 0, c21 = 0, c22 = 0, c23 = 0;
	double c24 = 0, c25 = 0, c30 = 0, c31 = 0, c32 = 0, c33 = 0, c34 = 0, c35 = 0;
	double c40 = 0, c41 = 0, c42 = 0, c43 = 0, c44 = 0, c45 = 0, c50 = 0, c51 = 0;
	double c52 = 0, c53 = 0, c54 = 0, c55 = 0, good = 0, hi = 0, index_ = 0, iv = 0;
	double lo = 0, owner = 0, ready = 0, revision = 0;
};

struct Following_t {
	Bg_work_t designer;
	Plot_t plot;
	Reader_t reader;
	Bg_ref_t v_ns;
};

struct AF_audio_t {
	Bg_work_t designer;
	Following_t following;
	Plot_t plot;
	Reader_t reader;
	Bg_ref_t v_ns;
};

struct CaL_t {
	double ax1 = 0, ay1 = 0, x1 = 0;
};

struct CfdL_t {
	double a = 0, x1 = 0, y1_ = 0;
};
