// The picture over each explainer. Its bottom right corner is turned up, and the turn breathes so it is noticed.
// Dragging the corner (or clicking it) peels the picture off the explainer underneath; the Picture button in the
// explainer lays it back. The turned part is the picture itself, mirrored across the fold and paled like the back
// of a print, so it bends as a page would.
XP.peel = (function () {
  'use strict';
  var reduced = window.matchMedia ? matchMedia('(prefers-reduced-motion: reduce)') : { matches: false };
  var all = [], running = false;

  // The part of a polygon on one side of a line (through m, across n): keep > 0 keeps the far side.
  function cut(poly, m, n, keep) {
    var out = [];
    for (var i = 0; i < poly.length; i++) {
      var a = poly[i], b = poly[(i + 1) % poly.length];
      var da = ((a[0] - m[0]) * n[0] + (a[1] - m[1]) * n[1]) * keep, db = ((b[0] - m[0]) * n[0] + (b[1] - m[1]) * n[1]) * keep;
      if (da >= 0) out.push(a);
      if ((da >= 0) !== (db >= 0)) { var k = da / (da - db); out.push([a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k]); }
    }
    return out;
  }
  function path(poly) {
    return poly.length < 3 ? 'polygon(0 0, 0 0, 0 0)' : 'polygon(' + poly.map(function (p) { return p[0].toFixed(1) + 'px ' + p[1].toFixed(1) + 'px'; }).join(', ') + ')';
  }

  function Peel(el) {
    var p = this;
    p.el = el; p.top = el.querySelector('.peel-top'); p.page = el.querySelector('.hero'); p.flap = el.querySelector('.peel-flap');
    p.corner = el.querySelector('.peel-corner'); p.xp = el.querySelector('.xp'); p.back = el.querySelector('.xp-cover');
    p.state = 'closed'; p.at = null; p.hover = 0; p.seen = false; p.grab = null;
    el.classList.add('ready');
    p.back.hidden = false;
    p.xp.inert = true;                                  // under the picture: out of the tab order and the reading order
    p.corner.addEventListener('pointerenter', function () { p.hover = 1; kick(); });
    p.corner.addEventListener('pointerleave', function () { p.hover = 0; kick(); });
    p.corner.addEventListener('pointerdown', function (e) {
      if (p.state !== 'closed') return;
      var r = p.top.getBoundingClientRect();
      p.grab = { x: e.clientX, y: e.clientY, moved: false };
      p.state = 'drag'; p.at = [e.clientX - r.left, e.clientY - r.top];
      try { p.corner.setPointerCapture(e.pointerId); } catch (err) {}
      e.preventDefault(); kick();
    });
    p.corner.addEventListener('pointermove', function (e) {
      if (p.state !== 'drag') return;
      var r = p.top.getBoundingClientRect();
      if (Math.abs(e.clientX - p.grab.x) + Math.abs(e.clientY - p.grab.y) > 6) p.grab.moved = true;
      p.at = [Math.min(r.width - 2, e.clientX - r.left), Math.min(r.height - 2, e.clientY - r.top)];
      kick();
    });
    var let_go = function () {
      if (p.state !== 'drag') return;
      var r = p.top.getBoundingClientRect(), far = p.at[0] < r.width * 0.72 || p.at[1] < r.height * 0.55;
      if (!p.grab.moved || far) p.open(); else p.spring();
    };
    p.corner.addEventListener('pointerup', let_go);
    p.corner.addEventListener('pointercancel', let_go);
    p.corner.addEventListener('click', function (e) { if (e.detail === 0 && p.state === 'closed') p.open(); });   // the keyboard
    p.back.addEventListener('click', function () { p.close(); });
  }
  Peel.prototype = {
    size: function () { var r = this.top.getBoundingClientRect(); return [r.width, r.height]; },
    // Lay the page out with its bottom right corner carried to `to`.
    fold: function (to) {
      var s = this.size(), W = s[0], H = s[1], c = [W, H], dx = c[0] - to[0], dy = c[1] - to[1], len = Math.sqrt(dx * dx + dy * dy);
      if (len < 0.5) { this.page.style.clipPath = ''; this.flap.style.clipPath = path([]); return; }
      var n = [dx / len, dy / len], m = [(c[0] + to[0]) / 2, (c[1] + to[1]) / 2], rect = [[0, 0], [W, 0], [W, H], [0, H]];
      this.page.style.clipPath = path(cut(rect, m, n, -1));
      this.flap.style.clipPath = path(cut(rect, m, n, 1));
      var d = 2 * (m[0] * n[0] + m[1] * n[1]);
      this.flap.style.transform = 'matrix(' + [1 - 2 * n[0] * n[0], -2 * n[0] * n[1], -2 * n[0] * n[1], 1 - 2 * n[1] * n[1], d * n[0], d * n[1]].map(function (v) { return v.toFixed(5); }).join(',') + ')';
      // light falls across the turned part from the fold
      this.flap.style.setProperty('--fold', (Math.atan2(n[1], n[0]) * 180 / Math.PI + 270).toFixed(1) + 'deg');
    },
    rest: function (t) {   // where the corner sits when nobody is touching it
      var s = this.size(), size = Math.min(s[0], s[1]) * 0.17 + 14, breath = reduced.matches ? 0.5 : 0.5 + 0.5 * Math.sin(t * 2.6);
      size *= 0.78 + 0.3 * breath + 0.45 * this.hover;
      return [s[0] - size, s[1] - size * 0.82];
    },
    run: function (from, to, ms, done) {
      var p = this;
      if (reduced.matches) { p.fold(to); done(); return; }
      var a = p.anim = { from: from, to: to, t0: performance.now(), ms: ms, done: done }; kick();
      // Frames stop while the page is in the background: the move still has to finish.
      setTimeout(function () { if (p.anim === a) { p.anim = null; p.fold(to); done(); } }, ms + 150);
    },
    open: function () {
      var p = this, s = p.size(), from = p.at || p.rest(0);
      p.state = 'opening';
      p.el.style.height = s[1] + 'px';
      p.run(from, [-s[0] * 1.05, -s[1] * 1.05], 620, function () {
        p.state = 'open'; p.el.classList.remove('closed'); p.el.classList.add('open');
        p.xp.inert = false;
        var x = p.xp._xp;
        if (x) { x.covered = false; x.fit(); x.redraw(); }
        p.settle(p.xp.offsetHeight);
        if (x && x.next) x.next.focus({ preventScroll: true });
      });
    },
    close: function () {
      var p = this;
      p.el.style.height = p.xp.offsetHeight + 'px';
      p.el.classList.remove('open'); p.el.classList.add('closed');
      p.state = 'closing';
      var x = p.xp._xp, s = p.size();
      if (x) x.covered = true;
      p.xp.inert = true;
      p.fold([-s[0] * 1.05, -s[1] * 1.05]);
      p.settle(s[1]);
      p.run([-s[0] * 1.05, -s[1] * 1.05], p.rest(0), 620, function () { p.state = 'closed'; p.at = null; p.corner.focus({ preventScroll: true }); kick(); });
    },
    spring: function () { var p = this; p.state = 'closing'; p.run(p.at, p.rest(0), 260, function () { p.state = 'closed'; p.at = null; kick(); }); },
    // Ease the box from the height of one layer to the other, then let it size itself again.
    settle: function (h) {
      var el = this.el;
      if (reduced.matches) { el.style.height = ''; return; }
      el.style.transition = 'height .35s ease'; el.offsetHeight; el.style.height = h + 'px';
      setTimeout(function () { el.style.transition = ''; el.style.height = ''; }, 380);
    }
  };

  function frame(now) {
    running = false;
    var again = false;
    all.forEach(function (p) {
      p.el.classList.toggle('peeling', p.state !== 'closed' && p.state !== 'open');
      if (p.anim) {
        var a = p.anim, k = Math.min(1, (now - a.t0) / a.ms), e = k * k * (3 - 2 * k);
        p.fold([a.from[0] + (a.to[0] - a.from[0]) * e, a.from[1] + (a.to[1] - a.from[1]) * e]);
        if (k >= 1) { p.anim = null; a.done(); } else again = true;
      } else if (p.state === 'drag') p.fold(p.at);
      else if (p.state === 'closed' && p.seen) { p.fold(p.rest(now / 1000)); if (!reduced.matches && !document.hidden) again = true; }
    });
    if (again) kick();
  }
  function kick() { if (!running) { running = true; requestAnimationFrame(frame); } }

  return function () {
    var seen = 'IntersectionObserver' in window ? new IntersectionObserver(function (entries) {
      entries.forEach(function (en) { if (en.target._peel) { en.target._peel.seen = en.isIntersecting; kick(); } });
    }, { rootMargin: '60px' }) : null;
    Array.prototype.forEach.call(document.querySelectorAll('.peel'), function (el) {
      if (!el.querySelector('.xp.live')) return;          // no working explainer underneath: it stays a plain picture
      var p = new Peel(el); el._peel = p; all.push(p);
      if (seen) seen.observe(el); else p.seen = true;
      var img = el.querySelector('.hero img');
      if (img && !img.complete) img.addEventListener('load', kick);
    });
    window.addEventListener('resize', kick);
    document.addEventListener('visibilitychange', kick);
    kick();
  };
})();
