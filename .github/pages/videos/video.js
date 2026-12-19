/* The overview video players on the landing page (markup from videos.py, looks in video.css).
   Nothing is fetched until play is pressed. Safari plays the HLS stream itself; other browsers get hls.js,
   loaded on that first press. If the stream cannot be played (no HLS support, or none of its codecs), the
   player moves to the plain .mp4 named in data-fallback, at the same position. */
(function () {
  'use strict';
  var hlsWaiting = null;

  function loadHls(src, done) {
    if (window.Hls) return done(window.Hls);
    if (hlsWaiting) return hlsWaiting.push(done);
    hlsWaiting = [done];
    var s = document.createElement('script');
    s.src = src;
    s.onload = s.onerror = function () {
      var list = hlsWaiting; hlsWaiting = null;
      list.forEach(function (f) { f(window.Hls || null); });
    };
    document.head.appendChild(s);
  }

  function clock(t) {
    if (!isFinite(t) || t < 0) t = 0;
    t = Math.floor(t);
    var h = Math.floor(t / 3600), m = Math.floor(t % 3600 / 60), s = t % 60;
    return (h ? h + ':' + (m < 10 ? '0' : '') : '') + m + ':' + (s < 10 ? '0' : '') + s;
  }

  function setup(root) {
    var video = root.querySelector('video');
    var $ = function (c) { return root.querySelector(c); };
    var big = $('.vp-big'), deck = $('.vp-deck'), note = $('.vp-note'), playKey = $('.vp-play'), time = $('.vp-time'),
        seek = $('.vp-seek'), cc = $('.vp-cc'), mute = $('.vp-mute'), vol = $('.vp-vol'), full = $('.vp-full');
    var stream = root.getAttribute('data-stream'), fallback = root.getAttribute('data-fallback'), hlsSrc = root.getAttribute('data-hls');
    var hls = null, started = false, onFallback = false, recovered = false, seeking = false;

    // The page's own controls take over from the browser's.
    video.removeAttribute('controls');
    Array.prototype.forEach.call(video.querySelectorAll('source'), function (s) { s.remove(); });
    big.hidden = false; deck.hidden = false;
    root.classList.add('live');

    function say(text, link) {
      note.textContent = text;
      if (link) { var a = document.createElement('a'); a.href = link; a.textContent = 'Open the video file'; note.appendChild(document.createTextNode(' ')); note.appendChild(a); }
      note.hidden = false;
      root.classList.remove('loading');
    }
    function play() { var p = video.play(); if (p && p.catch) p.catch(function () { root.classList.remove('loading'); }); }

    function toFallback() {
      var at = video.currentTime || 0;
      if (hls) { hls.destroy(); hls = null; }
      if (onFallback || !fallback) return say('This browser could not play the video.', onFallback ? fallback : null);
      onFallback = true;
      video.src = fallback;
      if (at > 0) video.addEventListener('loadedmetadata', function () { video.currentTime = at; }, { once: true });
      play();
    }

    function begin() {
      started = true;
      big.hidden = true;
      root.classList.add('loading');
      if (!/\.m3u8($|\?)/.test(stream)) { video.src = stream; return play(); }
      var own = video.canPlayType('application/vnd.apple.mpegurl');
      if (own && /Apple/.test(navigator.vendor || '')) { video.src = stream; return play(); }
      loadHls(hlsSrc, function (Hls) {
        if (Hls && Hls.isSupported()) {
          hls = new Hls({ capLevelToPlayerSize: true });
          hls.on(Hls.Events.ERROR, function (_e, data) {
            if (!data.fatal) return;
            if (data.type === Hls.ErrorTypes.MEDIA_ERROR && !recovered) { recovered = true; hls.recoverMediaError(); return; }
            toFallback();
          });
          hls.loadSource(stream);
          hls.attachMedia(video);
          play();
        } else if (own) { video.src = stream; play(); }
        else toFallback();
      });
    }

    function toggle() {
      if (!started) return begin();
      if (video.paused || video.ended) play(); else video.pause();
    }

    video.addEventListener('error', function () { if (started && !hls) toFallback(); });
    video.addEventListener('play', function () {
      // One video at a time.
      Array.prototype.forEach.call(document.querySelectorAll('.vp video'), function (v) { if (v !== video && !v.paused) v.pause(); });
    });
    ['playing', 'pause', 'ended', 'waiting', 'canplay'].forEach(function (name) {
      video.addEventListener(name, function () {
        var on = !video.paused && !video.ended;
        root.classList.toggle('playing', on);
        root.classList.toggle('loading', name === 'waiting' && on);
        playKey.setAttribute('aria-label', on ? 'Pause' : 'Play');
      });
    });

    function show() {
      var d = video.duration, t = video.currentTime;
      time.textContent = clock(t) + ' / ' + clock(d);
      if (isFinite(d) && d > 0) {
        seek.disabled = false;
        if (!seeking) seek.value = Math.round(t / d * 1000);
        seek.style.setProperty('--p', (seek.value / 10) + '%');
        var b = 0;
        for (var i = 0; i < video.buffered.length; i++) if (video.buffered.start(i) <= t + 1) b = Math.max(b, video.buffered.end(i));
        seek.style.setProperty('--b', Math.max(seek.value / 10, b / d * 100) + '%');
        seek.setAttribute('aria-valuetext', clock(t) + ' of ' + clock(d));
      }
    }
    ['timeupdate', 'durationchange', 'progress', 'seeked', 'loadedmetadata'].forEach(function (n) { video.addEventListener(n, show); });
    seek.addEventListener('input', function () {
      seeking = true;
      seek.style.setProperty('--p', (seek.value / 10) + '%');
      if (isFinite(video.duration)) { video.currentTime = seek.value / 1000 * video.duration; time.textContent = clock(video.currentTime) + ' / ' + clock(video.duration); }
    });
    seek.addEventListener('change', function () { seeking = false; });

    function sound() {
      var quiet = video.muted || video.volume === 0;
      mute.setAttribute('aria-pressed', quiet ? 'true' : 'false');
      mute.setAttribute('aria-label', quiet ? 'Unmute' : 'Mute');
      vol.value = quiet ? 0 : Math.round(video.volume * 100);
      vol.style.setProperty('--p', vol.value + '%');
    }
    mute.addEventListener('click', function () {
      if (video.muted || video.volume === 0) { video.muted = false; if (video.volume === 0) video.volume = 1; } else video.muted = true;
    });
    vol.addEventListener('input', function () { video.volume = vol.value / 100; video.muted = vol.value === '0'; });
    video.addEventListener('volumechange', sound);
    sound();

    function captions(on) {
      Array.prototype.forEach.call(video.textTracks, function (t, i) { t.mode = on && i === 0 ? 'showing' : 'hidden'; });
      cc.setAttribute('aria-pressed', on ? 'true' : 'false');
    }
    if (!cc.hidden) { captions(false); cc.addEventListener('click', function () { captions(cc.getAttribute('aria-pressed') !== 'true'); }); }

    var enter = root.requestFullscreen || root.webkitRequestFullscreen;
    var leave = document.exitFullscreen || document.webkitExitFullscreen;
    function isFull() { return (document.fullscreenElement || document.webkitFullscreenElement) === root; }
    function fullscreen() {
      if (enter && leave) { if (isFull()) leave.call(document); else { var p = enter.call(root); if (p && p.catch) p.catch(function () {}); } }
      else if (video.webkitEnterFullscreen) { if (!started) begin(); video.webkitEnterFullscreen(); }   // iPhone: the video alone
    }
    if (!enter && !video.webkitEnterFullscreen) full.hidden = true;
    full.addEventListener('click', fullscreen);
    ['fullscreenchange', 'webkitfullscreenchange'].forEach(function (n) {
      document.addEventListener(n, function () { full.setAttribute('aria-label', isFull() ? 'Leave full screen' : 'Full screen'); });
    });

    big.addEventListener('click', toggle);
    playKey.addEventListener('click', toggle);
    video.addEventListener('click', toggle);
    root.addEventListener('keydown', function (e) {
      if (e.altKey || e.ctrlKey || e.metaKey) return;
      var onRange = e.target.tagName === 'INPUT', onButton = e.target.tagName === 'BUTTON', k = e.key;
      if ((k === ' ' && !onButton && !onRange) || k === 'k') { e.preventDefault(); toggle(); }
      else if (k === 'm') { mute.click(); }
      else if (k === 'f') { fullscreen(); }
      else if (!onRange && started && isFinite(video.duration) && (k === 'ArrowLeft' || k === 'ArrowRight')) {
        e.preventDefault();
        video.currentTime = Math.min(video.duration, Math.max(0, video.currentTime + (k === 'ArrowLeft' ? -5 : 5)));
      }
    });
  }

  function go() { Array.prototype.forEach.call(document.querySelectorAll('[data-vp]'), setup); }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', go); else go();
})();
