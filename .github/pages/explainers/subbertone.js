// Subbertone: an engine you rev, the sub an octave below it, harmonics you draw, Phase Align, Learn, and Weld.
XP.scene('subbertone', function (x) {
  'use strict';
  x.useCanvas();
  var HIST = 160;
  var st = { throttle: 0.3, rpm: 0.3, sub: 1, bars: [], oct2: false, oct3: false, align: 0, aligned: false, learned: 0, grabbed: false, amount: 0.35, shown: 0.35, split: 400 };
  var hist = [];
  for (var i = 0; i < 16; i++) st.bars.push(i === 0 ? 1 : i < 4 ? 0.5 / i : 0);
  for (i = 0; i < HIST; i++) hist.push(0.3);

  function hz(rpm) { return 70 * Math.pow(2, rpm * 1.6); }                    // the engine's pitch
  function fx(f) { var m = x.w < 520 ? 12 : 22; return m + (x.w - m * 2) * Math.log(f / 16) / Math.log(1400 / 16); }
  function label(text, xx, y, colour, align) {
    var g = x.g; g.font = x.font(10, 'mono', 500); g.fillStyle = colour; g.textAlign = align || 'left'; g.textBaseline = 'alphabetic'; g.fillText(text, xx, y);
  }

  // A speaker seen from the front. Its cone moves, and rings come off it, by how much it has to play.
  function speaker(cx, cy, r, amount, name, colour) {
    var g = x.g, beat = x.reduced ? 0.6 : 0.5 + 0.5 * Math.sin(x.t * (r > 26 ? 9 : 16));
    g.strokeStyle = x.col('dim'); g.lineWidth = 1.5;
    if (g.roundRect) { g.beginPath(); g.roundRect(cx - r - 7, cy - r - 7, r * 2 + 14, r * 2 + 14, 5); g.stroke(); } else g.strokeRect(cx - r - 7, cy - r - 7, r * 2 + 14, r * 2 + 14);
    g.beginPath(); g.arc(cx, cy, r, 0, 7); g.stroke();
    g.fillStyle = colour; g.globalAlpha = 0.15 + 0.85 * amount;
    g.beginPath(); g.arc(cx, cy, r * (0.42 + 0.3 * amount * beat), 0, 7); g.fill();
    g.globalAlpha = amount * (1 - beat) * 0.8; g.strokeStyle = colour; g.lineWidth = 2;
    g.beginPath(); g.arc(cx, cy, r + 9 + beat * 9, -0.6, 0.6); g.stroke(); g.beginPath(); g.arc(cx, cy, r + 9 + beat * 9, Math.PI - 0.6, Math.PI + 0.6); g.stroke();
    g.globalAlpha = 1;
    label(name, cx, cy + r + 21, amount > 0.12 ? x.col('ink') : x.col('dim'), 'center');
  }
  function speakers(big, small, cy) {
    var m = x.w < 520 ? 12 : 22;
    speaker(x.w - m - 132, cy, 30, XP.clamp(big, 0, 1), 'BIG SPEAKER', x.col('a2'));
    speaker(x.w - m - 36, cy, 15, XP.clamp(small, 0, 1), 'SMALL ONE', x.col('a3'));
  }

  function engine(dt) {
    var g = x.g, f = hz(st.rpm), k, m = x.w < 520 ? 12 : 22, top = 30, base = Math.round(x.h * 0.4), scopeH = 74;
    // what is in the sound: a bar for each harmonic of the engine, low notes on the left
    g.strokeStyle = x.col('line'); g.lineWidth = 1; g.beginPath(); g.moveTo(m, base + 0.5); g.lineTo(x.w - m, base + 0.5); g.stroke();
    [20, 50, 100, 200, 500, 1000].forEach(function (v) { label(v + '', fx(v), base + 13, x.col('dim'), 'center'); });
    label('HZ', x.w - m, base + 13, x.col('dim'), 'right');
    for (k = 1; k <= 9; k++) {
      var a = (1 / Math.pow(k, 0.8)) * (0.8 + 0.2 * Math.sin(k * 2.1 + (x.reduced ? 0 : x.t * 9)));
      g.fillStyle = x.col('a1'); g.globalAlpha = 0.9; g.fillRect(fx(f * k) - 3, base - a * (base - top - 14), 6, a * (base - top - 14));
    }
    g.globalAlpha = 1;
    label('ENGINE ' + Math.round(f) + ' HZ', fx(f) + 8, top + 4, x.col('a1'));
    if (x.step >= 1 && st.sub > 0.01) {
      g.fillStyle = x.col('a2'); g.fillRect(fx(f / 2) - 4, base - st.sub * (base - top - 14) * 0.92, 8, st.sub * (base - top - 14) * 0.92);
      label('SUB ' + Math.round(f / 2) + ' HZ', fx(f / 2) - 8, top + 22, x.col('a2'), 'right');
    }
    // its pitch over the last few seconds, newest on the right
    var lo = base + 30, hi = x.h - 12 - scopeH - 22;
    function py(r, oct) { return hi - (hi - lo) * XP.clamp((r * 1.6 + 1 - oct) / 2.7, 0, 1); }
    label('PITCH', m, lo - 4, x.col('dim'));
    [[0, x.col('a1'), 2.2, 1], [1, x.col('a2'), 2.2, st.sub]].forEach(function (ln) {
      if (ln[0] && x.step < 1) return;
      g.beginPath();
      for (var n = 0; n < HIST; n++) { var xx = m + (x.w - m * 2) * n / (HIST - 1), yy = py(hist[n], ln[0]); if (n) g.lineTo(xx, yy); else g.moveTo(xx, yy); }
      g.strokeStyle = ln[1]; g.lineWidth = ln[2]; g.globalAlpha = ln[3]; g.lineJoin = 'round'; g.stroke(); g.globalAlpha = 1;
    });
    if (x.step >= 1) speakers(st.sub, 0, top + 34);
    if (x.step >= 1 && st.sub > 0.5) label('ONE OCTAVE BELOW', x.w - m, py(hist[HIST - 1], 1) + 14, x.col('a2'), 'right');
    // the same thing against time: 40 ms of the engine, and of the sub, which turns once for every two turns of the engine
    var st0 = x.h - 10 - scopeH, mid = st0 + scopeH / 2, amp = scopeH / 2 - 4, W = x.w - m * 2, n = Math.round(W / 1.5), i, j;
    label('WAVEFORM, 40 MS', m, st0 - 4, x.col('dim'));
    g.strokeStyle = x.col('line'); g.lineWidth = 1; g.beginPath(); g.moveTo(m, mid + 0.5); g.lineTo(x.w - m, mid + 0.5); g.stroke();
    g.beginPath();
    for (i = 0; i <= n; i++) {
      var ang = i / n * 0.04 * f * Math.PI * 2, y = 0;
      for (j = 1; j <= 9; j++) y += Math.sin(ang * j + j * 1.3) / Math.pow(j, 0.8);
      if (i) g.lineTo(m + W * i / n, mid - y / 3.1 * amp); else g.moveTo(m, mid - y / 3.1 * amp);
    }
    g.strokeStyle = x.col('a1'); g.lineWidth = 1.4; g.lineJoin = 'round'; g.stroke();
    if (x.step >= 1 && st.sub > 0.01) {
      g.beginPath();
      for (i = 0; i <= n; i++) { var ys = Math.sin(i / n * 0.04 * f * Math.PI + 1.3) * st.sub; if (i) g.lineTo(m + W * i / n, mid - ys * amp * 0.9); else g.moveTo(m, mid - ys * amp * 0.9); }
      g.strokeStyle = x.col('a2'); g.lineWidth = 2.6; g.stroke();
    }
    void dt;
  }

  function barBox() { var m = x.w < 520 ? 12 : 22; return { l: m, r: x.w - m, t: x.h > 360 ? 206 : 132, b: x.h - 26 }; }
  function harmonics() {
    var g = x.g, b = barBox(), n, bw = (b.r - b.l) / 16;
    // one cycle of the sub with what has been drawn
    var mid = 62, amp = 34, total = 0.0001, pts = [], u;
    for (u = 0; u <= 1.0001; u += 1 / 160) {
      var a = u * Math.PI * 4 + (x.reduced ? 0 : x.t * 2.4), y = 0;
      for (n = 0; n < 16; n++) y += st.bars[n] * Math.sin(a * (n + 1));
      if (st.oct2) y += 0.8 * Math.sin(a / 2);
      if (st.oct3) y += 0.8 * Math.sin(a / 4);
      pts.push(y); total = Math.max(total, Math.abs(y));
    }
    g.beginPath();
    pts.forEach(function (v, k) { var xx = b.l + (b.r - b.l - 200) * k / 160, yy = mid - v / Math.max(1.2, total) * amp; if (k) g.lineTo(xx, yy); else g.moveTo(xx, yy); });
    g.strokeStyle = x.col('a2'); g.lineWidth = 2; g.lineJoin = 'round'; g.stroke();
    label('THE SUB', b.l, 16, x.col('a2'));
    if (b.t > 180) {
      // what a small speaker makes of it: the low partials are gone, and the harmonics that are left carry the pitch
      var mid2 = 150, amp2 = 30;
      g.strokeStyle = x.col('line'); g.lineWidth = 1; g.beginPath(); g.moveTo(b.l, mid2 + 0.5); g.lineTo(b.r - 200, mid2 + 0.5); g.stroke();
      g.beginPath();
      for (var q = 0; q <= 160; q++) {
        var a2 = q / 160 * Math.PI * 4 + (x.reduced ? 0 : x.t * 2.4), y2 = 0;
        for (n = 2; n < 16; n++) y2 += st.bars[n] * Math.min(1, n / 4) * Math.sin(a2 * (n + 1));
        var xq = b.l + (b.r - b.l - 200) * q / 160, yq = mid2 - y2 / Math.max(1.2, total) * amp;
        if (q) g.lineTo(xq, yq); else g.moveTo(xq, yq);
      }
      g.strokeStyle = x.col('a3'); g.lineWidth = 2; g.lineJoin = 'round'; g.stroke();
      label('THROUGH THE SMALL SPEAKER', b.l, 114, x.col('a3'));
      void amp2;
    }
    var low = st.bars[0] + st.bars[1] * 0.5 + (st.oct2 ? 0.6 : 0) + (st.oct3 ? 0.6 : 0), highs = 0;
    for (n = 2; n < 16; n++) highs += st.bars[n] * Math.min(1, n / 4);
    speakers(low, highs * 0.8, 48);
    label('HARMONICS: DRAG TO DRAW', b.l, b.t - 8, x.col('dim'));
    if (x.w >= 520) { label('EVEN: ON THE ENGINE\'S OWN HARMONICS', b.r - 150, b.t - 8, x.col('a3'), 'right'); label('ODD: BETWEEN THEM', b.r, b.t - 8, x.col('a4'), 'right'); }
    for (n = 0; n < 16; n++) {
      var bx = b.l + n * bw;
      g.fillStyle = 'rgba(166,140,245,.10)'; g.fillRect(bx + 2, b.t, bw - 4, b.b - b.t);
      g.fillStyle = n === 0 ? x.col('a2') : n % 2 ? x.col('a3') : x.col('a4'); g.fillRect(bx + 2, b.b - st.bars[n] * (b.b - b.t), bw - 4, st.bars[n] * (b.b - b.t));
      if (bw > 20 || n % 2 === 0) label(String(n + 1), bx + bw / 2, b.b + 14, x.col('dim'), 'center');
    }
  }
  function drawBar(p) {
    var b = barBox(), n = XP.clamp(Math.floor((p.x - b.l) / ((b.r - b.l) / 16)), 0, 15);
    st.bars[n] = XP.clamp((b.b - p.y) / (b.b - b.t), 0, 1);
    if (st.bars[n] < 0.04) st.bars[n] = 0;
  }

  function phase() {
    var g = x.g, m = x.w < 520 ? 12 : 22, rowH = (x.h - 30) / 3, off = (1 - st.align) * Math.PI * 0.86, rows = [
      ['ALREADY IN THE SOUND', x.col('a1'), function (a) { return Math.sin(a); }],
      ['ADDED', x.col('a2'), function (a) { return Math.sin(a + off); }],
      ['TOGETHER', x.col('ink'), function (a) { return Math.sin(a) + Math.sin(a + off); }]
    ];
    rows.forEach(function (rw, k) {
      var mid = 22 + rowH * k + rowH / 2, amp = rowH / 2 - 16;
      g.strokeStyle = x.col('line'); g.lineWidth = 1; g.beginPath(); g.moveTo(m, mid + 0.5); g.lineTo(x.w - m, mid + 0.5); g.stroke();
      g.beginPath();
      for (var u = 0; u <= 1.0001; u += 1 / 140) {
        var yy = mid - rw[2](u * Math.PI * 7 + (x.reduced ? 0 : x.t * 2)) / 2 * amp;
        if (u) g.lineTo(m + (x.w - m * 2) * u, yy); else g.moveTo(m, yy);
      }
      g.strokeStyle = rw[1]; g.lineWidth = k === 2 ? 3 : 2; g.stroke();
      label(rw[0], m, mid - rowH / 2 + 12, rw[1]);
    });
    var gain = 20 * Math.log(Math.max(0.03, Math.abs(2 * Math.cos(off / 2)))) / Math.LN10;
    label((gain >= 0 ? '+' : '') + gain.toFixed(1) + ' DB AGAINST THE SOUND ALONE', x.w - m, 22 + rowH * 2 + 12, x.col('ink'), 'right');
  }

  function learn() {
    var g = x.g, m = x.w < 520 ? 12 : 22, t = 26, b = x.h - 28, n = 140, k, r = XP.rng(77), last = 0.1;
    function tru(u) { return 0.1 + 0.8 * Math.pow(XP.ease(u * 1.15), 1.2); }                         // the run-up
    function yy(v) { return b - (b - t) * v; }
    function xx(u) { return m + (x.w - m * 2) * u; }
    label('PITCH', m, t - 8, x.col('dim')); label('TIME', m, b + 16, x.col('dim'));
    g.beginPath(); for (k = 0; k <= n; k++) { if (k) g.lineTo(xx(k / n), yy(tru(k / n))); else g.moveTo(xx(0), yy(tru(0))); }
    g.strokeStyle = x.col('a1'); g.lineWidth = 8; g.globalAlpha = 0.22; g.lineCap = 'round'; g.stroke(); g.globalAlpha = 1;
    // followed as it plays: a little late, and thrown now and then
    g.beginPath();
    for (k = 0; k <= n; k++) {
      var u = k / n, want = tru(Math.max(0, u - 0.07)), jump = r() > 0.93 ? (r() > 0.5 ? 0.5 : -0.28) * tru(u) : 0;
      last += (want + jump - last) * 0.5;
      if (k) g.lineTo(xx(u), yy(XP.clamp(last, 0.02, 1))); else g.moveTo(xx(0), yy(last));
    }
    g.strokeStyle = x.col('a2'); g.lineWidth = 1.6; g.globalAlpha = st.learned >= 1 ? 0.4 : 1; g.stroke(); g.globalAlpha = 1;
    if (st.learned > 0) {
      g.beginPath(); for (k = 0; k <= n * st.learned; k++) { if (k) g.lineTo(xx(k / n), yy(tru(k / n))); else g.moveTo(xx(0), yy(tru(0))); }
      g.strokeStyle = x.col('a4'); g.lineWidth = 3; g.stroke();
      if (st.learned < 1) { g.fillStyle = x.col('a4'); g.fillRect(xx(st.learned) - 1, t, 2, b - t); }
    }
    label('THE ENGINE', xx(0.16), yy(tru(0.16)) - 16, x.col('a1'));
    label('FOLLOWED AS IT PLAYS', x.w - m, b - 6, x.col('a2'), 'right');
    if (st.learned >= 1) label('LEARNED', xx(0.72), yy(tru(0.72)) - 14, x.col('a4'), 'right');
  }

  // Weld: the same engine at idle (quiet) and at redline (loud). The saturated part of each bar is the same share
  // of the bar in both, because the clip point follows the level of what goes in.
  function weld() {
    var g = x.g, m = x.w < 520 ? 12 : 22, gap = 18, t = 34, b = x.h - 30, wide = x.w >= 520;
    var panels = [['IDLE, QUIET', 62, 0.5], ['REDLINE, LOUD', 250, 1]];
    st.shown += (st.amount - st.shown) * (x.reduced ? 1 : 0.18);
    panels.forEach(function (pn, k) {
      var l = wide ? m + k * ((x.w - m * 2 + gap) / 2) : m, r = wide ? l + (x.w - m * 2 - gap) / 2 : x.w - m;
      var top = wide ? t : t + k * ((b - t + gap) / 2), bot = wide ? b : top + (b - t - gap) / 2;
      function px(f) { return l + (r - l) * Math.log(f / 30) / Math.log(9000 / 30); }
      g.strokeStyle = x.col('line'); g.lineWidth = 1; g.beginPath(); g.moveTo(l, bot + 0.5); g.lineTo(r, bot + 0.5); g.stroke();
      label(pn[0], l, top - 10, x.col('dim'));
      var sx = px(st.split);
      g.setLineDash([3, 4]); g.strokeStyle = x.col('dim'); g.beginPath(); g.moveTo(sx + 0.5, top); g.lineTo(sx + 0.5, bot); g.stroke(); g.setLineDash([]);
      if (k === 0 || !wide) label('SPLIT', sx + 5, top + 10, x.col('dim'));
      for (var n = 1; n <= 40; n++) {
        var f = pn[1] * n; if (f > 8600) break;
        var own = pn[2] * Math.pow(n, -1.25);                                    // the recording's own harmonic
        var breathe = x.reduced ? 1 : 1 + 0.05 * Math.sin(x.t * 5 + n * 1.7 + k);
        var add = pn[2] * st.shown * 0.62 * Math.pow(n, -0.45) * (1 - Math.exp(-n / 2.5)) * breathe;   // what Weld adds
        var h = (bot - top - 14), xx = px(f), w = Math.max(2, Math.min(7, (r - l) / 70));
        var hOwn = h * Math.min(1, own), hAdd = h * Math.min(1 - Math.min(1, own), add);
        g.fillStyle = x.col('a1'); g.fillRect(xx - w / 2, bot - hOwn, w, hOwn);
        g.fillStyle = f < st.split ? x.col('a3') : x.col('a2'); g.fillRect(xx - w / 2, bot - hOwn - hAdd, w, hAdd);
      }
    });
    label('THE RECORDING', m, b + 18, x.col('a1'));
    label('ADDED BELOW THE SPLIT', m + 118, b + 18, x.col('a3'));
    if (wide) label('ADDED ABOVE IT', m + 290, b + 18, x.col('a2'));
    label('SAME LOUDNESS AT ANY AMOUNT', x.w - m, t - 10, x.col('ink'), 'right');
  }

  return {
    enter: function (step) {
      if (step <= 1) {
        x.slider('Throttle', 0, 1, st.throttle, 0.01, function (v) { st.throttle = v; }, function (v) { return Math.round(hz(v)) + ' Hz'; });
        if (step === 1) { st.sub = 0; x.tween(st, 'sub', 1, 600); x.toggle('Sub', true, function (on) { x.tween(st, 'sub', on ? 1 : 0, 300); }); }
      } else if (step === 2) {
        x.drag('none');
        x.toggle('2 octaves down', st.oct2, function (on) { st.oct2 = on; });
        x.toggle('3 octaves down', st.oct3, function (on) { st.oct3 = on; });
        x.button('Just the sub', function () { for (var n = 0; n < 16; n++) st.bars[n] = n ? 0 : 1; });
      } else if (step === 3) {
        st.align = st.aligned ? 1 : 0;
        x.toggle('Phase Align', st.aligned, function (on) { st.aligned = on; x.tween(st, 'align', on ? 1 : 0, 700); });
      } else if (step === 4) {
        st.learned = 0;
        x.button('Learn', function () { st.learned = 0.001; x.tween(st, 'learned', 1, 1600); }, 'go');
      } else {
        x.slider('Amount', 0, 1, st.amount, 0.01, function (v) { st.amount = v; }, function (v) { return Math.round(v * 100) + '%'; });
        x.slider('Split', 0, 1, Math.log(st.split / 80) / Math.log(3000 / 80), 0.01, function (v) { st.split = 80 * Math.pow(3000 / 80, v); },
          function (v) { var f = 80 * Math.pow(3000 / 80, v); return f < 1000 ? Math.round(f) + ' Hz' : (f / 1000).toFixed(1) + ' kHz'; });
      }
    },
    down: function (p) { if (x.step === 2) { st.grabbed = true; drawBar(p); } },
    move: function (p, held) { if (held && x.step === 2) drawBar(p); },
    draw: function (dt) {
      x.g.clearRect(0, 0, x.w, x.h);
      if (x.step <= 1) {
        // the revs follow the throttle with some weight, and idle with a slight wobble
        var want = st.throttle + (x.reduced ? 0 : 0.012 * Math.sin(x.t * 7));
        st.rpm = x.reduced ? st.throttle : st.rpm + (want - st.rpm) * Math.min(1, (dt || 0.016) * 3.5);
        if (x.reduced) { for (var n = 0; n < HIST; n++) hist[n] = st.throttle; } else { hist.push(st.rpm); hist.shift(); }
        engine(dt);
      } else if (x.step === 2) harmonics(); else if (x.step === 3) phase(); else if (x.step === 4) learn(); else weld();
    }
  };
});
