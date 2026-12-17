// STS-J106 — STS LABS by Stereotape Syndicate
// Copyright (C) 2026 STS LABS by Stereotape Syndicate
// SPDX-License-Identifier: GPL-3.0-or-later
//
// STS-J106 plugin face, v3 — the J106's own part of the line's plugin layer (ui/src/sts-pro.js): its colours (brick on
// the screen), its Quick Controls, the engine's own numbers for what the screen draws (the DCO's pulse, saw, sub and noise
// and their mix, the high-pass, the ladder, the envelopes with their straight attack, the cutoff ENV 1 reaches), the
// modulation as cables, the overlays that follow the touch, and its hooks. The pages are ui/src/j106-v3.js.
// ui/build.mjs appends this file after the device's code (ui/src/device.js) and sts-pro.js, before the kit.
var V3P = { name: 'J106', screen: '#ec7452', deep: '#a8442c', light: '#f9dcc6', dim: '#a85e48', led: '#f0603a', dimAcid: '#94503f', light2: '#f9dcc6' };
var V3PAGES = [['SOUND', 0], ['MOD', 2], ['PLAY', 3]], PAGES = V3PAGES;

var QC_DEFAULT = ['cut', 'res', 'fenv', 'e1r', 'vol'], QC = QC_DEFAULT.slice();
var QC_CHOICES = ['range', 'pwm', 'lv_pul', 'lv_saw', 'lv_sub', 'lv_nz', 'hpf', 'cut', 'res', 'fenv', 'flfo', 'kbd', 'velf', 'e1a', 'e1d', 'e1s', 'e1r', 'e2a', 'e2d', 'e2s', 'e2r', 'tone', 'vela', 'lf_rt', 'lf_dl', 'dco_lfo', 'cond', 'glide', 'udet', 'spread', 'chlvl', 'vol', 'tune'];
var QC_NAMES = { range: 'DCO range', pwm: 'Pulse width', lv_pul: 'Pulse level', lv_saw: 'Saw level', lv_sub: 'Sub level', lv_nz: 'Noise level', hpf: 'High-pass', cut: 'Cutoff', res: 'Resonance', fenv: 'Filter env amount', flfo: 'Filter LFO',
  kbd: 'Keyboard follow', velf: 'Velocity › filter', e1a: 'ENV 1 attack', e1d: 'ENV 1 decay', e1s: 'ENV 1 sustain', e1r: 'ENV 1 release', e2a: 'ENV 2 attack', e2d: 'ENV 2 decay', e2s: 'ENV 2 sustain', e2r: 'ENV 2 release',
  tone: 'Tone', vela: 'Velocity › amp', lf_rt: 'LFO rate', lf_dl: 'LFO delay', dco_lfo: 'DCO LFO', cond: 'Condition', glide: 'Portamento', udet: 'Unison detune', spread: 'Spread', chlvl: 'Chorus level', vol: 'Volume', tune: 'Tune' };
var QC_GROUPS = [['DCO', ['range', 'pwm', 'lv_pul', 'lv_saw', 'lv_sub', 'lv_nz']], ['Filter', ['hpf', 'cut', 'res', 'fenv', 'flfo', 'kbd', 'velf']], ['Envelopes', ['e1a', 'e1d', 'e1s', 'e1r', 'e2a', 'e2d', 'e2s', 'e2r']],
  ['Mod', ['lf_rt', 'lf_dl', 'dco_lfo', 'tone', 'vela']], ['Play', ['cond', 'glide', 'udet', 'spread', 'chlvl', 'tune', 'vol']]];
var V3QCLAB = { range: 'RANGE', pwm: 'WIDTH', lv_pul: 'PULSE', lv_saw: 'SAW', lv_sub: 'SUB', lv_nz: 'NOISE', hpf: 'HPF', cut: 'CUTOFF', res: 'RESONANCE', fenv: 'ENV AMOUNT', flfo: 'VCF LFO', kbd: 'KEYBOARD', velf: 'VEL › VCF',
  e1a: 'E1 ATTACK', e1d: 'E1 DECAY', e1s: 'E1 SUSTAIN', e1r: 'E1 RELEASE', e2a: 'E2 ATTACK', e2d: 'E2 DECAY', e2s: 'E2 SUSTAIN', e2r: 'E2 RELEASE', tone: 'TONE', vela: 'VEL › VCA', lf_rt: 'LFO RATE', lf_dl: 'LFO DELAY',
  dco_lfo: 'DCO LFO', cond: 'CONDITION', glide: 'PORTA', udet: 'DETUNE', spread: 'SPREAD', chlvl: 'CHORUS', vol: 'VOLUME', tune: 'TUNE' };
