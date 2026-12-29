// Startseite der Tafflyns. Alle Wesen malt derselbe Zeichner wie auf den Geräten (wesen.wasm), hier im Browser.
{
const $ = (i) => document.getElementById(i);
const HAUT = ['glatte Haut', 'Fell', 'Schuppen', 'Federn', 'Panzer', 'Lackhaut', 'Samt', 'Kristall', 'Moos', 'Perlmutt', 'Stein', 'Glut'];
const MUSTER = ['', 'Punkte', 'Streifen', 'Flecken', 'Sterne', 'Ringe', 'Rauten', 'Wellen', 'Zickzack', 'Sprenkel', 'Blüten', 'Marmor', 'Netz', 'Monde', 'Herzen', 'Blätter'];
const ruhig = matchMedia('(prefers-reduced-motion:reduce)');
let X = null;

// ---- Himmel nach der Uhr des Besuchers
const std = new Date().getHours();
const zeit = std >= 8 && std < 16 ? 'tag' : std >= 21 || std < 6 ? 'nacht' : '';
if (zeit) $('buehne').classList.add(zeit);
$('tor').classList.add('nacht');

// ---- Die Zahlen ausgeschrieben
const stellen = (s) => s.replace(/\B(?=(\d{3})+$)/g, ' ');
$('n80').textContent = stellen('1' + '0'.repeat(80));
$('n111').textContent = stellen('16' + '0'.repeat(110));

// ---- Der Flyer bewegt sich nur, solange er zu sehen ist, und nie bei „Bewegung reduzieren“
new IntersectionObserver(([e]) => { if (e.isIntersecting && !ruhig.matches) e.target.play().catch(() => {}); else e.target.pause(); }).observe($('flyerfilm'));

// ---- Zeichner
const hinein = (b) => { new Uint8Array(X.memory.buffer).set(b.subarray(0, 64), X.bild_eingabe()); return Math.min(64, b.length); };
const lies = (p) => { if (!p) return null; const b = new Uint8Array(X.memory.buffer); let e = p; while (b[e]) e++; return new TextDecoder().decode(b.subarray(p, e)); };
const vonHex = (h) => Uint8Array.from(h.match(/../g) || [], (x) => parseInt(x, 16));
const alsHex = (b) => Array.from(b, (x) => x.toString(16).padStart(2, '0')).join('');
const zufall = (n) => crypto.getRandomValues(new Uint8Array(n));
const unter = (n) => crypto.getRandomValues(new Uint32Array(1))[0] % n;

// 32 Gene, 16 Zusatzgene und die erwachsene Gestalt
function wuerfel() {
  const g = zufall(49), e = g.subarray(32);
  const art = () => 1 + unter(17), los = unter(100);
  e[0] = (1 + unter(12)) << 4 | 6 + unter(10);
  e[1] = los < 30 ? 0 : art();
  e[2] = los < 30 || los < 45 ? 0 : los < 65 ? e[1] : art();
  e[3] = unter(7) ? 0 : art();
  e[4] = 78 + unter(100); e[5] = 60 + unter(136);
  e[14] = unter(9) << 4 | 4 + unter(12);
  g[48] = 11 + unter(6);
  return g;
}
function wesen(g) { // null, wenn die Gene nicht stimmen
  const n = hinein(g.subarray(0, 48)), w = JSON.parse(lies(X.stamm_wesen(n, g[48])) || 'null');
  if (w) { w.b8 = vonHex(w.bild); w.gene = g; }
  return w;
}
function male(c, t) {
  const g = Math.max(64, Math.min(480, Math.round(c.clientWidth * Math.min(2, devicePixelRatio || 1))));
  if (!c.clientWidth || !c.w) return;
  const n = hinein(c.w.b8), z = c.zeit + t, h = new Float32Array(X.memory.buffer, X.bild_haltung(), 17);
  h.fill(0);
  const froh = c.froh ? Math.max(0, 1 - (performance.now() - c.froh) / 1400) : 0;
  h[0] = froh ? Math.abs(Math.sin(performance.now() / 130)) * .07 * froh : 0;
  h[1] = .02 * Math.sin(z * 2.1); h[2] = .035 * Math.sin(z * .8); h[3] = z % 4.3 < .16 && t ? 1 : 0;
  h[4] = .6 * Math.sin(z * .5) * Math.sin(z * .23 + 1); h[6] = froh * .6; h[7] = froh; h[8] = z;
  const ab = performance.now(), p = X.bild_figur(n, g);
  if (!p) return;
  if (c.da) X.bild_dauer(performance.now() - ab);
  if (c.width !== g) c.width = c.height = g;
  c.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(X.memory.buffer, p, g * g * 4), g, g), 0, 0);
  c.da = performance.now();
}
// Bewegt wird, was zu sehen ist, reihum mit höchstens 12 ms je Bild. Bilder mit still malt er einmal
let bilder = [], nr = 0, vor = 0;
const schau = new IntersectionObserver((l) => { for (const e of l) e.target.sicht = e.isIntersecting; }, { rootMargin: '150px' });
function zeige(c, w, still) { c.w = w; c.zeit = Math.random() * 9; c.still = still; c.da = 0; if (!bilder.includes(c)) { bilder.push(c); schau.observe(c); } }
function lauf(ms) {
  requestAnimationFrame(lauf);
  if (document.hidden || ms - vor < 30) return;
  vor = ms;
  bilder = bilder.filter((c) => c.isConnected || schau.unobserve(c));
  const l = bilder.filter((c) => c.sicht && (!c.da || !c.still && !ruhig.matches)), ende = performance.now() + 12;
  for (let i = 0; i < l.length && performance.now() < ende; i++) male(l.find((c) => !c.da) || l[nr++ % l.length], ruhig.matches ? 0 : ms / 1000);
}
const leinwand = () => { const c = document.createElement('canvas'); c.setAttribute('aria-hidden', 'true'); return c; };

