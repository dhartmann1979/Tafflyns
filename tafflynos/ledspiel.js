// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Animationen für Ring und Streifen mit mehreren LEDs, zum Ansehen und Wählen. Eine Datei für TafflynOS (monitor.html), TafflynOS Mini und die App.
// Die Bilder rechnet sie wie tafflyn/ledspiel.hpp: Änderungen immer an beiden Stellen, tests/ledspiel.test.mjs vergleicht sie.
//   <led-bild n="8" form="ring" wahl="0"></led-bild>   Vorschau, wahl = Art + 8 × Farbe
//   LEDSPIEL.wahl(feld, name, text, wert, n, form)      Karte mit Vorschau und Knöpfen (data-tu="led" data-k=feld data-wert=neue Wahl)
globalThis.LEDSPIEL=(()=>{const ARTEN=['Füllen','Atmen','Lauflicht','Funkeln','Aus'],FARBEN=['Magenta','Grün','Blau','Türkis','Gelb','Orange','Rot','Weiß','Lila','Regenbogen'],
F=[[255,0,255],[0,255,73],[0,40,255],[0,220,220],[255,170,0],[255,80,0],[255,0,0],[170,170,170],[120,0,255]];
function farbe(f,i,n,ms){if(f<9)return F[f];const h=Math.floor(i*1530/n+0)+Math.floor(ms%4000*1530/4000),k=h%1530,s=k%255;return[[255,s,0],[255-s,255,0],[0,255,s],[0,255-s,255],[s,0,255],[255,0,255-s]][Math.floor(k/255)]}
const welle=(ms,d)=>.5-.5*Math.cos(ms%d*6.2831853/d),wurf=(i,s)=>{let x=(Math.imul(s,2654435761)^Math.imul(i+1,40503))>>>0;x=(x^x>>>15)>>>0;x=Math.imul(x,2246822519)>>>0;x=(x^x>>>13)>>>0;return(x&255)/255};
function anteil(art,i,da,voll,fertig,ms){if(art==1)return.15+.85*welle(ms,2400);
if(art==2){let w=ms%1600*da/1600-i;if(w<0)w+=da;return Math.max(.08,1-w/Math.max(1.5,da*.45))}
if(art==3){const t=ms+i*97,s=Math.floor(t/220),a=wurf(i,s),v=a+(wurf(i,s+1)-a)*(t%220)/220;return.08+.92*v*v}
return fertig?.4+.6*welle(ms,1200):voll?1:.1+.9*welle(ms,1200)}
// Je LED [Rot, Grün, Blau, Helligkeit 0..1], die Farbe voll
function bild(n,wahl,prozent,ms){const art=wahl&7,f=wahl>>3,voll=Math.floor(n*Math.min(prozent,100)/100),da=Math.min(n,voll+1);return Array.from({length:n},(_,i)=>[...farbe(f,i,n,ms),art==4||i>=da?0:anteil(art,i,da,i<voll,prozent>=100,ms)])}
const probe=ms=>Math.min(100,Math.floor(ms%6000/45));
const gueltig=w=>Number.isInteger(w)&&w>=0&&(w&7)<5&&w>>3<10;
if(!customElements.get('led-bild'))customElements.define('led-bild',class extends HTMLElement{
connectedCallback(){if(!this.shadowRoot){this.attachShadow({mode:'open'}).innerHTML='<style>:host{display:block}canvas{display:block;width:100%;height:auto}</style><canvas aria-hidden="true"></canvas>'}this.an=1;const ruhig=matchMedia('(prefers-reduced-motion:reduce)');
const lauf=()=>{if(!this.an)return;if(!document.hidden&&this.offsetWidth)this.male(ruhig.matches?2700:performance.now());setTimeout(()=>requestAnimationFrame(lauf),ruhig.matches?400:25)};lauf()}
disconnectedCallback(){this.an=0}
male(ms){const n=+this.getAttribute('n')||8,streif=this.getAttribute('form')=='streifen',c=this.shadowRoot.querySelector('canvas'),W=streif?320:200,H=streif?72:200,z=2;if(c.width!=W*z||c.height!=H*z)c.width=W*z,c.height=H*z;const g=c.getContext('2d'),wahl=+this.getAttribute('wahl')||0,p=probe(ms);
g.setTransform(z,0,0,z,0,0);g.clearRect(0,0,W,H);g.lineCap='round';g.strokeStyle='#0d0e1b';g.beginPath();if(streif)g.lineWidth=44,g.moveTo(28,H/2),g.lineTo(W-28,H/2);else g.lineWidth=40,g.arc(100,100,68,0,7);g.stroke();
bild(n,wahl,p,ms).forEach(([r,gr,b,a],i)=>{const w=i/n*2*Math.PI,x=streif?32+i*(W-64)/(n-1):100+68*Math.sin(w),y=streif?H/2:100-68*Math.cos(w),R=Math.min(8,streif?(W-64)/n/2.6:190/n),t=Math.sqrt(a),hell=255/Math.max(r,gr,b,1);[r,gr,b]=[r,gr,b].map(v=>Math.min(255,v*hell));
g.fillStyle='#2c303e';g.beginPath();g.arc(x,y,R,0,7);g.fill();if(!a)return;const s=g.createRadialGradient(x,y,0,x,y,R*3);s.addColorStop(0,`rgba(${r},${gr},${b},${.65*t})`);s.addColorStop(1,`rgba(${r},${gr},${b},0)`);g.fillStyle=s;g.beginPath();g.arc(x,y,R*3,0,7);g.fill();
g.fillStyle=`rgba(${[r,gr,b].map(v=>v+(255-v)*.3)},${t})`;g.beginPath();g.arc(x,y,R,0,7);g.fill()});
if(!streif){g.fillStyle='#8b8fa8';g.font='600 24px system-ui,sans-serif';g.textAlign='center';g.textBaseline='middle';g.fillText((wahl&7)==4?'aus':p+' %',100,101)}}});
if(!document.getElementById('ledspiel-stil')){const s=document.createElement('style');s.id='ledspiel-stil';s.textContent=`.ledw{display:grid;grid-template-columns:132px 1fr;gap:6px 20px;align-items:center;padding:16px 0;border-top:1px solid var(--linie,var(--r))}.ledw.streif{grid-template-columns:1fr}.ledw:first-child{border-top:0}.ledw led-bild{grid-row:1/4;align-self:center}.ledw.streif led-bild{grid-row:auto;max-width:330px}.ledw h3{margin:0;font-size:17px}.ledw p{margin:2px 0 0;font-size:15px;color:var(--leise,var(--l))}.ledw>div>div{display:flex;flex-wrap:wrap;gap:7px;margin-top:10px}
.ledw button{font:inherit;font-size:15px;min-height:40px;margin:0;padding:6px 13px;border:1.5px solid var(--linie,var(--r));border-radius:10px;background:none;color:inherit;cursor:pointer}.ledw button[aria-pressed=true]{background:var(--akzent,var(--a));border-color:transparent;color:var(--akzent-text,var(--auf))}.ledw button.lf{width:40px;min-width:40px;height:40px;padding:0;border-radius:50%;border:3px solid var(--flaeche,var(--k));box-shadow:0 0 0 1.5px var(--linie,var(--r))}.ledw button.lf[aria-pressed=true]{box-shadow:0 0 0 3px var(--akzent,var(--a))}
@media(max-width:520px){.ledw{grid-template-columns:96px 1fr;gap:6px 14px}.ledw:not(.streif)>div{display:contents}.ledw:not(.streif)>div>div{grid-column:1/3}.ledw:not(.streif) led-bild{grid-row:1/3}}`;document.head.append(s)}
const css=f=>f==9?'conic-gradient(#f00,#ff0,#0f0,#0ff,#00f,#f0f,#f00)':['#f0f','#1fe05a','#1f4bff','#12d6d6','#ffb400','#ff6a00','#ff1f1f','#fff','#8a2bff'][f];
return{ARTEN,FARBEN,bild,probe,gueltig,text:w=>(w&7)==4?'Aus':`${ARTEN[w&7]}, ${FARBEN[w>>3]}`,
wahl:(k,name,text,w,n,form)=>{const art=w&7,f=w>>3;return`<div class="ledw ${form=='streifen'?'streif':''}" role="group" aria-label="${name}"><led-bild n="${n}" form="${form}" wahl="${w}"></led-bild><div><h3>${name}</h3><p>${text}</p><div role="group" aria-label="Art">${ARTEN.map((t,i)=>`<button type="button" data-tu="led" data-k="${k}" data-wert="${i+8*f}" aria-pressed="${i==art}">${t}</button>`).join('')}</div>${art==4?'':`<div role="group" aria-label="Farbe">${FARBEN.map((t,i)=>`<button type="button" class="lf" data-tu="led" data-k="${k}" data-wert="${art+8*i}" aria-pressed="${i==f}" aria-label="${t}" title="${t}" style="background:${css(i)}"></button>`).join('')}</div>`}</div></div>`}}})();