function infoOf(k) { return INFO[k] || ''; }

/** the effective value the engine plays now, in the parameter's units (the cyan arc): the lead voice's cutoff */
function modNow(k) {
  if (k !== 'cut') return null;
  var lv = leadVoice(); if (lv < 0) return null;
  return eng.v[lv].fco / 10.2 * 100;   // octaves over 16 Hz; CUTOFF is 10.2 octaves over 16 Hz
}

// ---- the engine's numbers, for drawing only ------------------------------------------------------------
/** an envelope (1, 2): a straight attack to the top, decay and release −60 dB at the knob's time */
function j6times(n) { var p = 'e' + n; return { a: 0.0006 * Math.pow(6500, vals[p + 'a'] / 100), d: 0.004 * Math.pow(3500, vals[p + 'd'] / 100), s: vals[p + 's'] / 100, r: 0.004 * Math.pow(3500, vals[p + 'r'] / 100) }; }
function j6env(n, t) { var e = j6times(n); if (t < e.a) return t / e.a; return e.s + (1 - e.s) * Math.exp(-6.9 * (t - e.a) / e.d); }
function j6lin(u) { return u; }
function j6envG(n, x, w, Y) { var e = j6times(n); return v3adsrGeom(e, x, w, Y, j6lin, v3expFall); }
function j6rgo() { var r = Math.round(vals.range); return r === 0 ? -12 : r === 1 ? 0 : 12; }
/** the cutoff (Hz) for a note and ENV 1's level: CUTOFF + ENV × 10 octaves (either way) + the keyboard's follow (either way) */
function j6cutAt(note, env) { var o = shown.cut / 100 * 10.2 + shown.fenv / 100 * 10 * env + shown.kbd / 100 * (note + j6rgo() - 60) / 12; return Math.min(16 * Math.pow(2, Math.max(0, Math.min(11.3, o))), 21000); }
function j6hpHz() { var hv = shown.hpf / 100; return 10 + 1400 * hv * hv; }
/** the high-pass into the ladder: [re, im] at f */
function j6resp(f, fc) {
  var res = shown.res / 100, k = 4.25 * Math.pow(res, 1.4) * (1 - 0.06 * Math.min(1, fc / 14000)), x = f / fc, ar = 1 - x * x, ai = 2 * x, br = ar * ar - ai * ai + k, bi = 2 * ar * ai, d = br * br + bi * bi, g0 = 1 + 0.15 * k;
  var hr = g0 * br / d, hi = -g0 * bi / d;
  if (shown.hpf > 0.5) { var y = f / j6hpHz(), dr = 1 + y * y, pr = (y * y) / dr, pi = y / dr, nr = hr * pr - hi * pi, ni = hr * pi + hi * pr; hr = nr; hi = ni; }
  return [hr, hi];
}
function j6db(f, fc) { var h = j6resp(f, fc); return 10 * Math.log(h[0] * h[0] + h[1] * h[1] + 1e-12) / Math.LN10; }
/** the pulse is high for the last part of the cycle (its width from the knob, the LFO at its middle, or ENV 1 at its top) */
function j6wd() { var pw = shown.pwm / 100, s = Math.round(vals.pwm_src), q = s === 0 ? pw : s === 1 ? pw * 0.5 : pw; return 0.5 - 0.46 * Math.max(0, Math.min(1, q)); }
/** the DCO's sources over two of its cycles (the sub is a square an octave down: up the first cycle, down the second) */
function j6src(p, t, i) {
  var wd = j6wd(), gpu = Math.pow(shown.lv_pul / 100, 2), gsa = Math.pow(shown.lv_saw / 100, 2), gsu = Math.pow(shown.lv_sub / 100, 2) * 1.15, gnz = Math.pow(shown.lv_nz / 100, 2) * 1.6;
  return (gpu * (p < 1 - wd ? -1 : 1) + gsa * (2 * p - 1) + gsu * (t < 1 ? 1 : -1) + gnz * 2.2 * v3noiseAt(i) * 0.6) * 0.3;
}
function j6mix(note) {
  note = Math.round(note);
  var key = [note, vals.range, shown.pwm, vals.pwm_src, shown.lv_pul, shown.lv_saw, shown.lv_sub, shown.lv_nz].map(function (v) { return Math.round(v * 20); }).join(',');
  return v3spec('dco', key, 440 * Math.pow(2, (note + j6rgo() - 69) / 12), function (t, i) { return j6src(t % 1, t, i); });
}
function j6note() { var lv = leadVoice(); return lv >= 0 ? eng.v[lv].pitch : 60; }
function j6leadFc() { var lv = leadVoice(); return lv >= 0 ? 16 * Math.pow(2, eng.v[lv].fco) : null; }
function j6sounding(v) { return eng.v[v].env > 0.003; }
function j6srcName() {
  var l = [['lv_pul', 'PULSE'], ['lv_saw', 'SAW'], ['lv_sub', 'SUB'], ['lv_nz', 'NOISE']].filter(function (q) { return vals[q[0]] > 0.5; }).map(function (q) { return q[1]; });
  return l.length ? l.join(' + ') : 'SILENT';
}

