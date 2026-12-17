// STS-J106 — STS LABS by Stereotape Syndicate
// Copyright (C) 2026 STS LABS by Stereotape Syndicate
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The voice engine: written first in GenExpr for the instrument's Max for Live version and translated to C++; this is
// now its source. tools/j106-render.cpp renders it without a host (see the README).
#include "J106Gen.h"
#include <cstring>
#include <cmath>
#include <algorithm>

static inline double gx_min(double a, double b) { return a < b ? a : (b < a ? b : a); }
static inline double gx_max(double a, double b) { return a > b ? a : (b > a ? b : a); }
static inline double gx_sign(double x) { return x > 0 ? 1.0 : x < 0 ? -1.0 : x; }
static inline double gx_clamp(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
static inline double gx_mix(double a, double b, double t) { return a + (b - a) * t; }
static inline double gx_fract(double x) { return x - std::floor(x); }
static inline double gx_fixdenorm(double x) { return std::fabs(x) < 1e-30 ? 0.0 : x; }
static inline double gx_fixnan(double x) { return std::isfinite(x) ? x : 0.0; }
static inline double gx_peek(const GxBuf& b, double i, double c = 0)
{
  const double fi = std::floor(i), fc = std::floor(c);
  if (!b.data || fi < 0 || fi >= b.len || fc < 0 || fc >= b.ch) return 0.0;
  return b.data[(int) fc * b.len + (int) fi];
}
static inline void gx_poke(GxBuf& b, double v, double i, double c = 0)
{
  const double fi = std::floor(i), fc = std::floor(c);
  if (!b.data || fi < 0 || fi >= b.len || fc < 0 || fc >= b.ch) return;
  b.data[(int) fc * b.len + (int) fi] = v;
}
static inline double gx_dim(const GxBuf& b) { return b.data ? b.len : 0; }
static inline double gx_channels(const GxBuf& b) { return b.data ? b.ch : 0; }

static double f_sat(double v_x)
{
return (((((v_x) > ((3.0))) ? 1.0 : 0.0)) ? ((1.0)) : (((((((v_x) < ((-(3.0)))) ? 1.0 : 0.0)) ? ((-(1.0))) : ((((v_x * (((27.0) + (v_x * v_x))))) / (((27.0) + (((9.0) * v_x) * v_x)))))))));
return 0;
}

static double f_blep(double v_t, double v_dt)
{
  double v_r = 0, v_u = 0;
v_r = (0.0);
if ((((v_t) < (v_dt)) ? 1.0 : 0.0)) {
v_u = (v_t / v_dt);
v_r = (((v_u + v_u) - (v_u * v_u)) - (1.0));
} else if ((((v_t) > (((1.0) - v_dt))) ? 1.0 : 0.0)) {
v_u = (((v_t - (1.0))) / v_dt);
v_r = ((((v_u * v_u) + v_u) + v_u) + (1.0));
}
return v_r;
return 0;
}

static double f_sel6(double v_i, double v_a, double v_b, double v_c, double v_d, double v_e2, double v_f)
{
return (((((v_i) < ((0.5))) ? 1.0 : 0.0)) ? (v_a) : (((((((v_i) < ((1.5))) ? 1.0 : 0.0)) ? (v_b) : (((((((v_i) < ((2.5))) ? 1.0 : 0.0)) ? (v_c) : (((((((v_i) < ((3.5))) ? 1.0 : 0.0)) ? (v_d) : (((((((v_i) < ((4.5))) ? 1.0 : 0.0)) ? (v_e2) : (v_f))))))))))))));
return 0;
}

static double f_softlim(double v_x)
{
  double v_a = 0;
v_a = std::fabs(v_x);
return (((((v_a) <= ((0.7))) ? 1.0 : 0.0)) ? (v_x) : ((((((((v_x) > ((0.0))) ? 1.0 : 0.0)) ? ((1.0)) : ((-(1.0))))) * (((0.7) + ((0.3) * std::tanh((((v_a - (0.7))) / (0.3)))))))));
return 0;
}

static double f_tri(double v_p)
{
return ((1.0) - ((4.0) * std::fabs((v_p - (0.5)))));
return 0;
}

static const char* const kParamNames[54] = { "lf_rt", "lf_dl", "lf_kt", "range", "dco_lfo", "pwm", "pwm_src", "lv_pul", "lv_saw", "lv_sub", "lv_nz", "hpf", "cut", "res", "fenv", "flfo", "kbd", "velf", "e1a", "e1d", "e1s", "e1r", "e2a", "e2d", "e2s", "e2r", "vcam", "tone", "vela", "cond", "glide", "tune", "bend", "bendv", "bendf", "wheel", "spread", "vol", "voices", "udet", "ugain", "cho", "chlvl", "tempo", "dlyon", "dlydiv", "dlyfb", "dlymix", "dlytone", "dlypp", "revon", "revsize", "revdamp", "revmix" };
static const double kParamMin[54] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -1, 0.0, -1, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -1, 0.0, 0.0, 0.0, -1, -1, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 20.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
static const double kParamMax[54] = { 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 2.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 12.0, 1.0, 1.0, 1.0, 2.0, 6.0, 1.0, 1.0, 3.0, 1.0, 999.0, 1.0, 7.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 };

J106Gen::J106Gen()
{
  s_vs.assign((size_t) 144 * 1, 0.0); b_vs.data = s_vs.data(); b_vs.len = 144; b_vs.ch = 1;
  s_firl.assign((size_t) 94 * 1, 0.0); b_firl.data = s_firl.data(); b_firl.len = 94; b_firl.ch = 1;
  s_firr.assign((size_t) 94 * 1, 0.0); b_firr.data = s_firr.data(); b_firr.len = 94; b_firr.ch = 1;
  s_chb.assign((size_t) 8192 * 1, 0.0); b_chb.data = s_chb.data(); b_chb.len = 8192; b_chb.ch = 1;
  s_dyl.assign((size_t) 192000 * 1, 0.0); b_dyl.data = s_dyl.data(); b_dyl.len = 192000; b_dyl.ch = 1;
  s_dyr.assign((size_t) 192000 * 1, 0.0); b_dyr.data = s_dyr.data(); b_dyr.len = 192000; b_dyr.ch = 1;
  s_rv0.assign((size_t) 8192 * 1, 0.0); b_rv0.data = s_rv0.data(); b_rv0.len = 8192; b_rv0.ch = 1;
  s_rv1.assign((size_t) 8192 * 1, 0.0); b_rv1.data = s_rv1.data(); b_rv1.len = 8192; b_rv1.ch = 1;
  s_rv2.assign((size_t) 8192 * 1, 0.0); b_rv2.data = s_rv2.data(); b_rv2.len = 8192; b_rv2.ch = 1;
  s_rv3.assign((size_t) 8192 * 1, 0.0); b_rv3.data = s_rv3.data(); b_rv3.len = 8192; b_rv3.ch = 1;
  s_apa.assign((size_t) 2048 * 1, 0.0); b_apa.data = s_apa.data(); b_apa.len = 2048; b_apa.ch = 1;
  s_apb.assign((size_t) 2048 * 1, 0.0); b_apb.data = s_apb.data(); b_apb.len = 2048; b_apb.ch = 1;
}

void J106Gen::reset(double fs)
{
  fs_ = fs; ns_ = 2463534242u;
  g_lf_rt = 0.45;
  g_lf_dl = 0.0;
  g_lf_kt = 0.0;
  g_range = 1.0;
  g_dco_lfo = 0.0;
  g_pwm = 0.0;
  g_pwm_src = 0.0;
  g_lv_pul = 0.0;
  g_lv_saw = 1.0;
  g_lv_sub = 0.0;
  g_lv_nz = 0.0;
  g_hpf = 0.0;
  g_cut = 0.7;
  g_res = 0.0;
  g_fenv = 0.3;
  g_flfo = 0.0;
  g_kbd = 0.5;
  g_velf = 0.0;
  g_e1a = 0.0;
  g_e1d = 0.4;
  g_e1s = 0.4;
  g_e1r = 0.3;
  g_e2a = 0.0;
  g_e2d = 0.4;
  g_e2s = 1.0;
  g_e2r = 0.3;
  g_vcam = 1.0;
  g_tone = 0.0;
  g_vela = 0.2;
  g_cond = 0.25;
  g_glide = 0.0;
  g_tune = 0.0;
  g_bend = 0.0;
  g_bendv = 2.0;
  g_bendf = 0.0;
  g_wheel = 0.0;
  g_spread = 0.15;
  g_vol = 1.0;
  g_voices = 6.0;
  g_udet = 0.0;
  g_ugain = 1.0;
  g_cho = 1.0;
  g_chlvl = 1.0;
  g_tempo = 120.0;
  g_dlyon = 0.0;
  g_dlydiv = 4.0;
  g_dlyfb = 0.35;
  g_dlymix = 0.25;
  g_dlytone = 0.55;
  g_dlypp = 1.0;
  g_revon = 0.0;
  g_revsize = 0.45;
  g_revdamp = 0.5;
  g_revmix = 0.22;
  g_cwi = 0.0;
  g_cph = 0.0;
  g_cin = 0.0;
  g_cwa = 0.0;
  g_cwb = 0.0;
  g_chs = 0.0;
  g_dwi = 0.0;
  g_dtime = 24000.0;
  g_dlpl = 0.0;
  g_dlpr = 0.0;
  g_rwi = 0.0;
  g_awi = 0.0;
  g_rl0 = 0.0;
  g_rl1 = 0.0;
  g_rl2 = 0.0;
  g_rl3 = 0.0;
  g_tnl = 0.0;
  g_tnr = 0.0;
  g_alive = 0.0;
  g_scpos = 0.0;
  g_inited = 0.0;
  g_firp = 0.0;
  g_lfph = 0.0;
  g_ldt = 0.0;
  g_anyg = 0.0;
  g_nzl = 0.0;
  std::fill(s_vs.begin(), s_vs.end(), 0.0);
  std::fill(s_firl.begin(), s_firl.end(), 0.0);
  std::fill(s_firr.begin(), s_firr.end(), 0.0);
  std::fill(s_chb.begin(), s_chb.end(), 0.0);
  std::fill(s_dyl.begin(), s_dyl.end(), 0.0);
  std::fill(s_dyr.begin(), s_dyr.end(), 0.0);
  std::fill(s_rv0.begin(), s_rv0.end(), 0.0);
  std::fill(s_rv1.begin(), s_rv1.end(), 0.0);
  std::fill(s_rv2.begin(), s_rv2.end(), 0.0);
  std::fill(s_rv3.begin(), s_rv3.end(), 0.0);
  std::fill(s_apa.begin(), s_apa.end(), 0.0);
  std::fill(s_apb.begin(), s_apb.end(), 0.0);
}

const char* J106Gen::paramName(int i) { return i >= 0 && i < kNumParams ? kParamNames[i] : nullptr; }
int J106Gen::paramIndex(const char* name) const { for (int i = 0; i < kNumParams; i++) if (!std::strcmp(name, kParamNames[i])) return i; return -1; }
void J106Gen::setIndex(int i, double v)
{
  if (i < 0 || i >= kNumParams) return;
  v = v < kParamMin[i] ? kParamMin[i] : v > kParamMax[i] ? kParamMax[i] : v;   // Math.min(max, Math.max(min, v))
  switch (i) { case 0: g_lf_rt = v; break; case 1: g_lf_dl = v; break; case 2: g_lf_kt = v; break; case 3: g_range = v; break; case 4: g_dco_lfo = v; break; case 5: g_pwm = v; break; case 6: g_pwm_src = v; break; case 7: g_lv_pul = v; break; case 8: g_lv_saw = v; break; case 9: g_lv_sub = v; break; case 10: g_lv_nz = v; break; case 11: g_hpf = v; break; case 12: g_cut = v; break; case 13: g_res = v; break; case 14: g_fenv = v; break; case 15: g_flfo = v; break; case 16: g_kbd = v; break; case 17: g_velf = v; break; case 18: g_e1a = v; break; case 19: g_e1d = v; break; case 20: g_e1s = v; break; case 21: g_e1r = v; break; case 22: g_e2a = v; break; case 23: g_e2d = v; break; case 24: g_e2s = v; break; case 25: g_e2r = v; break; case 26: g_vcam = v; break; case 27: g_tone = v; break; case 28: g_vela = v; break; case 29: g_cond = v; break; case 30: g_glide = v; break; case 31: g_tune = v; break; case 32: g_bend = v; break; case 33: g_bendv = v; break; case 34: g_bendf = v; break; case 35: g_wheel = v; break; case 36: g_spread = v; break; case 37: g_vol = v; break; case 38: g_voices = v; break; case 39: g_udet = v; break; case 40: g_ugain = v; break; case 41: g_cho = v; break; case 42: g_chlvl = v; break; case 43: g_tempo = v; break; case 44: g_dlyon = v; break; case 45: g_dlydiv = v; break; case 46: g_dlyfb = v; break; case 47: g_dlymix = v; break; case 48: g_dlytone = v; break; case 49: g_dlypp = v; break; case 50: g_revon = v; break; case 51: g_revsize = v; break; case 52: g_revdamp = v; break; case 53: g_revmix = v; break; default: break; }
}
double J106Gen::getIndex(int i) const { switch (i) { case 0: return g_lf_rt; case 1: return g_lf_dl; case 2: return g_lf_kt; case 3: return g_range; case 4: return g_dco_lfo; case 5: return g_pwm; case 6: return g_pwm_src; case 7: return g_lv_pul; case 8: return g_lv_saw; case 9: return g_lv_sub; case 10: return g_lv_nz; case 11: return g_hpf; case 12: return g_cut; case 13: return g_res; case 14: return g_fenv; case 15: return g_flfo; case 16: return g_kbd; case 17: return g_velf; case 18: return g_e1a; case 19: return g_e1d; case 20: return g_e1s; case 21: return g_e1r; case 22: return g_e2a; case 23: return g_e2d; case 24: return g_e2s; case 25: return g_e2r; case 26: return g_vcam; case 27: return g_tone; case 28: return g_vela; case 29: return g_cond; case 30: return g_glide; case 31: return g_tune; case 32: return g_bend; case 33: return g_bendv; case 34: return g_bendf; case 35: return g_wheel; case 36: return g_spread; case 37: return g_vol; case 38: return g_voices; case 39: return g_udet; case 40: return g_ugain; case 41: return g_cho; case 42: return g_chlvl; case 43: return g_tempo; case 44: return g_dlyon; case 45: return g_dlydiv; case 46: return g_dlyfb; case 47: return g_dlymix; case 48: return g_dlytone; case 49: return g_dlypp; case 50: return g_revon; case 51: return g_revsize; case 52: return g_revdamp; case 53: return g_revmix; default: return 0; } }
bool J106Gen::set(const char* name, double v) { const int i = paramIndex(name); if (i < 0) return false; setIndex(i, v); return true; }
bool J106Gen::bind(const char* name, double* data, int len, int ch)
{
  if (!std::strcmp(name, "meter")) { b_meter.data = data; b_meter.len = len; b_meter.ch = ch; return true; }
  if (!std::strcmp(name, "vtab")) { b_vtab.data = data; b_vtab.len = len; b_vtab.ch = ch; return true; }
  return false;
}
GxBuf* J106Gen::data(const char* name)
{
  if (!std::strcmp(name, "vs")) return &b_vs;
  if (!std::strcmp(name, "firl")) return &b_firl;
  if (!std::strcmp(name, "firr")) return &b_firr;
  if (!std::strcmp(name, "chb")) return &b_chb;
  if (!std::strcmp(name, "dyl")) return &b_dyl;
  if (!std::strcmp(name, "dyr")) return &b_dyr;
  if (!std::strcmp(name, "rv0")) return &b_rv0;
  if (!std::strcmp(name, "rv1")) return &b_rv1;
  if (!std::strcmp(name, "rv2")) return &b_rv2;
  if (!std::strcmp(name, "rv3")) return &b_rv3;
  if (!std::strcmp(name, "apa")) return &b_apa;
  if (!std::strcmp(name, "apb")) return &b_apb;
  return nullptr;
}

void J106Gen::tick(const double* in_, double* out_)
{
  for (int k = 0; k < kNumOut; k++) out_[k] = 0;
  double v_fs = 0, v_fos = 0, v_q = 0, v_nv = 0, v_gany = 0, v_newn = 0, v_k = 0, v_vb = 0, v_tb = 0, v_gk = 0, v_tk = 0, v_lk = 0, v_p_ldt = 0, v_p_lph = 0, v_lfov = 0, v_lhold = 0, v_lfade = 0, v_lamt = 0, v_lfsig = 0, v_nzv = 0, v_ml0 = 0, v_mr0 = 0, v_ml1 = 0, v_mr1 = 0, v_nact = 0, v_rgo = 0, v_vnote = 0, v_vvel = 0, v_vgate = 0, v_vtrig = 0, v_ltr0 = 0, v_gon0 = 0, v_pv0 = 0, v_gon1 = 0, v_e1s1 = 0, v_e1v1 = 0, v_e2s1 = 0, v_e2v1 = 0, v_gv1 = 0, v_ccc = 0, v_cct = 0, v_cce = 0, v_fcm = 0, v_amv = 0, v_act = 0, v_cpn = 0, v_cun = 0, v_vtg = 0, v_vpit = 0, v_vvl = 0, v_gsec = 0, v_gstp = 0, v_dr0 = 0, v_env1 = 0, v_env2 = 0, v_es0_1 = 0, v_ev0_1 = 0, v_tsc_1 = 0, v_xd_1 = 0, v_xr_1 = 0, v_es0_2 = 0, v_ev0_2 = 0, v_tsc_2 = 0, v_xd_2 = 0, v_xr_2 = 0, v_gvv = 0, v_pbase = 0, v_pdc = 0, v_fq = 0, v_pwd = 0, v_wd = 0, v_fco0 = 0, v_kres = 0, v_ch = 0, v_ae = 0, v_amp = 0, v_pnv = 0, v_gl = 0, v_gr = 0, v_gpu = 0, v_gsa = 0, v_gsu = 0, v_gnz = 0, v_p1 = 0, v_sb1 = 0, v_hp0 = 0, v_s0 = 0, v_s1 = 0, v_s2 = 0, v_s3 = 0, v_dt1 = 0, v_ya = 0, v_yb = 0, v_fcx = 0, v_gg = 0, v_gG = 0, v_gB = 0, v_os = 0, v_sw = 0, v_w1 = 0, v_q1 = 0, v_pl = 0, v_sgn = 0, v_sbv = 0, v_xin = 0, v_sg = 0, v_zz = 0, v_uu = 0, v_fv = 0, v_y1 = 0, v_y2 = 0, v_y3 = 0, v_y4 = 0, v_mb = 0, v_pa = 0, v_start = 0, v_sql = 0, v_sqr = 0, v_tlc = 0, v_tlo = 0, v_tro = 0, v_glo = 0, v_ghi = 0, v_x_cwi = 0, v_x_cph = 0, v_x_cin = 0, v_x_cwa = 0, v_x_cwb = 0, v_x_chs = 0, v_x_dwi = 0, v_x_dtime = 0, v_x_dlpl = 0, v_x_dlpr = 0, v_x_rwi = 0, v_x_awi = 0, v_x_rl0 = 0, v_x_rl1 = 0, v_x_rl2 = 0, v_x_rl3 = 0, v_fxl = 0, v_fxr = 0, v_cic = 0, v_cxi = 0, v_hz = 0, v_cw = 0, v_crt = 0, v_clo = 0, v_chi = 0, v_cp = 0, v_ta = 0, v_tb2 = 0, v_dla = 0, v_dlb = 0, v_crl = 0, v_ci0 = 0, v_cf0 = 0, v_cwl = 0, v_crr = 0, v_ci1 = 0, v_cf1 = 0, v_cwr = 0, v_coc = 0, v_cmx = 0, v_dbeats = 0, v_dtgt = 0, v_dtm2 = 0, v_dw = 0, v_drd = 0, v_di0 = 0, v_df0 = 0, v_di1 = 0, v_dol2 = 0, v_dor2 = 0, v_dtc = 0, v_dfb = 0, v_din = 0, v_wdl = 0, v_wdr = 0, v_rsc = 0, v_rin = 0, v_aw = 0, v_la = 0, v_va = 0, v_yra = 0, v_lbb = 0, v_vb2 = 0, v_yrb = 0, v_rw = 0, v_n0 = 0, v_n1 = 0, v_n2 = 0, v_n3 = 0, v_q0 = 0, v_qq1 = 0, v_qq2 = 0, v_q3 = 0, v_rdc = 0, v_rtime = 0, v_g0 = 0, v_gr1 = 0, v_gr2 = 0, v_g3 = 0, v_hs = 0, v_rdry = 0, v_p_sc = 0;
if ((((g_alive) < ((0.5))) ? 1.0 : 0.0)) {
v_fs = fs_;
v_fos = (v_fs * (2.0));
if ((((g_inited) < ((0.5))) ? 1.0 : 0.0)) {
for (v_q = (0.0); (((v_q) < ((6.0))) ? 1.0 : 0.0); v_q += (1.0)) {
gx_poke(b_vs, (4.0), ((v_q * (24.0)) + (7.0)), (0.0));
gx_poke(b_vs, (4.0), ((v_q * (24.0)) + (9.0)), (0.0));
}
g_inited = (1.0);
}
v_nv = gx_clamp(std::floor((g_voices + (0.5))), (1.0), (6.0));
v_gany = (0.0);
v_newn = (0.0);
for (v_k = (0.0); (((v_k) < ((6.0))) ? 1.0 : 0.0); v_k += (1.0)) {
v_vb = (v_k * (24.0));
v_tb = (v_k * (5.0));
v_gk = gx_peek(b_vtab, (v_tb + (2.0)), (0.0));
v_tk = gx_peek(b_vtab, (v_tb + (3.0)), (0.0));
v_lk = gx_peek(b_vs, (v_vb + (5.0)), (0.0));
if ((((v_k) < (v_nv)) ? 1.0 : 0.0)) {
v_gany = (v_gany + ((((((v_gk) > ((0.5))) ? 1.0 : 0.0)) ? ((1.0)) : ((0.0)))));
v_newn = (v_newn + ((((((v_tk) != (v_lk)) ? 1.0 : 0.0)) ? ((1.0)) : ((0.0)))));
}
}
v_p_ldt = g_ldt;
v_p_lph = g_lfph;
if (((((((v_gany) > ((0.5))) ? 1.0 : 0.0)) && ((((g_anyg) < ((0.5))) ? 1.0 : 0.0))) ? 1.0 : 0.0)) {
v_p_ldt = (0.0);
}
if (((((((v_newn) > ((0.5))) ? 1.0 : 0.0)) && ((((g_lf_kt) > ((0.5))) ? 1.0 : 0.0))) ? 1.0 : 0.0)) {
v_p_lph = (0.25);
}
g_anyg = (((((v_gany) > ((0.5))) ? 1.0 : 0.0)) ? ((1.0)) : ((0.0)));
v_p_ldt = (v_p_ldt + ((1.0) / v_fs));
v_p_lph = (v_p_lph + (((0.06) * std::pow((500.0), g_lf_rt)) / v_fs));
v_p_lph = (v_p_lph - std::floor(v_p_lph));
v_lfov = f_tri(v_p_lph);
v_lhold = (((2.4) * g_lf_dl) * g_lf_dl);
v_lfade = ((0.05) + ((2.45) * g_lf_dl));
v_lamt = (((((g_lf_dl) <= ((0.001))) ? 1.0 : 0.0)) ? ((1.0)) : (gx_clamp((((v_p_ldt - v_lhold)) / v_lfade), (0.0), (1.0))));
v_lfsig = (v_lfov * v_lamt);
g_lfph = v_p_lph;
g_ldt = gx_min(v_p_ldt, (100.0));
v_nzv = (g_nzl + (((noise_() - g_nzl)) * (0.35)));
g_nzl = v_nzv;
v_ml0 = (0.0);
v_mr0 = (0.0);
v_ml1 = (0.0);
v_mr1 = (0.0);
v_nact = (0.0);
v_rgo = (((((g_range) < ((0.5))) ? 1.0 : 0.0)) ? ((-(12.0))) : (((((((g_range) < ((1.5))) ? 1.0 : 0.0)) ? ((0.0)) : ((12.0))))));
for (v_k = (0.0); (((v_k) < ((6.0))) ? 1.0 : 0.0); v_k += (1.0)) {
v_vb = (v_k * (24.0));
v_tb = (v_k * (5.0));
v_vnote = gx_peek(b_vtab, v_tb, (0.0));
v_vvel = gx_peek(b_vtab, (v_tb + (1.0)), (0.0));
v_vgate = gx_peek(b_vtab, (v_tb + (2.0)), (0.0));
v_vtrig = gx_peek(b_vtab, (v_tb + (3.0)), (0.0));
v_ltr0 = gx_peek(b_vs, (v_vb + (5.0)), (0.0));
v_gon0 = gx_peek(b_vs, (v_vb + (4.0)), (0.0));
if ((((v_k) < (v_nv)) ? 1.0 : 0.0)) {
if ((((v_vtrig) != (v_ltr0)) ? 1.0 : 0.0)) {
gx_poke(b_vs, v_vtrig, (v_vb + (5.0)), (0.0));
gx_poke(b_vs, v_vvel, (v_vb + (3.0)), (0.0));
gx_poke(b_vs, (1.0), (v_vb + (4.0)), (0.0));
gx_poke(b_vs, v_vnote, (v_vb + (17.0)), (0.0));
v_pv0 = gx_peek(b_vs, (v_vb + (2.0)), (0.0));
if (((((((g_glide) <= ((0.0))) ? 1.0 : 0.0)) || ((((v_pv0) < ((0.5))) ? 1.0 : 0.0))) ? 1.0 : 0.0)) {
gx_poke(b_vs, v_vnote, (v_vb + (2.0)), (0.0));
}
gx_poke(b_vs, (0.0), (v_vb + (7.0)), (0.0));
gx_poke(b_vs, (0.0), (v_vb + (9.0)), (0.0));
} else if (((((((v_vgate) < ((0.5))) ? 1.0 : 0.0)) && ((((v_gon0) > ((0.5))) ? 1.0 : 0.0))) ? 1.0 : 0.0)) {
gx_poke(b_vs, (0.0), (v_vb + (4.0)), (0.0));
gx_poke(b_vs, (3.0), (v_vb + (7.0)), (0.0));
gx_poke(b_vs, (3.0), (v_vb + (9.0)), (0.0));
} else if (((((((v_vgate) > ((0.5))) ? 1.0 : 0.0)) && ((((v_gon0) > ((0.5))) ? 1.0 : 0.0))) ? 1.0 : 0.0)) {
gx_poke(b_vs, v_vnote, (v_vb + (17.0)), (0.0));
}
}
v_gon1 = gx_peek(b_vs, (v_vb + (4.0)), (0.0));
v_e1s1 = gx_peek(b_vs, (v_vb + (7.0)), (0.0));
v_e1v1 = gx_peek(b_vs, (v_vb + (6.0)), (0.0));
v_e2s1 = gx_peek(b_vs, (v_vb + (9.0)), (0.0));
v_e2v1 = gx_peek(b_vs, (v_vb + (8.0)), (0.0));
v_gv1 = gx_peek(b_vs, (v_vb + (16.0)), (0.0));
v_ccc = f_sel6(v_k, (0.0), (0.21), (-(0.17)), (0.09), (-(0.24)), (0.14));
v_cct = f_sel6(v_k, (0.0), (0.9), (-(1.2)), (0.5), (-(0.7)), (1.4));
v_cce = f_sel6(v_k, (0.0), (0.05), (-(0.04)), (0.07), (-(0.06)), (0.03));
v_fcm = (0.0);
v_amv = (0.0);
v_act = ((((((((g_vcam) < ((0.5))) ? 1.0 : 0.0)) ? ((((((((v_e1s1) < ((3.5))) ? 1.0 : 0.0)) || ((((v_e1v1) > ((0.0))) ? 1.0 : 0.0))) ? 1.0 : 0.0))) : (((((((g_vcam) < ((1.5))) ? 1.0 : 0.0)) ? ((((((((v_e2s1) < ((3.5))) ? 1.0 : 0.0)) || ((((v_e2v1) > ((0.0))) ? 1.0 : 0.0))) ? 1.0 : 0.0))) : ((((((((v_gon1) > ((0.5))) ? 1.0 : 0.0)) || ((((v_gv1) > ((0.00001))) ? 1.0 : 0.0))) ? 1.0 : 0.0))))))))) ? ((1.0)) : ((0.0)));
if ((((v_act) > ((0.5))) ? 1.0 : 0.0)) {
v_nact = (v_nact + (1.0));
v_cpn = f_sel6(v_k, (0.0), (0.5), (-(0.5)), (0.25), (-(0.25)), (0.75));
v_cun = f_sel6(v_k, (-(1.0)), (1.0), (-(0.5)), (0.5), (-(0.2)), (0.2));
v_vtg = gx_peek(b_vs, (v_vb + (17.0)), (0.0));
v_vpit = gx_peek(b_vs, (v_vb + (2.0)), (0.0));
v_vvl = gx_peek(b_vs, (v_vb + (3.0)), (0.0));
v_gsec = (((2.0) * g_glide) * g_glide);
v_gstp = ((12.0) / ((gx_max(v_gsec, (0.0005)) * v_fs)));
v_vpit = (((((v_gsec) <= ((0.0005))) ? 1.0 : 0.0)) ? (v_vtg) : (((((((std::fabs((v_vtg - v_vpit))) <= (v_gstp)) ? 1.0 : 0.0)) ? (v_vtg) : ((v_vpit + ((((((v_vtg) > (v_vpit)) ? 1.0 : 0.0)) ? (v_gstp) : (((0.0) - v_gstp))))))))));
gx_poke(b_vs, v_vpit, (v_vb + (2.0)), (0.0));
v_dr0 = gx_peek(b_vs, (v_vb + (15.0)), (0.0));
v_dr0 = ((v_dr0 + (noise_() * std::sqrt(((2.0) / (((4.0) * v_fs)))))) - (v_dr0 / (((4.0) * v_fs))));
gx_poke(b_vs, v_dr0, (v_vb + (15.0)), (0.0));
v_env1 = (0.0);
v_env2 = (0.0);
v_es0_1 = gx_peek(b_vs, (v_vb + (7.0)), (0.0));
v_ev0_1 = gx_peek(b_vs, (v_vb + (6.0)), (0.0));
v_tsc_1 = ((1.0) + (g_cond * v_cce));
if ((((v_es0_1) < ((0.5))) ? 1.0 : 0.0)) {
v_ev0_1 = (v_ev0_1 + ((1.0) / (((((0.0006) * std::pow((6500.0), g_e1a)) * v_tsc_1) * v_fs))));
if ((((v_ev0_1) >= ((1.0))) ? 1.0 : 0.0)) {
v_ev0_1 = (1.0);
v_es0_1 = (1.0);
}
} else if ((((v_es0_1) < ((2.5))) ? 1.0 : 0.0)) {
v_xd_1 = ((6.9) / (((((0.004) * std::pow((3500.0), g_e1d)) * v_tsc_1) * v_fs)));
v_ev0_1 = (v_ev0_1 + ((((g_e1s - v_ev0_1)) * v_xd_1) / (((1.0) + v_xd_1))));
} else if ((((v_es0_1) < ((3.5))) ? 1.0 : 0.0)) {
v_xr_1 = ((6.9) / (((((0.004) * std::pow((3500.0), g_e1r)) * v_tsc_1) * v_fs)));
v_ev0_1 = (v_ev0_1 - ((v_ev0_1 * v_xr_1) / (((1.0) + v_xr_1))));
if ((((v_ev0_1) < ((0.00002))) ? 1.0 : 0.0)) {
v_ev0_1 = (0.0);
v_es0_1 = (4.0);
}
}
gx_poke(b_vs, v_es0_1, (v_vb + (7.0)), (0.0));
gx_poke(b_vs, v_ev0_1, (v_vb + (6.0)), (0.0));
v_env1 = v_ev0_1;
v_es0_2 = gx_peek(b_vs, (v_vb + (9.0)), (0.0));
v_ev0_2 = gx_peek(b_vs, (v_vb + (8.0)), (0.0));
v_tsc_2 = ((1.0) + (g_cond * v_cce));
if ((((v_es0_2) < ((0.5))) ? 1.0 : 0.0)) {
v_ev0_2 = (v_ev0_2 + ((1.0) / (((((0.0006) * std::pow((6500.0), g_e2a)) * v_tsc_2) * v_fs))));
if ((((v_ev0_2) >= ((1.0))) ? 1.0 : 0.0)) {
v_ev0_2 = (1.0);
v_es0_2 = (1.0);
}
} else if ((((v_es0_2) < ((2.5))) ? 1.0 : 0.0)) {
v_xd_2 = ((6.9) / (((((0.004) * std::pow((3500.0), g_e2d)) * v_tsc_2) * v_fs)));
v_ev0_2 = (v_ev0_2 + ((((g_e2s - v_ev0_2)) * v_xd_2) / (((1.0) + v_xd_2))));
} else if ((((v_es0_2) < ((3.5))) ? 1.0 : 0.0)) {
v_xr_2 = ((6.9) / (((((0.004) * std::pow((3500.0), g_e2r)) * v_tsc_2) * v_fs)));
v_ev0_2 = (v_ev0_2 - ((v_ev0_2 * v_xr_2) / (((1.0) + v_xr_2))));
if ((((v_ev0_2) < ((0.00002))) ? 1.0 : 0.0)) {
v_ev0_2 = (0.0);
v_es0_2 = (4.0);
}
}
gx_poke(b_vs, v_es0_2, (v_vb + (9.0)), (0.0));
gx_poke(b_vs, v_ev0_2, (v_vb + (8.0)), (0.0));
v_env2 = v_ev0_2;
v_gvv = (v_gv1 + (((((((((v_gon1) > ((0.5))) ? 1.0 : 0.0)) ? ((1.0)) : ((0.0)))) - v_gv1)) * (((1.0) - std::exp(((-(1.0)) / (((0.0015) * v_fs))))))));
gx_poke(b_vs, v_gvv, (v_vb + (16.0)), (0.0));
v_pbase = (((((v_vpit + v_rgo) + g_tune) + (g_bend * g_bendv)) + (g_cond * (((v_cct / (100.0)) + (v_dr0 * (0.012)))))) + (((g_udet * g_udet) * (0.4)) * v_cun));
v_pdc = (v_pbase + (((gx_clamp((g_dco_lfo + (g_wheel * (0.5))), (0.0), (1.0)) * gx_clamp((g_dco_lfo + (g_wheel * (0.5))), (0.0), (1.0))) * (1.2)) * v_lfsig));
v_fq = gx_min(((440.0) * std::pow((2.0), (((v_pdc - (69.0))) / (12.0)))), ((0.42) * v_fs));
v_pwd = (((((g_pwm_src) < ((0.5))) ? 1.0 : 0.0)) ? (g_pwm) : (((((((g_pwm_src) < ((1.5))) ? 1.0 : 0.0)) ? ((g_pwm * (((0.5) + ((0.5) * v_lfsig))))) : ((g_pwm * v_env1))))));
v_wd = ((0.5) - ((0.46) * gx_clamp(v_pwd, (0.0), (1.0))));
v_fco0 = (((((((g_cut * (10.2)) + ((g_fenv * (10.0)) * v_env1)) + (((g_flfo * g_flfo) * (4.0)) * v_lfsig)) + ((g_kbd * (((v_vpit + v_rgo) - (60.0)))) / (12.0))) + ((g_velf * (3.0)) * ((v_vvl - (0.5))))) + ((g_bend * g_bendf) * (3.0))) + (g_cond * v_ccc));
v_kres = (((4.25) * std::pow(g_res, (1.4))) * (((1.0) - ((0.06) * gx_min((1.0), (((16.0) * std::pow((2.0), gx_clamp(v_fco0, (0.0), (11.0)))) / (14000.0)))))));
v_ch = ((1.0) - std::exp(((((0.0) - ((2.0 * 3.141592653589793) * (((10.0) + (((1400.0) * g_hpf) * g_hpf)))))) / v_fos)));
v_ae = (((((g_vcam) < ((0.5))) ? 1.0 : 0.0)) ? (v_env1) : (((((((g_vcam) < ((1.5))) ? 1.0 : 0.0)) ? (v_env2) : (v_gvv)))));
v_amv = v_ae;
v_amp = ((v_ae * ((((1.0) - g_vela) + ((g_vela * v_vvl) * (1.25))))) * g_ugain);
v_pnv = gx_clamp((g_spread * v_cpn), (-(1.0)), (1.0));
v_gl = (v_amp * std::sqrt(((0.5) * (((1.0) - v_pnv)))));
v_gr = (v_amp * std::sqrt(((0.5) * (((1.0) + v_pnv)))));
v_gpu = (g_lv_pul * g_lv_pul);
v_gsa = (g_lv_saw * g_lv_saw);
v_gsu = ((g_lv_sub * g_lv_sub) * (1.15));
v_gnz = ((g_lv_nz * g_lv_nz) * (1.6));
v_p1 = gx_peek(b_vs, (v_vb + (0.0)), (0.0));
v_sb1 = gx_peek(b_vs, (v_vb + (1.0)), (0.0));
v_hp0 = gx_peek(b_vs, (v_vb + (10.0)), (0.0));
v_s0 = gx_peek(b_vs, (v_vb + (11.0)), (0.0));
v_s1 = gx_peek(b_vs, (v_vb + (12.0)), (0.0));
v_s2 = gx_peek(b_vs, (v_vb + (13.0)), (0.0));
v_s3 = gx_peek(b_vs, (v_vb + (14.0)), (0.0));
if ((((v_sb1) == ((0.0))) ? 1.0 : 0.0)) {
v_sb1 = (1.0);
}
v_dt1 = gx_clamp((v_fq / v_fos), (0.0), (0.45));
v_ya = (0.0);
v_yb = (0.0);
v_fcx = gx_min(((16.0) * std::pow((2.0), gx_clamp(v_fco0, (0.0), (11.3)))), ((0.44) * v_fos));
v_gg = std::tan(((3.141592653589793 * v_fcx) / v_fos));
v_gG = (v_gg / (((1.0) + v_gg)));
v_gB = ((1.0) - v_gG);
for (v_os = (0.0); (((v_os) < ((2.0))) ? 1.0 : 0.0); v_os += (1.0)) {
v_p1 = (v_p1 + v_dt1);
if ((((v_p1) >= ((1.0))) ? 1.0 : 0.0)) {
v_p1 = (v_p1 - (1.0));
v_sb1 = ((0.0) - v_sb1);
}
v_sw = ((((2.0) * v_p1) - (1.0)) - f_blep(v_p1, v_dt1));
v_w1 = ((1.0) - v_wd);
v_q1 = ((v_p1 + (1.0)) - v_w1);
v_q1 = (v_q1 - std::floor(v_q1));
v_pl = ((0.0) - ((((((((((v_p1) < (v_w1)) ? 1.0 : 0.0)) ? ((1.0)) : ((-(1.0))))) + f_blep(v_p1, v_dt1)) - f_blep(v_q1, v_dt1)) - ((((2.0) * v_w1) - (1.0))))));
v_sgn = (((((v_p1) < ((0.5))) ? 1.0 : 0.0)) ? (((((((v_sb1) < ((0.0))) ? 1.0 : 0.0)) ? ((1.0)) : ((-(1.0)))))) : (((((((v_sb1) > ((0.0))) ? 1.0 : 0.0)) ? ((1.0)) : ((-(1.0)))))));
v_sbv = (v_sb1 - (v_sgn * f_blep(v_p1, v_dt1)));
v_xin = (((((((v_pl * v_gpu) + (v_sw * v_gsa)) + (v_sbv * v_gsu)) + ((v_nzv * v_gnz) * (2.2)))) * (0.3)) + (noise_() * (0.00001)));
v_hp0 = (v_hp0 + (((v_xin - v_hp0)) * v_ch));
v_xin = (v_xin - v_hp0);
v_sg = (((((((v_gG * v_gG) * v_gG) * v_gB) * v_s0) + (((v_gG * v_gG) * v_gB) * v_s1)) + ((v_gG * v_gB) * v_s2)) + (v_gB * v_s3));
v_zz = ((((v_xin * (((1.0) + ((0.15) * v_kres)))) - (v_kres * v_sg))) / (((1.0) + ((((v_kres * v_gG) * v_gG) * v_gG) * v_gG))));
v_uu = (f_sat((v_zz * (0.5))) / (0.5));
v_fv = (((v_uu - v_s0)) * v_gG);
v_y1 = (v_fv + v_s0);
v_s0 = (v_y1 + v_fv);
v_fv = (((v_y1 - v_s1)) * v_gG);
v_y2 = (v_fv + v_s1);
v_s1 = (v_y2 + v_fv);
v_fv = (((v_y2 - v_s2)) * v_gG);
v_y3 = (v_fv + v_s2);
v_s2 = (v_y3 + v_fv);
v_fv = (((v_y3 - v_s3)) * v_gG);
v_y4 = (v_fv + v_s3);
v_s3 = (v_y4 + v_fv);
if ((((v_os) < ((0.5))) ? 1.0 : 0.0)) {
v_ya = v_y4;
} else {
v_yb = v_y4;
}
}
gx_poke(b_vs, v_p1, (v_vb + (0.0)), (0.0));
gx_poke(b_vs, v_sb1, (v_vb + (1.0)), (0.0));
gx_poke(b_vs, v_hp0, (v_vb + (10.0)), (0.0));
gx_poke(b_vs, v_s0, (v_vb + (11.0)), (0.0));
gx_poke(b_vs, v_s1, (v_vb + (12.0)), (0.0));
gx_poke(b_vs, v_s2, (v_vb + (13.0)), (0.0));
gx_poke(b_vs, v_s3, (v_vb + (14.0)), (0.0));
v_ml0 = (v_ml0 + (v_ya * v_gl));
v_mr0 = (v_mr0 + (v_ya * v_gr));
v_ml1 = (v_ml1 + (v_yb * v_gl));
v_mr1 = (v_mr1 + (v_yb * v_gr));
v_fcm = v_fco0;
} else {
gx_poke(b_vs, (0.0), (v_vb + (16.0)), (0.0));
}
gx_poke(b_vs, v_fcm, (v_vb + (18.0)), (0.0));
v_mb = ((0.0) + (v_k * (5.0)));
gx_poke(b_meter, v_amv, v_mb, (0.0));
gx_poke(b_meter, gx_peek(b_vs, (v_vb + (2.0)), (0.0)), (v_mb + (1.0)), (0.0));
gx_poke(b_meter, v_fcm, (v_mb + (2.0)), (0.0));
gx_poke(b_meter, v_gon1, (v_mb + (3.0)), (0.0));
gx_poke(b_meter, (0.0), (v_mb + (4.0)), (0.0));
}
v_pa = std::fmod(((g_firp + (1.0))), (47.0));
gx_poke(b_firl, v_ml0, v_pa, (0.0));
gx_poke(b_firl, v_ml0, (v_pa + (47.0)), (0.0));
gx_poke(b_firr, v_mr0, v_pa, (0.0));
gx_poke(b_firr, v_mr0, (v_pa + (47.0)), (0.0));
v_pa = std::fmod(((v_pa + (1.0))), (47.0));
gx_poke(b_firl, v_ml1, v_pa, (0.0));
gx_poke(b_firl, v_ml1, (v_pa + (47.0)), (0.0));
gx_poke(b_firr, v_mr1, v_pa, (0.0));
gx_poke(b_firr, v_mr1, (v_pa + (47.0)), (0.0));
g_firp = v_pa;
v_start = (v_pa + (1.0));
v_sql = ((((((((((((((((((((((((((((0.00010451055827103651) * gx_peek(b_firl, (v_start + (2.0)), (0.0))) + ((-(0.00049581885120414968)) * gx_peek(b_firl, (v_start + (4.0)), (0.0)))) + ((0.0013718065034654988) * gx_peek(b_firl, (v_start + (6.0)), (0.0)))) + ((-(0.0030522379666525598)) * gx_peek(b_firl, (v_start + (8.0)), (0.0)))) + ((0.0059963595749628236) * gx_peek(b_firl, (v_start + (10.0)), (0.0)))) + ((-(0.010847625757932812)) * gx_peek(b_firl, (v_start + (12.0)), (0.0)))) + ((0.018581654022125804) * gx_peek(b_firl, (v_start + (14.0)), (0.0)))) + ((-(0.030992063476643916)) * gx_peek(b_firl, (v_start + (16.0)), (0.0)))) + ((0.052465979242486326) * gx_peek(b_firl, (v_start + (18.0)), (0.0)))) + ((-(0.099016831949696085)) * gx_peek(b_firl, (v_start + (20.0)), (0.0)))) + ((0.31588379840625153) * gx_peek(b_firl, (v_start + (22.0)), (0.0)))) + ((0.50000093938913315) * gx_peek(b_firl, (v_start + (23.0)), (0.0)))) + ((0.31588379840625158) * gx_peek(b_firl, (v_start + (24.0)), (0.0)))) + ((-(0.099016831949696071)) * gx_peek(b_firl, (v_start + (26.0)), (0.0)))) + ((0.052465979242486339) * gx_peek(b_firl, (v_start + (28.0)), (0.0)))) + ((-(0.030992063476643916)) * gx_peek(b_firl, (v_start + (30.0)), (0.0)))) + ((0.018581654022125808) * gx_peek(b_firl, (v_start + (32.0)), (0.0)))) + ((-(0.010847625757932808)) * gx_peek(b_firl, (v_start + (34.0)), (0.0)))) + ((0.0059963595749628271) * gx_peek(b_firl, (v_start + (36.0)), (0.0)))) + ((-(0.0030522379666525637)) * gx_peek(b_firl, (v_start + (38.0)), (0.0)))) + ((0.0013718065034654980) * gx_peek(b_firl, (v_start + (40.0)), (0.0)))) + ((-(0.00049581885120414968)) * gx_peek(b_firl, (v_start + (42.0)), (0.0)))) + ((0.00010451055827103799) * gx_peek(b_firl, (v_start + (44.0)), (0.0))))) * g_vol) * g_vol) * (1.7));
v_sqr = ((((((((((((((((((((((((((((0.00010451055827103651) * gx_peek(b_firr, (v_start + (2.0)), (0.0))) + ((-(0.00049581885120414968)) * gx_peek(b_firr, (v_start + (4.0)), (0.0)))) + ((0.0013718065034654988) * gx_peek(b_firr, (v_start + (6.0)), (0.0)))) + ((-(0.0030522379666525598)) * gx_peek(b_firr, (v_start + (8.0)), (0.0)))) + ((0.0059963595749628236) * gx_peek(b_firr, (v_start + (10.0)), (0.0)))) + ((-(0.010847625757932812)) * gx_peek(b_firr, (v_start + (12.0)), (0.0)))) + ((0.018581654022125804) * gx_peek(b_firr, (v_start + (14.0)), (0.0)))) + ((-(0.030992063476643916)) * gx_peek(b_firr, (v_start + (16.0)), (0.0)))) + ((0.052465979242486326) * gx_peek(b_firr, (v_start + (18.0)), (0.0)))) + ((-(0.099016831949696085)) * gx_peek(b_firr, (v_start + (20.0)), (0.0)))) + ((0.31588379840625153) * gx_peek(b_firr, (v_start + (22.0)), (0.0)))) + ((0.50000093938913315) * gx_peek(b_firr, (v_start + (23.0)), (0.0)))) + ((0.31588379840625158) * gx_peek(b_firr, (v_start + (24.0)), (0.0)))) + ((-(0.099016831949696071)) * gx_peek(b_firr, (v_start + (26.0)), (0.0)))) + ((0.052465979242486339) * gx_peek(b_firr, (v_start + (28.0)), (0.0)))) + ((-(0.030992063476643916)) * gx_peek(b_firr, (v_start + (30.0)), (0.0)))) + ((0.018581654022125808) * gx_peek(b_firr, (v_start + (32.0)), (0.0)))) + ((-(0.010847625757932808)) * gx_peek(b_firr, (v_start + (34.0)), (0.0)))) + ((0.0059963595749628271) * gx_peek(b_firr, (v_start + (36.0)), (0.0)))) + ((-(0.0030522379666525637)) * gx_peek(b_firr, (v_start + (38.0)), (0.0)))) + ((0.0013718065034654980) * gx_peek(b_firr, (v_start + (40.0)), (0.0)))) + ((-(0.00049581885120414968)) * gx_peek(b_firr, (v_start + (42.0)), (0.0)))) + ((0.00010451055827103799) * gx_peek(b_firr, (v_start + (44.0)), (0.0))))) * g_vol) * g_vol) * (1.7));
v_tlc = ((1.0) - std::exp(((((0.0) - ((2.0 * 3.141592653589793) * (700.0)))) / v_fs)));
v_tlo = (g_tnl + (((v_sql - g_tnl)) * v_tlc));
g_tnl = v_tlo;
v_tro = (g_tnr + (((v_sqr - g_tnr)) * v_tlc));
g_tnr = v_tro;
v_glo = std::pow((2.0), ((0.0) - (g_tone * (1.7))));
v_ghi = std::pow((2.0), (g_tone * (1.7)));
v_sql = ((((v_tlo * v_glo) + (((v_sql - v_tlo)) * v_ghi))) * ((((((g_tone) < ((0.0))) ? 1.0 : 0.0)) ? (((1.0) / (((1.0) - (g_tone * (0.9)))))) : ((1.0)))));
v_sqr = ((((v_tro * v_glo) + (((v_sqr - v_tro)) * v_ghi))) * ((((((g_tone) < ((0.0))) ? 1.0 : 0.0)) ? (((1.0) / (((1.0) - (g_tone * (0.9)))))) : ((1.0)))));
v_x_cwi = g_cwi;
v_x_cph = g_cph;
v_x_cin = g_cin;
v_x_cwa = g_cwa;
v_x_cwb = g_cwb;
v_x_chs = g_chs;
v_x_dwi = g_dwi;
v_x_dtime = g_dtime;
v_x_dlpl = g_dlpl;
v_x_dlpr = g_dlpr;
v_x_rwi = g_rwi;
v_x_awi = g_awi;
v_x_rl0 = g_rl0;
v_x_rl1 = g_rl1;
v_x_rl2 = g_rl2;
v_x_rl3 = g_rl3;
v_fxl = v_sql;
v_fxr = v_sqr;
v_cic = ((1.0) - std::exp(((((0.0) - ((2.0 * 3.141592653589793) * (9000.0)))) / v_fs)));
v_cxi = (v_x_cin + ((((((v_fxl + v_fxr)) * (0.5)) - v_x_cin)) * v_cic));
v_x_cin = v_cxi;
v_hz = (v_x_chs + (((noise_() - v_x_chs)) * (0.25)));
v_x_chs = v_hz;
v_cw = std::fmod(((v_x_cwi + (1.0))), (8192.0));
v_x_cwi = v_cw;
gx_poke(b_chb, (v_cxi + (v_hz * (0.00012))), v_cw, (0.0));
v_crt = (((((g_cho) < ((1.5))) ? 1.0 : 0.0)) ? ((0.48)) : (((((((g_cho) < ((2.5))) ? 1.0 : 0.0)) ? ((0.82)) : ((7.2))))));
v_clo = (((((g_cho) < ((1.5))) ? 1.0 : 0.0)) ? ((0.0018)) : (((((((g_cho) < ((2.5))) ? 1.0 : 0.0)) ? ((0.0016)) : ((0.0031))))));
v_chi = (((((g_cho) < ((1.5))) ? 1.0 : 0.0)) ? ((0.0052)) : (((((((g_cho) < ((2.5))) ? 1.0 : 0.0)) ? ((0.0049)) : ((0.0037))))));
v_cp = (v_x_cph + (v_crt / v_fs));
v_cp = (v_cp - std::floor(v_cp));
v_x_cph = v_cp;
v_ta = ((0.5) + ((0.5) * f_tri(v_cp)));
v_tb2 = ((1.0) - v_ta);
v_dla = (((v_clo + (((v_chi - v_clo)) * v_ta))) * v_fs);
v_dlb = (((v_clo + (((v_chi - v_clo)) * v_tb2))) * v_fs);
v_crl = (v_cw - v_dla);
if ((((v_crl) < ((0.0))) ? 1.0 : 0.0)) {
v_crl = (v_crl + (8192.0));
}
v_ci0 = std::floor(v_crl);
v_cf0 = (v_crl - v_ci0);
v_cwl = ((gx_peek(b_chb, v_ci0, (0.0)) * (((1.0) - v_cf0))) + (gx_peek(b_chb, std::fmod(((v_ci0 + (1.0))), (8192.0)), (0.0)) * v_cf0));
v_crr = (v_cw - v_dlb);
if ((((v_crr) < ((0.0))) ? 1.0 : 0.0)) {
v_crr = (v_crr + (8192.0));
}
v_ci1 = std::floor(v_crr);
v_cf1 = (v_crr - v_ci1);
v_cwr = ((gx_peek(b_chb, v_ci1, (0.0)) * (((1.0) - v_cf1))) + (gx_peek(b_chb, std::fmod(((v_ci1 + (1.0))), (8192.0)), (0.0)) * v_cf1));
v_coc = ((1.0) - std::exp(((((0.0) - ((2.0 * 3.141592653589793) * (7500.0)))) / v_fs)));
v_x_cwa = (v_x_cwa + (((v_cwl - v_x_cwa)) * v_coc));
v_x_cwb = (v_x_cwb + (((v_cwr - v_x_cwb)) * v_coc));
if ((((g_cho) > ((0.5))) ? 1.0 : 0.0)) {
v_cmx = (g_chlvl * (0.85));
v_fxl = ((v_fxl * (((1.0) - ((0.3) * g_chlvl)))) + (v_x_cwa * v_cmx));
v_fxr = ((v_fxr * (((1.0) - ((0.3) * g_chlvl)))) + (v_x_cwb * v_cmx));
}
gx_poke(b_meter, ((v_dla / v_fs) * (1000.0)), (43.0), (0.0));
gx_poke(b_meter, ((v_dlb / v_fs) * (1000.0)), (47.0), (0.0));
v_dbeats = (((((g_dlydiv) < ((0.5))) ? 1.0 : 0.0)) ? ((0.25)) : (((((((g_dlydiv) < ((1.5))) ? 1.0 : 0.0)) ? (((1.0) / (3.0))) : (((((((g_dlydiv) < ((2.5))) ? 1.0 : 0.0)) ? ((0.5)) : (((((((g_dlydiv) < ((3.5))) ? 1.0 : 0.0)) ? (((2.0) / (3.0))) : (((((((g_dlydiv) < ((4.5))) ? 1.0 : 0.0)) ? ((0.75)) : (((((((g_dlydiv) < ((5.5))) ? 1.0 : 0.0)) ? ((1.0)) : (((((((g_dlydiv) < ((6.5))) ? 1.0 : 0.0)) ? ((1.5)) : ((2.0)))))))))))))))))))));
v_dtgt = gx_min((((v_dbeats * (60.0)) / gx_max(g_tempo, (20.0))) * v_fs), (191000.0));
v_dtm2 = (v_x_dtime + (((v_dtgt - v_x_dtime)) * (0.0003)));
v_x_dtime = v_dtm2;
v_dw = std::fmod(((v_x_dwi + (1.0))), (192000.0));
v_x_dwi = v_dw;
v_drd = (v_dw - v_dtm2);
if ((((v_drd) < ((0.0))) ? 1.0 : 0.0)) {
v_drd = (v_drd + (192000.0));
}
v_di0 = std::floor(v_drd);
v_df0 = (v_drd - v_di0);
v_di1 = std::fmod(((v_di0 + (1.0))), (192000.0));
v_dol2 = ((gx_peek(b_dyl, v_di0, (0.0)) * (((1.0) - v_df0))) + (gx_peek(b_dyl, v_di1, (0.0)) * v_df0));
v_dor2 = ((gx_peek(b_dyr, v_di0, (0.0)) * (((1.0) - v_df0))) + (gx_peek(b_dyr, v_di1, (0.0)) * v_df0));
v_dtc = ((1.0) - std::exp(((((0.0) - ((2.0 * 3.141592653589793) * (((1200.0) + (((13000.0) * g_dlytone) * g_dlytone)))))) / v_fs)));
v_x_dlpl = (v_x_dlpl + (((v_dol2 - v_x_dlpl)) * v_dtc));
v_x_dlpr = (v_x_dlpr + (((v_dor2 - v_x_dlpr)) * v_dtc));
v_dfb = (g_dlyfb * (0.93));
v_din = (((((g_dlyon) > ((0.5))) ? 1.0 : 0.0)) ? ((((v_fxl + v_fxr)) * (0.5))) : ((0.0)));
v_wdl = (0.0);
v_wdr = (0.0);
if ((((g_dlypp) > ((0.5))) ? 1.0 : 0.0)) {
v_wdl = (v_din + (v_dfb * v_x_dlpr));
v_wdr = (v_dfb * v_x_dlpl);
} else {
v_wdl = (v_din + (v_dfb * v_x_dlpl));
v_wdr = (v_din + (v_dfb * v_x_dlpr));
}
gx_poke(b_dyl, std::tanh(v_wdl), v_dw, (0.0));
gx_poke(b_dyr, std::tanh(v_wdr), v_dw, (0.0));
v_fxl = (v_fxl + ((g_dlymix * (1.2)) * v_x_dlpl));
v_fxr = (v_fxr + ((g_dlymix * (1.2)) * v_x_dlpr));
v_rsc = (v_fs / (48000.0));
v_rin = (((((g_revon) > ((0.5))) ? 1.0 : 0.0)) ? ((((v_fxl + v_fxr)) * (0.35))) : ((0.0)));
v_aw = std::fmod(((v_x_awi + (1.0))), (2048.0));
v_x_awi = v_aw;
v_la = std::floor(((142.0) * v_rsc));
v_va = gx_peek(b_apa, std::fmod((((v_aw - v_la) + (2048.0))), (2048.0)), (0.0));
v_yra = (v_va - ((0.6) * v_rin));
gx_poke(b_apa, (v_rin + ((0.6) * v_yra)), v_aw, (0.0));
v_lbb = std::floor(((379.0) * v_rsc));
v_vb2 = gx_peek(b_apb, std::fmod((((v_aw - v_lbb) + (2048.0))), (2048.0)), (0.0));
v_yrb = (v_vb2 - ((0.6) * v_yra));
gx_poke(b_apb, (v_yra + ((0.6) * v_yrb)), v_aw, (0.0));
v_rw = std::fmod(((v_x_rwi + (1.0))), (8192.0));
v_x_rwi = v_rw;
v_n0 = std::floor(((1687.0) * v_rsc));
v_n1 = std::floor(((1999.0) * v_rsc));
v_n2 = std::floor(((2371.0) * v_rsc));
v_n3 = std::floor(((2753.0) * v_rsc));
v_q0 = gx_peek(b_rv0, std::fmod((((v_rw - v_n0) + (8192.0))), (8192.0)), (0.0));
v_qq1 = gx_peek(b_rv1, std::fmod((((v_rw - v_n1) + (8192.0))), (8192.0)), (0.0));
v_qq2 = gx_peek(b_rv2, std::fmod((((v_rw - v_n2) + (8192.0))), (8192.0)), (0.0));
v_q3 = gx_peek(b_rv3, std::fmod((((v_rw - v_n3) + (8192.0))), (8192.0)), (0.0));
v_rdc = ((1.0) - std::exp(((((0.0) - ((2.0 * 3.141592653589793) * (((16000.0) - ((14500.0) * g_revdamp)))))) / v_fs)));
v_x_rl0 = (v_x_rl0 + (((v_q0 - v_x_rl0)) * v_rdc));
v_x_rl1 = (v_x_rl1 + (((v_qq1 - v_x_rl1)) * v_rdc));
v_x_rl2 = (v_x_rl2 + (((v_qq2 - v_x_rl2)) * v_rdc));
v_x_rl3 = (v_x_rl3 + (((v_q3 - v_x_rl3)) * v_rdc));
v_rtime = ((0.35) + (((7.65) * g_revsize) * g_revsize));
v_g0 = (v_x_rl0 * std::pow((10.0), (((((0.0) - (3.0))) * v_n0) / ((v_fs * v_rtime)))));
v_gr1 = (v_x_rl1 * std::pow((10.0), (((((0.0) - (3.0))) * v_n1) / ((v_fs * v_rtime)))));
v_gr2 = (v_x_rl2 * std::pow((10.0), (((((0.0) - (3.0))) * v_n2) / ((v_fs * v_rtime)))));
v_g3 = (v_x_rl3 * std::pow((10.0), (((((0.0) - (3.0))) * v_n3) / ((v_fs * v_rtime)))));
v_hs = (((((v_g0 + v_gr1) + v_gr2) + v_g3)) * (0.5));
gx_poke(b_rv0, ((v_yrb + v_g0) - v_hs), v_rw, (0.0));
gx_poke(b_rv1, ((v_yrb + v_gr1) - v_hs), v_rw, (0.0));
gx_poke(b_rv2, ((v_yrb + v_gr2) - v_hs), v_rw, (0.0));
gx_poke(b_rv3, ((v_yrb + v_g3) - v_hs), v_rw, (0.0));
v_rdry = (((((g_revon) > ((0.5))) ? 1.0 : 0.0)) ? (((1.0) - ((0.25) * g_revmix))) : ((1.0)));
v_fxl = ((v_fxl * v_rdry) + ((g_revmix * (0.9)) * ((v_x_rl0 + v_x_rl2))));
v_fxr = ((v_fxr * v_rdry) + ((g_revmix * (0.9)) * ((v_x_rl1 + v_x_rl3))));
g_cwi = v_x_cwi;
g_cph = v_x_cph;
g_cin = v_x_cin;
g_cwa = v_x_cwa;
g_cwb = v_x_cwb;
g_chs = v_x_chs;
g_dwi = v_x_dwi;
g_dtime = v_x_dtime;
g_dlpl = v_x_dlpl;
g_dlpr = v_x_dlpr;
g_rwi = v_x_rwi;
g_awi = v_x_awi;
g_rl0 = v_x_rl0;
g_rl1 = v_x_rl1;
g_rl2 = v_x_rl2;
g_rl3 = v_x_rl3;
out_[0] = f_softlim(v_fxl);
out_[1] = f_softlim(v_fxr);
v_p_sc = std::fmod(((g_scpos + (1.0))), (512.0));
g_scpos = v_p_sc;
gx_poke(b_meter, (((v_sql + v_sqr)) * (0.5)), ((64.0) + v_p_sc), (0.0));
gx_poke(b_meter, v_p_sc, (46.0), (0.0));
gx_poke(b_meter, v_fs, (40.0), (0.0));
gx_poke(b_meter, v_nact, (41.0), (0.0));
gx_poke(b_meter, v_lfov, (42.0), (0.0));
gx_poke(b_meter, v_lamt, (48.0), (0.0));
g_alive = (0.0);
}
}
