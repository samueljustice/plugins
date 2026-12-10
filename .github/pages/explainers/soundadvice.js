// Sound Advice: a book. It opens on a closed cover; choosing a category or rolling the die shuts it and opens
// it at a new page, and the entry is written in. The entries are a few of the plug-in's own (build.py picks them).
XP.scene('soundadvice', function (x) {
  'use strict';
  var entries = [];
  try { entries = JSON.parse(x.root.dataset.entries || '[]'); } catch (e) {}
  var cats = [];
  entries.forEach(function (e) { if (cats.indexOf(e.c) < 0) cats.push(e.c); });
  var st = { open: false, cat: cats[0], last: -1, timer: null };

  function el(tag, cls, text) { var n = document.createElement(tag); if (cls) n.className = cls; if (text) n.textContent = text; return n; }
  var book = el('div', 'sa-book shut'), page = el('div', 'sa-page'), cover = el('button', 'sa-cover');
  cover.type = 'button'; cover.setAttribute('aria-label', 'The closed cover of Sound Advice. Open the book');
  cover.appendChild(el('span', 'sa-rule')); cover.appendChild(el('span', 'sa-title', 'Sound Advice')); cover.appendChild(el('span', 'sa-sub', 'Advice from sound professionals')); cover.appendChild(el('span', 'sa-rule'));
  var kicker = el('p', 'sa-kicker'), text = el('p', 'sa-text'), who = el('p', 'sa-who'), src = el('a', 'sa-src');
  src.target = '_blank'; src.rel = 'noopener';
  text.setAttribute('aria-live', 'polite');
  page.appendChild(kicker); page.appendChild(text); page.appendChild(who); page.appendChild(src);
  var thru = el('div', 'sa-thru');
  thru.innerHTML = '<span>In</span><svg viewBox="0 0 300 30" preserveAspectRatio="none" aria-hidden="true"><path/></svg><span>Out</span>';
  var d = 'M0 15';
  for (var i = 1; i <= 100; i++) d += ' L' + i * 3 + ' ' + (15 + Math.sin(i * 0.55) * Math.sin(i * 0.09) * 12).toFixed(1);
  thru.querySelector('path').setAttribute('d', d);
  book.appendChild(page); book.appendChild(cover);
  x.stage.appendChild(book); x.stage.appendChild(thru);
  x.stage.classList.add('sa-stage');

  function write(e) {
    clearInterval(st.timer);
    kicker.textContent = e.c + ' · Field note';
    who.textContent = e.who; src.textContent = e.from; src.href = e.url;
    if (x.reduced) { text.textContent = e.text; return; }
    var n = 0; text.textContent = '';
    who.style.opacity = src.style.opacity = 0;
    st.timer = setInterval(function () {
      n += 2; text.textContent = e.text.slice(0, n);
      if (n >= e.text.length) { clearInterval(st.timer); who.style.opacity = src.style.opacity = 1; }
    }, 22);
  }
  function deal() {
    var mine = entries.map(function (e, i) { return i; }).filter(function (i) { return entries[i].c === st.cat && i !== st.last; });
    if (!mine.length) return;
    st.last = mine[Math.floor(Math.random() * mine.length)];
    var e = entries[st.last];
    if (!st.open || x.reduced) { st.open = true; book.classList.remove('shut'); write(e); return; }
    book.classList.add('shut');                       // shut the book, then open it at the new page
    setTimeout(function () { book.classList.remove('shut'); write(e); }, 520);
  }
  function open() { if (!st.open) deal(); }
  cover.addEventListener('click', function () { open(); if (x.step === 0) x.go(0); });

  return {
    enter: function (step) {
      thru.classList.toggle('on', step === 3);
      if (step === 0) {
        if (st.open) x.button('Close the book', function () { st.open = false; clearInterval(st.timer); book.classList.add('shut'); x.go(0); });
        else x.button('Open the book', function () { open(); x.go(0); }, 'go');
        return;
      }
      open();
      if (step === 1) x.choice('Category', cats, st.cat, function (v) { st.cat = v; deal(); });
      if (step === 2) x.button('Roll the die', deal, 'go');
    }
  };
});