// ---- the modulation: three sources, four destinations ---------------------------------------------------------------------------
var J6DST = ['DCO', 'PW', 'VCF', 'VCA'];
function j6route(si, di) {
  if (di === 0) return si === 0 ? { amt: vals.dco_lfo / 100, on: vals.dco_lfo > 0.4 } : null;
  if (di === 1) { if (si === 2) return null; var s = Math.round(vals.pwm_src); return { amt: vals.pwm / 100, on: si === 0 ? s === 1 : s === 2 }; }
  if (di === 2) { if (si === 0) return { amt: vals.flfo / 100, on: vals.flfo > 0.4 }; if (si === 1) return { amt: Math.abs(vals.fenv) / 100, on: Math.abs(vals.fenv) > 0.4 }; return null; }
  if (si === 0) return null; return { amt: 1, on: Math.round(vals.vcam) === si - 1 };
}
function j6ensure(k, v) { if (Math.abs(vals[k]) < 0.5) setVal(k, v); }
function j6link(si, di) {
  if (di === 0) { j6ensure('dco_lfo', 20); return null; }
  if (di === 1) { setVal('pwm_src', si === 0 ? 1 : 2); j6ensure('pwm', 40); return null; }
  if (di === 2) { j6ensure(si === 0 ? 'flfo' : 'fenv', 30); return null; }
  setVal('vcam', si - 1); return null;
}
function j6cut(si, di) {
  if (di === 0) { setVal('dco_lfo', 0); return; }
  if (di === 1) { setVal('pwm_src', 0); return; }
  if (di === 2) { setVal(si === 0 ? 'flfo' : 'fenv', 0); return; }
  setVal('vcam', 2);   // the VCA follows the gate
}
function j6why(si) { return si === 0 ? 'reaches the DCO, the pulse width and the VCF' : si === 1 ? 'reaches the pulse width, the VCF and the VCA' : 'reaches the VCA'; }
function j6cablesCfg() {
  var lv = eng.active > 0 ? Math.max(-1, Math.min(1, eng.lfo * eng.lamt)) : null;
  return { src: [['LFO', fmt('lf_rt', vals.lf_rt), lv], ['ENV 1', '', null], ['ENV 2', '', null]], dst: J6DST, route: j6route, link: j6link, cut: j6cut, why: j6why };
}

