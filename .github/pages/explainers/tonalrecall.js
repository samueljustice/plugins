// Tonal Recall: the music's notes, an effect whose pitch sits between them, the shift that lands it on one,
// and the stamped clip, the same length with its hits where they were.
XP.scene('tonalrecall', function (x) {
  'use strict';
  x.useCanvas();
  var NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
  var TUNE = 0.14, MUSIC = [2 + TUNE, 5 + TUNE, 9 + TUNE];   // D, F and A, in a recording that sits 14 cents sharp
  var LO = -0.5, HI = 11.5;
  var st = { heard: 0, pitch: 6.45, pts: [0, 0, 0], matched: 0, stamped: 0, grab: -1, flat: 0 };

  function effect(u) { return st.pitch - 0.7 * u * u; }            // the sting droops a little through its tail
  function curve(u) {                                              // the shift, through three points
    var p = st.pts;
    return u < 0.5 ? XP.lerp(p[0], p[1], XP.ease(u * 2)) : XP.lerp(p[1], p[2], XP.ease(u * 2 - 2 + 1));
  }
  function nearest(s) { var best = MUSIC[0]; MUSIC.forEach(function (m) { if (Math.abs(m - s) < Math.abs(best - s)) best = m; }); return best; }
  function name(s) {
    var n = Math.round(s), cents = Math.round((s - n) * 100);
    return NAMES[((n % 12) + 12) % 12] + (cents ? ' ' + (cents > 0 ? '+' : '') + cents + ' CENTS' : '');
  }
  // One fixed shift puts the effect's start on the nearest strong note and leaves its own movement alone. Bend,
  // turned towards flatten, takes that movement out so it holds the note.
  function match() {
    var shift = nearest(effect(0)) - effect(0);
    [0, 0.5, 1].forEach(function (u, i) { x.tween(st.pts, i, shift + st.flat * (effect(0) - effect(u)), 500); });
    st.matched = 1;
  }
  function box() { var m = x.w < 520 ? 10 : 20; return { l: m + 32, r: x.w - m, t: 14, b: x.h - (x.step >= 2 ? 128 : 30) - (x.step === 1 || x.step === 2 ? 64 : 0) }; }
  function py(b, s) { return b.b - (b.b - b.t) * (s - LO) / (HI - LO); }
  function strip(b) { return { t: b.b + 46 + 64, b: x.h - 12 }; }
  function sy(sb, v) { return (sb.t + sb.b) / 2 - XP.clamp(v / 3, -1, 1) * (sb.b - sb.t) / 2; }

  function clip(top, h, colour, fill, label) {
    var g = x.g, b = box(), mid = top + h / 2, n = Math.round((b.r - b.l) / 3), i;
    g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(b.l + 0.5, top + 0.5, b.r - b.l, h);
    g.fillStyle = colour; g.globalAlpha = fill < 1 ? 0.25 : 1;
    for (var pass = 0; pass < (fill < 1 ? 2 : 1); pass++) {
      g.beginPath();
      var upto = pass ? Math.round(n * fill) : n;
      if (pass) g.globalAlpha = 1;
      for (i = 0; i <= upto; i++) g.lineTo(b.l + (b.r - b.l) * i / n, mid - amp(i / n) * (h / 2 - 5));
      for (i = upto; i >= 0; i--) g.lineTo(b.l + (b.r - b.l) * i / n, mid + amp(i / n) * (h / 2 - 5));
      g.closePath(); g.fill();
    }
    g.globalAlpha = 1;
    g.fillStyle = x.col('dim'); g.font = x.font(10, 'mono'); g.textAlign = 'left'; g.textBaseline = 'bottom';
    g.fillText(label, b.l, top - 4);
  }
  var HITS = [0.06, 0.34, 0.58];
  function amp(u) {
    var a = 0;
    HITS.forEach(function (h, i) { if (u >= h) a = Math.max(a, Math.exp(-(u - h) * (i === 2 ? 5 : 11)) * (0.75 + 0.25 * Math.abs(Math.sin(u * 190 + i)))); });
    return a;
  }

  function draw() {
    var g = x.g, b = box(), i, u;
    g.clearRect(0, 0, x.w, x.h);
    if (x.step === 3) {
      var h = (x.h - 96) / 2, bb = box();
      clip(30, h, x.col('a2'), 1, 'THE EFFECT');
      clip(30 + h + 38, h, x.col('a1'), st.stamped, 'STAMPED: THE SAME LENGTH');
      g.strokeStyle = x.col('ink'); g.setLineDash([3, 4]); g.lineWidth = 1;
      HITS.forEach(function (hh) { var hx = Math.round(bb.l + (bb.r - bb.l) * hh) + 0.5; g.beginPath(); g.moveTo(hx, 22); g.lineTo(hx, 30 + h * 2 + 44); g.stroke(); });
      g.setLineDash([]);
      return;
    }
    // the lanes: one for each semitone, the music's notes lit
    var laneH = (b.b - b.t) / 12;
    g.font = x.font(10, 'mono'); g.textBaseline = 'middle';
    for (i = 0; i < 12; i++) {
      var y = py(b, i), lit = MUSIC.some(function (mm) { return Math.round(mm) === i; }), ty = py(b, i + TUNE);
      g.fillStyle = i % 2 ? 'rgba(69,211,197,.035)' : 'rgba(69,211,197,.07)';
      g.fillRect(b.l, y - laneH / 2, b.r - b.l, laneH - 1);
      var black = NAMES[i].length > 1;
      g.fillStyle = lit && st.heard > 0 ? x.col('a1') : black ? '#05090a' : x.col('ink');
      g.fillRect(b.l - 30, y - laneH / 2, black ? 19 : 28, laneH - 1);
      g.fillStyle = lit && st.heard > 0 ? '#04201d' : black ? x.col('dim') : '#0a1315'; g.textAlign = 'left'; g.font = x.font(8, 'mono', 700);
      if (laneH > 11) g.fillText(NAMES[i], b.l - 28, y + 0.5);
      g.font = x.font(10, 'mono');
      if (lit && st.heard > 0) {
        var w = (b.r - b.l) * st.heard;
        g.fillStyle = 'rgba(69,211,197,.5)'; g.fillRect(b.l, ty - laneH / 2 + 2, w, laneH - 5);
        g.fillStyle = x.col('a1');
        for (var k = 0; k < w; k += 5) g.fillRect(b.l + k, ty - 1 + 2 * Math.sin(k * 0.08 + i + (x.reduced ? 0 : x.t * 2)), 3, 2);
      }
    }
    if (x.step === 0 && st.heard > 0 && st.heard < 1) { g.fillStyle = x.col('ink'); g.fillRect(b.l + (b.r - b.l) * st.heard - 1, b.t, 2, b.b - b.t); }
    g.textAlign = 'left'; g.fillStyle = x.col('a1'); g.textBaseline = 'alphabetic';
    if (x.step === 0 || x.w >= 520) g.fillText(st.heard >= 1 ? 'MUSIC: D  F  A, 14 CENTS SHARP' : st.heard > 0 ? 'LISTENING' : 'NO MUSIC YET', b.l, b.b + 16);

    if (x.step >= 1) {
      var shifted = x.step >= 2, on = true, x0 = b.l + (b.r - b.l) * 0.12, x1 = b.l + (b.r - b.l) * 0.88;
      // the effect as it was
      g.beginPath();
      var clash = shifted ? 0 : XP.clamp(Math.abs(effect(0) - nearest(effect(0))) * 2, 0, 1);       // off the music's notes, it shakes
      for (u = 0; u <= 1.001; u += 0.02) { var ex = XP.lerp(x0, x1, u), ey = py(b, effect(u)) + clash * 3 * Math.sin(u * 90 + (x.reduced ? 0 : x.t * 30)); if (u) g.lineTo(ex, ey); else g.moveTo(ex, ey); }
      g.strokeStyle = x.col('a2'); g.lineWidth = shifted ? 1.5 : 4; g.globalAlpha = shifted ? 0.45 : 1; g.lineCap = 'round';
      if (shifted) g.setLineDash([4, 5]);
      g.stroke(); g.setLineDash([]); g.globalAlpha = 1;
      if (shifted) {
        g.beginPath();
        for (u = 0; u <= 1.001; u += 0.02) {
          var v = effect(u) + curve(u);
          if (Math.abs(v - nearest(v)) > 0.12) on = false;
          if (u) g.lineTo(XP.lerp(x0, x1, u), py(b, v)); else g.moveTo(x0, py(b, v));
        }
        g.strokeStyle = on ? x.col('ink') : x.col('a2'); g.lineWidth = 4; g.stroke();
      } else {
        g.fillStyle = x.col('a2'); g.beginPath(); g.arc(x0, py(b, effect(0)), 7, 0, Math.PI * 2); g.fill();
      }
      var where = effect(0) + (shifted ? curve(0) : 0), near = nearest(where), off = where - near;
      g.textAlign = 'right'; g.fillStyle = Math.abs(off) < 0.06 ? x.col('ink') : x.col('a2');
      g.fillText('EFFECT: ' + name(where) + (Math.abs(off) < 0.06 ? ', ON THE MUSIC\'S ' + NAMES[Math.round(near)] : ', ' + Math.abs(off).toFixed(1) + ' ST ' + (off > 0 ? 'ABOVE ' : 'BELOW ') + 'ITS ' + NAMES[Math.round(near)]), b.r, b.b + 16);
    }
    if (x.step === 1 || x.step === 2) {
      // the effect played with the music's nearest note: off the note the two beat, and the level pumps; on it, it holds
      var top = b.b + 26, hh = 40, mid = top + hh / 2, sx0 = b.l + (b.r - b.l) * 0.12, sx1 = b.l + (b.r - b.l) * 0.88, n = Math.round((sx1 - sx0) / 2), dphi = x.reduced ? 0 : x.t * 5, env = [], worst = 0, j;
      for (j = 0; j <= n; j++) {
        var uu = j / n, vv = effect(uu) + (x.step === 2 ? curve(uu) : 0), dd = vv - nearest(vv);
        dphi += Math.PI * 2 * 170 * (Math.pow(2, dd / 12) - 1) / n; worst = Math.max(worst, Math.abs(dd));
        env.push(Math.abs(Math.cos(dphi / 2)) * (0.45 + 0.55 * Math.exp(-uu * 1.6)));
      }
      g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(b.l + 0.5, top + 0.5, b.r - b.l, hh);
      g.beginPath();
      for (j = 0; j <= n; j++) g.lineTo(XP.lerp(sx0, sx1, j / n), mid - env[j] * (hh / 2 - 4));
      for (j = n; j >= 0; j--) g.lineTo(XP.lerp(sx0, sx1, j / n), mid + env[j] * (hh / 2 - 4));
      g.closePath(); g.fillStyle = worst < 0.12 ? x.col('ink') : x.col('a2'); g.globalAlpha = 0.3; g.fill(); g.globalAlpha = 1;
      g.beginPath();
      for (j = 0; j <= n; j++) { var yy = mid - env[j] * (hh / 2 - 4) * Math.sin(j * 1.9); if (j) g.lineTo(XP.lerp(sx0, sx1, j / n), yy); else g.moveTo(sx0, yy); }
      g.strokeStyle = worst < 0.12 ? x.col('ink') : x.col('a2'); g.lineWidth = 1; g.stroke();
      g.font = x.font(9, 'mono', 500); g.textBaseline = 'alphabetic'; g.textAlign = 'left'; g.fillStyle = x.col('dim');
      g.fillText(x.w < 520 ? 'MIX' : 'EFFECT + MUSIC', b.l + 5, top + 11);
      g.textAlign = 'right'; g.fillStyle = worst < 0.12 ? x.col('ink') : x.col('a2'); g.fillText(worst < 0.12 ? 'STEADY' : 'BEATING', b.r - 5, top + 11);
      g.font = x.font(10, 'mono');
    }
    if (x.step === 2) {
      var sb = strip(b), xs = [0.12, 0.5, 0.88];
      g.fillStyle = x.col('dim'); g.textAlign = 'left'; g.fillText('SHIFT ' + (st.pts[0] >= 0 ? '+' : '') + st.pts[0].toFixed(2) + ' ST AT THE START', b.l, sb.t - 4);
      g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(b.l + 0.5, sb.t + 0.5, b.r - b.l, sb.b - sb.t);
      g.strokeStyle = 'rgba(112,144,143,.5)'; g.beginPath(); g.moveTo(b.l, sy(sb, 0) + 0.5); g.lineTo(b.r, sy(sb, 0) + 0.5); g.stroke();
      g.beginPath();
      for (u = 0; u <= 1.001; u += 0.02) { var cx = b.l + (b.r - b.l) * XP.lerp(0.12, 0.88, u), cy = sy(sb, curve(u)); if (u) g.lineTo(cx, cy); else g.moveTo(cx, cy); }
      g.strokeStyle = x.col('a2'); g.lineWidth = 2; g.stroke();
      xs.forEach(function (f, n) {
        g.fillStyle = st.grab === n ? x.col('ink') : x.col('a2');
        g.fillRect(b.l + (b.r - b.l) * f - 6, sy(sb, st.pts[n]) - 6, 12, 12);
      });
    }
  }

  function point(p) {
    var b = box(), sb = strip(b), best = -1, d = 40;
    [0.12, 0.5, 0.88].forEach(function (f, n) { var dx = Math.abs(p.x - (b.l + (b.r - b.l) * f)); if (dx < d && p.y > sb.t - 24) { d = dx; best = n; } });
    return best;
  }
  return {
    enter: function (step) {
      if (step === 0) {
        x.button('Play the music', function () { st.heard = 0.001; x.tween(st, 'heard', 1, 1500); }, 'go');
      } else {
        st.heard = 1;
        if (step === 1) { x.drag('none'); x.note('Drag the orange line up and down'); }
        if (step === 2) {
          x.drag('none');
          x.button('Match', match, 'go');
          x.button('No shift', function () { st.matched = 0; [0, 1, 2].forEach(function (i) { x.tween(st.pts, i, 0, 300); }); });
          x.slider('Bend', 0, 100, st.flat * 100, 1, function (v) { st.flat = v / 100; if (st.matched) match(); }, function (v) { return v < 3 ? 'as is' : 'flatten ' + Math.round(v) + '%'; });
          if (!st.matched) st.pts = [0, 0, 0];
        }
        if (step === 3) {
          st.stamped = 0;
          x.button('Stamp', function () { st.stamped = 0; x.tween(st, 'stamped', 1, 1200); }, 'go');
        }
      }
    },
    down: function (p) {
      if (x.step === 1) this.move(p, true);
      if (x.step === 2) { st.grab = point(p); this.move(p, true); }
    },
    move: function (p, held) {
      if (!held) return;
      var b = box();
      if (x.step === 1) { st.pitch = XP.clamp(LO + (b.b - p.y) / (b.b - b.t) * (HI - LO), 1, 11); st.matched = 0; }
      if (x.step === 2 && st.grab >= 0) { var sb = strip(b); st.pts[st.grab] = XP.clamp(((sb.t + sb.b) / 2 - p.y) / ((sb.b - sb.t) / 2) * 3, -3, 3); }
    },
    up: function () { st.grab = -1; },
    draw: draw
  };
});
