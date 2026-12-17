// STS-J106 — STS LABS by Stereotape Syndicate
// Copyright (C) 2026 STS LABS by Stereotape Syndicate
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The parameter table (order = the host's parameter ids: append, never reorder). ui/params.json lists the same
// parameters for the interface: change both together.
#pragma once

enum EParam {
  kLfRt = 0, kLfDl, kLfKt, kRange, kDcoLfo, kPwm, kPwmSrc, kLvPul, kLvSaw, kLvSub, kLvNz, kHpf, kCut, kRes, kFenv, kFlfo, kKbd, kVelf, kE1a, kE1d, kE1s, kE1r, kE2a, kE2d, kE2s, kE2r, kVcam, kTone, kVela, kCond, kGlide, kVmode, kUdet, kHold, kSpread, kVol, kTune, kBendv, kBendf, kCho, kChlvl, kDlyon, kDlydiv, kDlyfb, kDlymix, kDlytone, kDlypp, kRevon, kRevsize, kRevdamp, kRevmix,
  kNumParams
};

struct J106ParamSpec { const char* key; const char* name; const char* shortName; double min, max, init;
  int nEnum; const char* const* enumLabels; const char* unit; const char* gen; double scale, off; };

static const char* const kE0[] = { "Off", "On" };
static const char* const kE1[] = { "16′", "8′", "4′" };
static const char* const kE2[] = { "Man", "LFO", "Env" };
static const char* const kE3[] = { "Env 1", "Env 2", "Gate" };
static const char* const kE4[] = { "Poly 1", "Poly 2", "Solo", "Unison" };
static const char* const kE5[] = { "Off", "I", "II", "I+II" };
static const char* const kE6[] = { "1/16", "1/8T", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2" };

static const J106ParamSpec kJ106Params[kNumParams] = {
  { "lf_rt", "LFO Rate", "LFO Rate", 0.0, 100.0, 45.0, 0, nullptr, "pct", "lf_rt", 0.01, 0.0 },
  { "lf_dl", "LFO Delay", "LFO Delay", 0.0, 100.0, 0.0, 0, nullptr, "pct", "lf_dl", 0.01, 0.0 },
  { "lf_kt", "LFO Key Trigger", "LFO Trig", 0.0, 1.0, 0.0, 2, kE0, "enum", "lf_kt", 1.0, 0.0 },
  { "range", "DCO Range", "Range", 0.0, 2.0, 1.0, 3, kE1, "enum", "range", 1.0, 0.0 },
  { "dco_lfo", "DCO LFO", "DCO LFO", 0.0, 100.0, 0.0, 0, nullptr, "pct", "dco_lfo", 0.01, 0.0 },
  { "pwm", "Pulse Width", "PWM", 0.0, 100.0, 0.0, 0, nullptr, "pct", "pwm", 0.01, 0.0 },
  { "pwm_src", "PWM Source", "PWM Src", 0.0, 2.0, 0.0, 3, kE2, "enum", "pwm_src", 1.0, 0.0 },
  { "lv_pul", "Pulse Level", "Pulse", 0.0, 100.0, 0.0, 0, nullptr, "pct", "lv_pul", 0.01, 0.0 },
  { "lv_saw", "Saw Level", "Saw", 0.0, 100.0, 100.0, 0, nullptr, "pct", "lv_saw", 0.01, 0.0 },
  { "lv_sub", "Sub Level", "Sub", 0.0, 100.0, 0.0, 0, nullptr, "pct", "lv_sub", 0.01, 0.0 },
  { "lv_nz", "Noise Level", "Noise", 0.0, 100.0, 0.0, 0, nullptr, "pct", "lv_nz", 0.01, 0.0 },
  { "hpf", "High-Pass", "HPF", 0.0, 100.0, 0.0, 0, nullptr, "pct", "hpf", 0.01, 0.0 },
  { "cut", "Cutoff", "Cutoff", 0.0, 100.0, 70.0, 0, nullptr, "pct", "cut", 0.01, 0.0 },
  { "res", "Resonance", "Reso", 0.0, 100.0, 0.0, 0, nullptr, "pct", "res", 0.01, 0.0 },
  { "fenv", "Filter Env", "Env", -100.0, 100.0, 30.0, 0, nullptr, "pct", "fenv", 0.01, 0.0 },
  { "flfo", "Filter LFO", "LFO", 0.0, 100.0, 0.0, 0, nullptr, "pct", "flfo", 0.01, 0.0 },
  { "kbd", "Key Follow", "Kbd", -100.0, 100.0, 50.0, 0, nullptr, "pct", "kbd", 0.01, 0.0 },
  { "velf", "Velocity → Filter", "Vel Filt", 0.0, 100.0, 0.0, 0, nullptr, "pct", "velf", 0.01, 0.0 },
  { "e1a", "Env 1 Attack", "1 Att", 0.0, 100.0, 0.0, 0, nullptr, "pct", "e1a", 0.01, 0.0 },
  { "e1d", "Env 1 Decay", "1 Dec", 0.0, 100.0, 40.0, 0, nullptr, "pct", "e1d", 0.01, 0.0 },
  { "e1s", "Env 1 Sustain", "1 Sus", 0.0, 100.0, 40.0, 0, nullptr, "pct", "e1s", 0.01, 0.0 },
  { "e1r", "Env 1 Release", "1 Rel", 0.0, 100.0, 30.0, 0, nullptr, "pct", "e1r", 0.01, 0.0 },
  { "e2a", "Env 2 Attack", "2 Att", 0.0, 100.0, 0.0, 0, nullptr, "pct", "e2a", 0.01, 0.0 },
  { "e2d", "Env 2 Decay", "2 Dec", 0.0, 100.0, 40.0, 0, nullptr, "pct", "e2d", 0.01, 0.0 },
  { "e2s", "Env 2 Sustain", "2 Sus", 0.0, 100.0, 100.0, 0, nullptr, "pct", "e2s", 0.01, 0.0 },
  { "e2r", "Env 2 Release", "2 Rel", 0.0, 100.0, 30.0, 0, nullptr, "pct", "e2r", 0.01, 0.0 },
  { "vcam", "VCA Mode", "VCA", 0.0, 2.0, 0.0, 3, kE3, "enum", "vcam", 1.0, 0.0 },
  { "tone", "Tone", "Tone", -100.0, 100.0, 0.0, 0, nullptr, "pct", "tone", 0.01, 0.0 },
  { "vela", "Velocity → Amp", "Vel Amp", 0.0, 100.0, 20.0, 0, nullptr, "pct", "vela", 0.01, 0.0 },
  { "cond", "Condition", "Condition", 0.0, 100.0, 25.0, 0, nullptr, "pct", "cond", 0.01, 0.0 },
  { "glide", "Portamento", "Porta", 0.0, 100.0, 0.0, 0, nullptr, "pct", "glide", 0.01, 0.0 },
  { "vmode", "Voice Mode", "Mode", 0.0, 3.0, 0.0, 4, kE4, "enum", nullptr, 1.0, 0.0 },
  { "udet", "Unison Detune", "Uni Det", 0.0, 100.0, 35.0, 0, nullptr, "pct", nullptr, 0.01, 0.0 },
  { "hold", "Hold", "Hold", 0.0, 1.0, 0.0, 2, kE0, "enum", nullptr, 1.0, 0.0 },
  { "spread", "Spread", "Spread", 0.0, 100.0, 15.0, 0, nullptr, "pct", "spread", 0.01, 0.0 },
  { "vol", "Volume", "Volume", 0.0, 100.0, 30.0, 0, nullptr, "pct", "vol", 0.02, 0.0 },
  { "tune", "Master Tune", "Tune", -100.0, 100.0, 0.0, 0, nullptr, "pct", "tune", 0.01, 0.0 },
  { "bendv", "Bend Range", "Bend", 0.0, 12.0, 2.0, 0, nullptr, "int", "bendv", 1.0, 0.0 },
  { "bendf", "Bend → Filter", "Bend Filt", 0.0, 100.0, 0.0, 0, nullptr, "pct", "bendf", 0.01, 0.0 },
  { "cho", "Chorus", "Chorus", 0.0, 3.0, 1.0, 4, kE5, "enum", "cho", 1.0, 0.0 },
  { "chlvl", "Chorus Level", "Cho Lvl", 0.0, 100.0, 100.0, 0, nullptr, "pct", "chlvl", 0.01, 0.0 },
  { "dlyon", "Delay On", "Delay On", 0.0, 1.0, 0.0, 2, kE0, "enum", "dlyon", 1.0, 0.0 },
  { "dlydiv", "Delay Time", "Dly Time", 0.0, 7.0, 4.0, 8, kE6, "enum", "dlydiv", 1.0, 0.0 },
  { "dlyfb", "Delay Feedback", "Dly Fb", 0.0, 100.0, 35.0, 0, nullptr, "pct", "dlyfb", 0.01, 0.0 },
  { "dlymix", "Delay Mix", "Dly Mix", 0.0, 100.0, 25.0, 0, nullptr, "pct", "dlymix", 0.01, 0.0 },
  { "dlytone", "Delay Tone", "Dly Tone", 0.0, 100.0, 55.0, 0, nullptr, "pct", "dlytone", 0.01, 0.0 },
  { "dlypp", "Ping-Pong", "Ping-Pong", 0.0, 1.0, 1.0, 2, kE0, "enum", "dlypp", 1.0, 0.0 },
  { "revon", "Reverb On", "Reverb On", 0.0, 1.0, 0.0, 2, kE0, "enum", "revon", 1.0, 0.0 },
  { "revsize", "Reverb Size", "Rev Size", 0.0, 100.0, 45.0, 0, nullptr, "pct", "revsize", 0.01, 0.0 },
  { "revdamp", "Reverb Damp", "Rev Damp", 0.0, 100.0, 50.0, 0, nullptr, "pct", "revdamp", 0.01, 0.0 },
  { "revmix", "Reverb Mix", "Rev Mix", 0.0, 100.0, 22.0, 0, nullptr, "pct", "revmix", 0.01, 0.0 },
};

// the older plugin (with the sequencer): its parameter count, and where each of its parameters is now (−1: gone)
constexpr int kJ106LegacyParams = 141;
static const int kJ106LegacyMap[kJ106LegacyParams] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

constexpr int kJ106MeterLen = 576;
constexpr int kJ106Voices = 6, kJ106VtStride = 5, kJ106MVoice = 0, kJ106MVStride = 5;
constexpr int kJ106MeterBuf = 1024, kJ106VtabBuf = 64;