// ---- the overlays that follow the touch -----------------------------------------------------------------------------------------
function v3ProductTouchKind(k) {
  if (/^(cut|res|fenv|kbd|hpf|velf)$/.test(k)) return 'filter';
  if (/^e1[adsr]$/.test(k)) return 'env1'; if (/^e2[adsr]$/.test(k)) return 'env2';
  if (/^(pwm|lv_pul|lv_saw|lv_sub|lv_nz)$/.test(k)) return 'osc';
  return 'readout';
}
function v3ProductTouch(tc, H) {
  var k = tc.key, kind = tc.kind, note = j6note(), i;
  if (kind === 'filter') {
    v3ftouch(H, j6db, j6cutAt(note, 0), Math.abs(vals.fenv) > 0.5 ? j6cutAt(note, 1) : null, j6leadFc(), 'FILTER',
      [['cut', 'CUT', fmt('cut', vals.cut)], ['res', 'RES', fmt('res', vals.res)], ['fenv', 'ENV', fmt('fenv', vals.fenv)], ['kbd', 'KBD', fmt('kbd', vals.kbd)], ['hpf', 'HPF', fmt('hpf', vals.hpf)], ['velf', 'VEL', fmt('velf', vals.velf)]]);
    return true;
  }
  if (kind === 'env1' || kind === 'env2') {
    var n = +kind.slice(3), st = k.charAt(2), x = H.x0 + 70, w = H.w0 - 140, y = H.y0 + 68, h = 108, Y = function (l) { return y + h - (h - 6) * l - 3; }, G = j6envG(n, x, w, Y), p = 'e' + n, lv = leadVoice();
    v3envTouch(H, G, st, v3adsrLab(G, st, Y, x), lv >= 0 && Math.round(vals.vcam) === n - 1 ? eng.v[lv].env : null, 'ENV ' + n, [[p + 'a', 'A', fmt(p + 'a', vals[p + 'a'])], [p + 'd', 'D', fmt(p + 'd', vals[p + 'd'])], [p + 's', 'S', fmt(p + 's', vals[p + 's'])], [p + 'r', 'R', fmt(p + 'r', vals[p + 'r'])]]);
    return true;
  }
  if (kind === 'osc') {
    var S = j6mix(note), wv = S.wave, ow = [], ox = H.x0 + 120, ow0 = H.w0 - 240, oy = H.y0 + 66, oh = 112;
    hline(ox, ox + ow0, oy + oh / 2, V3C.amber, 0.2);
    for (i = 0; i < V3N; i++) ow.push([ox + ow0 * i / (V3N - 1), oy + oh / 2 - (oh / 2 - 6) * wv[i] / Math.max(0.15, S.peak)]);
    v3path(ow); glowOn(V3C.amber, 6, 0.8); rgba(V3C.amber, 1); g.set_line_width(2.2); g.set_line_join('round'); g.stroke(); glowOff();
    H.head('DCO');
    H.legend([['pwm', 'PW', fmt('pwm', vals.pwm)], ['lv_pul', 'PULSE', fmt('lv_pul', vals.lv_pul)], ['lv_saw', 'SAW', fmt('lv_saw', vals.lv_saw)], ['lv_sub', 'SUB', fmt('lv_sub', vals.lv_sub)], ['lv_nz', 'NOISE', fmt('lv_nz', vals.lv_nz)]]);
    return true;
  }
  return false;
}

// ---- the J106's hooks into the line's plugin layer (ui/src/sts-pro.js) ----------------------------------------------------------
function productPage() { if (page === 0) v3Page(j6SoundScreen, j6SoundDeck); else if (page === 2) v3Page(j6ModScreen, j6ModDeck); else v3Page(j6PlayScreen, j6PlayDeck); }
function productPanelOpen() { return false; }
function productClick(r, x, y, cmd, sh) {
  if (r.kind === 'fscr') return v3fscrClick(x, y, r, 'cut', 'res');
  if (r.kind === 'mnode' || r.kind === 'mcable') return v3cableClick(r, x, y);
  return false;
}
function productDrag(x, y, but, cmd, sh) {
  if (drag.id === 'fscr') return v3fscrDrag(x, y, but, sh);
  if (drag.id === 'mlink') return v3cableDrag(x, y, but);
  return false;
}
function productTip(id) {
  if (id.indexOf('bt:') === 0) return [{ 0: 'SOUND', 2: 'MOD', 3: 'PLAY' }[+id.slice(3)], { 0: 'The DCO, the mixer, the filter, the envelopes and the VCA', 2: 'The LFO and the modulation: drag a source onto a destination on the screen', 3: 'The voices, the pitch, the output and the effects' }[+id.slice(3)]];
  if (id === 'fscr') return ['Filter', 'Drag sideways for CUTOFF, up or down for RESONANCE (Shift: finer)'];
  var ct = v3cableTip(id); if (ct !== undefined) return ct;
  return undefined;
}
