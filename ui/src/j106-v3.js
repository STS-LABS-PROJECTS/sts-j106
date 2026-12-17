// STS-J106 — STS LABS by Stereotape Syndicate
// Copyright (C) 2026 STS LABS by Stereotape Syndicate
// SPDX-License-Identifier: GPL-3.0-or-later
//
// STS-J106 plugin face, v3 — the pages on the line's kit (ui/src/sts-v3-kit.js, sts-v3-synth.js):
//   SOUND — the DCO's mix through the filter as a phosphor surface: each slice is the wave at the cutoff ENV 1 gives that
//           far into the note (front: the key goes down), the slice the lead voice is at lit cyan; beside it the
//           filter's response with the high-pass, which you drag
//   MOD   — the LFO, ENV 1 and ENV 2 as cables to the DCO, the pulse width, the VCF and the VCA (the VCA's cable is its
//           mode: ENV 1, ENV 2, or none for the gate); drag a source onto a destination, click a cable to cut it
//   PLAY  — the six voices as scopes at their own cutoff; voices, pitch, output and the effects (the chorus's two taps
//           as the engine moves them) on the deck
// The region ids and kinds are the device's (k: knobs, sw: switches, seg rows). Names start j6 / v3.

// ---- SOUND -------------------------------------------------------------------------------------------------------------------------
function j6SoundScreen() {
  var x = V3X, y = V3Y, w = V3W, note = j6note(), S = j6mix(note), j, v;
  v3ScreenHead('DCO ' + spec.range.e[Math.round(vals.range)], j6srcName() + (vals.lv_pul > 0.5 ? ' · WIDTH ' + fmt('pwm', vals.pwm) + ' ' + spec.pwm_src.e[Math.round(vals.pwm_src)].toUpperCase() : '') + ' · VCA ' + spec.vcam.e[Math.round(vals.vcam)].toUpperCase());
  var on = []; for (v = 0; v < Q.VOICES; v++) if (j6sounding(v)) on.push(eng.v[v]);
  if (V3A.headA > 0.01) {
    g.save(); if (g.set_alpha) g.set_alpha(V3A.headA);
    text('CUTOFF', x + w - 22, y + 30, F3B, 11, V3C.amber, 0.6, 1, 1.4);
    v3big(hz(cutHz(shown.cut)).toUpperCase(), x + w - 22, y + 66, 32, V3C.amber, 1);
    text('RES ' + fmt('res', vals.res) + (vals.hpf > 0.5 ? ' · HPF ' + hz(j6hpHz()).toUpperCase() : ''), x + w - 22, y + 88, F3NM, 13, V3C.amber, 0.75, 1, 0);
    if (on.length) {
      text('VOICES', x + w - 22, y + 118, F3B, 11, V3C.cyan, 0.7, 1, 1.4);
      glowOn(V3C.cyan, 2.8, 0.8); text(on.slice(0, 4).map(function (e) { return noteName(e.pitch); }).join(' · ') + (on.length > 4 ? ' …' : ''), x + w - 22, y + 136, F3NM, 14, V3C.cyan, 1, 1, 0); glowOff(); dirty = true;
    }
    g.restore();
  }
  g.save(); if (g.set_alpha) g.set_alpha(1 - 0.92 * V3A.dim);
  var n = 16, e = j6times(1), T = Math.max(0.25, Math.min(6, e.a + e.d * 0.9)), fcs = [], sl = [];
  for (j = 0; j < n; j++) { var t = T * j / (n - 1); if (j === 0 && e.a < T / (n - 1)) t = e.a; fcs.push(j6cutAt(note, j6env(1, t))); }
  fcs.forEach(function (fc) { sl.push(v3thru(S, function (f) { return j6resp(f, fc); })); });
  var lead = j6leadFc();
  v3surface(sl, lead ? v3nearest(fcs, lead) : -1, 1 / Math.max(0.15, S.peak), T);
  v3fgraph(x + 668, y + 66, 206, 112, j6db, j6cutAt(note, 0), Math.abs(vals.fenv) > 0.5 ? j6cutAt(note, 1) : null, lead, { drag: true });
  g.restore();
}
function j6SoundDeck() {
  var T0 = V3TOP, note = j6note(), lv = leadVoice(), i;
  // DCO: the range, and the mix over two cycles as the DCO makes it (before the filter)
  v3title(24, 300, T0 + 12, 'DCO');
  v3seg('sw:range', 'range', 24, T0 + 34, 276, 30, spec.range.e, 4, { noLed: true });
  var S = j6mix(note), lx = 24, ly = T0 + 80, lw = 276, lh = 112, pts = [];
  v3lcd(lx, ly, lw, lh); hline(lx + 8, lx + lw - 8, ly + lh / 2, V3C.amber, 0.18);
  for (i = 0; i < V3N; i++) pts.push([lx + 12 + (lw - 24) * i / (V3N - 1), ly + lh / 2 - (lh / 2 - 12) * S.wave[i] / Math.max(0.15, S.peak)]);
  v3path(pts); glowOn(V3C.amber, 2.8, 0.85); rgba(V3C.amber, 1); g.set_line_width(1.6); g.set_line_join('round'); g.stroke(); glowOff();

  // MIXER: the four sources' levels
  v3title(340, 620, T0 + 12, 'MIXER');
  [['lv_pul', 'PULSE'], ['lv_saw', 'SAW'], ['lv_sub', 'SUB'], ['lv_nz', 'NOISE']].forEach(function (q, j) { v3knob(q[0], 340 + 70 * (j + 0.5), T0 + 110, 22, q[1], T0 + 160); });

  // HPF
  v3title(660, 760, T0 + 12, 'HPF');
  v3knob('hpf', 710, T0 + 110, 26, 'CUTOFF', T0 + 160);

  // FILTER: the ladder; the response in the small display, where the lead voice is cyan
  v3title(800, 974, T0 + 12, 'FILTER'); v3lcd(986, T0 - 2, 90, 26);
  v3fgraph(990, T0 + 1, 82, 20, j6db, j6cutAt(note, 0), null, j6leadFc(), { small: true });
  v3knob('cut', 850, T0 + 96, 30, 'CUTOFF', T0 + 152); v3knob('res', 950, T0 + 66, 17, 'RESONANCE', T0 + 98); v3knob('fenv', 1036, T0 + 66, 17, 'ENV 1', T0 + 98);
  v3knob('kbd', 950, T0 + 158, 15, 'KEYBOARD', T0 + 188); v3knob('velf', 1036, T0 + 158, 15, 'VELOCITY', T0 + 188);
  // the envelopes and the VCA (its mode: which envelope shapes it, or the gate)
  var EY = V3EY, cw = 400;
  [[1, 24, 'ENV 1', 'FILTER · PW'], [2, 448, 'ENV 2', '']].forEach(function (c) {
    var n = c[0], x = c[1], p = 'e' + n, kw = cw / 4, amp = Math.round(vals.vcam) === n - 1;
    v3title(x, x + cw, EY + 6, c[2], (c[3] ? c[3] : '') + (amp ? (c[3] ? ' · ' : '') + 'VCA' : ''));
    v3lcd(x, EY + 20, cw, 62); var ex = x + 12, ew = cw - 24, ey = EY + 27, eh = 48, Y = function (l) { return ey + eh - (eh - 4) * l - 2; };
    v3envLcd(j6envG(n, ex, ew, Y), ex, ey, ew, eh, amp && lv >= 0 ? eng.v[lv].env : null);
    [[p + 'a', 'ATTACK'], [p + 'd', 'DECAY'], [p + 's', 'SUSTAIN'], [p + 'r', 'RELEASE']].forEach(function (q, j) { v3knob(q[0], x + kw * (j + 0.5), EY + 114, 16, q[1], EY + 148); });
  });
  v3title(872, 1076, EY + 6, 'VCA');
  v3seg('sw:vcam', 'vcam', 872, EY + 20, 204, 32, ['ENV 1', 'ENV 2', 'GATE'], 4);
  v3knob('tone', 924, EY + 114, 16, 'TONE', EY + 148); v3knob('vela', 1024, EY + 114, 16, 'VELOCITY', EY + 148);
}

