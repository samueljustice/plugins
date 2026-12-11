// Reversinator, with letters standing in for sound: the word you type runs down the plug-in's road from NOW
// into the past, each read head is a gate of light sweeping back along it, and the rows above the road are
// what each head plays.
XP.scene('reversinator', function (x) {
  'use strict';
  x.useCanvas();
  var RATE = 3, MODES = ['Reverse Playback', 'Forward Backwards', 'Reverse Repeat'];
  var st = { text: 'HELLO WORLD ', time: 2, mode: 0, reversing: true, rev: 1 };

  function clock() { return x.reduced ? 7.4 : x.t + 4; }
  function letter(time) { var L = st.text.length, i = Math.floor(time * RATE); return st.text.charAt(((i % L) + L) % L); }
  // The sound each letter stands for: a burst that starts hard and dies away, so backwards it swells and stops dead.
  function sig(time) {
    var L = st.text.length, n = Math.floor(time * RATE), p = time * RATE - n, ch = st.text.charCodeAt(((n % L) + L) % L);
    if (ch === 32) return 0;
    return Math.min(1, p / 0.04) * Math.exp(-3.4 * p) * Math.sin(Math.PI * 2 * (3 + ch % 4) * p);
  }
  function win(p) { return Math.pow(Math.sin(Math.PI * p), 2); }
  // The heads at a moment: how far back each is reading (seconds), how loud it is, and which row it is drawn on.
  function heads(at) {
    var T = st.time, p = (((at / T) % 1) + 1) % 1, q = (p + 0.5) % 1;      // times before the scene started are negative
    if (st.mode === 0) return [{ d: 2 * T * p, w: win(p), row: 0 }, { d: 2 * T * q, w: win(q), row: 1 }];
    if (st.mode === 1) return [{ d: 0, w: 1 - win(p), row: 0, now: true }, { d: 2 * T * p, w: win(p), row: 1 }];
    return [{ d: 2 * T * p, w: win(p), row: 0 }, { d: 2 * T * q + T / 2, w: win(q) * 0.75, row: 1, repeat: true }];
  }
  function rowNames() {
    if (x.step === 0 || st.rev < 0.5) return ['IN'];
    return st.mode === 0 ? ['HEAD 1', 'HEAD 2'] : st.mode === 1 ? ['FORWARDS', 'BACKWARDS'] : ['BACKWARDS', 'ITS REPEAT'];
  }

  function draw() {
    var g = x.g, w = x.w, h = x.h, cx = w / 2, now = clock(), names = rowNames(), i, k;
    var PITCH = 52, hz = x.step > 0 ? 228 : 134, bottom = h - 22, span = Math.max(4.6, st.time * 2.6), col = st.rev > 0.5 ? x.col('a1') : x.col('dim');
    g.clearRect(0, 0, w, h);
    function sy(d) { return hz + (bottom - hz) / (1 + d * 3.4 / span); }      // seconds back -> height on screen
    function sc(d) { return (sy(d) - hz) / (bottom - hz); }                   // and how big things are there
    var maxHalf = Math.min(w * 0.4, 250), showHeads = x.step > 0 && st.rev > 0.5, hs = showHeads ? heads(now) : [];

    // what comes out: a row for each head, the newest letter on the right, brighter where that head is louder
    var slot = x.w < 520 ? 17 : 21, left = x.w < 520 ? 74 : 104, count = Math.floor((w - left - 10) / slot), frac = now * RATE - Math.floor(now * RATE);
    g.textBaseline = 'middle';
    names.forEach(function (nm, row) {
      var y = 22 + row * PITCH;
      g.font = x.font(10, 'mono', 500); g.textAlign = 'left'; g.fillStyle = row && st.mode === 2 ? x.col('a5') : row === 0 && st.mode === 1 && showHeads ? x.col('a3') : col;
      g.fillText(nm, 12, y);
      g.font = x.font(x.w < 520 ? 17 : 20, 'mono', 700); g.textAlign = 'center';
      for (k = 0; k < count; k++) {
        var at = (Math.floor(now * RATE) - k + 0.5) / RATE, ch, a;
        if (!showHeads) { ch = letter(at); a = 1; }
        else { var hd = heads(at)[row]; ch = letter(at - hd.d); a = hd.w; }
        g.globalAlpha = XP.clamp(a, 0.06, 1) * Math.min(1, (count - k) / 4);
        g.fillText(ch, w - 14 - (k + frac) * slot, y);
      }
      g.globalAlpha = 1;
      // the same row as a waveform, inside the window that fades its head in and out
      var wy = y + 25, wa = 12, xx, tm, hd2, v, started = false, rowCol = g.fillStyle = row && st.mode === 2 ? x.col('a5') : row === 0 && st.mode === 1 && showHeads ? x.col('a3') : col;
      if (showHeads) {
        g.beginPath();
        for (xx = left; xx <= w - 10; xx += 3) { tm = now - ((w - 14 - xx) / slot - 0.5) / RATE; g.lineTo(xx, wy - heads(tm)[row].w * wa); }
        for (xx = w - 10; xx >= left; xx -= 3) { tm = now - ((w - 14 - xx) / slot - 0.5) / RATE; g.lineTo(xx, wy + heads(tm)[row].w * wa); }
        g.closePath(); g.globalAlpha = 0.16; g.fill(); g.globalAlpha = 1;
      }
      g.beginPath();
      for (xx = left; xx <= w - 10; xx += 1.25) {
        tm = now - ((w - 14 - xx) / slot - 0.5) / RATE;
        if (showHeads) { hd2 = heads(tm)[row]; v = sig(tm - hd2.d) * hd2.w; } else v = sig(tm);
        if (started) g.lineTo(xx, wy - v * wa); else { g.moveTo(xx, wy - v * wa); started = true; }
      }
      g.strokeStyle = rowCol; g.lineWidth = 1.2; g.lineJoin = 'round'; g.stroke();
    });

    // The mechanism, on the same time axis as the rows above: each head's delay. It ramps from zero to twice TIME,
    // so the head reads backwards at normal speed, and jumps back while its window is shut.
    if (x.step > 0) {
      var dt = 132, db = 198, top2 = st.mode === 2 && showHeads ? 2.5 : 2, xr = w - 10, px, pd, seg;
      function dy(dl) { return db - (db - dt) * dl / (top2 * st.time); }
      function tmAt(xx) { return now - ((w - 14 - xx) / slot - 0.5) / RATE; }
      g.font = x.font(10, 'mono', 500); g.textAlign = 'left'; g.textBaseline = 'middle'; g.fillStyle = x.col('dim');
      g.fillText('DELAY', 12, (dt + db) / 2); g.font = x.font(9, 'mono');
      g.fillText(x.w < 520 ? '2×TIME' : '2 × TIME', 12, dy(2 * st.time)); g.fillText('0', 12, db);
      g.strokeStyle = 'rgba(236,231,221,.16)'; g.lineWidth = 1; g.setLineDash([3, 4]);
      g.beginPath(); g.moveTo(left, Math.round(dy(2 * st.time)) + 0.5); g.lineTo(xr, Math.round(dy(2 * st.time)) + 0.5); g.stroke(); g.setLineDash([]);
      g.beginPath(); g.moveTo(left, db + 0.5); g.lineTo(xr, db + 0.5); g.stroke();
      if (!showHeads) {
        g.strokeStyle = x.col('dim'); g.lineWidth = 2; g.beginPath(); g.moveTo(left, db); g.lineTo(xr, db); g.stroke();
        g.font = x.font(9, 'mono', 500); g.textAlign = 'right'; g.fillText('REVERSER OFF: NO DELAY', xr, db - 10);
      } else {
        // where head 1's sweep last jumped back
        var jt = Math.floor(now / st.time) * st.time, jx = w - 14 - ((now - jt) * RATE + 0.5) * slot;
        {
          if (jx > left + 4) {
            g.strokeStyle = 'rgba(236,231,221,.4)'; g.setLineDash([2, 3]); g.beginPath(); g.moveTo(jx + 0.5, 14); g.lineTo(jx + 0.5, db); g.stroke(); g.setLineDash([]);
            if (x.w >= 520 && jx > left + 190) { g.font = x.font(9, 'mono', 500); g.fillStyle = x.col('ink'); g.textAlign = 'right'; g.fillText('THE SWEEP JUMPS BACK: WINDOW SHUT', jx - 6, dt + 2); }
          }
        }
        names.forEach(function (nm, row) {
          var c = row && st.mode === 2 ? x.col('a5') : row === 0 && st.mode === 1 ? x.col('a3') : col;
          g.strokeStyle = c; g.lineWidth = 2; px = null;
          for (seg = left; seg <= xr; seg += 2) {
            var hh = heads(tmAt(seg))[row];
            if (px !== null && Math.abs(hh.d - pd) < st.time) { g.globalAlpha = XP.clamp(hh.w, 0.1, 1); g.beginPath(); g.moveTo(px, dy(pd)); g.lineTo(seg, dy(hh.d)); g.stroke(); }
            px = seg; pd = hh.d;
          }
          g.globalAlpha = 1;
          var hn = heads(now)[row]; g.fillStyle = c; g.globalAlpha = XP.clamp(hn.w, 0.25, 1); g.beginPath(); g.arc(Math.min(xr, w - 14 - 0.5 * slot), dy(hn.d), 3.5, 0, 7); g.fill(); g.globalAlpha = 1;
        });
      }
    }

    // stars out of the horizon
    var r = XP.rng(9);
    for (i = 0; i < 40; i++) {
      var ang = Math.PI + r() * Math.PI, sp = 0.3 + r() * 0.8, ph = (r() + (x.reduced ? 0 : x.t * sp * 0.12 * (0.15 + st.rev))) % 1;
      g.fillStyle = 'rgba(236,231,221,' + (0.1 + ph * 0.4) + ')'; g.fillRect(cx + Math.cos(ang) * ph * w * 0.7, hz - 4 + Math.sin(ang) * ph * 18, 1.5, 1.5);
    }
    // the road, with a line across for every second
    g.beginPath(); g.moveTo(cx - maxHalf, bottom); g.lineTo(cx - maxHalf * sc(span), sy(span)); g.lineTo(cx + maxHalf * sc(span), sy(span)); g.lineTo(cx + maxHalf, bottom); g.closePath();
    var grad = g.createLinearGradient(0, hz, 0, bottom);
    grad.addColorStop(0, 'rgba(59,157,242,0)'); grad.addColorStop(1, st.rev > 0.5 ? 'rgba(59,157,242,.2)' : 'rgba(145,139,128,.18)');
    g.fillStyle = grad; g.fill();
    g.font = x.font(10, 'mono');
    for (var d = 1; d <= span; d++) {
      var yy = Math.round(sy(d)) + 0.5, hw = maxHalf * sc(d);
      g.strokeStyle = 'rgba(236,231,221,.16)'; g.lineWidth = 1; g.beginPath(); g.moveTo(cx - hw, yy); g.lineTo(cx + hw, yy); g.stroke();
      if (d <= 2) { g.fillStyle = x.col('dim'); g.textAlign = 'left'; g.fillText(d + ' S AGO', cx + hw + 8, yy); }
    }
    // the letters lying on the road, each where it is in the past
    g.textAlign = 'center';
    var first = Math.floor(now * RATE);
    for (k = 0; k <= span * RATE; k++) {
      var when = (first - k + 0.5) / RATE, ago = now - when, size = 38 * sc(ago);
      if (ago < 0 || size < 10) continue;
      var lit = 0;
      hs.forEach(function (hd) { if (!hd.now) lit = Math.max(lit, hd.w * XP.clamp(1 - Math.abs(hd.d - ago) * RATE, 0, 1)); });
      g.font = x.font(size, 'mono', 700);
      g.fillStyle = x.col('ink'); g.globalAlpha = 0.28 + 0.72 * lit; g.fillText(letter(when), cx, sy(ago) - size * 0.1);
    }
    g.globalAlpha = 1;
    g.strokeStyle = x.col('a3'); g.lineWidth = 2.5; g.beginPath(); g.moveTo(cx - maxHalf * 1.06, bottom); g.lineTo(cx + maxHalf * 1.06, bottom); g.stroke();
    g.font = x.font(10, 'mono', 500); g.fillStyle = x.col('a3'); g.textAlign = 'left'; g.fillText('NOW', cx - maxHalf * 1.06, bottom + 11);
    // the gates
    hs.forEach(function (hd) {
      var y = sy(hd.d), s = sc(hd.d), hw = maxHalf * s * 1.03, tall = 46 * s + 5, a = 0.12 + 0.88 * hd.w, c = hd.now ? x.col('a3') : hd.repeat ? x.col('a5') : col;
      g.globalAlpha = a; g.fillStyle = c;
      g.fillRect(cx - hw, y - 1.5, hw * 2, 3); g.fillRect(cx - hw - 3, y - tall, 3, tall); g.fillRect(cx + hw, y - tall, 3, tall);
      g.globalAlpha = a * 0.16; g.fillRect(cx - hw, y - tall, hw * 2, tall); g.globalAlpha = 1;
    });
    if (x.step > 0) {
      g.font = x.font(10, 'mono', 500); g.textAlign = 'right'; g.fillStyle = col;
      g.fillText((st.reversing ? 'REVERSING' : 'FORWARDS') + '  TIME ' + st.time.toFixed(2) + ' S', w - 12, bottom + 11);
    }
  }

  return {
    enter: function (step) {
      if (step === 0) {
        var wrap = document.createElement('label'), name = document.createElement('span'), input = document.createElement('input');
        wrap.className = 'xp-s'; name.textContent = 'Your word'; input.type = 'text'; input.maxLength = 14; input.className = 'xp-in';
        input.value = st.text.trim(); input.autocapitalize = 'characters'; input.spellcheck = false;
        input.addEventListener('input', function () { st.text = (input.value.toUpperCase().replace(/[^A-Z0-9 !?']/g, '') || 'HELLO') + ' '; x.redraw(); });
        wrap.appendChild(name); wrap.appendChild(input); x.controls.appendChild(wrap);
      }
      if (step >= 1 && step <= 3) { st.mode = step - 1; st.reversing = true; st.rev = 1; st.time = 2; }
      if (step === 4) {
        x.choice('Mode', MODES, MODES[st.mode], function (v) { st.mode = MODES.indexOf(v); });
        x.slider('Time', 0.5, 4, st.time, 0.05, function (v) { st.time = v; }, function (v) { return v.toFixed(2) + ' s'; });
        x.toggle('Reverser', st.reversing, function (on) { st.reversing = on; x.tween(st, 'rev', on ? 1 : 0, 250); });
      }
    },
    draw: draw
  };
});
