// Swooshbuckler: a swing you make yourself, then sounds sorted onto two buses and a hits layer, faders that move by themselves, Swell,
// a pass through the room, and a page of rendered variations.
XP.scene('swooshbuckler', function (x) {
  'use strict';
  x.useCanvas();
  var POOL = [['Wind', 'w'], ['Cloth', 'w'], ['Fire', 'w'], ['Thud', 'h'], ['Rope', 'w'], ['Sail', 'w'], ['Clank', 'h'], ['Steam', 'w'], ['Sand', 'w'], ['Snap', 'h']];
  var PERIOD = 3.4;
  var st = { sounds: [], swell: 0, held: false, path: 'Across the front', rendered: 0, picked: -1, rects: [] };
  var cells = [];
  var trail = [], swing = [];
  function S() { return x.step - 1; }   // the first step is the swing; the rest count from 0

  // The swing: a ribbon as wide as the pointer was fast, and under it the shape that swing made.
  function swingAt(p, start) {
    var last = trail[trail.length - 1], now = performance.now();
    if (start) { trail = []; swing = []; last = null; }
    var v = last ? Math.hypot(p.x - last.x, p.y - last.y) / Math.max(8, now - last.at) : 0;
    v = last ? last.v + (Math.min(3.5, v) - last.v) * 0.35 : 0;
    trail.push({ x: p.x, y: p.y, at: now, t: x.t, v: v }); swing.push(v);
  }
  function drawSwing() {
    var g = x.g, i, base = x.h - 54;
    g.font = x.font(11, 'mono', 500); g.textBaseline = 'middle'; g.textAlign = 'center'; g.fillStyle = x.col('a1');
    if (!trail.length) g.fillText('SWING ACROSS HERE, FAST', x.w / 2, (base - 20) / 2);
    g.lineCap = 'round';
    for (i = 1; i < trail.length; i++) {
      var a = trail[i - 1], b = trail[i], age = x.reduced ? 0 : (x.t - b.t) / 2.2;
      if (age > 1) continue;
      g.strokeStyle = x.col(i % 7 < 4 ? 'a2' : 'a1'); g.globalAlpha = (1 - age) * 0.9; g.lineWidth = 2 + b.v * 16;
      g.beginPath(); g.moveTo(a.x, a.y); g.lineTo(b.x, b.y); g.stroke();
    }
    g.globalAlpha = 1;
    g.setLineDash([4, 5]); g.strokeStyle = 'rgba(242,182,61,.45)'; g.lineWidth = 1; g.strokeRect(12.5, base - 14.5, x.w - 25, 56); g.setLineDash([]);
    g.textAlign = 'left'; g.fillStyle = x.col('dim'); g.font = x.font(10, 'mono');
    g.fillText(swing.length > 3 ? 'THE SHAPE OF THAT SWING' : 'ITS SHAPE WILL DRAW HERE', 22, base - 3);
    if (swing.length > 3) {
      var peak = Math.max.apply(null, swing) || 1, mid = base + 20;
      g.beginPath();
      for (i = 0; i < swing.length; i++) g.lineTo(22 + (x.w - 44) * i / (swing.length - 1), mid - swing[i] / peak * 15);
      for (i = swing.length - 1; i >= 0; i--) g.lineTo(22 + (x.w - 44) * i / (swing.length - 1), mid + swing[i] / peak * 15);
      g.closePath(); g.fillStyle = x.col('a2'); g.fill();
    }
  }

  function add(name) {
    var kind = POOL.filter(function (p) { return p[0] === name; })[0][1];
    var onA = st.sounds.filter(function (s) { return s.bus === 'A'; }).length, onB = st.sounds.filter(function (s) { return s.bus === 'B'; }).length;
    st.sounds.push({ name: name, bus: kind === 'h' ? 'H' : (onA <= onB ? 'A' : 'B'), seed: st.sounds.length * 7 + 3, drop: x.t });
  }
  ['Wind', 'Cloth', 'Fire', 'Thud'].forEach(add);
  st.sounds.forEach(function (s) { s.drop = -9; });

  // One whoosh, as numbers: how long, where it peaks, how bright, how far its pitch falls as it passes.
  function variation(seed) {
    var r = XP.rng(seed * 2654435761 + 17);
    return { dur: 1.4 + r() * 1.8, peak: 0.35 + r() * 0.4, lo: 180 + r() * 400, hi: 1400 + r() * 5200, q: 0.7 + r() * 3, fall: 0.06 + r() * 0.2, hit: r() > 0.45, tilt: r() };
  }
  for (var c = 0; c < 100; c++) cells.push(variation(c + 1));
  function shape(v, k) {   // loudness through one whoosh, 0..1
    var up = k < v.peak ? k / v.peak : (1 - k) / (1 - v.peak);
    return Math.pow(XP.clamp(up, 0, 1), k < v.peak ? 2.2 : 1.5 + v.tilt);
  }
  var base = { dur: PERIOD * 0.94, peak: 0.52, lo: 260, hi: 4200, q: 1.4, fall: 0.14, hit: true, tilt: 0.4 };

  function phase() { return x.reduced ? base.peak : (x.since % PERIOD) / base.dur; }
  function setSwell(on) { st.held = on; x.tween(st, 'swell', on ? 1 : 0, on ? 180 : 500); }

  // ---- drawing ----
  // What comes out over one whoosh: each layer's share stacked from the middle outwards (Bus A, then Bus B, then
  // the hits), with the grain of a waveform, and a line where it is playing now.
  function out(k) {
    var g = x.g, left = x.w < 520 ? 12 : 22, top = x.h - 78, h = 68, mid = top + h / 2 + 5, W = x.w - left * 2, cols = Math.floor(W / 3), r = XP.rng(5), i;
    var parts = st.sounds.map(function (s) { var rr = XP.rng(s.seed); return { bus: s.bus, offset: rr() * 0.2 - 0.1, depth: 0.55 + rr() * 0.45 }; });
    var gain = (1 + st.swell * 0.45) / Math.max(1.5, parts.length * 0.42), half = h / 2 - 8;
    g.font = x.font(10, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'alphabetic'; g.fillStyle = x.col('dim');
    g.fillText('OUT, ONE WHOOSH', left, top + 4);
    g.strokeStyle = 'rgba(255,241,214,.14)'; g.lineWidth = 1; g.beginPath(); g.moveTo(left, mid + 0.5); g.lineTo(left + W, mid + 0.5); g.stroke();
    for (i = 0; i < cols; i++) {
      var u = i / (cols - 1), sum = { A: 0, B: 0, H: 0 }, n = 0.4 + 0.6 * r(), xx = left + i * 3, from = 0;
      parts.forEach(function (p) {
        sum[p.bus] += S() === 0 ? 0.5 : p.bus === 'H' ? Math.exp(-Math.pow((u - base.peak) / 0.05, 2)) : shape(base, XP.clamp(u + p.offset, 0, 1)) * p.depth;
      });
      [['A', 'a1'], ['B', 'a2'], ['H', 'a3']].forEach(function (b) {
        var to = Math.min(1, from + sum[b[0]] * gain);
        if (to > from) { g.fillStyle = x.col(b[1]); g.globalAlpha = u > k && S() > 0 ? 0.4 : 0.95; g.fillRect(xx, mid - to * n * half, 2, (to - from) * n * half); g.fillRect(xx, mid + from * n * half, 2, (to - from) * n * half); }
        from = to;
      });
    }
    g.globalAlpha = 1;
    if (S() > 0) { g.fillStyle = x.col('ink'); g.fillRect(left + W * k - 0.75, top + 8, 1.5, h - 6); }
  }
  function lanes() {
    var g = x.g, k = XP.clamp(phase(), 0, 1), names = [['A', 'BUS A'], ['B', 'BUS B'], ['H', 'HITS']];
    var top = 14, laneH = (x.h - 14 - 88) / 3, left = x.w < 520 ? 12 : 22, labelW = x.w < 520 ? 52 : 70;
    names.forEach(function (nm, row) {
      var y = top + row * laneH, mine = st.sounds.filter(function (s) { return s.bus === nm[0]; });
      g.setLineDash([4, 5]); g.strokeStyle = 'rgba(242,182,61,.45)'; g.lineWidth = 1;
      g.strokeRect(left + 0.5, y + 0.5, x.w - left * 2, laneH - 8); g.setLineDash([]);
      g.fillStyle = x.col(row === 2 ? 'a3' : row ? 'a2' : 'a1'); g.font = x.font(11, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'middle';
      g.fillText(nm[1], left + 10, y + (laneH - 8) / 2);
      var slot = Math.min(104, (x.w - left * 2 - labelW - 10) / Math.max(4, mine.length));
      mine.forEach(function (s, i) {
        var r = XP.rng(s.seed), offset = r() * 0.2 - 0.1, depth = 0.55 + r() * 0.45;
        var mykind = nm[0] === 'H';
        var lv = S() === 0 ? 0.5 : mykind ? Math.exp(-Math.pow((k - base.peak) / 0.05, 2)) : shape(base, XP.clamp(k + offset, 0, 1)) * depth;
        lv = XP.clamp(lv * (1 + st.swell * 0.45), 0, 1);
        var cx = left + labelW + 8 + i * slot, h = laneH - 26, fy = y + 9;
        var fall = x.reduced ? 1 : XP.ease((x.t - s.drop) / 0.5);
        g.globalAlpha = fall;
        g.fillStyle = 'rgba(255,241,214,.14)'; g.fillRect(cx + 5, fy, 3, h);
        g.fillStyle = g.strokeStyle = x.col(row === 2 ? 'a3' : row ? 'a2' : 'a1');
        g.fillRect(cx + 5, fy + h * (1 - lv), 3, h * lv);
        g.fillStyle = x.col('ink'); g.fillRect(cx, fy + (h - 7) * (1 - lv) - (1 - fall) * 30, 13, 7);
        if (slot > 50) {
          g.font = x.font(slot > 80 ? 13 : 11, 'body', 500); g.fillStyle = x.col('ink'); g.fillText(s.name, cx + 20, y + (laneH - 8) / 2 - 9);
          // the sound itself, as loud as its fader has it now
          var tw = Math.min(slot - 30, 68), ty = y + (laneH - 8) / 2 + 10, tr = XP.rng(s.seed + 40), q;
          g.fillStyle = x.col(row === 2 ? 'a3' : row ? 'a2' : 'a1'); g.globalAlpha = fall * 0.85;
          for (q = 0; q < tw; q += 2) {
            var body = mykind ? Math.exp(-q / tw * 5) : 0.45 + 0.55 * Math.abs(Math.sin(q * 0.11 + s.seed));
            var th = Math.max(0.5, body * (0.35 + 0.65 * tr()) * (0.2 + 0.8 * lv) * 13);
            g.fillRect(cx + 20 + q, ty - th, 1.2, th * 2);
          }
        }
        g.globalAlpha = 1;
      });
    });
    out(k);
  }
  function pass() {
    var g = x.g, k = XP.clamp(phase(), 0, 1), cx = x.w / 2, cy = (x.h - 70) / 2 + 6, R = Math.min(x.w * 0.42, (x.h - 70) * 0.42);
    // the room from above, with the listener in the middle
    g.strokeStyle = 'rgba(242,182,61,.4)'; g.setLineDash([4, 5]); g.lineWidth = 1;
    g.beginPath(); g.ellipse(cx, cy, R * 1.25, R, 0, 0, Math.PI * 2); g.stroke(); g.setLineDash([]);
    g.fillStyle = x.col('dim'); g.font = x.font(10, 'mono'); g.textAlign = 'center'; g.textBaseline = 'middle';
    g.fillText('FRONT', cx, cy - R - 9); g.fillText('BACK', cx, cy + R + 10);
    g.fillStyle = x.col('ink'); g.beginPath(); g.arc(cx, cy, 9, 0, Math.PI * 2); g.fill();
    g.beginPath(); g.moveTo(cx - 5, cy - 8); g.lineTo(cx, cy - 15); g.lineTo(cx + 5, cy - 8); g.fill();
    function at(u) {
      if (st.path === 'Across the front') return { x: cx + (u * 2 - 1) * R * 1.2, y: cy - R * 0.55, z: 0 };
      if (st.path === 'Past your head') return { x: cx + R * 0.22, y: cy - R * 0.95 + u * R * 1.9, z: 0 };
      return { x: cx + (u * 2 - 1) * R * 0.5, y: cy - R * 0.8 + u * R * 1.6, z: Math.sin(u * Math.PI) };
    }
    g.strokeStyle = 'rgba(63,202,177,.5)'; g.lineWidth = 1.5; g.beginPath();
    for (var u = 0; u <= 1.001; u += 0.05) { var p = at(u); if (u) g.lineTo(p.x, p.y); else g.moveTo(p.x, p.y); }
    g.stroke();
    for (var t = 0; t < 7; t++) {
      var uu = k - t * 0.035; if (uu < 0) break;
      var q = at(uu), lv = shape(base, uu);
      g.globalAlpha = (1 - t / 7) * (0.35 + 0.65 * lv);
      g.fillStyle = x.col('a1'); g.beginPath(); g.arc(q.x, q.y, (7 + lv * 7) * (1 + q.z * 0.9), 0, Math.PI * 2); g.fill();
    }
    g.globalAlpha = 1;
    function bend(u) { return u < base.peak - 0.12 ? base.fall : u > base.peak + 0.12 ? -base.fall : base.fall * (base.peak - u) / 0.12; }
    var rate = bend(k);
    // what reaches the listener: the cycles closer together on the way in, further apart on the way out
    var left = 14, W = x.w - 28, top = x.h - 64, h = 54, mid = top + h / 2 + 4, n = Math.round(W / 1.5), cyc = W / 9, ph = 0, i;
    g.textAlign = 'left'; g.textBaseline = 'alphabetic'; g.fillStyle = x.col('dim'); g.font = x.font(10, 'mono', 500); g.fillText('WHAT REACHES YOU', left, top + 2);
    g.strokeStyle = 'rgba(255,241,214,.14)'; g.lineWidth = 1; g.beginPath(); g.moveTo(left, mid + 0.5); g.lineTo(left + W, mid + 0.5); g.stroke();
    g.beginPath();
    for (i = 0; i <= n; i++) {
      var uw = i / n; ph += Math.PI * 2 * cyc / n * (1 + bend(uw));
      var yw = mid - Math.sin(ph) * (0.12 + 0.88 * shape(base, uw)) * (h / 2 - 6);
      if (i) g.lineTo(left + W * uw, yw); else g.moveTo(left, yw);
    }
    g.strokeStyle = x.col('a2'); g.lineWidth = 1.3; g.lineJoin = 'round'; g.stroke();
    g.fillStyle = x.col('ink'); g.fillRect(left + W * k - 0.75, top + 6, 1.5, h - 4);
    g.textBaseline = 'middle';
    g.textAlign = 'left'; g.fillStyle = x.col('a2'); g.font = x.font(11, 'mono', 500);
    g.fillText('PITCH ' + (rate >= 0 ? '+' : '') + (12 * Math.log(1 + rate) / Math.log(2)).toFixed(1) + ' ST', 14, 20);
    if (st.path === 'Overhead') { g.fillStyle = x.col('dim'); g.fillText('BIGGER = HIGHER UP', 14, 38); }
  }
  function grid() {
    var g = x.g, cols = x.w < 520 ? 10 : 20, rows = 100 / cols, pad = 12, cw = (x.w - pad * 2) / cols, chh = (x.h - pad * 2 - 18) / rows;
    st.rects = [];
    g.font = x.font(11, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = x.col('a1');
    g.fillText(st.rendered ? Math.round(st.rendered) + ' RENDERED' + (st.picked >= 0 ? ' · NO. ' + (st.picked + 1) + ', ' + cells[st.picked].dur.toFixed(1) + ' S' + (cells[st.picked].hit ? ', WITH A HIT' : '') : '') : 'NOTHING RENDERED YET', pad, pad + 4);
    for (var i = 0; i < 100; i++) {
      var cx = pad + (i % cols) * cw, cy = pad + 18 + Math.floor(i / cols) * chh, v = cells[i], done = i < st.rendered;
      st.rects.push([cx, cy, cw, chh]);
      g.strokeStyle = i === st.picked ? x.col('a1') : 'rgba(255,241,214,.14)'; g.lineWidth = i === st.picked ? 2 : 1;
      g.strokeRect(cx + 2.5, cy + 2.5, cw - 5, chh - 5);
      if (!done) continue;
      g.beginPath();
      var w = (cw - 10) * v.dur / 3.2, mid = cy + chh / 2, a = (chh - 12) / 2;
      for (var s = 0; s <= 16; s++) g.lineTo(cx + 5 + w * s / 16, mid - a * shape(v, s / 16));
      for (s = 16; s >= 0; s--) g.lineTo(cx + 5 + w * s / 16, mid + a * shape(v, s / 16));
      g.closePath(); g.fillStyle = i === st.picked ? x.col('a1') : (i % 3 ? x.col('a2') : x.col('a4')); g.globalAlpha = i === st.picked ? 1 : 0.75; g.fill(); g.globalAlpha = 1;
    }
  }

  function held(b) {   // a button that is on while it is held: mouse, finger, space or enter
    function on(e) { if (e.type === 'keydown' && e.key !== ' ' && e.key !== 'Enter') return; if (e.type === 'keydown') e.preventDefault(); if (!st.held) { setSwell(true); b.setAttribute('aria-pressed', 'true'); } }
    function off() { if (st.held) { setSwell(false); b.setAttribute('aria-pressed', 'false'); } }
    b.addEventListener('pointerdown', on); b.addEventListener('keydown', on);
    ['pointerup', 'pointerleave', 'pointercancel', 'keyup', 'blur'].forEach(function (ev) { b.addEventListener(ev, off); });
    b.style.touchAction = 'none';
  }

  return {
    enter: function (step) {
      st.picked = -1; step -= 1;
      if (step < 0) x.drag('none');
      if (st.held) setSwell(false);
      if (step === 0) {
        var left = function () { return POOL.filter(function (p) { return !st.sounds.some(function (s) { return s.name === p[0]; }); }); };
        var fill = function () {
          x.clearControls();
          left().forEach(function (p) { x.button('+ ' + p[0], function () { add(p[0]); fill(); }); });
          x.note(st.sounds.length + ' of 10 sounds in');
        };
        fill();
      } else if (step === 2) {
        var b = x.button('Hold for Swell', function () {}, 'go');
        b.setAttribute('aria-pressed', 'false'); held(b);
      } else if (step === 3) {
        x.choice('Path', ['Across the front', 'Past your head', 'Overhead'], st.path, function (v) { st.path = v; });
      } else if (step === 4) {
        x.button(st.rendered >= 100 ? 'Render 100 more' : 'Render 100', function () {
          for (var i = 0; i < 100; i++) cells[i] = variation(Math.floor(Math.random() * 1e6) + i);
          st.rendered = 0; st.picked = -1; x.tween(st, 'rendered', 100, 1600);
        }, 'go');
      }
    },
    move: function (p, held) { if (held && S() < 0) swingAt(p, false); },
    down: function (p) {
      if (S() < 0) { swingAt(p, true); return; }
      if (S() !== 4 || st.rendered < 100) return;
      for (var i = 0; i < st.rects.length; i++) {
        var r = st.rects[i];
        if (p.x >= r[0] && p.x < r[0] + r[2] && p.y >= r[1] && p.y < r[1] + r[3]) {
          st.picked = i;
        }
      }
    },
    draw: function () {
      x.g.clearRect(0, 0, x.w, x.h);
      if (S() < 0) drawSwing(); else if (S() <= 2) lanes(); else if (S() === 3) pass(); else grid();
    }
  };
});