// ---- MOD ---------------------------------------------------------------------------------------------------------------------------
function j6ModScreen() {
  var x = V3X, y = V3Y, w = V3W, C = j6cablesCfg(), nr = 0;
  for (var si = 0; si < 3; si++) for (var di = 0; di < 4; di++) { var q = j6route(si, di); if (q && q.on) nr++; }
  v3ScreenHead(nr ? nr + (nr > 1 ? ' ROUTES' : ' ROUTE') : 'NO ROUTES', 'LFO TRIANGLE' + (vals.lf_dl > 0.5 ? ' · DELAY ' + fmt('lf_dl', vals.lf_dl).toUpperCase() : '') + (vals.lf_kt > 0.5 ? ' · KEY TRIGGER' : ''));
  if (V3A.headA > 0.01) {
    g.save(); if (g.set_alpha) g.set_alpha(V3A.headA);
    text('LFO', x + w - 22, y + 30, F3B, 11, V3C.amber, 0.6, 1, 1.4);
    v3big(fmt('lf_rt', vals.lf_rt).toUpperCase(), x + w - 22, y + 62, 26, V3C.amber, 1);
    if (eng.active > 0 && vals.lf_dl > 0.5) { text('FADE IN ' + Math.round(clamp01(eng.lamt) * 100) + '%', x + w - 22, y + 84, F3NM, 12, V3C.cyan, 0.85, 1, 0); dirty = true; }
    g.restore();
  }
  v3cables(C);
}
function j6ModDeck() {
  var T0 = V3TOP, lfo = eng.active > 0 ? Math.max(-1, Math.min(1, eng.lfo)) : null, la = eng.active > 0 ? clamp01(eng.lamt) : 1;
  // LFO: the triangle over two cycles (its height the delay's fade-in), where it is now; rate, delay, key trigger
  v3title(24, 540, T0 + 12, 'LFO', 'TRIANGLE');
  var lx = 24, lw = 240, ly = T0 + 34, lh = 160, mid = ly + lh / 2, pts = [];
  v3lcd(lx, ly, lw, lh); hline(lx + 8, lx + lw - 8, mid, V3C.amber, 0.18);
  var full = []; for (var k = 0; k <= 160; k++) { var p = (k / 160 * 2) % 1, tri = 1 - 4 * Math.abs(p - 0.5); full.push([lx + 12 + (lw - 34) * k / 160, mid - (lh / 2 - 16) * tri]); pts.push([lx + 12 + (lw - 34) * k / 160, mid - (lh / 2 - 16) * la * tri]); }
  if (la < 0.99) { v3path(full); rgba(V3C.amber, 0.3); g.set_line_width(1.2); g.stroke(); }   // the whole shape; bright: how far the delay has let it in
  v3path(pts); glowOn(V3C.amber, 2.8, 0.85); rgba(V3C.amber, 1); g.set_line_width(1.6); g.set_line_join('round'); g.stroke(); glowOff();
  if (lfo !== null) { v3circle(lx + lw - 12, mid - (lh / 2 - 16) * lfo * la, 4); glowOn(V3C.cyan, 4, 0.9); rgba(V3C.cyan, 1); g.fill(); glowOff(); dirty = true; }
  v3knob('lf_rt', 330, T0 + 104, 28, 'RATE', T0 + 158); v3knob('lf_dl', 450, T0 + 104, 22, 'DELAY', T0 + 158);
  v3tog('lf_kt', 290, T0 + 184, 230, 28, 'KEY TRIGGER');

  // the LFO's depth on the DCO and the filter
  v3title(580, 1076, T0 + 12, 'LFO DEPTH');
  v3knob('dco_lfo', 700, T0 + 112, 30, 'DCO', T0 + 168); v3knob('flfo', 950, T0 + 112, 30, 'VCF', T0 + 168);
  // the pulse width (by hand, by the LFO, by ENV 1) and the bender
  var EY = V3EY;
  v3title(24, 540, EY + 6, 'PULSE WIDTH');
  v3seg('sw:pwm_src', 'pwm_src', 24, EY + 20, 516, 32, ['MANUAL', 'LFO', 'ENV 1'], 4);
  v3knob('pwm', 282, EY + 104, 24, 'WIDTH', EY + 148);

  v3title(580, 1076, EY + 6, 'BENDER');
  v3knob('bendv', 700, EY + 92, 28, 'PITCH', EY + 148); v3knob('bendf', 950, EY + 92, 28, 'VCF', EY + 148);
}

