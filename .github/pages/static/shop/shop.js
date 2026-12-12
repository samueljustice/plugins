// The shop: makes each Buy button on the page work. Settings come from shop.json beside this file (the site
// build copies .github/pages/shop.json there). No framework and nothing from elsewhere, except Paddle.js,
// which is fetched from Paddle's own address only when someone presses a button to go to the checkout.
//
// A Buy button lives in an element with data-shop-product="<id>"; its button has data-shop-buy. An element
// with data-shop-intro data-ends="YYYY-MM-DD" inside it is the launch price line, hidden once that day has
// passed. An element with data-shop-all gets a block with a Buy button for every product in shop.json (the
// test page uses this). Pressing Buy opens a box under it: the buyer ticks the agreement, then goes to
// Paddle's checkout. When the payment is done the box says the code is on its way.
(function () {
  'use strict';
  var script = document.currentScript;
  var here = new URL('.', script ? script.src : location.href);   // .../shop/
  var root = new URL('..', here);                                 // the site's root
  var PADDLE_JS = 'https://cdn.paddle.com/paddle/v2/paddle.js';
  var config = null, paddleReady = null, current = null;

  function el(tag, attrs, children) {
    var node = document.createElement(tag);
    Object.keys(attrs || {}).forEach(function (k) {
      if (k === 'text') node.textContent = attrs[k];
      else node.setAttribute(k, attrs[k]);
    });
    (children || []).forEach(function (c) { node.appendChild(typeof c === 'string' ? document.createTextNode(c) : c); });
    return node;
  }

  // The launch price applies to the end of its last day, UTC (the same rule as the site build).
  function introApplies(p) {
    if (!p.introPrice || !p.introEnds) return false;
    var today = new Date().toISOString().slice(0, 10);
    return today <= p.introEnds;
  }

  function longDate(iso) {
    var d = new Date(iso + 'T12:00:00Z');
    return d.toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric', timeZone: 'UTC' });
  }

  function loadPaddle() {
    if (paddleReady) return paddleReady;
    paddleReady = new Promise(function (resolve, reject) {
      var s = document.createElement('script');
      s.src = PADDLE_JS;
      s.async = true;
      s.onload = function () {
        try {
          var P = window.Paddle;
          if (config.paddle.environment === 'sandbox') P.Environment.set('sandbox');
          P.Initialize({ token: config.paddle.clientToken, eventCallback: onPaddleEvent });
          resolve(P);
        } catch (e) { reject(e); }
      };
      s.onerror = function () { reject(new Error('Paddle.js did not load')); };
      document.head.appendChild(s);
    });
    paddleReady.catch(function () { paddleReady = null; });   // let a later press try again
    return paddleReady;
  }

  function onPaddleEvent(ev) {
    if (!ev || !current) return;
    if (ev.name === 'checkout.completed') thank(current);
  }

  function thank(panel) {
    panel.textContent = '';
    var msg = el('p', { role: 'status', class: 'shop-thanks' }, [
      'Thank you. Your registration code is on its way to the email address you gave. It can take a minute. ',
      'To see or remove the computers a code is authorised on, use the ',
      el('a', { href: new URL('licences/', root).href, text: 'Licences page' }),
      '.'
    ]);
    panel.appendChild(msg);
  }

  // The box under a Buy button: the agreement, then the way to the checkout.
  function panelFor(box, id, p) {
    var existing = box.querySelector('.shop-panel');
    if (existing) return existing;
    var n = box.getAttribute('data-shop-n') || String(Math.random()).slice(2, 8);
    box.setAttribute('data-shop-n', n);
    var tick = el('input', { type: 'checkbox', id: 'shop-agree-' + n });
    var status = el('span', { role: 'status', 'aria-live': 'polite' });
    var go = el('button', { type: 'button', class: 'button shop-go', text: 'Go to checkout' });
    var label = el('label', { for: 'shop-agree-' + n }, [
      tick,
      el('span', {}, [
        'I agree to the ', el('a', { href: new URL('terms/', root).href, text: 'Terms' }),
        ' and the ', el('a', { href: new URL('refunds/', root).href, text: 'Refund policy' }),
        ', and I ask for the download and licence code to be supplied immediately. I understand that I lose my 14-day right to cancel once I have activated the code.'
      ])
    ]);
    var panel = el('div', { class: 'shop-panel', role: 'group', 'aria-label': 'Buy ' + p.name }, [label, go, status]);
    tick.addEventListener('change', function () { if (tick.checked) status.textContent = ''; });
    go.addEventListener('click', function () {
      if (!tick.checked) {
        status.textContent = 'Tick the box first.';
        tick.focus();
        return;
      }
      status.textContent = 'Opening the checkout.';
      go.disabled = true;
      loadPaddle().then(function (Paddle) {
        current = panel;
        var options = {
          items: [{ priceId: p.priceId, quantity: 1 }],
          settings: { displayMode: 'overlay', locale: 'en' }
        };
        if (p.discountId && introApplies(p)) options.discountId = p.discountId;
        Paddle.Checkout.open(options);
        status.textContent = '';
        go.disabled = false;
      }).catch(function () {
        status.textContent = 'The checkout did not load. Check your connection, or anything that blocks content on this page, and try again.';
        go.disabled = false;
      });
    });
    box.appendChild(panel);
    return panel;
  }

  function wire(box) {
    var id = box.getAttribute('data-shop-product');
    var p = config.products && Object.prototype.hasOwnProperty.call(config.products, id) ? config.products[id] : null;
    var button = box.querySelector('[data-shop-buy]');
    if (!p || !button) return;
    box.querySelectorAll('[data-shop-intro]').forEach(function (line) { if (!introApplies(p)) line.hidden = true; });
    button.setAttribute('aria-expanded', 'false');
    button.addEventListener('click', function () {
      var panel = panelFor(box, id, p);
      var open = panel.hidden || button.getAttribute('aria-expanded') !== 'true';
      panel.hidden = !open;
      button.setAttribute('aria-expanded', open ? 'true' : 'false');
      if (open) { var t = panel.querySelector('input'); if (t) t.focus(); }
    });
  }

  // A block for every product (the test page): name, price, Buy, launch price, trial.
  function listAll(target) {
    // The test page promises the sandbox: with live payments set, it sells nothing.
    if (!config.paddle || config.paddle.environment !== 'sandbox') {
      target.appendChild(el('p', { class: 'message', text: 'The shop is set to take real payments, so this test page sells nothing.' }));
      return;
    }
    Object.keys(config.products || {}).forEach(function (id) {
      var p = config.products[id];
      var box = el('div', { class: 'shop-buy', 'data-shop-product': id }, [
        el('h3', { text: p.name + (p.listed ? '' : ' (not listed on the site)') }),
        el('p', { class: 'shop-price' }, [el('span', { text: p.price || '' }), el('button', { type: 'button', class: 'button shop-button', 'data-shop-buy': '', text: 'Buy' })])
      ]);
      if (introApplies(p)) box.appendChild(el('p', { class: 'shop-intro', 'data-shop-intro': '', text: 'Launch price ' + p.introPrice + ' until ' + longDate(p.introEnds) + '.' }));
      if (p.trialDays) box.appendChild(el('p', { class: 'shop-trial', text: p.trialDays + '-day free trial: download the installer and run it without a code.' }));
      box.appendChild(el('p', { class: 'shop-tax', text: 'Tax is added at checkout where it applies.' }));
      if (p.seats) box.appendChild(el('p', { text: 'One code authorises up to ' + p.seats + ' computers.' }));
      target.appendChild(box);
    });
  }

  function start() {
    var boxes = document.querySelectorAll('[data-shop-product]');
    var all = document.querySelector('[data-shop-all]');
    if (!boxes.length && !all) return;
    fetch(new URL('shop.json', here).href, { cache: 'no-cache' })
      .then(function (r) { if (!r.ok) throw new Error(r.status); return r.json(); })
      .then(function (c) {
        config = c;
        if (all) listAll(all);
        document.querySelectorAll('[data-shop-product]').forEach(wire);
      })
      .catch(function () {
        document.querySelectorAll('[data-shop-buy]').forEach(function (b) {
          b.disabled = true;
          b.title = 'The shop could not load. Reload the page to try again.';
        });
        if (all) all.appendChild(el('p', { role: 'status', text: 'The shop settings did not load. Reload the page to try again.' }));
      });
  }

  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
  else start();
})();
