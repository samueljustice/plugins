// Swooshbuckler: sounds sorted onto two buses and a hits layer, faders that move by themselves, Swell,
// a pass through the room, and a page of rendered variations.
XP.scene('swooshbuckler', function (x) {
  'use strict';
  x.useCanvas();
  var POOL = [['Wind', 'w'], ['Cloth', 'w'], ['Fire', 'w'], ['Thud', 'h'], ['Rope', 'w'], ['Sail', 'w'], ['Clank', 'h'], ['Steam', 'w'], ['Sand', 'w'], ['Snap', 'h']];
  var PERIOD = 3.4;
  var st = { sounds: [], swell: 0, held: false, path: 'Across the front', rendered: 0, picked: -1, rects: [] };
  var cells = [];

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

  // ---- sound ----
  var chain = null, timer = null, nextAt = 0, cycleAt = 0;
  function build(ctx) {
    if (chain) return chain;
    var lp = ctx.createBiquadFilter(), g = ctx.createGain(), pan = ctx.createStereoPanner ? ctx.createStereoPanner() : ctx.createGain();
    lp.type = 'lowpass'; lp.frequency.value = 3200; g.gain.value = 0.8;
    pan.connect(lp); lp.connect(g); g.connect(x.out);
    return (chain = { in: pan, lp: lp, g: g, pan: pan });
  }
  function whoosh(ctx, when, v, path) {
    var ch = build(ctx), src = ctx.createBufferSource(), bp = ctx.createBiquadFilter(), g = ctx.createGain(), n = 48, curve = new Float32Array(n), i;
    src.buffer = x.noise(); src.loop = true;
    bp.type = 'bandpass'; bp.Q.value = v.q;
    for (i = 0; i < n; i++) curve[i] = shape(v, i / (n - 1)) * 0.9;
    curve[0] = curve[n - 1] = 0;
    g.gain.setValueAtTime(0, when); g.gain.setValueCurveAtTime(curve, when, v.dur);
    var peakAt = when + v.dur * v.peak;
    bp.frequency.setValueAtTime(v.lo, when);
    bp.frequency.exponentialRampToValueAtTime(v.hi, peakAt);
    bp.frequency.exponentialRampToValueAtTime(v.lo * 0.8, when + v.dur);
    // the pass: the pitch sits high on the way in and falls as it goes by
    src.playbackRate.setValueAtTime(1 + v.fall, when);
    src.playbackRate.setValueAtTime(1 + v.fall, peakAt - v.dur * 0.12);
    src.playbackRate.linearRampToValueAtTime(1 - v.fall, peakAt + v.dur * 0.12);
    src.connect(bp); bp.connect(g); g.connect(ch.in);
    src.start(when, Math.random() * 2); src.stop(when + v.dur + 0.05);
    if (ch.pan.pan) {
      ch.pan.pan.cancelScheduledValues(when);
      if (path === 'Across the front') { ch.pan.pan.setValueAtTime(-0.9, when); ch.pan.pan.linearRampToValueAtTime(0.9, when + v.dur); }
      else ch.pan.pan.setValueAtTime(0, when);
    }
    if (path === 'Past your head') {
      ch.lp.frequency.setValueAtTime(6000, when); ch.lp.frequency.setValueAtTime(6000, peakAt);
      ch.lp.frequency.exponentialRampToValueAtTime(900, when + v.dur);
    }
    if (v.hit && st.sounds.some(function (s) { return s.bus === 'H'; })) {
      var o = ctx.createOscillator(), og = ctx.createGain();
      o.frequency.setValueAtTime(150, peakAt); o.frequency.exponentialRampToValueAtTime(42, peakAt + 0.22);
      og.gain.setValueAtTime(0, when); og.gain.setValueAtTime(0.9, peakAt); og.gain.exponentialRampToValueAtTime(0.001, peakAt + 0.4);
      o.connect(og); og.connect(ch.g); o.start(peakAt); o.stop(peakAt + 0.45);
    }
  }
  function looping() { return x.step >= 1 && x.step <= 3; }
  function schedule() {
    var ctx = x.ctx; if (!ctx || !looping()) return;
    while (nextAt < ctx.currentTime + 0.25) {
      if (nextAt < ctx.currentTime) nextAt = ctx.currentTime + 0.06;
      cycleAt = nextAt;
      whoosh(ctx, nextAt, base, x.step === 3 ? st.path : '');
      nextAt += PERIOD;
    }
  }
  function phase() {
    var ctx = x.ctx;
    if (ctx && looping() && cycleAt) return XP.clamp((ctx.currentTime - cycleAt) / base.dur, 0, 1);
    return x.reduced ? base.peak : (x.since % PERIOD) / base.dur;
  }
  function setSwell(on) {
    st.held = on;
    x.tween(st, 'swell', on ? 1 : 0, on ? 180 : 500);
    var ctx = x.ctx;
    if (ctx && chain) {
      chain.g.gain.setTargetAtTime(on ? 1.7 : 0.8, ctx.currentTime, on ? 0.06 : 0.2);
      chain.lp.frequency.setTargetAtTime(on ? 9000 : 3200, ctx.currentTime, on ? 0.06 : 0.2);
    }
  }

  // ---- drawing ----
  function sea(level) {
    var g = x.g, y0 = x.h - 26, i;
    for (var layer = 0; layer < 2; layer++) {
      g.beginPath(); g.moveTo(0, x.h);
      for (i = 0; i <= x.w; i += 8) g.lineTo(i, y0 + layer * 9 - (4 + level * 16) * Math.sin(i * 0.018 + x.t * (1.1 + layer * 0.5) + layer * 2) * Math.sin(i * 0.006 + layer));
      g.lineTo(x.w, x.h); g.closePath();
      g.fillStyle = layer ? 'rgba(63,202,177,.28)' : 'rgba(63,202,177,.14)'; g.fill();
    }
  }
  function lanes() {
    var g = x.g, k = XP.clamp(phase(), 0, 1), names = [['A', 'BUS A'], ['B', 'BUS B'], ['H', 'HITS']];
    var top = 16, laneH = (x.h - 62) / 3, left = x.w < 520 ? 12 : 22, labelW = x.w < 520 ? 52 : 70;
    var level = x.step === 0 ? 0 : shape(base, k) * (1 + st.swell * 0.5);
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
        var lv = x.step === 0 ? 0.5 : mykind ? Math.exp(-Math.pow((k - base.peak) / 0.05, 2)) : shape(base, XP.clamp(k + offset, 0, 1)) * depth;
        lv = XP.clamp(lv * (1 + st.swell * 0.45), 0, 1);
        var cx = left + labelW + 8 + i * slot, h = laneH - 26, fy = y + 9;
        var fall = x.reduced ? 1 : XP.ease((x.t - s.drop) / 0.5);
        g.globalAlpha = fall;
        g.fillStyle = 'rgba(255,241,214,.14)'; g.fillRect(cx + 5, fy, 3, h);
        g.fillStyle = g.strokeStyle = x.col(row === 2 ? 'a3' : row ? 'a2' : 'a1');
        g.fillRect(cx + 5, fy + h * (1 - lv), 3, h * lv);
        g.fillStyle = x.col('ink'); g.fillRect(cx, fy + (h - 7) * (1 - lv) - (1 - fall) * 30, 13, 7);
        if (slot > 50) { g.font = x.font(slot > 80 ? 13 : 11, 'body', 500); g.fillStyle = x.col('ink'); g.fillText(s.name, cx + 20, y + (laneH - 8) / 2); }
        g.globalAlpha = 1;
      });
    });
    sea(level);
  }
  function pass() {
    var g = x.g, k = XP.clamp(phase(), 0, 1), cx = x.w / 2, cy = x.h / 2 + 6, R = Math.min(x.w * 0.42, x.h * 0.42);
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
    var rate = k < base.peak - 0.12 ? base.fall : k > base.peak + 0.12 ? -base.fall : base.fall * (base.peak - k) / 0.12;
    g.textAlign = 'left'; g.fillStyle = x.col('a2'); g.font = x.font(11, 'mono', 500);
    g.fillText('PITCH ' + (rate >= 0 ? '+' : '') + (12 * Math.log(1 + rate) / Math.log(2)).toFixed(1) + ' ST', 14, 20);
    if (st.path === 'Overhead') { g.fillStyle = x.col('dim'); g.fillText('BIGGER = HIGHER UP', 14, 38); }
  }
  function grid() {
    var g = x.g, cols = x.w < 520 ? 10 : 20, rows = 100 / cols, pad = 12, cw = (x.w - pad * 2) / cols, chh = (x.h - pad * 2 - 18) / rows;
    st.rects = [];
    g.font = x.font(11, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = x.col('a1');
    g.fillText(st.rendered ? Math.round(st.rendered) + ' RENDERED' + (st.rendered >= 100 ? ' · TAP ONE TO HEAR IT' : '') : 'NOTHING RENDERED YET', pad, pad + 4);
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
    function on(e) { if (e.type === 'keydown' && e.key !== ' ' && e.key !== 'Enter') return; if (e.type === 'keydown') e.preventDefault(); if (!st.held) { x.ensureSound(); schedule(); setSwell(true); b.setAttribute('aria-pressed', 'true'); } }
    function off() { if (st.held) { setSwell(false); b.setAttribute('aria-pressed', 'false'); } }
    b.addEventListener('pointerdown', on); b.addEventListener('keydown', on);
    ['pointerup', 'pointerleave', 'pointercancel', 'keyup', 'blur'].forEach(function (ev) { b.addEventListener(ev, off); });
    b.style.touchAction = 'none';
  }

  return {
    sound: function (on, ctx) {
      clearInterval(timer); timer = null;
      if (on) { build(ctx); nextAt = 0; cycleAt = 0; schedule(); timer = setInterval(schedule, 100); }
    },
    enter: function (step) {
      st.picked = -1;
      if (step < 1 || step > 3) { nextAt = 0; cycleAt = 0; }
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
      schedule();
    },
    down: function (p) {
      if (x.step !== 4 || st.rendered < 100) return;
      for (var i = 0; i < st.rects.length; i++) {
        var r = st.rects[i];
        if (p.x >= r[0] && p.x < r[0] + r[2] && p.y >= r[1] && p.y < r[1] + r[3]) {
          st.picked = i;
          var ctx = x.ensureSound(); if (ctx) whoosh(ctx, ctx.currentTime + 0.03, cells[i], '');
        }
      }
    },
    draw: function () {
      x.g.clearRect(0, 0, x.w, x.h);
      if (x.step <= 2) lanes(); else if (x.step === 3) pass(); else grid();
    }
  };
});