// ---- PLAY --------------------------------------------------------------------------------------------------------------------------
var J6MODES = ['POLY 1', 'POLY 2', 'SOLO', 'UNISON'];
function j6PlayScreen() {
  var x = V3X, y = V3Y, w = V3W, md = Math.round(vals.vmode), act = 0, v;
  for (v = 0; v < Q.VOICES; v++) if (j6sounding(v)) act++;
  v3ScreenHead(J6MODES[md], (vals.hold > 0.5 ? 'HOLD · ' : '') + 'PORTA ' + fmt('glide', vals.glide).toUpperCase() + ' · CONDITION ' + fmt('cond', vals.cond));
  if (V3A.headA > 0.01) { glowOn(act ? V3C.cyan : V3C.amber, 3, 0.8); text(act + ' / 6', x + w - 104, y + 36, F3N, 20, act ? V3C.cyan : V3C.amber, V3A.headA, 1, 0); glowOff(); text('SOUNDING', x + w - 22, y + 35, F3B, 11, act ? V3C.cyan : V3C.amber, 0.6 * V3A.headA, 1, 1.2); }
  var gx = x + 22, gy = y + 52, gw = w - 44, gh = 186, cols = 3, gap = 12, cw = (gw - gap * 2) / cols, ch = (gh - gap) / 2, ord = [];
  for (v = 0; v < Q.VOICES; v++) if (j6sounding(v)) ord.push(v); for (v = 0; v < Q.VOICES; v++) if (ord.indexOf(v) < 0) ord.push(v);
  for (var i = 0; i < Q.VOICES; i++) {
    var vv = ord[i], e = eng.v[vv], on = j6sounding(vv), S = j6mix(on ? e.pitch : 48), fc = on ? 16 * Math.pow(2, e.fco) : j6cutAt(48, 0);
    var ys = v3thru(S, function (f) { return j6resp(f, fc); });
    v3scope(gx + (i % cols) * (cw + gap), gy + Math.floor(i / cols) * (ch + gap), cw, ch, ys, 1 / Math.max(0.15, S.peak), { on: on, label: 'VOICE ' + (vv + 1), note: noteName(e.pitch), level: e.env, fc: hz(fc).toUpperCase() });
  }
}
function j6PlayDeck() {
  var T0 = V3TOP, md = Math.round(vals.vmode);
  // VOICES: the mode, HOLD, unison's detune, CONDITION (the voices' own small differences), which voices are sounding
  v3title(24, 500, T0 + 12, 'VOICES');
  v3seg('sw:vmode', 'vmode', 24, T0 + 34, 352, 30, J6MODES, 4);
  v3tog('hold', 384, T0 + 34, 116, 30, 'HOLD');
  for (var v = 0; v < 6; v++) {
    var lx = 300 + v * 34, ly = T0 + 108, s = j6sounding(v), lv0 = clamp01(eng.v[v].env * 1.6);
    v3circle(lx, ly, 5); rgba(V3C.ledOff, 1); g.fill();
    if (s) { glowOn(V3C.ledOn, 3 + 6 * lv0, 0.9); v3circle(lx, ly, 5); rgba(V3C.ledOn, 0.35 + 0.65 * lv0); g.fill(); glowOff(); dirty = true; }
    text('' + (v + 1), lx, ly + 22, F3N, 12, V3C.dim, 1, 0.5, 0);
  }
  v3knob('udet', 74, T0 + 150, 22, 'DETUNE', T0 + 192, { dim: md !== 3 }); v3knob('cond', 180, T0 + 150, 22, 'CONDITION', T0 + 192);

  // PITCH: portamento, tune
  v3title(540, 780, T0 + 12, 'PITCH');
  v3knob('glide', 610, T0 + 112, 30, 'PORTA', T0 + 168); v3knob('tune', 720, T0 + 112, 19, 'TUNE', T0 + 168);

  // OUTPUT
  v3title(820, 1076, T0 + 12, 'OUTPUT');
  v3knob('vol', 890, T0 + 112, 30, 'VOLUME', T0 + 168); v3knob('spread', 1010, T0 + 112, 19, 'SPREAD', T0 + 168);
  // the effects: the chorus (its two taps, as the engine moves them), the delay, the reverb
  var EY = V3EY;
  var cm = Math.round(vals.cho), cx0 = 24, cw0 = 316;
  v3title(cx0, cx0 + cw0, EY + 6, 'CHORUS');
  v3seg('sw:cho', 'cho', cx0, EY + 20, cw0, 32, ['OFF', 'I', 'II', 'I + II'], 4, { noLed: true });
  var dx0 = cx0 + 96, dw0 = cw0 - 96, dy0 = EY + 66, dh0 = 92;
  v3lcd(dx0, dy0, dw0, dh0);
  var tap = function (ms, row, col) { var tx = dx0 + 12 + (dw0 - 24) * clamp01((ms - 1) / 6), ty = dy0 + 26 + row * 40; hline(dx0 + 12, dx0 + dw0 - 12, ty, V3C.amber, 0.15); v3circle(tx, ty, 4); glowOn(col, 4, 0.9); rgba(col, 1); g.fill(); glowOff(); };
  if (cm) { tap(eng.cha || 3, 0, V3C.amber); tap(eng.chb || 3, 1, V3C.cream); if (eng.active > 0) dirty = true; }
  else text('OFF', dx0 + dw0 / 2, dy0 + dh0 / 2 + 5, F3B, 12, V3C.amber, 0.5, 0.5, 1.4);
  v3knob('chlvl', cx0 + 40, EY + 114, 16, 'LEVEL', EY + 148, { dim: !cm });

  var dx = 380, dw = 360, don = vals.dlyon > 0.5;
  v3title(dx, dx + dw, EY + 6, 'DELAY');
  v3tog('dlyon', dx, EY + 20, 70, 32, 'ON'); v3stepper('dlt', 'dlydiv', dx + 78, EY + 20, 130, 32, spec.dlydiv.e, spec.dlydiv.e); v3tog('dlypp', dx + 216, EY + 20, dw - 216, 32, 'PING-PONG');
  [['dlyfb', 'FEEDBACK'], ['dlymix', 'MIX'], ['dlytone', 'TONE']].forEach(function (q, j) { v3knob(q[0], dx + dw / 3 * (j + 0.5), EY + 114, 16, q[1], EY + 148, { dim: !don }); });

  var rx = 780, rw = 296, ron = vals.revon > 0.5;
  v3title(rx, rx + rw, EY + 6, 'REVERB');
  v3tog('revon', rx, EY + 20, 70, 32, 'ON');
  [['revsize', 'SIZE'], ['revdamp', 'DAMP'], ['revmix', 'MIX']].forEach(function (q, j) { v3knob(q[0], rx + rw / 3 * (j + 0.5), EY + 114, 16, q[1], EY + 148, { dim: !ron }); });
}
