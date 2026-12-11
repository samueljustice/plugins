// Swooshbuckler: a swing you make yourself, then sounds sorted onto two buses and a hits layer, faders that move by themselves, Swell,
// a pass through the room, and a page of rendered variations.
XP.scene('swooshbuckler', function (x) {
  'use strict';
  x.useCanvas();
  // name, sound type, and the bus that type plays on
  var POOL = [['Wind', 'Air / Swish', 'B'], ['Fire', 'Crackle', 'A'], ['Ring', 'Tonal Content', 'A'], ['Thud', 'Impact', 'H'], ['Engine', 'Energy Bed', 'B'],
    ['Sail', 'Air / Swish', 'B'], ['Clank', 'Impact', 'H'], ['Drone', 'Tonal Content', 'A'], ['Debris', 'Mixed Content', 'A'], ['Snap', 'Impact', 'H']];
  var PERIOD = 3.4;
  var st = { sounds: [], energy: 35, swell: 0, held: false, path: 'Across the front', rendered: 0, picked: -1, rects: [] };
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
    var p = POOL.filter(function (q) { return q[0] === name; })[0];
    st.sounds.push({ name: name, type: p[1], bus: p[2], seed: st.sounds.length * 7 + 3, drop: x.t });
  }
  ['Wind', 'Fire', 'Ring', 'Thud'].forEach(add);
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
  var BUSES = [['A', 'BUS A', 'a1', 'TONAL, CRACKLE, MIXED'], ['B', 'BUS B', 'a2', 'BEDS, AIR'], ['H', 'HITS', 'a3', 'IMPACTS']];
  // How a sound of each type looks, 0..1 along its length.
  function grain(type, q, seed, rnd) {
    if (type === 'Impact') return Math.exp(-q * 5) * (0.5 + 0.5 * rnd);
    if (type === 'Tonal Content') return Math.abs(Math.sin(q * 34 + seed)) * (0.45 + 0.55 * Math.exp(-q * 1.4));
    if (type === 'Crackle') return rnd > 0.72 ? 0.5 + 0.5 * rnd : 0.1;
    if (type === 'Energy Bed') return 0.6 + 0.4 * rnd;
    if (type === 'Mixed Content') return 0.3 + 0.25 * rnd + (rnd > 0.85 ? 0.45 : 0);
    return (0.4 + 0.35 * Math.sin(q * 9 + seed)) * (0.45 + 0.55 * rnd);                       // air, swish
  }
  // Step one of the rig: each sound's type decides its bus.
  function sorting() {
    var g = x.g, left = x.w < 520 ? 12 : 22, wide = x.w >= 520, labelW = wide ? 150 : 58, top = 14, laneH = (x.h - 14 - 34) / 3;
    BUSES.forEach(function (bus, row) {
      var y = top + row * laneH, mine = st.sounds.filter(function (s) { return s.bus === bus[0]; }), mid = y + (laneH - 8) / 2;
      g.setLineDash([4, 5]); g.strokeStyle = 'rgba(242,182,61,.45)'; g.lineWidth = 1; g.strokeRect(left + 0.5, y + 0.5, x.w - left * 2, laneH - 8); g.setLineDash([]);
      g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = x.col(bus[2]); g.font = x.font(11, 'mono', 500); g.fillText(bus[1], left + 10, mid - (wide ? 8 : 0));
      if (wide) { g.fillStyle = x.col('dim'); g.font = x.font(9, 'mono'); g.fillText(bus[3], left + 10, mid + 9); }
      var slot = Math.min(132, (x.w - left * 2 - labelW - 8) / Math.max(3, mine.length));
      mine.forEach(function (s, i) {
        var cx = left + labelW + i * slot, tw = slot - 14, r = XP.rng(s.seed + 40), fall = x.reduced ? 1 : XP.ease((x.t - s.drop) / 0.5), q;
        g.globalAlpha = fall; g.fillStyle = x.col(bus[2]);
        for (q = 0; q < tw; q += 2) { var th = Math.max(0.6, grain(s.type, q / tw, s.seed, r()) * 13); g.fillRect(cx + q, mid - 10 - th - (1 - fall) * 26, 1.2, th * 2); }
        g.fillStyle = x.col('ink'); g.font = x.font(slot > 80 ? 13 : 11, 'body', 500); g.fillText(s.name, cx, mid + 13);
        if (slot > 84) { g.fillStyle = x.col('dim'); g.font = x.font(9, 'mono'); g.fillText(s.type.toUpperCase(), cx, mid + 28); }
        g.globalAlpha = 1;
      });
    });
    g.fillStyle = x.col('dim'); g.font = x.font(10, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'alphabetic';
    g.fillText('THE SOUND TYPE DECIDES THE BUS', left, x.h - 12);
  }

  // One whoosh as the rig plays it. Every track rides its own curve; Bus A's level ducks Bus B; the hit gate opens on
  // the loudest moment and the hit pushes the buses down.
  function model() {
    var parts = st.sounds.map(function (s) { var rr = XP.rng(s.seed); return { s: s, bus: s.bus, offset: rr() * 0.2 - 0.1, depth: 0.55 + rr() * 0.45 }; });
    var fl = Math.pow(10, -0.4 * st.energy / 20) * (st.energy >= 100 ? 0 : 1), push = 1 + st.swell * 0.45;
    var as = parts.filter(function (p) { return p.bus === 'A'; }), hits = parts.some(function (p) { return p.bus === 'H'; });
    function ride(p, u) { return (fl + (1 - fl) * shape(base, XP.clamp(u + p.offset, 0, 1))) * p.depth; }
    function levelA(u) { var t = 0; as.forEach(function (p) { t += ride(p, u); }); return as.length ? t / as.length : 0; }
    function hit(u) { return hits && u >= base.peak ? Math.exp(-(u - base.peak) / 0.07) : 0; }
    return {
      parts: parts, ride: ride, hit: hit,
      gain: function (p, u) {
        if (p.bus === 'H') return hit(u) * Math.min(1.15, push);
        return Math.min(1.15, ride(p, u) * (p.bus === 'B' ? 1 - 0.6 * levelA(u) : 1) * (1 - 0.35 * hit(u)) * push);
      }
    };
  }
  function out(m, k) {
    var g = x.g, left = x.w < 520 ? 12 : 22, top = x.h - 78, h = 68, mid = top + h / 2 + 5, W = x.w - left * 2, cols = Math.floor(W / 3), r = XP.rng(5), i;
    var scale = 1 / Math.max(1.5, m.parts.length * 0.42), half = h / 2 - 8;
    g.font = x.font(10, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'alphabetic'; g.fillStyle = x.col('dim');
    g.fillText('OUT: EACH LAYER\'S SHARE, STACKED', left, top + 4);
    g.strokeStyle = 'rgba(255,241,214,.14)'; g.lineWidth = 1; g.beginPath(); g.moveTo(left, mid + 0.5); g.lineTo(left + W, mid + 0.5); g.stroke();
    for (i = 0; i < cols; i++) {
      var u = i / (cols - 1), sum = { A: 0, B: 0, H: 0 }, n = 0.4 + 0.6 * r(), xx = left + i * 3, from = 0;
      m.parts.forEach(function (p) { sum[p.bus] += m.gain(p, u); });
      BUSES.forEach(function (b) {
        var to = Math.min(1, from + sum[b[0]] * scale);
        if (to > from) { g.fillStyle = x.col(b[2]); g.globalAlpha = u > k ? 0.4 : 0.95; g.fillRect(xx, mid - to * n * half, 2, (to - from) * n * half); g.fillRect(xx, mid + from * n * half, 2, (to - from) * n * half); }
        from = to;
      });
    }
    g.globalAlpha = 1;
    g.fillStyle = x.col('ink'); g.fillRect(left + W * k - 0.75, top + 8, 1.5, h - 6);
  }
  function lanes() {
    var g = x.g, k = XP.clamp(phase(), 0, 1), m = model(), left = x.w < 520 ? 12 : 22, wide = x.w >= 520, labelW = wide ? 96 : 54;
    var top = 14, laneH = (x.h - 14 - 88) / 3, x0 = left + labelW, x1 = x.w - left - 8, W = x1 - x0, cols = Math.floor(W / 3), n = Math.round(W / 3);
    BUSES.forEach(function (bus, row) {
      var y = top + row * laneH, mine = m.parts.filter(function (p) { return p.bus === bus[0]; }), floor = y + laneH - 16, H = (laneH - 34) * 1.3, r = XP.rng(11 + row), i, u;
      g.setLineDash([4, 5]); g.strokeStyle = 'rgba(242,182,61,.45)'; g.lineWidth = 1; g.strokeRect(left + 0.5, y + 0.5, x.w - left * 2, laneH - 8); g.setLineDash([]);
      g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = x.col(bus[2]); g.font = x.font(11, 'mono', 500); g.fillText(bus[1], left + 10, y + 16);
      g.fillStyle = x.col('dim'); g.font = x.font(wide ? 11 : 10, 'body', 500);
      mine.slice(0, Math.max(1, Math.floor((laneH - 40) / 13))).forEach(function (p, q) { g.fillText(p.s.name, left + 10, y + 34 + q * 13); });
      if (!mine.length) return;
      // the bus's sound under its curves, as tall as the tracks are loud
      g.fillStyle = x.col(bus[2]);
      for (i = 0; i < cols; i++) {
        u = i / (cols - 1); var sum = 0; mine.forEach(function (p) { sum += m.gain(p, u); });
        var bh = Math.min(1.1, sum / mine.length) * (0.45 + 0.55 * r()) * H;
        g.globalAlpha = u > k ? 0.16 : 0.42; g.fillRect(x0 + i * 3, floor - bh, 2, bh);
      }
      g.globalAlpha = 1;
      if (bus[0] === 'B') {                                           // where the faders would be without Bus A's key
        g.setLineDash([3, 4]); g.strokeStyle = x.col(bus[2]); g.globalAlpha = 0.5; g.lineWidth = 1;
        mine.forEach(function (p) { g.beginPath(); for (i = 0; i <= n; i++) { u = i / n; var yy = floor - Math.min(1.1, m.ride(p, u)) * H; if (i) g.lineTo(x0 + W * u, yy); else g.moveTo(x0, yy); } g.stroke(); });
        g.setLineDash([]); g.globalAlpha = 1;
      }
      if (bus[0] === 'H') {                                           // the gate: it opens on the buses' loudest moment
        var gx = x0 + W * base.peak;
        g.strokeStyle = x.col('ink'); g.globalAlpha = 0.5; g.lineWidth = 1; g.beginPath();
        for (i = 0; i <= n; i++) { u = i / n; var lv = 0, cnt = 0; m.parts.forEach(function (p) { if (p.bus !== 'H') { lv += m.ride(p, u); cnt++; } }); var ly = floor - (cnt ? lv / cnt : 0) * H; if (i) g.lineTo(x0 + W * u, ly); else g.moveTo(x0, ly); }
        g.stroke(); g.globalAlpha = 1;
        g.fillStyle = x.col('ink'); g.fillRect(gx - 0.5, y + 8, 1, laneH - 24);
        g.font = x.font(9, 'mono', 500); g.fillStyle = x.col('ink'); g.textAlign = 'right'; g.fillText(wide ? 'BUS LEVEL PEAKS: THE GATE OPENS' : 'GATE OPENS', gx - 6, y + 16);
      }
      // each track's fader over the whoosh, and where it is now
      mine.forEach(function (p) {
        g.beginPath();
        for (i = 0; i <= n; i++) { u = i / n; var cy = floor - m.gain(p, u) * H; if (i) g.lineTo(x0 + W * u, cy); else g.moveTo(x0, cy); }
        g.strokeStyle = x.col(bus[2]); g.lineWidth = 1.5; g.lineJoin = 'round'; g.stroke();
        g.fillStyle = x.col('ink'); g.fillRect(x0 + W * k - 5, floor - m.gain(p, k) * H - 3, 10, 6);
      });
      if (bus[0] === 'B' && wide && m.parts.some(function (p) { return p.bus === 'A'; })) {
        g.font = x.font(9, 'mono', 500); g.fillStyle = x.col('dim'); g.textAlign = 'left'; g.fillText('DASHED: WITHOUT BUS A DUCKING IT', x0 + W * 0.62, y + 16);
      }
    });
    g.fillStyle = 'rgba(255,241,214,.35)'; g.fillRect(x0 + W * k - 0.5, top, 1, laneH * 3 - 8);
    out(m, k);
  }
  function pass() {
    var g = x.g, k = XP.clamp(phase(), 0, 1), cx = x.w / 2, cy = (x.h - 100) / 2 + 6, R = Math.min(x.w * 0.42, (x.h - 100) * 0.42);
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
    function bend(u) { var d = XP.clamp((base.peak - u) / 0.12, -1, 1); return base.fall * (d > 0 ? d : d * 0.7); }      // up on the way in, down by less on the way out
    var rate = bend(k);
    // what reaches the listener: the cycles closer together on the way in, further apart on the way out
    var left = 14, W = x.w - 28, top = x.h - 62, h = 54, mid = top + h / 2 + 4, pm = x.h - 84, n = Math.round(W / 1.5), cyc = W / 9, ph = 0, i;
    g.textAlign = 'left'; g.textBaseline = 'alphabetic'; g.fillStyle = x.col('dim'); g.font = x.font(10, 'mono', 500); g.fillText('WHAT REACHES YOU', left, top + 4);
    g.fillText('PITCH', left, pm - 14);
    g.setLineDash([3, 4]); g.strokeStyle = 'rgba(255,241,214,.25)'; g.lineWidth = 1; g.beginPath(); g.moveTo(left + 44, pm + 0.5); g.lineTo(left + W, pm + 0.5); g.stroke(); g.setLineDash([]);
    g.beginPath(); for (i = 0; i <= 80; i++) { var pu = i / 80, pyy = pm - bend(pu) / base.fall * 11; if (i) g.lineTo(left + 44 + (W - 44) * pu, pyy); else g.moveTo(left + 44, pyy); }
    g.strokeStyle = x.col('a1'); g.lineWidth = 2; g.stroke();
    g.fillStyle = x.col('a1'); g.fillRect(left + 44 + (W - 44) * k - 3, pm - bend(k) / base.fall * 11 - 3, 6, 6);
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
    var g = x.g, cols = x.w < 520 ? 10 : 20, rows = 100 / cols, pad = 12, cw = (x.w - pad * 2) / cols, over = 62, chh = (x.h - pad * 2 - 18 - over) / rows;
    st.rects = [];
    g.font = x.font(11, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = x.col('a1');
    g.fillText(st.rendered ? Math.round(st.rendered) + ' RENDERED' + (st.picked >= 0 ? ' · NO. ' + (st.picked + 1) + ', ' + cells[st.picked].dur.toFixed(1) + ' S' + (cells[st.picked].hit ? ', WITH A HIT' : '') : '') : 'NOTHING RENDERED YET', pad, pad + 4);
    // every rendered whoosh on one set of axes: the same sound, each with its own length, peak and tail
    var ob = pad + 18 + over - 10, oh = over - 22, ow = x.w - pad * 2, e, sI;
    g.strokeStyle = 'rgba(255,241,214,.14)'; g.lineWidth = 1; g.beginPath(); g.moveTo(pad, ob + 0.5); g.lineTo(pad + ow, ob + 0.5); g.stroke();
    for (e = 0; e <= Math.min(99, Math.floor(st.rendered) - 1); e++) {
      if (e === st.picked) continue;
      g.beginPath(); for (sI = 0; sI <= 24; sI++) g.lineTo(pad + ow * cells[e].dur / 3.3 * sI / 24, ob - shape(cells[e], sI / 24) * oh);
      g.strokeStyle = x.col(e % 3 ? 'a2' : 'a4'); g.globalAlpha = 0.22; g.lineWidth = 1; g.stroke();
    }
    g.globalAlpha = 1;
    if (st.picked >= 0 && st.picked < st.rendered) {
      g.beginPath(); for (sI = 0; sI <= 24; sI++) g.lineTo(pad + ow * cells[st.picked].dur / 3.3 * sI / 24, ob - shape(cells[st.picked], sI / 24) * oh);
      g.strokeStyle = x.col('a1'); g.lineWidth = 2.5; g.stroke();
    }
    for (var i = 0; i < 100; i++) {
      var cx = pad + (i % cols) * cw, cy = pad + 18 + over + Math.floor(i / cols) * chh, v = cells[i], done = i < st.rendered;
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
      } else if (step === 1) {
        x.slider('Energy', 0, 100, st.energy, 1, function (v) { st.energy = v; }, function (v) { return Math.round(v) + '%'; });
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
      if (S() < 0) drawSwing(); else if (S() === 0) sorting(); else if (S() <= 2) lanes(); else if (S() === 3) pass(); else grid();
    }
  };
});
