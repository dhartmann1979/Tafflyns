// Die Galaxiekarte. Was sie zeigt, steht in galaxie.json, die der Server einmal am Tag schreibt (dienst/galaxie.py)
{
const $ = (i) => document.getElementById(i);
const el = (t, k, s) => { const e = document.createElement(t); if (k) e.className = k; if (s) e.textContent = s; return e; };
// Kürzel: Name, Länge, Breite, Größe, Farbe. Am Handy rücken manche Namen zur Seite
const GEGEND = {
  SH: ['Schleswig-Holstein', 9.5, 54.35, .75, 0], HH: ['Hamburg', 10.45, 53.55, .34, 3], MV: ['Mecklenburg-\nVorpommern', 12.7, 53.75, .8, 1], HB: ['Bremen', 8.35, 53.3, .28, 3],
  NI: ['Niedersachsen', 9.1, 52.55, 1.05, 2], BE: ['Berlin', 13.45, 52.6, .38, 3], BB: ['Brandenburg', 14.1, 51.85, .75, 0], ST: ['Sachsen-Anhalt', 11.75, 52.1, .7, 4],
  NW: ['Nordrhein-\nWestfalen', 7.2, 51.45, 1.1, 1], HE: ['Hessen', 9, 50.55, .8, 3], TH: ['Thüringen', 11.1, 50.85, .65, 2], SN: ['Sachsen', 13.3, 50.85, .75, 4],
  RP: ['Rheinland-Pfalz', 7, 49.95, .7, 0], SL: ['Saarland', 6.9, 49, .34, 2], BW: ['Baden-Württemberg', 8.9, 48.45, 1, 4], BY: ['Bayern', 11.7, 48.9, 1.25, 1],
  AT: ['Österreich', 13.1, 47.35, .8, 3], CH: ['Schweiz', 8.4, 46.95, .6, 2] };
const FARBE = [['60,120,255', '130,210,255'], ['150,70,235', '230,150,255'], ['20,160,170', '130,255,220'], ['235,120,50', '255,220,130'], ['225,60,140', '255,170,200']];
const STUFE = ['gerade keins', '1 bis 2', '3 bis 5', 'mehr als 5'];
const ruhig = matchMedia('(prefers-reduced-motion:reduce)');
let karte = null, sterne = [], gewaehlt = null, X = null;

// ---- Himmel
function malen() {
  const k = $('galaxie'), c = $('himmel'), B = k.clientWidth, H = k.clientHeight, d = Math.min(2, devicePixelRatio || 1), schmal = B < 760;
  c.width = B * d; c.height = H * d;
  const x = c.getContext('2d'); x.scale(d, d);
  let s = 11;  // immer derselbe Zufall, damit der Himmel jedes Mal gleich aussieht
  const r = () => { s = (Math.imul(s, 1664525) + 1013904223) >>> 0; return s / 4294967296; };
  const E = schmal ? (B - 20) / 10.6 : Math.min(B * .052, H * .105);
  const ort = (l, b) => schmal ? [B * .5 + (l - 10.4) * E, 232 + (55 - b) * 56] : [B * .515 + (l - 10.4) * E, H * .05 + (55.1 - b) * H * .104];
  const g = x.createLinearGradient(0, 0, 0, H); g.addColorStop(0, '#24155a'); g.addColorStop(.6, '#150b3a'); g.addColorStop(1, '#090519'); x.fillStyle = g; x.fillRect(0, 0, B, H);
  const fleck = (X, Y, w, f, a) => { const q = x.createRadialGradient(X, Y, 0, X, Y, w); q.addColorStop(0, `rgba(${f},${a})`); q.addColorStop(1, `rgba(${f},0)`); x.fillStyle = q; x.fillRect(X - w, Y - w, 2 * w, 2 * w); };
  for (let i = 0; i < 70; i++) fleck(r() * B, r() * H, 90 + r() * 200, ['70,40,150', '20,60,130', '100,40,120'][i % 3], .09);
  for (let i = 0; i < 900; i++) { x.fillStyle = `rgba(255,${225 + r() * 30 | 0},${200 + r() * 55 | 0},${.2 + .5 * r()})`; x.beginPath(); x.arc(r() * B, r() * H, .4 + r() * .9, 0, 7); x.fill(); }
  const stern = (X, Y, w, f) => { fleck(X, Y, w * 4.2, f, .6); x.fillStyle = '#fffbe8'; x.beginPath(); for (let i = 0; i < 8; i++) { const a = i * Math.PI / 4 - Math.PI / 2, l = w * (i % 2 ? .42 : 1.7); x.lineTo(X + Math.cos(a) * l, Y + Math.sin(a) * l); } x.closePath(); x.fill(); };
  sterne = []; const namen = [];
  for (const [kurz, [name, l, b, w, fi]] of Object.entries(GEGEND)) {
    const [X, Y] = ort(l, b), R = E * w * 1.08, [f1, f2] = FARBE[fi], da = karte?.gegenden[kurz] || [];
    x.globalCompositeOperation = 'lighter'; fleck(X, Y, R * 1.7, f1, .38);
    for (let i = 0; i < 70 * w + 30; i++) { const q = Math.sqrt(r()), a = r() * 7, kn = 1 + .22 * Math.sin(a * 3 + fi) + .14 * Math.sin(a * 5 + l); fleck(X + Math.cos(a) * q * R * kn, Y + Math.sin(a) * q * R * .72 * kn, R * (.18 + .3 * r()), r() < .3 + .4 * (1 - q) ? f2 : f1, .1 + .09 * r()); }
    fleck(X, Y, R * .6, f2, .22); x.globalCompositeOperation = 'source-over';
    // Der Server lost den Platz im Nebel aus. Hier rücken nur die auseinander, die aufeinander lägen
    const P = da.map((d) => { const a = d[4] * 2 * Math.PI, q = Math.sqrt(d[5]) * .95; return { d, kurz, x: Math.cos(a) * q * R * 1.05, y: Math.sin(a) * q * R * .72 - R * .08 }; });
    const platz = Math.min(schmal ? 11 : 17, 1.35 * R * Math.sqrt(1 / Math.max(1, P.length)));
    if (P.length <= 400) for (let i = 0; i < 24; i++) for (const p of P) {
      for (const o of P) { const dx = p.x - o.x, dy = p.y - o.y, e = Math.hypot(dx, dy); if (o !== p && e < platz) { const z = (platz - e) / 2 / (e || 1); p.x += e ? dx * z : .5; p.y += dy * z; } }
      const a = Math.hypot(p.x / (R * 1.05), (p.y + R * .08) / (R * .72)); if (a > 1) { p.x /= a; p.y = (p.y + R * .08) / a - R * .08; }
    }
    for (const p of P) { p.x += X; p.y += Y; stern(p.x, p.y, Math.max(1.4, platz * (.17 + .1 * r())), f2); sterne.push(p); }
    const n = el(da.length ? 'button' : 'span', 'gegend', schmal && name === 'Rheinland-Pfalz' ? 'Rheinland-\nPfalz' : schmal && name === 'Baden-Württemberg' ? 'Baden-\nWürttemberg' : name);
    if (schmal && (w < .5 && !da.length || kurz === 'HH' || kurz === 'BB')) continue;  // dafür ist am Handy kein Platz, die Sterne lassen sich trotzdem antippen
    n.append(el('small', '', da.length ? String(da.length) : 'unter 5')); n.style.left = X + 'px'; n.style.top = Y + R * .52 + 'px';
    if (da.length) { n.type = 'button'; n.onclick = () => liste(kurz); }
    namen.push(n);
  }
  $('namen').replaceChildren(...namen); ring();
}
const finde = (v) => { const r = $('himmel').getBoundingClientRect(), x = v.clientX - r.left, y = v.clientY - r.top; let n = null, e = v.pointerType === 'touch' ? 26 : 14; for (const p of sterne) { const w = Math.hypot(p.x - x, p.y - y); if (w < e) { e = w; n = p; } } return n; };
function ring() {
  const p = gewaehlt && sterne.find((q) => q.d === gewaehlt.d);
  $('ring').hidden = !p; if (p) { $('ring').style.left = p.x + 'px'; $('ring').style.top = p.y + 'px'; }
}

// ---- Blatt zum Stern oder zur Gegend
const eben = (s) => s.replace(/-\n/, '-');
function zeige(p, still) {
  gewaehlt = p; ring(); $('blatt').hidden = false; $('blatt').className = '';
  const art = X && p.d[2] < 18 ? lies(X.stamm_artname(p.d[2] - 1)) : '';
  $('titel').textContent = p.d[0]; $('leute').hidden = true; $('werte').hidden = false; $('wesen').hidden = !X;
  $('werte').replaceChildren(...[['Gegend', eben(GEGEND[p.kurz][0])], ['Tafflyns', STUFE[p.d[1]] || ''], ['Leuchtet seit', p.d[3]], ...art ? [['Wahrzeichen', art]] : []].flatMap(([a, b]) => [el('dt', '', a), el('dd', '', b)]));
  if (X) { const w = JSON.parse(lies(X.stamm_art(p.d[2] - 1, 3))); $('wesen').b = Uint8Array.from(w.bild.match(/../g), (h) => parseInt(h, 16)); $('wesen').neu = 1; }
  if (!still) $('titel').focus({ preventScroll: true });
}
function liste(kurz) {
  gewaehlt = null; ring(); const l = sterne.filter((p) => p.kurz === kurz);
  $('blatt').hidden = false; $('blatt').className = 'liste'; $('werte').hidden = $('wesen').hidden = true; $('leute').hidden = false;
  $('titel').textContent = `${eben(GEGEND[kurz][0])}, ${l.length} Sterne`;
  $('leute').replaceChildren(...l.map((p) => { const z = el('li'), k = el('button', '', p.d[0]); k.type = 'button'; k.onclick = () => zeige(p); z.append(k); return z; }));
  $('titel').focus({ preventScroll: true });
}

// ---- Wahrzeichen, vom selben Zeichner wie auf den Geräten
const lies = (p) => { const b = new Uint8Array(X.memory.buffer); let e = p; while (b[e]) e++; return new TextDecoder().decode(b.subarray(p, e)); };
let vor = 0;
function lauf(ms) {
  requestAnimationFrame(lauf);
  const c = $('wesen'); if (!c.b || c.hidden || document.hidden || ms - vor < 40 || ruhig.matches && !c.neu) return;
  vor = ms; const z = ms / 1000, G = 300, n = Math.min(64, c.b.length); new Uint8Array(X.memory.buffer).set(c.b.subarray(0, 64), X.bild_eingabe());
  const h = new Float32Array(X.memory.buffer, X.bild_haltung(), 17); h.fill(0); h[1] = .02 * Math.sin(z * 2.1); h[2] = .035 * Math.sin(z * .8); h[3] = !ruhig.matches && z % 4.3 < .16 ? 1 : 0; h[8] = z;
  const p = X.bild_figur(n, G); if (!p) return;
  c.neu = 0; c.width = c.height = G; c.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(X.memory.buffer, p, G * G * 4), G, G), 0, 0);
}

