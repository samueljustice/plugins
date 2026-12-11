(function () {
  function go() { XP.boot(); XP.peel(); }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', go); else go();
})();
