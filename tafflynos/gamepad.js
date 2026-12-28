// Gamepad auf allen Seiten von TafflynOS und in Tafflyns Welt: Steuerkreuz und linker Stick wandern, A öffnet, B geht zurück
// Nur solange eins erkannt ist: Vorher und nach dem Abziehen ist davon nichts auf der Seite. Läuft auch ohne HTTPS (Chrome, Edge, Firefox ab 125). Eine Seite kann mit window.PADWELT eigene Griffe mitbringen, siehe entwuerfe/welt/griffe.js
(()=>{'use strict';const TOT=.22,ENG='a[href],button,input,select,textarea,summary,video[controls],[tabindex]:not([tabindex="-1"])',mess=v=>{const a=Math.abs(v||0);return a<TOT?0:Math.sign(v)*((a-TOT)/(1-TOT))**1.5};
let da=false,stelle=null,alt=0,vorher=[],warte=false,wieder=0,richtung='',ring=null,hilfe=null,halt=null;
const css=document.createElement('style');css.textContent=`#padring{position:fixed;z-index:2147483000;left:0;top:0;pointer-events:none;border:4px solid #ffb52e;border-radius:18px;box-shadow:0 0 0 2px rgba(35,16,74,.85),0 0 22px rgba(255,181,46,.55);opacity:0;transition:opacity .15s}#padring span{position:absolute;left:50%;top:calc(100% + 8px);transform:translateX(-50%);white-space:nowrap;background:#23104a;color:#fff;border-radius:14px;padding:5px 13px;font:700 16px/1.3 Nunito,Figtree,"Segoe UI",sans-serif}#padring span:empty{display:none}
#padhilfe{position:fixed;z-index:2147483001;inset:auto auto 56px 50%;transform:translateX(-50%);margin:0;border:0;display:flex;flex-wrap:wrap;justify-content:center;gap:8px 18px;width:max-content;max-width:calc(100vw - 24px);background:rgba(35,16,74,.94);color:#fff;border-radius:22px;padding:12px 20px;font:650 16px/1.4 Nunito,Figtree,"Segoe UI",sans-serif;box-shadow:0 14px 40px rgba(10,4,40,.45);pointer-events:none}#padhilfe span{white-space:nowrap}#padhilfe b{display:inline-grid;place-items:center;min-width:28px;height:28px;padding:0 8px;margin-right:7px;border-radius:14px;background:#ffb52e;color:#23104a;font-weight:800;font-size:15px}@media(max-width:760px){#padhilfe{bottom:110px;font-size:15px}}`;
const NAMEN=id=>/054c|dualsh|dualse|playstation|^wireless controller/i.test(id)?['✕','○','□','△','L1','R1','L2','R2','Create','Options']:/057e|nintendo|joy-con|pro controller/i.test(id)?['B','A','Y','X','L','R','ZL','ZR','−','+']:['A','B','X','Y','LB','RB','LT','RT','Ansicht','Menü'];
let name=NAMEN('');
const sichtbar=e=>{if(e.disabled||e.closest('[hidden],[inert],[aria-hidden="true"]')||e.checkVisibility&&!e.checkVisibility())return null;const r=e.getBoundingClientRect();if(r.width<4||r.height<4)return null;const s=getComputedStyle(e);return s.visibility=='hidden'||s.pointerEvents=='none'||+s.opacity<.1?null:r};
// Was gerade obenauf liegt, hält den Fokus bei sich: Kontextmenü, Dialog, Zeitung
const ebene=()=>document.getElementById('kmenu')||[...document.querySelectorAll('dialog[open]')].pop()||window.PADWELT?.ebene()||null;
const punkte=()=>[...(ebene()||document).querySelectorAll(ENG)].map(e=>[e,sichtbar(e)]).filter(p=>p[1]);
const fest=e=>{for(;e&&e!=document.body;e=e.parentElement)if(/fixed|sticky/.test(getComputedStyle(e).position))return true;return false};
const zeig=e=>{halt=e;e.focus({preventScroll:true,focusVisible:true});if(!fest(e)||e.closest('dialog'))e.scrollIntoView({block:'nearest',inline:'nearest'});const r=e.getBoundingClientRect(),o=100,u=innerHeight-130;if(!ebene()&&!fest(e)&&r.height<u-o)r.top<o?scrollBy(0,r.top-o):r.bottom>u&&scrollBy(0,r.bottom-u)};
// Der nächste Punkt in einer Richtung: Was in der Flucht liegt, geht vor
const angeheftet=e=>{for(;e&&e!=document.body;e=e.parentElement)if(getComputedStyle(e).position=='fixed')return true;return false};
// Angeheftete Leisten kommen erst dran, wenn die Seite selbst in dieser Richtung nichts mehr hat
const naechster=(L,von,x,y)=>{let best=null,w=1e9;const leiste=!ebene()&&!angeheftet(halt);for(const[e,r]of L){if(e==halt)continue;const weit=x?(x>0?r.left-von.right:von.left-r.right):(y>0?r.top-von.bottom:von.top-r.bottom),mitte=x?((r.left+r.right)-(von.left+von.right))*x:((r.top+r.bottom)-(von.top+von.bottom))*y;if(mitte<=2||weit<-Math.min(x?r.width:r.height,x?von.width:von.height)*.6)continue;const quer=x?Math.max(0,r.top-von.bottom,von.top-r.bottom):Math.max(0,r.left-von.right,von.left-r.right),schief=x?Math.abs(r.top+r.bottom-von.top-von.bottom)/2:Math.abs(r.left+r.right-von.left-von.right)/2,k=Math.max(0,weit)+quer*3+Math.min(schief,200)*.15+(leiste&&angeheftet(e)?1e5:0);if(k<w)w=k,best=e}return best};
// Baut eine Seite ihre Liste neu auf, geht es dort weiter, wo der Rahmen zuletzt stand
const hier=()=>{if(halt&&halt.isConnected&&sichtbar(halt)&&(ebene()||document).contains(halt))return halt;if(!halt||!stelle||halt.isConnected)return null;let best=null,w=60;for(const[e,r]of punkte()){const d=Math.hypot(r.left-stelle.left,r.top-stelle.top);if(d<w)w=d,best=e}if(best)zeig(best);else halt=null;return best};
const erster=()=>{const A=punkte(),M=ebene()?[]:A.filter(p=>!p[0].closest('nav,#hw,#kopf')),L=M.length?M:A;return(L.find(([e,r])=>!fest(e)&&r.top>=0&&r.bottom<=innerHeight)||L[0]||[])[0]};
const melde=(e,a)=>{for(const n of a)e.dispatchEvent(new Event(n,{bubbles:true}))};
function wandern(x,y){const W=window.PADWELT;if(W&&!ebene())return W.wandern(x,y);const e=hier();if(!e){const n=erster();return n?zeig(n):0}
 // Regler und Auswahllisten verstellt das Steuerkreuz nach links und rechts
 if(x&&e.type=='range'){const v=+e.value,s=(+e.step||1),g=Math.max(s,((+e.max||100)-(+e.min||0))/25);e.value=v+x*Math.round(g/s)*s;if(+e.value!=v)melde(e,['input','change']);return}
 if(x&&e.localName=='select'){const n=e.selectedIndex+x;if(n>=0&&n<e.length){e.selectedIndex=n;melde(e,['input','change'])}return}
 const n=naechster(punkte(),e.getBoundingClientRect(),x,y);n?zeig(n):y&&rollen(y*innerHeight*.4,e)}
const rollen=(w,e)=>{for(let k=e||ebene()||document.scrollingElement;k;k=k.parentElement)if(k.scrollHeight>k.clientHeight+4&&(k==document.scrollingElement||/auto|scroll/.test(getComputedStyle(k).overflowY))){k.scrollBy(0,w);return}document.scrollingElement.scrollBy(0,w)};
const weg=f=>{try{sessionStorage.padweg=Date.now()}catch{}f()};
function oeffnen(){const W=window.PADWELT;if(W&&!ebene())return W.oeffnen();const e=hier();if(!e){const n=erster();return n?zeig(n):0}if(e.localName=='select'||/^(range|text|search|password|email|url|number|time|date)$/.test(e.type)||e.localName=='textarea')return e.focus();weg(()=>e.click());setTimeout(()=>{if(da&&!hier()&&!(window.PADWELT&&!ebene())){const n=erster();if(n)zeig(n)}},250)}
function zurueck(){const o=ebene();if(o){if(o.id=='kmenu')dispatchEvent(new Event('blur'));else if(o.localName=='dialog'){if(o.dispatchEvent(new Event('cancel',{cancelable:true})))o.close()}else window.PADWELT.zu(o);return}
 const W=window.PADWELT;if(W&&W.zurueck())return;const k=hier()?.closest('details[open]');if(k&&!W){k.open=false;return zeig(k.querySelector('summary'))}const p=location.pathname;if(p=='/'||location.protocol=='file:')return;const z=document.getElementById('zl');weg(()=>{if(z&&sichtbar(z))z.click();else location.href='/'})}
// Schultertasten blättern im Hauptmenü, in der Welt von Tafflyn zu Tafflyn
function blaettern(d){if(ebene())return;const W=window.PADWELT;if(W)return W.blaettern(d);const L=[...document.querySelectorAll('#hm a')].filter(sichtbar);if(!L.length)return;const i=L.findIndex(a=>a.getAttribute('aria-current'));weg(()=>L[(i+d+L.length)%L.length].click())}
function menue(){if(ebene())return zurueck();const W=window.PADWELT;if(W)return W.menue();const a=document.querySelector('#hm a[aria-current]')||document.querySelector('#hm a');if(a)zeig(a)}
function mehr(){if(ebene())return;const W=window.PADWELT,p=W?W.ort():hier()&&(r=>[hier(),r.left+Math.min(r.width/2,60),r.top+r.height/2])(hier().getBoundingClientRect());if(!p)return;p[0].dispatchEvent(new MouseEvent('contextmenu',{bubbles:true,cancelable:true,clientX:p[1],clientY:p[2],button:2}));const k=document.querySelector('#kmenu button');if(k)halt=k,k.focus()}
let hilfeBis=0;const hilfeZeigen=s=>{const W=window.PADWELT,T=W?W.hilfe(name):[['Steuerkreuz','auswählen'],[name[0],'öffnen'],[name[1],'zurück'],[name[4]+' '+name[5],'Menü blättern'],[name[3],'mehr'],['Stick rechts','rollen']];hilfe.replaceChildren(...T.map(([t,w])=>{const s=document.createElement('span'),b=document.createElement('b');b.textContent=t;s.append(b,w);return s}));hilfe.hidden=false;hilfe.style.display='';hilfeBis=performance.now()+s*1000};
const hilfeWeg=()=>{hilfe.style.display='none';hilfeBis=0};
// Dialoge liegen über allem. Ring und Hilfe wandern darum mit hinein
const obenauf=()=>{const o=[...document.querySelectorAll('dialog[open]')].pop()||document.body;if(ring.parentNode!=o)o.append(ring,hilfe)};
function ringSetzen(){const W=window.PADWELT;let r=null,t='',rund=18;if(W&&!ebene()){const w=W.ring();if(w)[r,t]=w}else{const e=hier();if(e){stelle=r=e.getBoundingClientRect();const b=getComputedStyle(e).borderTopLeftRadius,n=parseFloat(b)||0;rund=Math.max(10,/%/.test(b)?r.width*n/100:Math.min(n,r.height/2))+6}}if(!r){ring.style.opacity=0;return}
 let x=r.left-6,y=r.top-6,b=r.width+12,h=r.height+12;const d=ring.parentNode;if(d!=document.body&&getComputedStyle(d).transform!='none'){const q=d.getBoundingClientRect();x-=q.left;y-=q.top}ring.style.cssText=`opacity:1;transform:translate(${x}px,${y}px);width:${b}px;height:${h}px;border-radius:${W&&!ebene()?Math.min(b,h)/2:rund}px;box-sizing:border-box`;if(ring.firstChild.textContent!=t)ring.firstChild.textContent=t}
const lesen=g=>{const B=g.buttons.map(b=>b.pressed||b.value>.5),A=g.axes;let kx=(B[15]?1:0)-(B[14]?1:0),ky=(B[13]?1:0)-(B[12]?1:0);
 // Ohne Standardbelegung meldet mancher Browser das Steuerkreuz als Achsen
 if(g.mapping!='standard'&&!kx&&!ky&&A.length>7)kx=Math.round(A[6]),ky=Math.round(A[7]);
 return{B,kx,ky,lx:mess(A[0]),ly:mess(A[1]),rx:mess(A[2]),ry:mess(A[3]),lt:g.buttons[6]?.value||0,rt:g.buttons[7]?.value||0}};
function an(g){da=true;name=NAMEN(g.id);if(!ring){document.head.append(css);ring=document.createElement('div');ring.id='padring';ring.setAttribute('aria-hidden','true');ring.append(document.createElement('span'));hilfe=document.createElement('div');hilfe.id='padhilfe';hilfe.setAttribute('role','status')}
 // Wer mit gedrückter Taste auf eine neue Seite kommt, öffnet dort nicht gleich das Nächste
 let kam=0;try{kam=+sessionStorage.padweg||0;delete sessionStorage.padweg}catch{}warte=Date.now()-kam<4000;vorher=[];let neu=true;try{neu=!sessionStorage.padhilfe;sessionStorage.padhilfe=1}catch{}obenauf();hilfeWeg();if(neu)hilfeZeigen(9);alt=performance.now();if(!window.PADWELT){const e=erster();if(e&&!hier())zeig(e)}requestAnimationFrame(bild)}
const finde=()=>[...(navigator.getGamepads?.()||[])].filter(g=>g&&g.connected&&g.buttons.length>3).sort((a,b)=>b.timestamp-a.timestamp)[0];
function bild(z){const g=finde();if(!g){da=false;halt=null;hilfeBis=0;ring.remove();hilfe.remove();css.remove();ring=null;window.PADWELT?.ring(true);return}requestAnimationFrame(bild);const dt=Math.min(.12,Math.max(0,(z-alt)/1000));alt=z;if(document.hidden||!document.hasFocus()){vorher=g.buttons.map(b=>b.pressed);return}
 const s=lesen(g),neu=i=>s.B[i]&&!vorher[i];obenauf();if(warte){if(s.B.some(b=>b))return ringSetzen();warte=false}
 const W=window.PADWELT,frei=W&&!ebene(),sx=frei?0:Math.abs(s.lx)>.3&&Math.abs(s.lx)>=Math.abs(s.ly)?Math.sign(s.lx):0,sy=frei||sx?0:Math.abs(s.ly)>.3?Math.sign(s.ly):0,x=s.kx||(s.ky?0:sx),y=s.kx?0:s.ky||sy,r=x+','+y;
 if(!x&&!y)richtung='';else if(r!=richtung)richtung=r,wieder=z+380,wandern(x,y);else if(z>wieder)wieder=z+130,wandern(x,y);
 if(frei)W.stick(s,dt);else if(s.ry)rollen(s.ry*1400*dt,hier());
 if(neu(0))oeffnen();else if(neu(1))zurueck();else if(neu(2))frei&&W.lesen();else if(neu(3))mehr();else if(neu(4))blaettern(-1);else if(neu(5))blaettern(1);else if(neu(8))hilfeBis?hilfeWeg():hilfeZeigen(15);else if(neu(9))menue();
 vorher=s.B;if(hilfeBis&&z>hilfeBis)hilfeWeg();ringSetzen()}
const sehen=()=>{if(da||document.body.classList.contains('hintergrund'))return;const g=finde();if(g)an(g)};addEventListener('gamepadconnected',sehen);
// Wer zur Maus, zur Tastatur oder zum Finger greift, sieht keinen Rahmen mehr, bis das Gamepad wieder dran ist
addEventListener('pointerdown',()=>{halt=null;window.PADWELT?.ring(true)},true);
addEventListener('focusin',v=>{if(da&&v.target.matches?.(ENG))halt=v.target});
if(document.readyState=='complete')sehen();else addEventListener('load',sehen)})();