(async () => {
  malen();
  $('himmel').onclick = (v) => { const p = finde(v); if (p) zeige(p); };
  $('himmel').onpointermove = (v) => $('himmel').classList.toggle('hand', !!finde(v));
  $('zu').onclick = () => { $('blatt').hidden = true; gewaehlt = null; ring(); };
  addEventListener('keydown', (v) => { if (v.key === 'Escape') $('zu').click(); });
  let breit = innerWidth, warte = 0; addEventListener('resize', () => { if (breit === innerWidth && breit < 760) return; breit = innerWidth; clearTimeout(warte); warte = setTimeout(malen, 120); });
  try {
    const a = await fetch('galaxie.json'), k = await a.json(); if (!a.ok || !k.gegenden) throw 0;
    karte = k; $('stand').textContent = 'Stand: ' + new Date(k.stand + 'T12:00').toLocaleDateString('de-DE', { day: 'numeric', month: 'long', year: 'numeric' }); malen();
  } catch { $('stand').textContent = 'Die Sterne laden gerade nicht. Bitte versuch es später noch einmal.'; }
  try { X = (await WebAssembly.instantiate(await (await fetch('wesen.wasm')).arrayBuffer(), { wasi_snapshot_preview1: { proc_exit() {} } })).instance.exports; X._initialize(); X.bild_raeumlich(1); } catch { X = null; }
  if (sterne.length && innerWidth >= 760) zeige(sterne[Math.floor(Math.random() * sterne.length)], true);
  requestAnimationFrame(lauf);
})();
}
