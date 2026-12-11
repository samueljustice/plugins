// Pitch Flattener: a car you drag past a microphone, the line its pitch leaves behind, and that line
// learned, flattened and held at a pitch.
XP.scene('pitchflattener', function (x) {
  'use strict';
  x.useCanvas();
  var N = 96, RANGE = 10, KINDS = ['Car passing', 'Siren', 'Engine climbing'];
  var pitch = new Float32Array(N);
  var st = { kind: KINDS[0], car: 0.06, seen: 0.06, learned: 0, amount: 0, target: 'Middle', length: 'Follows the speed' };

  function preset(name) {
    st.kind = name;
    for (var i = 0; i < N; i++) {
      var t = i / (N - 1);
      if (name === KINDS[0]) pitch[i] = -3.5 * Math.tanh((t - 0.5) * 9);
      else if (name === KINDS[1]) pitch[i] = 6 * Math.sin(t * Math.PI * 2 * 2.25) - 1.5 * Math.tanh((t - 0.5) * 9);
      else pitch[i] = -8 + 16 * Math.pow(t, 1.25) - (t > 0.55 && t < 0.62 ? 3 * Math.sin((t - 0.55) / 0.07 * Math.PI) : 0);
    }
  }
  preset(KINDS[0]);
  function at(u) { return pitch[Math.round(XP.clamp(u, 0, 1) * (N - 1))]; }
  function targetPitch() {
    var lo = Infinity, hi = -Infinity;
    for (var i = 0; i < N; i++) { lo = Math.min(lo, pitch[i]); hi = Math.max(hi, pitch[i]); }
    return st.target === 'Top' ? hi : st.target === 'Bottom' ? lo : st.target === 'Start' ? pitch[0] : (lo + hi) / 2;
  }
  function flat(i) { return pitch[i] + st.amount * (targetPitch() - pitch[i]); }
  function speed(i) { return Math.pow(2, (flat(i) - pitch[i]) / 12); }   // how fast the playback runs at that moment

  function lay() {
    var m = x.w < 520 ? 12 : 24, road = x.h - 40, later = x.step >= 2;
    var wb = later ? road - 112 : road - 34, wh = later ? 62 : 34;           // the waveform rows sit under the pitch graph
    return { l: m + 8, r: x.w - m - 8, t: 16, b: wb - wh - 16, road: road, st: road - 92, sb: road - 58, wt: wb - wh };
  }
  function px(b, u) { return b.l + (b.r - b.l) * u; }
  function py(b, s) { return (b.t + b.b) / 2 - (b.b - b.t) / 2 * XP.clamp(s / RANGE, -1, 1); }
  function line(b, f, colour, width, upto) {
    var g = x.g, n = Math.round((N - 1) * XP.clamp(upto, 0, 1)); g.beginPath();
    for (var i = 0; i <= n; i++) { if (i) g.lineTo(px(b, i / (N - 1)), py(b, f(i))); else g.moveTo(px(b, 0), py(b, f(0))); }
    g.strokeStyle = colour; g.lineWidth = width; g.lineJoin = 'round'; g.lineCap = 'round'; g.stroke();
  }
  function label(text, xx, y, colour, align) {
    var g = x.g; g.font = x.font(10, 'mono', 500); g.fillStyle = colour; g.textAlign = align || 'left'; g.textBaseline = 'alphabetic'; g.fillText(text, xx, y);
  }
  // The sound itself, drawn as a wave: its cycles sit closer together where the pitch is higher. The flattened
  // wave is the same samples played at the changing speed, so its cycles come out evenly spaced.
  function loud(u) { return 0.3 + 0.7 / (1 + Math.pow((u - 0.5) * 4.5, 2)); }
  function tag(text, xx, y, colour) {
    var g = x.g; g.font = x.font(10, 'mono', 500); var w = g.measureText(text).width + 8;
    g.fillStyle = x.col('bg'); g.globalAlpha = 0.8; g.fillRect(xx, y - 9, w, 12); g.globalAlpha = 1;
    label(text, xx + 3, y, colour);
  }
  function waves(b, u) {
    var g = x.g, W = b.r - b.l, cyc = Math.max(16, W / 9), k, i, phIn = [0], phOut = [0], tau = [0], later = x.step >= 2;
    for (k = 0; k < N; k++) {
      phIn.push(phIn[k] + Math.pow(2, pitch[k] / 12) * cyc * Math.PI * 2 / N);
      phOut.push(phOut[k] + Math.pow(2, flat(k) / 12) * cyc * Math.PI * 2 / N);
      tau.push(tau[k] + 1 / speed(k));
    }
    function lerp(a, kf) { var i0 = Math.min(N - 1, Math.floor(kf)); return a[i0] + (a[i0 + 1] - a[i0]) * (kf - i0); }
    function row(top, h, colour, name, f, upto, head) {
      var mid = top + h / 2, amp = h / 2 - 2, n = Math.round(W / 1.5);
      g.strokeStyle = 'rgba(128,144,168,.25)'; g.lineWidth = 1; g.beginPath(); g.moveTo(b.l, mid + 0.5); g.lineTo(b.r, mid + 0.5); g.stroke();
      for (var pass = 0; pass < 2; pass++) {
        var end = pass ? Math.round(n * XP.clamp(upto, 0, 1)) : n, started = false;
        if (pass && upto >= 1) break;
        g.beginPath();
        for (i = 0; i <= end; i++) { var v = f(i / n); if (v === null) continue; if (started) g.lineTo(b.l + W * i / n, mid - v * amp); else { g.moveTo(b.l + W * i / n, mid - v * amp); started = true; } }
        g.strokeStyle = colour; g.lineWidth = 1.3; g.lineJoin = 'round'; g.globalAlpha = (upto >= 1 || pass) ? 1 : 0.22; g.stroke(); g.globalAlpha = 1;
      }
      if (head !== null) { g.fillStyle = x.col('ink'); g.fillRect(b.l + W * XP.clamp(head, 0, 1) - 0.75, top, 1.5, h); }
      tag(name, b.l, top + 9, colour);
    }
    var showIn = x.step === 0 ? st.seen : x.step === 1 ? Math.max(0.0001, st.learned) : 1;
    row(b.wt, later ? 26 : 34, x.col('a3'), later ? 'IN' : 'THE RECORDING', function (f) { return Math.sin(lerp(phIn, f * (N - 1))) * loud(f); }, x.step === 1 && st.learned <= 0 ? 0 : showIn, x.step === 0 && u > st.seen ? null : u);
    if (!later) return;
    var total = tau[N], len = st.length === 'Follows the speed' ? total / N : 1, scale = len / Math.max(1, len), ptr = 0, head;
    function back(f) {                                   // which moment of the recording is playing at that place in the result
      var want = f / scale * total;
      if (want > total) return null;
      while (ptr < N - 1 && tau[ptr + 1] < want) ptr++;
      return ptr + (want - tau[ptr]) / Math.max(1e-6, tau[ptr + 1] - tau[ptr]);
    }
    if (st.length === 'Follows the speed') {
      head = lerp(tau, u * (N - 1)) / total * scale;
      row(b.wt + 36, 26, x.col('a2'), 'OUT', function (f) { if (f === 0) ptr = 0; var kf = back(f); return kf === null ? null : Math.sin(lerp(phIn, kf)) * loud(kf / (N - 1)); }, 1, head);
    } else row(b.wt + 36, 26, x.col('a2'), 'OUT', function (f) { return Math.sin(lerp(phOut, f * (N - 1))) * loud(f); }, 1, u);
  }

  function carAt() {
    if (x.step === 0) return st.car;
    if (x.step === 1) return st.learned > 0 ? st.learned : 0.06;
    return x.reduced ? 0.3 : XP.clamp((x.since % 4.2) / 3.4, 0, 1);
  }

  function scene(b, u) {
    var g = x.g, cx = px(b, u), y = b.road, mic = px(b, 0.5), s = at(u), i;
    g.strokeStyle = x.col('line'); g.lineWidth = 2; g.beginPath(); g.moveTo(0, y + 16.5); g.lineTo(x.w, y + 16.5); g.stroke();
    // the waves the sound sends out: packed tight where the pitch is high, spread where it is low
    var gap = 13 / Math.pow(2, s / 12);
    for (i = 1; i <= 4; i++) {
      g.strokeStyle = 'rgba(41,208,242,' + (0.55 - i * 0.11) + ')'; g.lineWidth = 1.5;
      g.beginPath(); g.arc(cx, y - 4, 18 + i * gap, Math.PI * 1.08, Math.PI * 1.92); g.stroke();
    }
    // the microphone
    g.strokeStyle = x.col('dim'); g.lineWidth = 2; g.beginPath(); g.moveTo(mic, y + 38); g.lineTo(mic, y + 28); g.stroke();
    g.fillStyle = x.col('ink'); g.beginPath(); if (g.roundRect) g.roundRect(mic - 4, y + 19, 8, 13, 4); else g.rect(mic - 4, y + 19, 8, 13); g.fill();
    label('MICROPHONE', mic + 10, y + 34, x.col('dim'));
    // the car
    g.fillStyle = x.col('a1');
    g.beginPath(); if (g.roundRect) g.roundRect(cx - 24, y - 6, 48, 14, 4); else g.rect(cx - 24, y - 6, 48, 14); g.fill();
    g.beginPath(); g.moveTo(cx - 13, y - 6); g.lineTo(cx - 7, y - 16); g.lineTo(cx + 9, y - 16); g.lineTo(cx + 16, y - 6); g.fill();
    if (st.kind === KINDS[1]) { g.fillStyle = (x.reduced || Math.floor(x.t * 5) % 2) ? x.col('a3') : x.col('a2'); g.fillRect(cx - 3, y - 21, 7, 5); }
    g.fillStyle = x.col('bg'); g.beginPath(); g.arc(cx - 13, y + 9, 6, 0, 7); g.fill(); g.beginPath(); g.arc(cx + 13, y + 9, 6, 0, 7); g.fill();
    g.strokeStyle = x.col('ink'); g.lineWidth = 2; g.beginPath(); g.arc(cx - 13, y + 9, 5, 0, 7); g.stroke(); g.beginPath(); g.arc(cx + 13, y + 9, 5, 0, 7); g.stroke();
  }

  function draw() {
    var g = x.g, b = lay(), u = carAt(), i, s;
    g.clearRect(0, 0, x.w, x.h);
    g.lineWidth = 1;
    for (s = -RANGE; s <= RANGE; s += 2.5) {
      g.strokeStyle = s === 0 ? 'rgba(41,208,242,.26)' : 'rgba(41,208,242,.09)';
      g.beginPath(); g.moveTo(b.l, Math.round(py(b, s)) + 0.5); g.lineTo(b.r, Math.round(py(b, s)) + 0.5); g.stroke();
    }
    label('HIGHER PITCH', b.l, b.t + 10, x.col('dim')); label('LOWER', b.l, b.b - 4, x.col('dim'));
    waves(b, u);
    if (x.step === 0) {
      line(b, function (k) { return pitch[k]; }, x.col('a3'), 3, st.seen);
      if (st.seen < 0.9) label('DRAG THE CAR PAST THE MICROPHONE', b.r, b.t + 10, x.col('a2'), 'right');
    } else if (x.step === 1) {
      line(b, function (k) { return pitch[k]; }, 'rgba(128,144,168,.5)', 2, 1);
      if (st.learned > 0) {
        line(b, function (k) { return pitch[k]; }, x.col('a3'), 3, st.learned);
        g.fillStyle = x.col('a2');
        for (i = 0; i <= (N - 1) * st.learned; i += 4) g.fillRect(px(b, i / (N - 1)) - 2, py(b, pitch[i]) - 2, 4, 4);
        label(st.learned >= 1 ? 'LEARNED' : 'LEARNING', b.r, b.t + 10, x.col('a2'), 'right');
        // the pitch is read three ways; the reading that flattens the sound best is the one used
        var tone = st.kind === KINDS[1], others = tone ? ['VOICE', 'ENGINE'] : ['VOICE', 'TONE'];
        [function (k) { return pitch[k] * 0.45 - 6 + 0.5 * Math.sin(k * 0.9); }, function (k) { return -8.6 + 0.9 * Math.sin(k * 0.37) + (k % 23 < 4 ? 1.5 : 0); }].forEach(function (f, n) {
          g.setLineDash(n ? [3, 5] : []); line(b, f, 'rgba(128,144,168,.55)', 1.5, st.learned); g.setLineDash([]);
          if (st.learned >= 1) label(others[n], b.l + 4 + n * 60, py(b, f(0)) - 8, x.col('dim'));
        });
        if (st.learned >= 1) label((tone ? 'TONE' : 'ENGINE') + ' · PICKED', b.r, py(b, pitch[N - 1]) - 8, x.col('a3'), 'right');
      }
    } else {
      var tp = targetPitch();
      line(b, function (k) { return pitch[k]; }, 'rgba(41,208,242,.45)', 1.5, 1);
      g.setLineDash([5, 5]); g.strokeStyle = x.col('a1'); g.lineWidth = 1;
      g.beginPath(); g.moveTo(b.l, py(b, tp)); g.lineTo(b.r, py(b, tp)); g.stroke(); g.setLineDash([]);
      label(st.target.toUpperCase(), b.r, py(b, tp) - 6, x.col('a1'), 'right');
      line(b, flat, x.col('a2'), 3.5, 1);
      // the playback speed that makes it flat: above the middle line is faster, below is slower
      var top = b.st, bot = b.sb, mid = (top + bot) / 2, total = 0, acc = 0, k;
      for (k = 0; k < N; k++) total += 1 / speed(k);
      var len = st.length === 'Follows the speed' ? total / N : 1;
      label('PLAYBACK SPEED', b.l, top - 6, x.col('dim'));
      if (x.step >= 3) label('LENGTH ' + Math.round(len * 100) + '%', b.r, top - 6, x.col('ink'), 'right');
      g.strokeStyle = 'rgba(128,144,168,.5)'; g.lineWidth = 1; g.beginPath(); g.moveTo(b.l, mid + 0.5); g.lineTo(b.r, mid + 0.5); g.stroke();
      g.beginPath(); g.moveTo(b.l, mid);
      for (i = 0; i < N; i++) g.lineTo(px(b, i / (N - 1)), mid - XP.clamp(Math.log(speed(i)) / Math.LN2 * 2.2, -1, 1) * (bot - top) / 2);
      g.lineTo(b.r, mid); g.closePath(); g.fillStyle = 'rgba(255,138,31,.55)'; g.fill();
      if (x.step !== 4) { label('FASTER', b.r, top + 9, x.col('dim'), 'right'); label('SLOWER', b.r, bot, x.col('dim'), 'right'); }
      if (x.step === 4) {
        // evenly spaced moments of the sound, drawn where they land in the result
        g.fillStyle = x.col('ink');
        for (k = 0; k < N; k++) {
          if (k % 8 === 0) {
            var where = st.length === 'Follows the speed' ? acc / total * len : k / N;
            g.fillRect(b.l + (b.r - b.l) * XP.clamp(where / Math.max(1, len), 0, 1) - 1, bot + 5, 2, 10);
          }
          acc += 1 / speed(k);
        }
      }
    }
    // where the car is now, on the line it made
    var idx = Math.round(u * (N - 1));
    if (x.step !== 0 || u <= st.seen + 0.001) {
      g.fillStyle = x.col('a3'); g.beginPath(); g.arc(px(b, u), py(b, pitch[idx]), x.step >= 2 ? 3.5 : 5.5, 0, 7); g.fill();
      if (x.step >= 2) { g.fillStyle = x.col('a2'); g.beginPath(); g.arc(px(b, u), py(b, flat(idx)), 5.5, 0, 7); g.fill(); }
    }
    scene(b, u);
  }

  function dragCar(p) {
    var b = lay();
    st.car = XP.clamp((p.x - b.l) / (b.r - b.l), 0, 1);
    st.seen = Math.max(st.seen, st.car);
  }
  return {
    enter: function (step) {
      if (step === 0) {
        x.choice('What is passing', KINDS, st.kind, function (v) { preset(v); st.car = st.seen = 0.06; });
        x.button('Drive it past', function () { st.car = st.seen = 0.04; x.tween(st, 'car', 1, 2200); x.tween(st, 'seen', 1, 2200); }, 'go');
      } else if (step === 1) {
        st.learned = 0;
        x.button('Learn', function () { st.learned = 0.001; x.tween(st, 'learned', 1, 2400); }, 'go');
      } else {
        st.learned = 1;
        if (step === 2) {
          st.amount = 0;
          var input = x.slider('Amount', 0, 100, 0, 1, function (v) { st.amount = v / 100; }, function (v) { return Math.round(v) + '%'; });
          x.tween(st, 'amount', 1, 1400, function () { input.value = 100; input.dispatchEvent(new Event('input')); });
        } else st.amount = 1;
        if (step === 3) x.choice('Hold it at', ['Top', 'Middle', 'Bottom', 'Start'], st.target, function (v) { st.target = v; });
        if (step === 4) x.choice('Length', ['Follows the speed', 'Keeps its timing'], st.length, function (v) { st.length = v; });
      }
    },
    down: function (p) { if (x.step === 0) dragCar(p); },
    move: function (p, held) { if (held && x.step === 0) dragCar(p); },
    draw: draw
  };
});
