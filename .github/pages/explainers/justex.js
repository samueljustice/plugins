// Justex: a door slammed in front of a microphone, and what the recorder's input makes of it. The front of the
// hit clips flat on the converter, the limiter catches up and holds the body down, then lets go and the tail
// comes back up. The figures are the plug-in's: 0.82 dB off for every dB over, about 14 dB at most, and a
// straight-line release of about 140 dB a second.
XP.scene('justex', function (x) {
  'use strict';
  x.useCanvas();
  var N = 360, SPAN = 0.6;                       // points along the recording, and its length in seconds
  var TOP = 14, FLOOR = -42;                     // the dB the recording is drawn between, 0 being the converter's full scale
  var THRESHOLD = -1.7, SLOPE = 0.82, MOST = 14, LETGO = 140, GRAB = 0.02, TRIM = 6.2;
  var st = { past: 18, plain: 1, level: 7, trim: 0, limiter: 1, twice: 0, amount: 0, match: 0, mix: 100, delta: 0, clock: 1, play: 1, door: 1, ring: 1, take: 3 };
  var sim = null;

  // LEVEL as measured on the unit: 4, 7 and 10 are -8.8, 0 and +9.9 dB.
  function levelDb(l) { return l >= 7 ? (l - 7) * 3.3 : (l - 7) * 2.94; }
  function lin(db) { return Math.pow(10, db / 20); }
  function db(v) { return 20 * Math.log(Math.max(v, 1e-6)) / Math.LN10; }

  // The slam as it reaches the input, in dB: a crack, the boom of the door under it, and the room dying away.
  // Each take is a little different, as slams are.
  function slam(take) {
    var r = XP.rng(take * 7919 + 13), e = [], t0 = 0.05 + r() * 0.012;
    var crack = -1 - r() * 1.2, boom = -4 - r() * 1.5, hold = 0.11 + r() * 0.03, room = boom - 17 - r() * 3, flutter = 0.7 + r() * 0.6, ph = r() * 6;
    for (var i = 0; i < N; i++) {
      var t = i / N * SPAN - t0, v = -60;
      if (t >= 0) {
        var body = boom - 38 * t + 1.2 * Math.sin(t * 95 * flutter + ph) - (t > hold ? 420 * (t - hold) : 0);   // the door's own boom stops short
        v = Math.max(crack - 330 * t, body, room - 42 * t, -60);                                                // the room carries on after it
      }
      e.push(v);
    }
    return e;
  }
  // Once through the unit: gain, then the limiter, then the converter's hard clip.
  function unit(e, gain) {
    var out = [], red = [], clip = [], r = 0, dt = SPAN / N;
    for (var i = 0; i < N; i++) {
      var s = e[i] + gain, over = s - THRESHOLD, want = 0;
      if (st.limiter && over > 0) want = Math.min(SLOPE * over, MOST);
      if (want > r) r += (want - r) * (1 - Math.exp(-dt / GRAB));       // slow to grab
      else r = Math.max(want, r - LETGO * dt);                          // quick to let go, in a straight line
      var o = s - r;
      clip.push(o > 0 ? o : 0);
      out.push(Math.min(o, 0)); red.push(r);
    }
    return { out: out, red: red, clip: clip };
  }
  function run() {
    var e = slam(st.take), gain = levelDb(st.level) + (st.trim ? TRIM : 0), a = unit(e, gain), b = st.twice ? unit(a.out, gain) : null, last = b || a, i;
    var driven = e.map(function (v) { return v + gain * (st.twice ? 2 : 1); });
    var red = a.red.map(function (v, n) { return v + (b ? b.red[n] : 0); });
    var clip = a.clip.map(function (v, n) { return Math.max(v, b ? b.clip[n] : 0); });
    // MATCH brings the output to the loudness of the input.
    var pin = 0, pout = 0;
    for (i = 0; i < N; i++) { pin += lin(e[i]) * lin(e[i]); pout += lin(last.out[i]) * lin(last.out[i]); }
    var match = st.match ? db(Math.sqrt(pin / pout)) : 0;
    var wet = last.out.map(function (v) { return v + match; });
    // MIX puts the untouched sound back under the limited one.
    var k = st.mix / 100, mixed = wet.map(function (v, n) { return db(k * lin(v) + (1 - k) * lin(e[n])); });
    sim = { input: e, driven: driven, out: mixed, wet: last.out, red: red, clip: clip, match: match, gain: gain };
  }

  function box() {
    var m = x.w < 520 ? 8 : 18, sceneH = x.w < 520 ? 92 : 112;
    return { l: m + 30, r: x.w - m, sceneB: sceneH, traceT: sceneH + 8, traceB: sceneH + 44, t: sceneH + 58, b: x.h - 22 };
  }
  function yOf(b, v, up) {
    var mid = (b.t + b.b) / 2, half = (b.b - b.t) / 2, k = XP.clamp((v - FLOOR) / (TOP - FLOOR), 0, 1);
    return mid + (up ? -1 : 1) * k * half;
  }
  function xOf(b, i) { return b.l + (b.r - b.l) * i / (N - 1); }

  // A sound as a body either side of the middle line, up to where the playhead has reached.
  function body(b, e, upto, colour, alpha, grain) {
    var g = x.g, n = Math.max(1, Math.round((N - 1) * upto)), i;
    g.beginPath();
    for (i = 0; i <= n; i++) g.lineTo(xOf(b, i), yOf(b, e[i], true));
    for (i = n; i >= 0; i--) g.lineTo(xOf(b, i), yOf(b, e[i], false));
    g.closePath(); g.fillStyle = colour; g.globalAlpha = alpha; g.fill(); g.globalAlpha = 1;
    if (!grain) return;
    // the wave inside the body, so it reads as sound and not as a shape
    var mid = (b.t + b.b) / 2, r = XP.rng(st.take * 31 + 5);
    g.beginPath();
    for (i = 0; i <= n; i++) {
      var h = mid - yOf(b, e[i], true), w = Math.sin(i * 1.7 + r() * 0.9) * (0.55 + 0.45 * r());
      if (sim.clip[i] > 0.5 && grain === 2) w = w > 0 ? 1 : -1;       // clipped: the tops are flat
      g.lineTo(xOf(b, i), mid - h * w);
    }
    g.strokeStyle = colour; g.lineWidth = 1; g.globalAlpha = Math.min(1, alpha + 0.45); g.stroke(); g.globalAlpha = 1;
  }

  function compare() { return st.match || st.mix < 100; }

  function scene(b) {
    var g = x.g, small = x.w < 520, base = b.sceneB - 14, dx = b.l + (small ? 6 : 26), dh = small ? 58 : 74, dw = small ? 30 : 38;
    var micX = b.l + (b.r - b.l) * (small ? 0.5 : 0.46), recX = b.r - (small ? 96 : 150), recW = small ? 90 : 132, recH = small ? 46 : 56;
    g.lineWidth = 1.5; g.strokeStyle = x.col('dim'); g.lineCap = 'round'; g.lineJoin = 'round';
    g.beginPath(); g.moveTo(b.l - 24, base + 0.5); g.lineTo(b.r, base + 0.5); g.stroke();                 // the floor
    // the door: its frame, and the leaf swinging shut on the hinge side
    g.strokeStyle = x.col('ink'); g.lineWidth = 2;
    g.strokeRect(dx, base - dh, dw, dh);
    var open = (1 - st.door) * 0.9, lw = dw * Math.cos(open * Math.PI / 2), skew = dw * 0.32 * Math.sin(open * Math.PI / 2);
    g.beginPath(); g.moveTo(dx, base - dh); g.lineTo(dx + lw, base - dh - skew * 0.45); g.lineTo(dx + lw, base + skew); g.lineTo(dx, base); g.closePath();
    g.fillStyle = x.col('panel'); g.fill(); g.stroke();
    g.fillStyle = x.col('ink'); g.beginPath(); g.arc(dx + lw * 0.8, base - dh * 0.46 + skew * 0.2, 2, 0, Math.PI * 2); g.fill();
    // the slam leaving the door: arcs that thin as they travel to the microphone
    if (st.ring > 0 && st.ring < 1) {
      for (var k = 0; k < 4; k++) {
        var p = st.ring - k * 0.13; if (p <= 0 || p >= 1) continue;
        var rx = XP.lerp(dx + dw + 4, micX - 10, p), rr = 10 + 22 * p;
        g.beginPath(); g.arc(rx - rr * 0.6, base - dh * 0.5, rr, -0.75, 0.75);
        g.strokeStyle = x.col('a2'); g.globalAlpha = (1 - p) * (1 - k * 0.2); g.lineWidth = 2.5 - k * 0.4; g.stroke(); g.globalAlpha = 1;
      }
    }
    // the microphone on its stand, and its lead to the recorder
    g.strokeStyle = x.col('ink'); g.lineWidth = 2;
    g.beginPath(); g.moveTo(micX, base); g.lineTo(micX, base - dh * 0.5); g.moveTo(micX - 10, base); g.lineTo(micX + 10, base); g.stroke();
    g.save(); g.translate(micX, base - dh * 0.5); g.rotate(-0.28);
    g.fillStyle = x.col('ink'); g.fillRect(-22, -4, 30, 8); g.fillStyle = x.col('dim'); g.fillRect(-28, -5, 8, 10); g.restore();
    g.strokeStyle = x.col('dim'); g.lineWidth = 1.5;
    g.beginPath(); g.moveTo(micX + 6, base - dh * 0.5 + 5); g.bezierCurveTo(micX + 40, base + 4, recX - 30, base - 2, recX, base - recH * 0.4); g.stroke();
    // the recorder: its display, the LEVEL knob and the limiter's light
    var ry = base - recH;
    g.fillStyle = x.col('panel'); g.strokeStyle = x.col('ink'); g.lineWidth = 2;
    g.fillRect(recX, ry, recW, recH); g.strokeRect(recX, ry, recW, recH);
    g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(recX + 8.5, ry + 8.5, recW * 0.46, recH - 17);
    var i = Math.round((N - 1) * st.play), now = st.play < 1 && sim ? sim.red[i] : 0, clipping = st.play < 1 && sim && sim.clip[i] > 0.3;
    g.fillStyle = x.col('a2'); g.fillRect(recX + 11, ry + 11, (recW * 0.46 - 5) * XP.clamp(now / 15, 0, 1), 5);          // reduction, as a bar
    g.fillStyle = clipping ? x.col('a1') : x.col('line'); g.fillRect(recX + 11, ry + recH - 16, 9, 5);                    // the converter's clip
    var kx = recX + recW * 0.76, ky = ry + recH * 0.5, kr = small ? 11 : 14, ang = (-0.75 + 1.5 * st.level / 10) * Math.PI;
    g.beginPath(); g.arc(kx, ky, kr, 0, Math.PI * 2); g.fillStyle = x.col('bg'); g.fill(); g.strokeStyle = x.col('ink'); g.lineWidth = 2; g.stroke();
    g.beginPath(); g.moveTo(kx, ky); g.lineTo(kx + Math.sin(ang) * kr, ky - Math.cos(ang) * kr); g.stroke();
    g.beginPath(); g.arc(recX + recW - 9, ry + 9, 3, 0, Math.PI * 2); g.fillStyle = now > 0.5 ? x.col('a2') : x.col('line'); g.fill();
    g.font = x.font(9, 'mono', 500); g.textBaseline = 'alphabetic'; g.textAlign = 'center'; g.fillStyle = x.col('dim');
    g.fillText('LEVEL ' + (Math.round(st.level * 10) / 10) + (st.trim ? ', TRIM UP' : ''), kx - (st.trim ? 14 : 0), base + 12);
    if (st.twice) { g.textAlign = 'left'; g.fillText('x2', recX + 2, base + 12); }
  }

  // A low tone, close up: what a plain digital clip makes of it, and what the recorder does. The recorder's
  // converter clips as hard, but its input gives way on one half of the wave first once it is more than about
  // 12 dB past full scale, and its output coupling (three low cuts at 2.23 Hz) leans each flat top over.
  function closeUp() {
    var g = x.g, m = x.w < 520 ? 8 : 18, l = m + 30, r = x.w - m, t = 34, bt = x.h - 30, mid = (t + bt) / 2, unit = (bt - t) / 2 * 0.56;
    var HZ = 40, PER = 160, CYC = 7, SHOW = 2.5, dt = 1 / (HZ * PER), amp = lin(st.past), i, k;
    var lean = st.past <= 12 ? 0 : st.past < 15 ? 0.022 * (st.past - 12) / 3 : Math.min(0.022 + 0.0016 * (st.past - 15), 0.06);
    var oc = 1 / (1 + 2 * Math.PI * 2.23 * dt), px = [0, 0, 0], py = [0, 0, 0], inp = [], dig = [], rec = [];
    for (i = 0; i < PER * CYC; i++) {
      var v = amp * Math.sin(2 * Math.PI * i / PER), acc = XP.clamp(v + lean * amp, -1, 1);
      inp.push(v); dig.push(XP.clamp(v, -1, 1));
      for (k = 0; k < 3; k++) { var y = oc * (py[k] + acc - px[k]); px[k] = acc; py[k] = y; acc = y; }
      rec.push(acc);
    }
    var from = Math.round(PER * (CYC - SHOW)), n = PER * CYC - from;
    function line(a, colour, width, dash) {
      g.beginPath();
      for (var j = 0; j < n; j++) { var yy = mid - a[from + j] * unit, xx = l + (r - l) * j / (n - 1); if (j) g.lineTo(xx, yy); else g.moveTo(xx, yy); }
      g.strokeStyle = colour; g.lineWidth = width; g.lineJoin = 'round'; g.setLineDash(dash || []); g.stroke(); g.setLineDash([]);
    }
    g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(l + 0.5, t + 0.5, r - l, bt - t);
    g.beginPath(); g.moveTo(l, mid + 0.5); g.lineTo(r, mid + 0.5); g.stroke();
    [1, -1].forEach(function (sgn) {
      var fy = Math.round(mid - sgn * unit) + 0.5;
      g.strokeStyle = x.col('a1'); g.setLineDash([5, 4]); g.beginPath(); g.moveTo(l, fy); g.lineTo(r, fy); g.stroke(); g.setLineDash([]);
    });
    g.font = x.font(10, 'mono'); g.textBaseline = 'middle'; g.textAlign = 'right'; g.fillStyle = x.col('a1');
    g.fillText('FS', l - 6, mid - unit); g.fillText('FS', l - 6, mid + unit);
    g.save(); g.beginPath(); g.rect(l, t, r - l, bt - t); g.clip();
    line(inp, x.col('dim'), 1, [2, 4]);                                   // what went in
    if (st.plain) line(dig, x.col('a1'), 1.5);                            // a plain digital clip
    line(rec, x.col('ink'), 2.5);                                         // the recorder
    g.restore();
    g.font = x.font(10, 'mono'); g.textBaseline = 'alphabetic'; g.textAlign = 'left';
    g.fillStyle = x.col('dim'); g.fillText('A 40 Hz TONE, CLOSE UP. DOTTED: WHAT WENT IN', l, t - 12);
    g.fillStyle = x.col('ink'); g.fillText('THE RECORDER', l, bt + 16);
    if (st.plain) { g.fillStyle = x.col('a1'); g.fillText('A PLAIN DIGITAL CLIP', l + 108, bt + 16); }
    g.textAlign = 'right'; g.fillStyle = lean ? x.col('a2') : x.col('dim');
    if (x.w >= 520) g.fillText(st.past < 0.5 ? 'NOTHING CLIPS YET' : lean ? 'TOPS LEAN OVER, AND ONE HALF GIVES WAY FIRST' : 'THE FLAT TOPS LEAN OVER', r, bt + 16);
  }

  function draw() {
    tick();
    var g = x.g, b = box(), i, n = Math.max(1, Math.round((N - 1) * st.play));
    if (!sim) run();
    g.clearRect(0, 0, x.w, x.h);
    if (x.step === 3) { closeUp(); return; }
    scene(b);

    // the reduction, hanging down from the top as on the plug-in's display
    g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(b.l + 0.5, b.traceT + 0.5, b.r - b.l, b.traceB - b.traceT);
    var deepest = 0, scale = st.twice ? 30 : 15;
    g.beginPath(); g.moveTo(b.l, b.traceT);
    for (i = 0; i <= n; i++) { deepest = Math.max(deepest, sim.red[i]); g.lineTo(xOf(b, i), b.traceT + (b.traceB - b.traceT - 2) * XP.clamp(sim.red[i] / scale, 0, 1)); }
    g.lineTo(xOf(b, n), b.traceT); g.closePath();
    g.fillStyle = x.col('a2'); g.globalAlpha = 0.85; g.fill(); g.globalAlpha = 1;
    g.font = x.font(10, 'mono'); g.textBaseline = 'middle'; g.textAlign = 'right'; g.fillStyle = x.col('dim');
    g.fillText('GR', b.l - 6, (b.traceT + b.traceB) / 2);
    g.textAlign = 'right'; g.fillStyle = x.col('a2'); g.textBaseline = 'alphabetic';
    g.fillText(st.limiter ? (deepest < 0.3 ? 'THE LIMITER HARDLY MOVES' : 'REDUCTION, ' + deepest.toFixed(1) + ' dB AT ITS DEEPEST') : 'LIMITER OFF', b.r - 6, b.traceB - 6);

    // the recording: full scale, where the limiter starts, and the sound
    g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(b.l + 0.5, b.t + 0.5, b.r - b.l, b.b - b.t);
    [true, false].forEach(function (up) {
      var fy = Math.round(yOf(b, 0, up)) + 0.5;
      g.strokeStyle = x.col('a1'); g.setLineDash([5, 4]); g.beginPath(); g.moveTo(b.l, fy); g.lineTo(b.r, fy); g.stroke(); g.setLineDash([]);
    });
    g.font = x.font(10, 'mono'); g.textBaseline = 'middle'; g.textAlign = 'right';
    g.fillStyle = x.col('a1'); g.fillText('FS', b.l - 6, yOf(b, 0, true));
    g.fillStyle = x.col('dim'); g.fillText('T', b.l - 6, yOf(b, THRESHOLD, true) + 9);

    if (st.delta) {
      // only what the plug-in changed: the driven sound with the recorded one taken away
      var gone = sim.driven.map(function (v, k) { return db(Math.max(lin(Math.min(v, TOP + 6)) - lin(sim.wet[k]), 0)); });
      body(b, gone, st.play, x.col('a1'), 0.55, 1);
    } else {
      body(b, compare() ? sim.input : sim.driven, st.play, x.col('dim'), 0.22, 0);   // what came in: after LEVEL, or untouched when the two are being compared
      body(b, sim.out, st.play, x.col('ink'), 0.3, 2);                // what was recorded
      // where the converter clipped: the flat top, with the spikes de-crackle is there to take out
      var r = XP.rng(st.take * 131 + 7), keep = 1 - st.amount / 10;
      g.strokeStyle = x.col('a1'); g.lineWidth = 2; g.beginPath();
      for (i = 1; i <= n; i++) {
        if (sim.clip[i] <= 0.3 || st.mix < 100) { r(); r(); continue; }
        var top = yOf(b, sim.out[i], true), bot = yOf(b, sim.out[i], false), spike = r() < 0.34 * keep ? 3 + r() * 7 * keep : (r(), 0);
        g.moveTo(xOf(b, i - 1), top); g.lineTo(xOf(b, i), top); g.moveTo(xOf(b, i - 1), bot); g.lineTo(xOf(b, i), bot);
        if (spike) { g.moveTo(xOf(b, i), top); g.lineTo(xOf(b, i), top + spike); g.moveTo(xOf(b, i), bot); g.lineTo(xOf(b, i), bot - spike); }
      }
      g.stroke();
    }
    // on the Door slam step, name the three things that happen, where they happen
    if (x.step === 2 && !st.delta && st.limiter && x.w >= 520) {
      var first = -1, deep = 0, gone2 = -1;
      for (i = 0; i < N; i++) {
        if (first < 0 && sim.clip[i] > 0.3) first = i;
        if (sim.red[i] > sim.red[deep]) deep = i;
      }
      for (i = deep; i < N && gone2 < 0; i++) if (sim.red[i] < 0.4) gone2 = i;
      g.font = x.font(9, 'mono', 700); g.textBaseline = 'alphabetic'; g.textAlign = 'left';
      [[first, 'CLIPS', x.col('a1')], [deep, 'HELD DOWN', x.col('a2')], [gone2, 'LET GO', x.col('ink')]].forEach(function (m) {
        if (m[0] < 0 || m[0] > n) return;
        var mx = Math.round(xOf(b, m[0])) + 0.5;
        g.strokeStyle = m[2]; g.lineWidth = 1; g.beginPath(); g.moveTo(mx, b.t + 4); g.lineTo(mx, b.t + 20); g.stroke();
        g.fillStyle = m[2]; g.fillText(m[1], mx + 5, b.t + 14);
      });
    }
    if (st.play > 0 && st.play < 1) { g.fillStyle = x.col('ink'); g.fillRect(xOf(b, n) - 1, b.traceT, 2, b.b - b.traceT); }

    // what is being looked at, in words
    var clipped = sim.clip.some(function (v) { return v > 0.3; });
    g.font = x.font(10, 'mono'); g.textBaseline = 'alphabetic'; g.textAlign = 'left'; g.fillStyle = x.col('dim');
    var left = st.delta ? 'DELTA: ONLY WHAT WAS TAKEN OFF' : x.w < 520 ? 'IN (GREY)  OUT (LIGHT)' : compare() ? 'THE UNTOUCHED SOUND (GREY) AND WHAT COMES OUT (LIGHT)' : 'WHAT CAME IN AFTER LEVEL (GREY) AND WHAT WAS RECORDED (LIGHT)';
    g.fillText(left, b.l, b.b + 15);
    g.textAlign = 'right'; g.fillStyle = clipped && !st.delta ? x.col('a1') : x.col('dim');
    var right = st.delta ? '' : st.mix < 100 ? 'MIX ' + Math.round(st.mix) + '%' : clipped ? (st.amount > 0 ? 'CLIPPED, DE-CRACKLE ' + st.amount : 'THE CONVERTER CLIPS') : 'NOTHING CLIPS';
    if (st.match && !st.delta && x.w >= 520) right += (right ? ',  ' : '') + 'MATCH ' + (sim.match >= 0 ? '+' : '') + sim.match.toFixed(1) + ' dB';
    g.fillText(right, b.r, b.b + 15);
  }

  // Slam the door: it swings shut, the sound crosses to the microphone, and the recording is drawn.
  function go(fresh) {
    if (fresh) st.take = st.take % 97 + 1;
    run();
    // One clock runs the door, the sound crossing the room and the recording, so they stay in step.
    st.clock = 0; tick();
    x.tween(st, 'clock', 1, 2100, tick);
  }
  function tick() {
    st.door = XP.clamp(st.clock / 0.08, 0, 1);
    st.ring = XP.clamp((st.clock - 0.08) / 0.22, 0, 1);
    st.play = XP.clamp((st.clock - 0.12) / 0.88, 0, 1);
  }
  function again() { run(); st.clock = 1; tick(); }

  return {
    enter: function (step) {
      st.delta = 0;
      if (step === 0) { st.trim = 0; st.level = 7; st.limiter = 1; st.twice = 0; st.amount = 0; st.match = 0; st.mix = 100; }
      if (step === 1) { st.trim = 0; st.limiter = 1; st.twice = 0; st.amount = 0; st.match = 0; st.mix = 100; if (st.level < 8) st.level = 9; }
      if (step === 2) { st.trim = 1; st.twice = 0; st.amount = 0; st.match = 0; st.mix = 100; st.level = 10; }
      if (step === 4) { st.trim = 1; st.limiter = 1; st.match = 0; st.mix = 100; st.level = 10; }
      if (step === 5) { st.trim = 1; st.limiter = 1; st.level = 10; st.match = 1; }
      if (step === 3) {
        x.slider('Past full scale', 0, 36, st.past, 1, function (v) { st.past = v; }, function (v) { return '+' + Math.round(v) + ' dB'; });
        x.toggle('Plain digital clip', !!st.plain, function (on) { st.plain = on ? 1 : 0; });
        return;
      }
      x.button('Slam the door', function () { go(true); }, 'go');
      if (step === 1) x.slider('Level', 4, 10, st.level, 0.1, function (v) { st.level = v; again(); }, function (v) { var d = levelDb(v); return (d >= 0 ? '+' : '') + d.toFixed(1) + ' dB'; });
      if (step === 2) {
        x.toggle('Limiter', !!st.limiter, function (on) { st.limiter = on ? 1 : 0; again(); });
        x.toggle('Delta', false, function (on) { st.delta = on ? 1 : 0; });
      }
      if (step === 4) {
        x.choice('Unit', ['x1', 'x2'], st.twice ? 'x2' : 'x1', function (o) { st.twice = o === 'x2' ? 1 : 0; again(); });
        x.slider('De-crackle', 0, 10, st.amount, 0.5, function (v) { st.amount = v; }, function (v) { return v ? 'amount ' + v : 'off'; });
      }
      if (step === 5) {
        x.toggle('Match', !!st.match, function (on) { st.match = on ? 1 : 0; again(); });
        x.slider('Mix', 0, 100, st.mix, 1, function (v) { st.mix = v; again(); }, function (v) { return Math.round(v) + '%'; });
      }
      go(false);
    },
    resize: function () {},
    draw: draw
  };
});
