// Roarschach: a drawn voice through a chain of modules you can switch, reorder and roll, under an ink blot
// that gathers out of cloud as the voice sounds.
XP.scene('roarschach', function (x) {
  'use strict';
  x.useCanvas();
  var PERIOD = 2.5, LEN = 1.15;
  var mods = [
    { id: 'pitch', name: 'Pitch & throat', on: false, amt: 0.5 },
    { id: 'speaker', name: 'Small speaker', on: false, amt: 0.5 },
    { id: 'ring', name: 'Ring mod', on: false, amt: 0.4 },
    { id: 'growl', name: 'Growl', on: false, amt: 0.5 },
    { id: 'tube', name: 'Tube', on: false, amt: 0.6 },
    { id: 'sub', name: 'Tracked sub', on: false, amt: 0.6 }
  ];
  var st = { sel: null, level: 0, form: 0 };

  var said = -1, loud = 1;
  function env(k) {   // the voice's loudness through one "ah", k in seconds; every "ah" has its own length and weight
    if (k < 0 || k > LEN) return 0;
    return loud * Math.min(1, k / 0.07) * Math.min(1, (LEN - k) / 0.35) * (0.85 + 0.15 * Math.sin(k * 19));
  }
  function on(id) { var m = mods.filter(function (q) { return q.id === id; })[0]; return m.on ? m : null; }

  function idx(id) { for (var i = 0; i < mods.length; i++) if (mods[i].id === id) return i; return 0; }
  function now() { return x.reduced ? 0.4 : x.t % PERIOD; }   // seconds into the current "ah"

  // ---- the blot: a field of soft blobs and their mirror image, dark where it is dense ----
  var FW = 132, FH = 76, field = document.createElement('canvas'), fg, img, blobs = [], r = XP.rng(51);
  field.width = FW; field.height = FH; fg = field.getContext('2d'); img = fg.createImageData(FW, FH);
  for (var b = 0; b < 20; b++) blobs.push({ x: 0, y: 0.5, r: 0.05, tx: 0, ty: 0.5, tr: 0.05, p: r() * 6.3, s: 0.3 + r() * 0.6, wx: 0.2 + r() * 0.3, wy: r() * 0.6 - 0.3 });
  // A new blot for each "ah": while the last one is still cloud, every blob is given somewhere new to gather.
  function reshape(n) {
    var q = XP.rng(n * 7919 + 13), wide = 0.13 + q() * 0.22, high = 0.3 + q() * 0.36, mid = 0.5 + (q() - 0.5) * 0.12;
    loud = 0.8 + q() * 0.2; LEN = 1.05 + q() * 0.6;
    blobs.forEach(function (bl, i) {
      // a few always sit on the fold, so the two halves join; some shrink to specks, so the outline changes
      bl.tx = i < 3 ? q() * 0.03 : 0.02 + q() * wide;
      bl.ty = mid + (q() - 0.5) * (i < 3 ? 0.22 : high); bl.tr = i < 3 ? 0.06 + q() * 0.04 : q() < 0.3 ? 0.015 + q() * 0.02 : 0.032 + q() * 0.058;
      bl.wx = 0.15 + q() * 0.4; bl.wy = q() * 0.7 - 0.35; bl.p = q() * 6.3;
      if (said < 0) { bl.x = bl.tx; bl.y = bl.ty; bl.r = bl.tr; }
    });
    said = n;
  }
  reshape(0);
  function blot(top, height) {
    var g = x.g, t = x.t, f = st.form, lv = st.level, d = img.data, i, bx = [], by = [], br = [];
    var n = x.reduced ? 0 : Math.floor(x.t / PERIOD), ease = x.reduced ? 1 : 0.05;
    if (n !== said) reshape(n);
    for (i = 0; i < blobs.length; i++) {
      var q = blobs[i], spread = 1 - f;
      q.x += (q.tx - q.x) * ease; q.y += (q.ty - q.y) * ease; q.r += (q.tr - q.r) * ease;
      bx.push((q.x + spread * q.wx + 0.012 * Math.sin(t * q.s + q.p)) * FW);
      by.push((q.y + spread * q.wy + 0.03 * Math.sin(t * q.s * 0.7 + q.p * 2) - lv * 0.03 * Math.sin(q.p)) * FH);
      br.push(q.r * FH * (0.75 + 0.3 * f + 0.45 * lv * (0.5 + 0.5 * Math.sin(q.p * 3))));
    }
    var k = 0, half = FW / 2;
    for (var py = 0; py < FH; py++) {
      for (var px = 0; px < FW; px++) {
        var mx = px < half ? half - px : px - half + 1, v = 0;
        for (i = 0; i < blobs.length; i++) { var dx = mx - bx[i], dy = py - by[i]; v += br[i] * br[i] / (dx * dx + dy * dy + 6); }
        var ink = XP.clamp((v - 1.3) * 3.6, 0, 1) * (0.25 + 0.75 * f), cloud = XP.clamp((v - 0.42) * 1.4, 0, 1) * 0.34;
        var edge = Math.min(1, Math.min(px, FW - 1 - px) / 22) * Math.min(1, Math.min(py, FH - 1 - py) / 12);
        var a = Math.max(ink * 0.95, cloud) * edge * edge * (3 - 2 * edge);
        d[k] = 27 + (1 - ink) * 70; d[k + 1] = 21 + (1 - ink) * 62; d[k + 2] = 20 + (1 - ink) * 66; d[k + 3] = a * 255;
        k += 4;
      }
    }
    fg.putImageData(img, 0, 0);
    var w = Math.min(x.w, height * FW / FH * 1.25);
    g.imageSmoothingEnabled = true; g.imageSmoothingQuality = 'high';
    g.drawImage(field, (x.w - w) / 2, top, w, height);
  }
  // The chain as a row of boxes: the voice, then each module that is on, in order, each with the voice as it
  // leaves that box drawn under it.
  var SHORT = { pitch: 'PITCH', speaker: 'SPEAKER', ring: 'RING', growl: 'GROWL', tube: 'TUBE', sub: 'SUB' };
  function voice(a) { return (Math.sin(a) + 0.55 * Math.sin(2 * a + 0.6) + 0.3 * Math.sin(5 * a + 1.1) + 0.18 * Math.sin(7 * a)) / 1.6; }
  function through(a, chain, upto) {
    var y = voice(a);
    for (var k = 0; k < upto; k++) {
      var m = chain[k];
      if (m.id === 'ring') y *= Math.sin(a * (0.35 + m.amt * 2.4));
      else if (m.id === 'growl') { var sw = (a * (0.18 + m.amt * 0.3) / (Math.PI * 2)) % 1; y = Math.tanh(y * (0.2 + sw) * 3); }
      else if (m.id === 'tube') y = Math.tanh(y * (1 + m.amt * 7)) * 0.85;
      else if (m.id === 'speaker') y = (y - through(a - 0.22, chain, k)) * 2.2;
      else if (m.id === 'sub') y = y * 0.7 + m.amt * 0.7 * Math.sin(a / 2);
    }
    return y;
  }
  // What each box holds besides the wave: how much there is at each multiple of the voice's pitch, in half steps
  // from half the pitch up to ten times it. Worked out once for each chain and setting.
  var BARS = 20, specs = {}, kept = 0;
  function spectrum(chain, upto) {
    var key = chain.slice(0, upto).map(function (m) { return m.id + m.amt.toFixed(2); }).join('|'), S = 256, span = Math.PI * 16, out = [], ys = [], i, j;
    if (specs[key]) return specs[key];
    for (i = 0; i < S; i++) ys.push(through(i / S * span, chain, upto) * (0.5 - 0.5 * Math.cos(Math.PI * 2 * i / S)));
    for (j = 1; j <= BARS; j++) {
      var re = 0, im = 0;
      for (i = 0; i < S; i++) { var a = i / S * span * j * 0.5; re += ys[i] * Math.cos(a); im += ys[i] * Math.sin(a); }
      out.push(Math.sqrt(re * re + im * im) / S * 4);
    }
    if (++kept > 300) { specs = {}; kept = 0; }
    return (specs[key] = out);
  }
  function wave(top, height) {
    var g = x.g, chain = mods.filter(function (m) { return m.on; }), cols = chain.length + 1, lv = env(now()), ph = x.reduced ? 0 : x.t * 5;
    var p = on('pitch'), stretch = p ? XP.lerp(0.95, 0.52, p.amt) : 1, gap = 8, cw = (x.w - 16 - gap * (cols - 1)) / cols, c, i;
    for (c = 0; c < cols; c++) {
      var specH = height > 130 ? 40 : 0, waveH = height - 22 - specH, left = 8 + c * (cw + gap), mid = top + 22 + waveH / 2, n = Math.max(24, Math.round(cw / 2));
      g.fillStyle = c ? x.col('a1') : x.col('ink'); g.fillRect(left, top, cw, 18);
      g.fillStyle = x.col('panel'); g.font = x.font(cw < 62 ? 9 : 10, 'body', 600); g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillText(c ? SHORT[chain[c - 1].id] : 'VOICE', left + cw / 2, top + 9.5);
      g.strokeStyle = x.col('line'); g.lineWidth = 1; g.strokeRect(left + 0.5, top + 0.5, cw - 1, height - 1);
      g.beginPath();
      for (i = 0; i <= n; i++) {
        var a = i / n * (cw / 34) * stretch * Math.PI * 2 + ph;
        var yy = mid - XP.clamp(through(a, chain, c), -1.15, 1.15) * ((waveH - 8) / 2) * (0.15 + 0.85 * lv);
        if (i) g.lineTo(left + 3 + (cw - 6) * i / n, yy); else g.moveTo(left + 3, yy);
      }
      g.strokeStyle = c ? x.col('a1') : x.col('ink'); g.lineWidth = 1.5; g.lineJoin = 'round'; g.stroke();
      if (specH) {
        var sp = spectrum(chain, c), bw = (cw - 8) / BARS, floor = top + height - 4, most = Math.max.apply(null, sp) || 1;
        g.strokeStyle = x.col('line'); g.lineWidth = 1; g.beginPath(); g.moveTo(left + 3, floor - specH + 4.5); g.lineTo(left + cw - 3, floor - specH + 4.5); g.stroke();
        g.fillStyle = c ? x.col('a1') : x.col('ink');
        for (i = 0; i < BARS; i++) {
          var bh = Math.sqrt(sp[i] / most) * (specH - 8) * (0.15 + 0.85 * lv);
          g.globalAlpha = i % 2 ? 0.95 : 0.45;                      // whole multiples of the pitch solid, the halves between them paler
          g.fillRect(left + 4 + i * bw, floor - bh, Math.max(1, bw - 1), bh);
        }
        g.globalAlpha = 1;
      }
      if (c) { g.fillStyle = x.col('dim'); g.beginPath(); g.moveTo(left - gap + 1, mid - 4); g.lineTo(left - 1, mid); g.lineTo(left - gap + 1, mid + 4); g.fill(); }
    }
  }

  // ---- the chain, as buttons: click to switch, drag (or the arrows) to reorder ----
  var row = null;
  function chips(drag, values) {
    row = document.createElement('div'); row.className = 'xp-chain'; row.setAttribute('role', 'group'); row.setAttribute('aria-label', 'The chain of modules, in order');
    mods.forEach(function (m) {
      var bt = document.createElement('button');
      bt.type = 'button'; bt.className = 'xp-b xp-chip'; bt.textContent = m.name + (values ? ' ' + Math.round(m.amt * 100) : '');
      bt.setAttribute('aria-pressed', m.on ? 'true' : 'false');
      if (st.sel === m && drag) bt.classList.add('sel');
      var start = null, moved = false;
      bt.addEventListener('pointerdown', function (e) { start = { x: e.clientX, y: e.clientY }; moved = false; if (drag) { try { bt.setPointerCapture(e.pointerId); } catch (err) {} } });
      bt.addEventListener('pointermove', function (e) {
        if (!drag || !start) return;
        if (!moved && Math.abs(e.clientX - start.x) + Math.abs(e.clientY - start.y) < 10) return;
        moved = true; bt.classList.add('dragging');
        var over = document.elementFromPoint(e.clientX, e.clientY);
        over = over && over.closest ? over.closest('.xp-chip') : null;
        if (over && over !== bt && over.parentNode === row) {
          var a = Array.prototype.indexOf.call(row.children, bt), c = Array.prototype.indexOf.call(row.children, over);
          mods.splice(c, 0, mods.splice(a, 1)[0]);
          row.insertBefore(bt, a < c ? over.nextSibling : over);
          x.redraw();
        }
      });
      var end = function () { start = null; bt.classList.remove('dragging'); };
      bt.addEventListener('pointerup', end); bt.addEventListener('pointercancel', end);
      bt.addEventListener('click', function () {
        if (moved) { moved = false; return; }
        if (drag && st.sel !== m && m.on) { st.sel = m; refresh(); return; }
        m.on = !m.on; st.sel = m; refresh();
      });
      if (drag) bt.style.touchAction = 'none';
      row.appendChild(bt);
    });
    x.controls.appendChild(row);
  }
  function shift(by) {
    var i = mods.indexOf(st.sel), j = i + by; if (i < 0 || j < 0 || j >= mods.length) return;
    mods.splice(j, 0, mods.splice(i, 1)[0]); refresh();
  }
  var DOES = {
    pitch: 'Pitch & throat: shifts the voice down and lowers its formants, so it reads as a bigger body. Here the cycles get longer.',
    speaker: 'Small speaker: the voice played through a small speaker into a tight, resonant room, blended back under the voice. The low end goes.',
    ring: 'Ring mod: multiplies the voice by a carrier. The original pitch goes and sidebands appear between its harmonics.',
    growl: 'Growl: chops the level at a low rate, 20 to 35 Hz for a growl. The wave swells and collapses under its own pitch.',
    tube: 'Tube: two-stage saturation. The peaks flatten and harmonics are added above the ones that were there.',
    sub: 'Tracked sub: adds a sine an octave below the voice\'s pitch: the bar to the left of the fundamental.'
  };
  function refresh() { x.clearControls(); controls(x.step); x.redraw(); }
  function controls(step) {
    if (step >= 1 && step <= 3 && st.sel && st.sel.on) x.note(DOES[st.sel.id]);
    if (step === 1) chips(false, false);
    else if (step === 2) {
      chips(true, false);
      x.button('← Earlier', function () { shift(-1); }).disabled = !st.sel;
      x.button('Later →', function () { shift(1); }).disabled = !st.sel;
    } else if (step === 3) {
      chips(false, true);
      x.button('Roll the dice', function () {
        mods.forEach(function (m) { m.amt = 0.15 + Math.random() * 0.8; });
        refresh();
      }, 'go');
    }
  }

  return {
    enter: function (step) {
      if (step === 1 && !mods.some(function (m) { return m.on; })) mods[idx('tube')].on = true;
      if (step === 2 && !st.sel) st.sel = mods.filter(function (m) { return m.on; })[0] || mods[0];
      controls(step);
    },
    draw: function (dt) {
      var g = x.g, lv = env(now());
      st.level += (lv - st.level) * Math.min(1, (dt || 0.016) * 9);
      st.form += ((0.25 + 0.75 * Math.min(1, st.level * 1.5)) - st.form) * Math.min(1, (dt || 0.016) * (lv > st.form ? 4.5 : 1.1));
      if (x.reduced) { st.level = 0.6; st.form = 0.95; }
      g.clearRect(0, 0, x.w, x.h);
      var waveH = x.step === 4 ? 0 : x.h > 360 ? 152 : 104;
      blot(4, x.h - waveH - (waveH ? 12 : 4));
      if (waveH) wave(x.h - waveH - 6, waveH);
    }
  };
});
