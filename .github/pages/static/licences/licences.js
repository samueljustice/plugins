// The Licences page: lists the computers a registration code is authorised on, removes one, and asks the
// licence service to send lost codes again. The service's address is in ../shop/shop.json (from
// .github/pages/shop.json). Its routes and errors are described in the licence service's CLIENT-CONTRACT.md.
//
// Everything the service sends back is put on the page as text (textContent), never as HTML: a computer's
// name is whatever its owner called it. The code is kept in this script's memory only: the fields have no
// name, so the forms never put it in an address, and nothing is written to storage.
(function () {
  'use strict';
  var ALPHABET = '0123456789ABCDEFGHJKMNPQRSTVWXYZ';
  var service = null, code = null, busy = false;

  var $ = function (id) { return document.getElementById(id); };
  var codeForm = $('code-form'), codeInput = $('code'), codeStatus = $('code-status');
  var result = $('result'), countLine = $('count'), list = $('machines');
  var recoverForm = $('recover-form'), emailInput = $('email'), recoverStatus = $('recover-status');

  function el(tag, attrs, children) {
    var node = document.createElement(tag);
    Object.keys(attrs || {}).forEach(function (k) {
      if (k === 'text') node.textContent = attrs[k];
      else node.setAttribute(k, attrs[k]);
    });
    (children || []).forEach(function (c) { node.appendChild(typeof c === 'string' ? document.createTextNode(c) : c); });
    return node;
  }

  function say(box, text, ok) {
    box.textContent = text || '';
    box.classList.toggle('ok', !!ok);
  }

  // The service's own rule (CLIENT-CONTRACT.md, "Codes"): the normalised code, or null if it can't be one.
  function normalise(input) {
    if (typeof input !== 'string' || input.length > 64 || /[^\x20-\x7e]/.test(input)) return null;
    var s = input.toUpperCase().replace(/[ -]/g, '').replace(/O/g, '0').replace(/[IL]/g, '1');
    if (s.length !== 25) return null;
    for (var i = 0; i < 25; i++) if (ALPHABET.indexOf(s[i]) < 0) return null;
    return s;
  }

  function checks(s) {
    var sum = 0;
    for (var i = 1; i <= 24; i++) sum += ALPHABET.indexOf(s[i - 1]) * (2 * i - 1);
    return ALPHABET[sum % 32] === s[24];
  }

  function post(route, body) {
    if (!service) return Promise.reject({ message: 'The page could not load its settings. Reload it to try again.' });
    return fetch(service + route, {
      method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(body),
      cache: 'no-store', credentials: 'omit', referrerPolicy: 'no-referrer'
    }).then(function (r) {
      return r.json().catch(function () { return {}; }).then(function (data) {
        if (r.ok) return data;
        var err = { status: r.status, error: data && data.error, data: data };
        err.message = (data && typeof data.message === 'string' && data.message) ||
          (r.status === 429 ? 'Too many tries. Wait a few minutes and try again.' : 'The licence service could not do that just now. Try again later.');
        throw err;
      });
    }, function () {
      throw { message: 'The licence service could not be reached. Check your connection and try again.' };
    });
  }

  function day(seconds) {
    if (!seconds) return 'not yet';
    return new Date(seconds * 1000).toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric' });
  }

  function show(data) {
    var lic = data.licence || {}, machines = Array.isArray(data.machines) ? data.machines : [];
    var used = typeof lic.used === 'number' ? lic.used : machines.length;
    countLine.textContent = '';
    countLine.appendChild(el('span', { text: String(used) }));
    countLine.appendChild(document.createTextNode(' of ' + (lic.seats || '?') + ' computers used' +
      (lic.hint ? ' · code ending ' + lic.hint : '')));
    list.textContent = '';
    if (!machines.length) list.appendChild(el('li', {}, [el('span', { text: 'No computers are authorised with this code.' })]));
    machines.forEach(function (m) { list.appendChild(row(m)); });
    result.hidden = false;
  }

  function row(m) {
    var name = String(m.name || 'Unnamed computer');
    var os = m.os === 'macOS' ? 'Mac' : m.os === 'Windows' ? 'Windows' : String(m.os || '');
    var remove = el('button', { type: 'button', class: 'button small', text: 'Remove' });
    remove.setAttribute('aria-label', 'Remove ' + name);
    var li = el('li', {}, [
      el('div', {}, [
        el('span', { class: 'name', text: name }),
        el('span', { class: 'meta', text: os + ' · authorised ' + day(m.activatedAt) + ' · last seen ' + day(m.lastSeen) })
      ]),
      remove
    ]);
    remove.addEventListener('click', function () { confirmRemove(li, remove, m, name); });
    return li;
  }

  // Asks on the page itself (no pop-up): Remove it, or Keep it.
  function confirmRemove(li, remove, m, name) {
    if (li.querySelector('.confirm')) return;
    remove.hidden = true;
    var yes = el('button', { type: 'button', class: 'button small fill', text: 'Remove it' });
    var no = el('button', { type: 'button', class: 'button small', text: 'Keep it' });
    var box = el('div', { class: 'confirm', role: 'group', 'aria-label': 'Remove ' + name + '?' },
      [el('span', { text: 'Remove ' + name + ' from this code?' }), yes, no]);
    li.appendChild(box);
    yes.focus();
    no.addEventListener('click', function () { box.remove(); remove.hidden = false; remove.focus(); });
    yes.addEventListener('click', function () {
      if (busy || !code) return;
      busy = true;
      yes.disabled = no.disabled = true;
      say(codeStatus, 'Removing ' + name + '.');
      post('/v1/deactivate', { code: code, activation: String(m.id) }).then(function (data) {
        say(codeStatus, name + ' has been removed.', true);
        show(data);
      }, function (err) {
        say(codeStatus, err.message);
        if (err.error === 'revoked' || err.error === 'bad_code') { result.hidden = true; code = null; }
        else { box.remove(); remove.hidden = false; }
      }).then(function () { busy = false; });
    });
  }

  codeForm.addEventListener('submit', function (e) {
    e.preventDefault();
    if (busy) return;
    var s = normalise(codeInput.value);
    if (!s || !checks(s)) {
      codeInput.setAttribute('aria-invalid', 'true');
      say(codeStatus, s ? 'That code has a typing mistake. Check it against the email and try again.'
                        : 'That is not a complete code. It has 25 letters and numbers, in five groups of five.');
      result.hidden = true;
      codeInput.focus();
      return;
    }
    codeInput.removeAttribute('aria-invalid');
    busy = true;
    say(codeStatus, 'Looking up the code.');
    post('/v1/machines', { code: s }).then(function (data) {
      code = s;
      say(codeStatus, '');
      show(data);
    }, function (err) {
      code = null;
      result.hidden = true;
      say(codeStatus, err.message);
    }).then(function () { busy = false; });
  });
  codeInput.addEventListener('input', function () { codeInput.removeAttribute('aria-invalid'); });

  recoverForm.addEventListener('submit', function (e) {
    e.preventDefault();
    var email = emailInput.value.trim();
    var at = email.lastIndexOf('@');
    if (email.length > 254 || at < 1 || email.slice(at + 1).indexOf('.') < 1 || /\s/.test(email)) {
      emailInput.setAttribute('aria-invalid', 'true');
      say(recoverStatus, 'Enter the whole email address, like name@example.com.');
      emailInput.focus();
      return;
    }
    emailInput.removeAttribute('aria-invalid');
    say(recoverStatus, 'Sending.');
    post('/v1/recover', { email: email }).then(function () {
      say(recoverStatus, 'If that address has bought a licence, its codes are on their way to it.', true);
    }, function (err) {
      // Too many tries, a fault at the service or no connection is shown as such. The service answers the
      // same whether or not an address has bought anything, so nothing here can tell either.
      if (err.status === 429 || !err.status || err.status >= 500) say(recoverStatus, err.message);
      else say(recoverStatus, 'If that address has bought a licence, its codes are on their way to it.', true);
    });
  });
  emailInput.addEventListener('input', function () { emailInput.removeAttribute('aria-invalid'); });

  var here = document.currentScript ? document.currentScript.src : location.href;
  fetch(new URL('../shop/shop.json', here).href, { cache: 'no-cache' })
    .then(function (r) { return r.json(); })
    .then(function (c) { service = String(c.service || '').replace(/\/+$/, '') || null; })
    .catch(function () { service = null; });
})();