// ---- Bühne: Platz in Prozent, Größe als Anteil der Höhe
const PLAETZE = [[56, 8, .5], [72, 0, .6], [90, 6, .5], [36, 3, .44], [15, -2, .5]], SCHMAL = [[25, 14, .37], [76, 12, .4], [48, -1, .43]];
function gruppe() {
  const schmal = innerWidth < 760, l = schmal ? SCHMAL : PLAETZE, teile = [];
  for (const [x, y, g] of l) {
    const w = wesen(wuerfel()), k = document.createElement('button'), s = document.createElement('i'), c = leinwand();
    k.className = 'gast'; s.className = 'schatten'; k.type = 'button';
    k.setAttribute('aria-label', w.art + ' begrüßen');
    for (const e of [k, s]) e.style.cssText = `--x:${x}%;--y:${y}%;--g:min(${g * 100}vh,${schmal ? g * 160 : g * 62}vw,${g * 980}px)`;
    k.onclick = () => { c.froh = performance.now(); };
    k.append(c); teile.push(s, k); zeige(c, w);
    c.froh = performance.now() + 300;
  }
  $('gruppe').replaceChildren(...teile);
}

// ---- Ein einzelnes
const teileVon = (g) => {
  const e = g.subarray(32), m = [...new Set([MUSTER[e[12] >> 4], MUSTER[e[12] & 15]])].filter(Boolean);
  return [['Oberfläche', HAUT[(e[0] >> 4) - 1] || HAUT[0]], ['Muster', m.join(' und ') || 'keins'], ['Statur', e[5] < 100 ? 'zierlich' : e[5] > 156 ? 'kräftig' : 'mittel']];
};
let jetzt = null; const alte = [];
function einzeln(w, merken = true) {
  if (jetzt && merken) { alte.unshift(jetzt); alte.length = Math.min(6, alte.length); }
  jetzt = w; zeige($('eins'), w); $('eins').froh = performance.now();
  $('eins').setAttribute('aria-label', w.art);
  $('art').textContent = w.art;
  $('merk').replaceChildren(...teileVon(w.gene).flatMap(([a, b]) => { const t = document.createElement('dt'), d = document.createElement('dd'); t.textContent = a; d.textContent = b; return [t, d]; }));
  $('zuletzt').replaceChildren(...alte.map((a) => { const k = document.createElement('button'), c = leinwand(); k.type = 'button'; k.setAttribute('aria-label', a.art + ' noch einmal zeigen'); k.append(c); k.onclick = () => { alte.splice(alte.indexOf(a), 1); einzeln(a); }; zeige(c, a, true); return k; }));
}
function ausLink() { const m = /^#w-([0-9a-f]{98})$/.exec(location.hash); return m && wesen(vonHex(m[1])); }

// ---- Mischen
let paar = [0, 13], saat = 1;
const artName = (a) => a < 0 ? 'Tafflyn' : lies(X.stamm_artname(a));
const fertig = (p) => { const w = JSON.parse(lies(p)); w.b8 = vonHex(w.bild); return w; };
function kinder() {
  $('paar').textContent = artName(paar[0]) + ' und ' + artName(paar[1]);
  $('kinder').replaceChildren(...[0, 1, 2, 3, 4, 5].map((i) => { const c = leinwand(), w = fertig(X.stamm_kind(paar[0], paar[1], saat + i)); c.setAttribute('role', 'img'); c.removeAttribute('aria-hidden'); c.setAttribute('aria-label', w.art); zeige(c, w); return c; }));
  for (const k of $('arten').children) k.setAttribute('aria-pressed', paar.includes(k.a));
}
function arten() {
  for (let a = -1; a < X.stamm_arten(); a++) {
    const k = document.createElement('button'), c = leinwand(), t = document.createElement('span');
    k.type = 'button'; k.a = a; t.textContent = artName(a); k.append(c, t); zeige(c, fertig(X.stamm_art(a, 3)), true);
    k.onclick = () => { paar = [paar[1], a]; saat += 6; kinder(); };
    $('arten').append(k);
  }
}

// ---- Reisende in der Abteilung Spiele
function reisende() {
  $('reisende').replaceChildren(...[[8, 7], [92, 7]].map(([x, y]) => { const d = document.createElement('div'), c = leinwand(); d.className = 'gast'; d.style.cssText = `--x:${x}%;--y:${y}px;--g:clamp(120px,15vw,215px)`; d.append(c); zeige(c, wesen(wuerfel())); return d; }));
}

(async () => {
  try {
    const m = await (await fetch('wesen.wasm')).arrayBuffer();
    X = (await WebAssembly.instantiate(m, { wasi_snapshot_preview1: { proc_exit() {} } })).instance.exports;
    X._initialize(); X.bild_raeumlich(1);
  } catch {
    $('art').textContent = 'Der Zeichner lädt gerade nicht. Bitte lade die Seite neu.';
    return;
  }
  for (let i = 0; i < 6; i++) alte.push(wesen(wuerfel()));
  gruppe(); einzeln(ausLink() || wesen(wuerfel())); arten(); kinder(); reisende();
  $('andere').onclick = gruppe;
  $('wuerfeln').onclick = () => einzeln(wesen(wuerfel()));
  $('kreuzen').onclick = () => { saat += 6; kinder(); };
  $('teilen').onclick = async (e) => {
    const k = e.currentTarget, url = location.href.split('#')[0] + '#w-' + alsHex(jetzt.gene);
    try { await navigator.clipboard.writeText(url); k.textContent = 'Link ist kopiert'; } catch { history.replaceState(null, '', url); k.textContent = 'Der Link steht in der Adresszeile'; }
    setTimeout(() => { k.textContent = 'Link zu diesem Tafflyn'; }, 2500);
  };
  const vomLink = () => { const w = ausLink(); if (w) { if (w.bild !== jetzt.bild) einzeln(w); $('wurf').scrollIntoView({ block: 'center' }); } };
  addEventListener('hashchange', vomLink); vomLink();
  let schmal = innerWidth < 760;
  addEventListener('resize', () => { if (schmal !== innerWidth < 760) { schmal = !schmal; gruppe(); } });
  requestAnimationFrame(lauf);
})();
}
