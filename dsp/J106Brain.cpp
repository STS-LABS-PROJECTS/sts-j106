// STS-J106 — STS LABS by Stereotape Syndicate
// Copyright (C) 2026 STS LABS by Stereotape Syndicate
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Port of the STS-J106 v8ui brain (see J106Brain.h). Names follow ui/src/device.js, line by line.
#include "J106Brain.h"
#include <algorithm>
#include <cmath>
#include <cstring>

static int jsRound(double x) { return (int) std::floor(x + 0.5); }   // Math.round

J106Brain::J106Brain(J106Gen& e) : mE(e)
{
  for (int i = 0; i < kNumParams; i++) { mVals[i] = kJ106Params[i].init; mGen[i] = kJ106Params[i].gen ? mE.paramIndex(kJ106Params[i].gen) : -1; }
  gBend = mE.paramIndex("bend"); gWheel = mE.paramIndex("wheel"); gUdet = mE.paramIndex("udet"); gUgain = mE.paramIndex("ugain");
  mE.bind("meter", mMeter, kJ106MeterBuf); mE.bind("vtab", mVtab, kJ106VtabBuf);
  std::memset(mPhys, 0, sizeof mPhys);
}

void J106Brain::reset(double fs)
{
  mE.reset(fs);
  std::memset(mMeter, 0, sizeof mMeter); std::memset(mVtab, 0, sizeof mVtab);
  for (int i = 0; i < kJ106Voices; i++) { mV[i] = Voice(); mVtab[i * kJ106VtStride] = 60; }
  mClock = 0; mNKeys = 0; std::memset(mPhys, 0, sizeof mPhys);
  for (int i = 0; i < kNumParams; i++) forward(i);
  brainReset();
}

void J106Brain::forward(int idx) { const J106ParamSpec& p = kJ106Params[idx]; if (mGen[idx] >= 0) mE.setIndex(mGen[idx], mVals[idx] * p.scale + p.off); }
void J106Brain::setParam(int idx, double v)
{
  if (idx < 0 || idx >= kNumParams) return;
  const double was = mVals[idx]; mVals[idx] = v; forward(idx);
  if (was != v) changed(idx);
}
// ui/src/device.js changed()
void J106Brain::changed(int k)
{
  if (k == kVmode) brainReset();
  else if (k == kHold) holdChanged();
  else if (k == kUdet) mode();
}

// ---- ui/src/device.js ------------------------------------------------------------------------------------------
int J106Brain::vmode() const { return jsRound(mVals[kVmode]); }
bool J106Brain::active(int v) const { return mMeter[kJ106MVoice + v * kJ106MVStride] > 0.00001; }
void J106Brain::put(int v, bool attack)
{
  const Voice& x = mV[v]; double* r = mVtab + v * kJ106VtStride;
  r[0] = x.note < 0 ? 60 : x.note; r[1] = x.vel; r[2] = x.gate; r[4] = 0;
  if (attack) r[3] = (double) ((int) r[3] + 1);
}
void J106Brain::start(int v, int note, double vel) { mV[v].note = note; mV[v].vel = vel; mV[v].gate = 1; mV[v].at = ++mClock; put(v, true); }
void J106Brain::stop(int v) { if (mV[v].gate) { mV[v].gate = 0; mV[v].off = ++mClock; put(v, false); } }
void J106Brain::mode() { const bool u = vmode() == 3; setGen(gUdet, u ? mVals[kUdet] / 100 : 0); setGen(gUgain, u ? std::pow((double) kJ106Voices, -0.3) : 1); }
const J106Brain::Key* J106Brain::lowest() const { const Key* k = &mKeys[0]; for (int j = 1; j < mNKeys; j++) if (mKeys[j].n < k->n) k = &mKeys[j]; return k; }
// SOLO / UNISON: k the key to sound (null: release); strike = a new attack
void J106Brain::mono(const Key* k, bool strike)
{
  const int n = vmode() == 3 ? kJ106Voices : 1;
  for (int j = 0; j < n; j++) { if (!k) stop(j); else if (!strike && mV[j].gate) { mV[j].note = k->n; put(j, false); } else start(j, k->n, k->v); }
}
int J106Brain::oldestHeld() const { int v = 0; for (int j = 1; j < kJ106Voices; j++) if (mV[j].at < mV[v].at) v = j; return v; }
void J106Brain::poly1(int n, double vel)
{
  int v = -1, j;
  for (j = 0; j < kJ106Voices && v < 0; j++) if (mV[j].note == n && (mV[j].gate || active(j))) v = j;   // the same key again
  if (v < 0) { for (j = 0; j < kJ106Voices; j++) if (!mV[j].gate && (v < 0 || mV[j].off < mV[v].off)) v = j; }   // the voice let go the longest ago
  if (v < 0) v = oldestHeld();
  start(v, n, vel);
}
void J106Brain::poly2(int n, double vel)
{
  int v = -1;
  for (int j = 0; j < kJ106Voices && v < 0; j++) if (!mV[j].gate) v = j;   // the first free voice in order, ringing or not
  if (v < 0) v = oldestHeld();
  start(v, n, vel);
}
void J106Brain::polyOff(int n) { for (int j = 0; j < kJ106Voices; j++) if (mV[j].gate && mV[j].note == n) stop(j); }
void J106Brain::removeKey(int n) { int w = 0; for (int i = 0; i < mNKeys; i++) if (mKeys[i].n != n) mKeys[w++] = mKeys[i]; mNKeys = w; }
void J106Brain::down(int n, double vel)
{
  const int m = vmode();
  removeKey(n); if (mNKeys < 128) mKeys[mNKeys++] = Key { n, vel };
  if (m == 0) poly1(n, vel); else if (m == 1) poly2(n, vel); else mono(&mKeys[mNKeys - 1], true);
}
void J106Brain::up(int n)
{
  const int m = vmode(); int sounding = -1;
  for (int j = 0; j < kJ106Voices; j++) if (mV[j].gate) { sounding = mV[j].note; break; }
  removeKey(n);
  if (m < 2) polyOff(n);
  else if (!mNKeys) mono(nullptr, false);
  else if (sounding == n) mono(lowest(), true);   // the sounding key let go: the lowest key still held strikes
}
void J106Brain::keyOn(int n, double vel) { mode(); mPhys[n] = true; down(n, vel); }
void J106Brain::keyOff(int n) { if (!mPhys[n]) return; mPhys[n] = false; if (mVals[kHold] > 0.5) return; up(n); }
void J106Brain::holdChanged()
{
  if (mVals[kHold] > 0.5) return;
  Key copy[128]; const int n = mNKeys; std::memcpy(copy, mKeys, sizeof(Key) * n);
  for (int i = 0; i < n; i++) if (!mPhys[copy[i].n]) up(copy[i].n);
}
void J106Brain::brainReset() { allOff(); mode(); }
void J106Brain::allOff() { mNKeys = 0; std::memset(mPhys, 0, sizeof mPhys); for (int j = 0; j < kJ106Voices; j++) stop(j); }

// ---- the keys (ui/src/device.js) ---------------------------------------------------------------------------------
void J106Brain::midinote(int n, int v)
{
  if (n < 0 || n > 127) return;
  if (v > 0) keyOn(n, v / 127.0); else keyOff(n);
}
void J106Brain::bend(double c) { setGen(gBend, std::max(-1.0, std::min(1.0, c))); }
void J106Brain::cc(int n, int v)
{
  if (n == 1) setGen(gWheel, v / 127.0);
  else if ((n == 123 || n == 120) && v == 0) allOff();
}
void J106Brain::allNotesOff() { allOff(); }

