// Pitch Flattener: a pitch line you can draw, learn, flatten and hold at a pitch.
XP.scene('pitchflattener', function (x) {
  'use strict';
  x.useCanvas();
  var N = 96, DUR = 3, RANGE = 10, BASE = 220;
  var pitch = new Float32Array(N), amp = new Float32Array(N);
  var st = { sound: 'Pass-by', learned: 0, amount: 0, target: 'Middle', length: 'Follows the speed', play: null };
  var drawnAt = -1;

  function preset(name) {
    st.sound = name;
    for (var i = 0; i < N; i++) {
      var t = i / (N - 1);
      if (name === 'Pass-by') { pitch[i] = -3.5 * Math.tanh((t - 0.5) * 9); amp[i] = 0.25 + 0.75 * Math.exp(-Math.pow(t - 0.5, 2) / 0.03); }
      else if (name === 'Siren') { pitch[i] = 7.5 * Math.sin(t * Math.PI * 2 * 2.25); amp[i] = 0.8; }
      else { pitch[i] = -8 + 16 * Math.pow(t, 1.25) - (t > 0.55 && t < 0.62 ? 3 * Math.sin((t - 0.55) / 0.07 * Math.PI) : 0); amp[i] = 0.55 + 0.4 * t; }
    }
  }
  preset('Pass-by');

  function targetPitch() {
    var lo = Infinity, hi = -Infinity;
    for (var i = 0; i < N; i++) { lo = Math.min(lo, pitch[i]); hi = Math.max(hi, pitch[i]); }
    return st.target === 'Top' ? hi : st.target === 'Bottom' ? lo : st.target === 'Start' ? pitch[0] : (lo + hi) / 2;
  }
  function flat(i) { return pitch[i] + st.amount * (targetPitch() - pitch[i]); }
  function speed(i) { return Math.pow(2, (flat(i) - pitch[i]) / 12); }   // how fast the playback runs at that moment
  function outLength() {
    if (st.length !== 'Follows the speed') return DUR;
    var sum = 0; for (var i = 0; i < N; i++) sum += 1 / speed(i);
    return DUR * sum / N;
  }

  // ---- drawing ----
  function box() { var m = x.w < 520 ? 14 : 26; return { l: m + 22, r: x.w - m, t: 22, b: x.h - (x.step >= 2 ? 104 : 34) }; }
  function px(b, i) { return b.l + (b.r - b.l) * i / (N - 1); }
  function py(b, s) { return (b.t + b.b) / 2 - (b.b - b.t) / 2 * XP.clamp(s / RANGE, -1, 1); }
  function line(b, f, colour, width, upto) {
    var g = x.g; g.beginPath();
    var n = Math.round((N - 1) * (upto === undefined ? 1 : upto));
    for (var i = 0; i <= n; i++) { if (i) g.lineTo(px(b, i), py(b, f(i))); else g.moveTo(px(b, i), py(b, f(i))); }
    g.strokeStyle = colour; g.lineWidth = width; g.lineJoin = 'round'; g.lineCap = 'round'; g.stroke();
  }
  function draw() {
    var g = x.g, b = box(), i;
    g.clearRect(0, 0, x.w, x.h);
    // the grid: a line for every two semitones, a tick for every half second
    g.lineWidth = 1;
    for (var s = -RANGE; s <= RANGE; s += 2) {
      g.strokeStyle = s === 0 ? 'rgba(41,208,242,.28)' : 'rgba(41,208,242,.10)';
      g.beginPath(); g.moveTo(b.l, py(b, s) + 0.5); g.lineTo(b.r, py(b, s) + 0.5); g.stroke();
    }
    for (i = 0; i <= 6; i++) {
      var gx = Math.round(b.l + (b.r - b.l) * i / 6) + 0.5;
      g.strokeStyle = 'rgba(41,208,242,.10)'; g.beginPath(); g.moveTo(gx, b.t); g.lineTo(gx, b.b); g.stroke();
    }
    g.fillStyle = x.col('dim'); g.font = x.font(10, 'mono'); g.textBaseline = 'middle';
    g.save(); g.translate(b.l - 22, (b.t + b.b) / 2); g.rotate(-Math.PI / 2); g.textAlign = 'center'; g.fillText('PITCH', 0, 0); g.restore();
    g.textAlign = 'right'; g.fillText('+' + RANGE, b.l - 5, py(b, RANGE) + 4); g.fillText('-' + RANGE, b.l - 5, py(b, -RANGE) - 4);
    if (x.step < 2) {
      g.textAlign = 'left'; g.fillText('TIME', b.l, b.b + 14);
      g.textAlign = 'right'; g.fillText(DUR.toFixed(1) + ' S', b.r, b.b + 14);
    }

    // the sound's loudness, as a faint shape behind its line
    g.beginPath();
    for (i = 0; i < N; i++) g.lineTo(px(b, i), py(b, pitch[i]) - amp[i] * 16);
    for (i = N - 1; i >= 0; i--) g.lineTo(px(b, i), py(b, pitch[i]) + amp[i] * 16);
    g.closePath(); g.fillStyle = 'rgba(41,208,242,.10)'; g.fill();

    var learning = x.step === 1 && st.learned > 0 && st.learned < 1;
    var known = x.step === 0 ? 1 : x.step === 1 ? st.learned : 1;
    line(b, function (k) { return pitch[k]; }, x.step >= 2 ? 'rgba(41,208,242,.45)' : (x.step === 1 ? 'rgba(128,144,168,.5)' : x.col('a3')), x.step >= 2 ? 1.5 : 2.5);
    if (x.step === 1 && known > 0) {
      line(b, function (k) { return pitch[k]; }, x.col('a3'), 2.5, known);
      g.fillStyle = x.col('a2');
      for (i = 0; i <= (N - 1) * known; i += 4) g.fillRect(px(b, i) - 2, py(b, pitch[i]) - 2, 4, 4);
      if (learning) {
        var sx = b.l + (b.r - b.l) * known;
        g.fillStyle = 'rgba(198,240,58,.16)'; g.fillRect(sx - 26, b.t, 26, b.b - b.t);
        g.fillStyle = x.col('a2'); g.fillRect(sx - 1, b.t, 2, b.b - b.t);
      }
    }
    if (x.step >= 2) {
      var tp = targetPitch();
      g.setLineDash([5, 5]); g.strokeStyle = x.col('a1'); g.lineWidth = 1;
      g.beginPath(); g.moveTo(b.l, py(b, tp)); g.lineTo(b.r, py(b, tp)); g.stroke(); g.setLineDash([]);
      g.fillStyle = x.col('a1'); g.textAlign = 'right'; g.fillText(st.target.toUpperCase(), b.r - 4, py(b, tp) - 9);
      line(b, flat, x.col('a2'), 3);

      // the playback speed that makes it flat: above the middle line is faster, below is slower
      var top = b.b + 32, bot = x.h - 18, mid = (top + bot) / 2, len = st.length === 'Follows the speed' ? outLength() / DUR : 1;
      g.fillStyle = x.col('dim'); g.textAlign = 'left'; g.fillText('PLAYBACK SPEED', b.l, top - 8);
      g.textAlign = 'right';
      g.fillText(x.step === 4 ? 'LENGTH ' + (DUR * len).toFixed(2) + ' S' : '', b.r, top - 8);
      g.strokeStyle = 'rgba(128,144,168,.5)'; g.beginPath(); g.moveTo(b.l, mid + 0.5); g.lineTo(b.r, mid + 0.5); g.stroke();
      g.beginPath(); g.moveTo(b.l, mid);
      for (i = 0; i < N; i++) g.lineTo(px(b, i), mid - XP.clamp(Math.log(speed(i)) / Math.log(2) * 2.2, -1, 1) * (bot - top) / 2);
      g.lineTo(b.r, mid); g.closePath(); g.fillStyle = 'rgba(255,138,31,.5)'; g.fill();
      if (x.step === 4) {
        // twelve evenly spaced moments of the sound, drawn where they land in the result
        var acc = 0, total = 0, k;
        for (k = 0; k < N; k++) total += 1 / speed(k);
        g.fillStyle = x.col('ink');
        for (k = 0; k < N; k++) {
          if (k % 8 === 0) {
            var where = st.length === 'Follows the speed' ? acc / total * len : k / N;
            g.fillRect(b.l + (b.r - b.l) * XP.clamp(where / Math.max(1, len), 0, 1) - 1, bot - 8, 2, 14);
          }
          acc += 1 / speed(k);
        }
      }
    }
    if (x.step === 0 && st.sound !== 'Yours') {
      g.fillStyle = x.col('dim'); g.textAlign = 'center';
      g.fillText('DRAG ACROSS THE GRID TO DRAW YOUR OWN', (b.l + b.r) / 2, b.t - 8);
    }
    // the playhead, while a sound plays
    var ctx = x.ctx;
    if (st.play && ctx && !x.reduced) {
      var k2 = (ctx.currentTime - st.play.t0) / st.play.dur;
      if (k2 >= 0 && k2 <= 1) { g.fillStyle = x.col('ink'); g.fillRect(b.l + (b.r - b.l) * k2 - 1, b.t, 2, b.b - b.t); }
      else if (k2 > 1) st.play = null;
    }
  }

  // ---- sound: one voice that follows the line ----
  var voice = null;
  function stop() {
    if (!voice) return;
    try { voice.o1.stop(); voice.o2.stop(); } catch (e) {}
    voice = null; st.play = null;
  }
  function play(flattened) {
    var ctx = x.ensureSound(); if (!ctx) return;
    stop();
    var M = 128, f = new Float32Array(M), a = new Float32Array(M), i;
    var warp = flattened && st.length === 'Follows the speed';
    var dur = warp ? outLength() : DUR;
    // where each moment of the result comes from in the sound
    var cum = [0];
    for (i = 0; i < N; i++) cum.push(cum[i] + 1 / speed(i));
    for (i = 0; i < M; i++) {
      var k = i / (M - 1), idx;
      if (warp) {
        var want = k * cum[N], j = 0;
        while (j < N - 1 && cum[j + 1] < want) j++;
        idx = j;
      } else idx = Math.min(N - 1, Math.round(k * (N - 1)));
      f[i] = BASE * Math.pow(2, (flattened ? flat(idx) : pitch[idx]) / 12);
      a[i] = amp[idx] * 0.5 * Math.min(1, i / 4, (M - 1 - i) / 4);
    }
    var t0 = ctx.currentTime + 0.05;
    var o1 = ctx.createOscillator(), o2 = ctx.createOscillator(), lp = ctx.createBiquadFilter(), gain = ctx.createGain(), half = ctx.createGain();
    o1.type = 'sawtooth'; o2.type = 'square';
    lp.type = 'lowpass'; lp.frequency.value = 1700; lp.Q.value = 0.7;
    half.gain.value = 0.35;
    o1.frequency.setValueCurveAtTime(f, t0, dur);
    o2.frequency.setValueCurveAtTime(f.map(function (v) { return v / 2; }), t0, dur);
    gain.gain.setValueAtTime(0, ctx.currentTime);
    gain.gain.setValueCurveAtTime(a, t0, dur);
    o1.connect(lp); o2.connect(half); half.connect(lp); lp.connect(gain); gain.connect(x.out);
    o1.start(t0); o2.start(t0); o1.stop(t0 + dur + 0.05); o2.stop(t0 + dur + 0.05);
    voice = { o1: o1, o2: o2 };
    st.play = { t0: t0, dur: dur };
  }

  function sketch(p) {
    var b = box();
    var i = Math.round(XP.clamp((p.x - b.l) / (b.r - b.l), 0, 1) * (N - 1));
    var s = XP.clamp(-((p.y - (b.t + b.b) / 2) / ((b.b - b.t) / 2)) * RANGE, -RANGE, RANGE);
    if (st.sound !== 'Yours') { st.sound = 'Yours'; for (var k = 0; k < N; k++) amp[k] = 0.75; }
    if (drawnAt < 0) drawnAt = i;
    var from = Math.min(drawnAt, i), to = Math.max(drawnAt, i), s0 = pitch[drawnAt];
    for (var j = from; j <= to; j++) pitch[j] = from === to ? s : XP.lerp(drawnAt === from ? s0 : s, drawnAt === from ? s : s0, (j - from) / (to - from));
    pitch[i] = s; drawnAt = i;
    st.learned = 0;
  }

  return {
    sound: function (on) { if (!on) stop(); },
    enter: function (step) {
      stop();
      if (step === 0) {
        x.drag('none');
        x.choice('Sound', ['Pass-by', 'Siren', 'Engine'], st.sound, function (v) { preset(v); st.learned = 0; });
        x.button('Play it', function () { play(false); }, 'go');
      } else if (step === 1) {
        x.button('Learn', function () {
          st.learned = 0.001; play(false);
          x.tween(st, 'learned', 1, DUR * 1000);
        }, 'go');
      } else {
        st.learned = 1;
        if (step === 2) {
          st.amount = 0;
          var input = x.slider('Amount', 0, 100, 0, 1, function (v) { st.amount = v / 100; }, function (v) { return Math.round(v) + '%'; });
          x.tween(st, 'amount', 1, 1400, function () { input.value = 100; input.dispatchEvent(new Event('input')); });
        } else st.amount = 1;
        if (step === 3) x.choice('Hold it at', ['Top', 'Middle', 'Bottom', 'Start'], st.target, function (v) { st.target = v; });
        if (step === 4) x.choice('Length', ['Follows the speed', 'Keeps its timing'], st.length, function (v) { st.length = v; });
        x.button('Play the sound', function () { play(false); });
        x.button('Play it flat', function () { play(true); }, 'go');
      }
    },
    down: function (p) { if (x.step === 0) { drawnAt = -1; sketch(p); } },
    move: function (p, held) { if (held && x.step === 0) sketch(p); },
    up: function () { drawnAt = -1; },
    draw: draw
  };
});
