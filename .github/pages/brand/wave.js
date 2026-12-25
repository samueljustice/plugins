/* The wave under the title drifts slowly from left to right. The dots stay where they are and rise and fall with it, as
   samples do, and every few seconds a pulse runs along them. It rests while off screen, and stands still for anyone
   who prefers less motion. */
(function(){
  var W=1200,M=48,still=window.matchMedia&&matchMedia('(prefers-reduced-motion: reduce)').matches;
  function sig(x,t){var u=x/W;return Math.sin(u*Math.PI*18-t*.75)*(.2+.8*Math.pow(Math.sin(u*Math.PI*1.9+.5-t*.11),2))*(.92+.08*Math.sin(t*.9));}
  var waves=[].map.call(document.querySelectorAll('svg.wave.u2'),function(s){
    return {s:s,line:s.querySelector('polyline'),st:[].map.call(s.querySelectorAll('.st line'),function(l){var c=l.nextElementSibling;return{l:l,c:c,x:+l.getAttribute('x1'),r:+c.getAttribute('r'),o:+l.getAttribute('opacity')};}),on:true};});
  function draw(w,t){
    var p='',x;for(x=0;x<=W;x+=4)p+=x+','+(M-40*sig(x,t)).toFixed(1)+' ';w.line.setAttribute('points',p);
    var head=((t/5.5)%1)*1.5*W-.1*W;
    w.st.forEach(function(d){var y=(M-40*sig(d.x,t)).toFixed(1),k=(d.x-head)/(d.x<head?150:34),g=Math.exp(-k*k);
      d.l.setAttribute('y2',y);d.c.setAttribute('cy',y);d.c.setAttribute('r',(d.r*(1+.95*g)).toFixed(2));
      d.l.setAttribute('opacity',Math.min(1,d.o*(.62+.7*g)).toFixed(2));d.c.setAttribute('opacity',(.72+.28*g).toFixed(2));});
  }
    if(still)return;
  if(window.IntersectionObserver){var io=new IntersectionObserver(function(es){es.forEach(function(e){waves.forEach(function(w){if(w.s===e.target)w.on=e.isIntersecting;});});});waves.forEach(function(w){io.observe(w.s);});}
  var last=0;requestAnimationFrame(function go(n){if(n-last>30){last=n;waves.forEach(function(w){if(w.on)draw(w,n/1000);});}requestAnimationFrame(go);});
})();
