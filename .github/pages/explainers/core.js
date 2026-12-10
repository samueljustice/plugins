// The explainers on the landing page: one small step-by-step demo per plug-in, drawn on a canvas (or built from
// page elements) with sound made here in the browser. build.py writes each explainer's words and frame from
// explainers.json and joins this file, the scenes (one file per plug-in) and boot.js into explainers.js.
//
// A scene is XP.scene(id, function (x) { return { enter(step), draw(), down(p), move(p), up(p), sound(on) }; })
// where x is the explainer it belongs to (its canvas, controls, colours, clock and sound output).
var XP = (function () {
  'use strict';
  var scenes = {}, all = [], sounding = null;
  var reduced = window.matchMedia ? matchMedia('(prefers-reduced-motion: reduce)') : { matches: false };
  var audio = { ctx: null, master: null, noiseBuf: null };

  function getAudio() {
    if (audio.ctx) return audio.ctx;
    var AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return null;
    var ctx = audio.ctx = new AC();
    var comp = ctx.createDynamicsCompressor();
    comp.threshold.value = -14; comp.ratio.value = 8; comp.attack.value = 0.004; comp.release.value = 0.2;
    audio.master = ctx.createGain();
    audio.master.gain.value = 0.5;
    audio.master.connect(comp); comp.connect(ctx.destination);
    return ctx;
  }
  function noise(ctx) {
    if (audio.noiseBuf) return audio.noiseBuf;
    var n = ctx.sampleRate * 3, buf = ctx.createBuffer(1, n, ctx.sampleRate), d = buf.getChannelData(0);
    for (var i = 0; i < n; i++) d[i] = Math.random() * 2 - 1;
    return (audio.noiseBuf = buf);
  }

  // A small repeatable random number maker, so a drawing is the same each time for the same seed.
  function rng(seed) {
    var s = seed >>> 0 || 1;
    return function () { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; };
  }
  function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }
  function lerp(a, b, k) { return a + (b - a) * k; }
  function ease(k) { k = clamp(k, 0, 1); return k * k * (3 - 2 * k); }

  function Explainer(root) {
    var x = this;
    x.root = root;
    x.id = root.dataset.xp;
    x.stage = root.querySelector('.xp-stage');
    x.controls = root.querySelector('.xp-controls');
    x.items = Array.prototype.slice.call(root.querySelectorAll('.xp-steps > li'));
    x.step = 0; x.t = 0; x.w = 0; x.h = 0; x.visible = false; x.soundOn = false; x.dirty = true;
    x.tweens = [];
    x.out = null;
    x.canvas = null; x.g = null;
    x.colours = {};
    var cs = getComputedStyle(root);
    ['bg', 'panel', 'ink', 'dim', 'line', 'a1', 'a2', 'a3', 'a4', 'a5', 'display', 'body', 'mono'].forEach(function (k) {
      x.colours[k] = cs.getPropertyValue('--' + k).trim();
    });
  }
  Explainer.prototype = {
    get reduced() { return reduced.matches; },
    col: function (k) { return this.colours[k] || this.colours.ink; },
    font: function (px, family, weight) { return (weight || 400) + ' ' + px + 'px ' + (this.colours[family || 'mono'] || 'monospace'); },
    useCanvas: function () {
      var x = this, c = x.canvas = document.createElement('canvas');
      c.setAttribute('role', 'img');
      c.setAttribute('aria-label', x.root.dataset.name + ': a drawing for the step described below');
      x.stage.appendChild(c);
      x.g = c.getContext('2d');
      function pos(e) { var r = c.getBoundingClientRect(); return { x: e.clientX - r.left, y: e.clientY - r.top, e: e }; }
      var held = false;
      c.addEventListener('pointerdown', function (e) {
        if (!x.scene.down) return;
        held = true;
        try { c.setPointerCapture(e.pointerId); } catch (err) {}
        x.scene.down(pos(e)); x.redraw();
      });
      c.addEventListener('pointermove', function (e) {
        if (x.scene.move) { x.scene.move(pos(e), held); x.redraw(); }
      });
      function end(e) { if (!held) return; held = false; if (x.scene.up) x.scene.up(pos(e)); x.redraw(); }
      c.addEventListener('pointerup', end);
      c.addEventListener('pointercancel', end);
      x.fit();
      return c;
    },
    // 'none' while a step needs up-and-down drags on the drawing; otherwise the page scrolls under a finger.
    drag: function (mode) { if (this.canvas) this.canvas.style.touchAction = mode || 'pan-y'; },
    fit: function () {
      var x = this; if (!x.canvas) return;
      var r = x.stage.getBoundingClientRect(), dpr = Math.min(window.devicePixelRatio || 1, 2);
      var w = Math.max(240, Math.round(r.width)), h = Math.round(r.height) || 320;
      if (w === x.w && h === x.h) return;
      x.w = w; x.h = h;
      x.canvas.width = w * dpr; x.canvas.height = h * dpr;
      x.g.setTransform(dpr, 0, 0, dpr, 0, 0);
      if (x.scene && x.scene.resize) x.scene.resize();
      x.dirty = true;
    },
    redraw: function () { this.dirty = true; kick(); },
    // Move a number to a new value over some milliseconds (at once for anyone who prefers less motion).
    tween: function (obj, key, to, ms, done) {
      var x = this;
      x.tweens = x.tweens.filter(function (w) { return !(w.obj === obj && w.key === key); });
      if (x.reduced || !ms) { obj[key] = to; if (done) done(); x.redraw(); return; }
      x.tweens.push({ obj: obj, key: key, from: obj[key], to: to, t0: performance.now(), ms: ms, done: done });
      kick();
    },
    clearControls: function () { this.controls.textContent = ''; },
    button: function (label, fn, cls) {
      var b = document.createElement('button');
      b.type = 'button'; b.className = 'xp-b' + (cls ? ' ' + cls : ''); b.textContent = label;
      var x = this;
      b.addEventListener('click', function () { fn(b); x.redraw(); });
      this.controls.appendChild(b);
      return b;
    },
    toggle: function (label, on, fn) {
      var b = this.button(label, function () {
        on = !on; b.setAttribute('aria-pressed', on ? 'true' : 'false'); fn(on);
      }, 'xp-t');
      b.setAttribute('aria-pressed', on ? 'true' : 'false');
      return b;
    },
    slider: function (label, min, max, value, step, fn, show) {
      var wrap = document.createElement('label'), x = this;
      wrap.className = 'xp-s';
      var name = document.createElement('span'); name.textContent = label;
      var input = document.createElement('input');
      input.type = 'range'; input.min = min; input.max = max; input.step = step; input.value = value;
      var val = document.createElement('output');
      function say() { val.textContent = show ? show(parseFloat(input.value)) : ''; }
      input.addEventListener('input', function () { fn(parseFloat(input.value)); say(); x.redraw(); });
      say();
      wrap.appendChild(name); wrap.appendChild(input); wrap.appendChild(val);
      this.controls.appendChild(wrap);
      return input;
    },
    choice: function (label, options, value, fn) {
      var x = this, box = document.createElement('div');
      box.className = 'xp-c'; box.setAttribute('role', 'group'); box.setAttribute('aria-label', label);
      var name = document.createElement('span'); name.textContent = label; box.appendChild(name);
      var buttons = options.map(function (o) {
        var b = document.createElement('button');
        b.type = 'button'; b.className = 'xp-b'; b.textContent = o;
        b.setAttribute('aria-pressed', o === value ? 'true' : 'false');
        b.addEventListener('click', function () {
          buttons.forEach(function (other) { other.setAttribute('aria-pressed', other === b ? 'true' : 'false'); });
          fn(o); x.redraw();
        });
        box.appendChild(b);
        return b;
      });
      this.controls.appendChild(box);
      return box;
    },
    note: function (text) {
      var p = document.createElement('p'); p.className = 'xp-n'; p.textContent = text;
      this.controls.appendChild(p); return p;
    },
    go: function (i) {
      var x = this;
      i = clamp(i, 0, x.items.length - 1);
      x.step = i;
      x.items.forEach(function (li, n) { li.classList.toggle('on', n === i); });
      x.dots.forEach(function (d, n) { d.setAttribute('aria-current', n === i ? 'step' : 'false'); });
      x.prev.disabled = i === 0;
      x.next.disabled = i === x.items.length - 1;
      x.where.textContent = 'Step ' + (i + 1) + ' of ' + x.items.length;
      x.clearControls();
      x.drag('pan-y');
      x.t0 = x.t;
      if (x.scene.enter) x.scene.enter(i);
      x.redraw();
    },
    // Seconds since this step began (frozen for anyone who prefers less motion).
    get since() { return this.t - (this.t0 || 0); },
    // The sound output for this explainer, or null if the browser has no Web Audio. Call from a click.
    ensureSound: function () {
      var ctx = getAudio(); if (!ctx) return null;
      if (ctx.state === 'suspended') ctx.resume();
      if (!this.soundOn) this.setSound(true);
      return ctx;
    },
    setSound: function (on) {
      var x = this, ctx = on ? getAudio() : audio.ctx;
      if (on && !ctx) return;
      if (on) {
        if (ctx.state === 'suspended') ctx.resume();
        if (sounding && sounding !== x) sounding.setSound(false);
        sounding = x;
        if (!x.out) { x.out = ctx.createGain(); x.out.connect(audio.master); }
        x.out.gain.cancelScheduledValues(ctx.currentTime);
        x.out.gain.setTargetAtTime(1, ctx.currentTime, 0.02);
      } else if (x.out) {
        x.out.gain.cancelScheduledValues(ctx.currentTime);
        x.out.gain.setTargetAtTime(0, ctx.currentTime, 0.03);
        if (sounding === x) sounding = null;
      }
      x.soundOn = on;
      x.soundButton.setAttribute('aria-pressed', on ? 'true' : 'false');
      x.soundButton.textContent = on ? 'Sound is on' : 'Sound is off';
      if (x.scene.sound) x.scene.sound(on, ctx);
      x.redraw();
    },
    get ctx() { return this.soundOn ? audio.ctx : null; },
    noise: function () { return noise(audio.ctx); }
  };

  var running = false, last = 0;
  function frame(now) {
    running = false;
    var dt = Math.min(0.05, (now - last) / 1000 || 0); last = now;
    var again = false;
    all.forEach(function (x) {
      if (!x.scene) return;
      if (x.tweens.length) {
        x.tweens = x.tweens.filter(function (w) {
          var k = clamp((now - w.t0) / w.ms, 0, 1);
          w.obj[w.key] = lerp(w.from, w.to, ease(k));
          if (k >= 1 && w.done) w.done();
          return k < 1;
        });
        x.dirty = true;
        if (x.tweens.length) again = true;
      }
      if (!x.visible) return;
      var moving = !reduced.matches && !document.hidden;
      if (moving) { x.t += dt; again = true; }
      if (moving || x.dirty) {
        x.dirty = false;
        if (x.scene.draw) x.scene.draw(dt);
      }
    });
    if (again) kick();
  }
  function kick() { if (!running) { running = true; requestAnimationFrame(frame); } }

  function boot() {
    var roots = document.querySelectorAll('.xp[data-xp]');
    var seen = 'IntersectionObserver' in window ? new IntersectionObserver(function (entries) {
      entries.forEach(function (en) {
        var x = en.target._xp; if (!x) return;
        x.visible = en.isIntersecting;
        if (!x.visible && x.soundOn) x.setSound(false);
        if (x.visible) { x.fit(); x.redraw(); }
      });
    }, { rootMargin: '80px' }) : null;
    Array.prototype.forEach.call(roots, function (root) {
      var make = scenes[root.dataset.xp]; if (!make) return;
      var x = new Explainer(root);
      root._xp = x;
      x.prev = root.querySelector('.xp-prev'); x.next = root.querySelector('.xp-next');
      x.where = root.querySelector('.xp-where');
      x.dots = Array.prototype.slice.call(root.querySelectorAll('.xp-dots button'));
      x.soundButton = root.querySelector('.xp-sound');
      try { x.scene = make(x); } catch (err) { if (window.console) console.error(err); return; }
      root.classList.add('live');
      x.fit();
      x.prev.addEventListener('click', function () { x.go(x.step - 1); });
      x.next.addEventListener('click', function () { x.go(x.step + 1); });
      x.dots.forEach(function (d, n) { d.addEventListener('click', function () { x.go(n); }); });
      if (!x.scene.sound && !x.scene.sounds) x.soundButton.hidden = true;
      x.soundButton.addEventListener('click', function () { x.setSound(!x.soundOn); });
      all.push(x);
      x.go(0);
      if (seen) seen.observe(root); else x.visible = true;
    });
    var again = function () { all.forEach(function (x) { x.fit(); x.redraw(); }); };
    window.addEventListener('resize', again);
    if (document.fonts && document.fonts.ready) document.fonts.ready.then(again);
    document.addEventListener('visibilitychange', function () {
      if (document.hidden && sounding) sounding.setSound(false);
      kick();
    });
    if (reduced.addEventListener) reduced.addEventListener('change', kick);
    kick();
  }

  return {
    scene: function (id, make) { scenes[id] = make; },
    boot: boot, rng: rng, clamp: clamp, lerp: lerp, ease: ease
  };
})();
