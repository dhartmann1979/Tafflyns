// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Funkland, Teil „Karte“, „Wege“ und „APRS“: Stationen an ihrem echten Ort, wie weit sie reichen, worüber sie zu erreichen sind.
// Läuft nach den Skripten in funkland.html und nutzt deren S, ST, sicht, tipp, zahl, her, e, zz, saeulen, tabelle.
// Der Hintergrund kommt erst nach Zustimmung von OpenFreeMap (Daten von OpenStreetMap), alles andere von der Basis.

// ---------------------------------------------------------------- Rechnen
const RAD = Math.PI / 180, ORT = n => n && n.lat != null && (n.lat || n.lon) && Math.abs(n.lat) <= 9e7 && Math.abs(n.lon) <= 18e7 ? [n.lat / 1e6, n.lon / 1e6] : null;
const kmZwischen = (a, b) => { const p = Math.sin((b[0] - a[0]) * RAD / 2), q = Math.sin((b[1] - a[1]) * RAD / 2); return 12742 * Math.asin(Math.min(1, Math.sqrt(p * p + Math.cos(a[0] * RAD) * Math.cos(b[0] * RAD) * q * q))) };
const richtung = (a, b) => { const y = Math.sin((b[1] - a[1]) * RAD) * Math.cos(b[0] * RAD), x = Math.cos(a[0] * RAD) * Math.sin(b[0] * RAD) - Math.sin(a[0] * RAD) * Math.cos(b[0] * RAD) * Math.cos((b[1] - a[1]) * RAD); return ['Norden', 'Nordosten', 'Osten', 'Südosten', 'Süden', 'Südwesten', 'Westen', 'Nordwesten'][Math.round(((Math.atan2(y, x) / RAD) + 360) % 360 / 45) % 8] };
const kmText = k => k < 1 ? zahl(Math.round(k * 100) * 10) + ' m' : zahl(k, k < 100 ? 1 : 0) + ' km';
const X = lon => (lon + 180) / 360, Y = lat => { const s = Math.sin(Math.max(-85, Math.min(85, lat)) * RAD); return .5 - Math.log((1 + s) / (1 - s)) / (4 * Math.PI) };
const LON = x => x * 360 - 180, LAT = y => Math.atan(Math.sinh(Math.PI * (1 - 2 * y))) / RAD;
const meinOrt = () => S?.dienst?.ort ? S.dienst.ort.map(v => v / 1e6) : null;

// Wer hinter einer kurzen Kennung aus einem Weg steckt. Strenger als wer(): Kommen mehrere in Frage, zählt die Strecke nicht. Sonst reichte plötzlich jemand 500 km weit
function werStreng(k) {
  if (!k) return 'ich';
  k = k.toUpperCase();
  const l = S.mesh.nachbarn.filter(n => (k.length > 7 || n.art == 2 || n.art == 3) && n.id.toUpperCase().startsWith(k.slice(0, 12))), ich = S.mesh.id.toUpperCase().startsWith(k), d = l.length > 1 ? l.filter(nahe) : l;
  return ich ? l.length ? null : 'ich' : d.length == 1 ? d[0].id.toUpperCase() : l.length ? null : '?' + k;
}
// Das Netz als Knoten und Strecken, je Paar eine. hin: a wird von b gehört, rueck: umgekehrt
let netzAlt = null, netzVon = null;
function netz() {
  if (!S?.mesh || !ST) return null;
  if (netzAlt && netzVon == ST && netzAlt.S == S) return netzAlt;
  const K = { ich: { id: 'ich', name: S.mesh.name, ort: meinOrt(), gibt: true } }, E = {};
  for (const n of S.mesh.nachbarn) K[n.id.toUpperCase()] = { id: n.id.toUpperCase(), name: stname(n), ort: ORT(n), gibt: n.art == 2 || n.art == 3, n };
  const dazu = (A, B, q) => {
    if (!A || !B || A == B) return;
    for (const x of [A, B]) K[x] ??= { id: x, name: 'Unbekannt ' + x.slice(1), gibt: true };
    const um = A > B, k = um ? B + '>' + A : A + '>' + B, s = E[k] ??= { a: um ? B : A, b: um ? A : B, mal: 0, her: 1e9, fehl: 0 }, w = um ? 'rueck' : 'hin', v = s[w];
    s.mal += q.mal, s.her = Math.min(s.her, q.her), s.fehl = Math.max(s.fehl, q.fehl || 0);
    if (!v || q.snr != null && (v.snr == null || q.her < v.her)) s[w] = { snr: q.snr, rssi: q.rssi, her: q.her };
  };
  for (const [a, b, mal, h, mq, rssi, snr, fehl] of ST.strecken) if (!mq) dazu(werStreng(a), werStreng(b), { mal, her: h, fehl, ...rssi || snr ? { snr, rssi } : {} });
  for (const n of S.mesh.nachbarn) if (nahe(n)) {
    const id = n.id.toUpperCase();
    dazu(id, 'ich', { mal: 0, her: n.nah, snr: n.nsnr, rssi: n.nrssi });
    if (n.hin != null) dazu('ich', id, { mal: 0, her: n.nah, snr: n.hin });
  }
  const L = Object.values(E);
  for (const s of L) {
    const w = [s.hin?.snr, s.rueck?.snr].filter(v => v != null), p = K[s.a].ort, q = K[s.b].ort;
    s.snr = w.length ? Math.min(...w) : null, s.beide = !!(s.hin && s.rueck), s.km = p && q ? kmZwischen(p, q) : null;
    s.sicher = s.a == 'ich' || s.b == 'ich' || s.beide || s.mal > 2;  // einmal gehört kann auch eine verwechselte Kennung sein
  }
  netzVon = ST;
  return netzAlt = { S, K, E, L };
}
const strecke = (N, a, b) => N.E[a > b ? b + '>' + a : a + '>' + b];
const gueteFarbe = s => s?.snr == null ? '#9a93b8' : s.snr >= 0 ? '#2fa36b' : s.snr >= -8 ? '#e0a020' : '#d9503f', gueteWort = s => s?.snr == null ? 'noch nicht gemessen' : s.snr >= 0 ? 'gut' : s.snr >= -8 ? 'brauchbar' : 'knapp';
const reichweite = (N, id) => N.L.filter(s => s.sicher && s.km && (s.a == id || s.b == id)).sort((a, b) => b.km - a.km)[0];
const sichtbar = n => n.id == 'ich' || !n.n || zeigt(n.n);
// Die Route der Basis als Liste von Knoten, von mir bis zum Ziel
const routeVon = (n, art = 'route') => n?.[art] == null ? null : ['ich', ...(n[art].match(/../g) || []).reverse().map(h => werStreng(h) || '?' + h.toUpperCase()), n.id.toUpperCase()];

// ---------------------------------------------------------------- Kacheln: Vektorkacheln im Aufbau von OpenMapTiles
const KACHEL = { da: new Map, laden: 0, warte: [], ort: null, fehler: 0 };
// Eigener Abruf, nicht fetch(): anmelden.js hinge dort den Zugang zur Basis an
const holFremd = (u, art) => new Promise((gut, schlecht) => { const x = new XMLHttpRequest; x.open('GET', u); x.responseType = art; x.timeout = 20000; x.onload = () => x.status == 200 ? gut(x.response) : schlecht(x.status); x.onerror = x.ontimeout = schlecht; x.send() });
function lieskachel(b) {
  const d = new Uint8Array(b), T = new TextDecoder, aus = { flaechen: {}, linien: {}, orte: [] };
  let p = 0;
  const zahlV = () => { let v = 0, s = 1, c; do c = d[p++], v += (c & 127) * s, s *= 128; while (c > 127); return v };
  const felder = (ende, f) => { while (p < ende) { const t = zahlV(), a = t & 7; if (a == 2) { const l = zahlV(), e2 = p + l; f(t >> 3, e2); p = e2 } else if (a == 0) f(t >> 3, null, zahlV()); else p += a == 5 ? 4 : 8 } };
  felder(d.length, (nr, eb) => {
    if (nr != 3) return;
    let name = ''; const K = [], W = [], F = [];
    const anfang = p;
    felder(eb, (n, e2) => { if (n == 1) name = T.decode(d.subarray(p, e2)); });
    if (!/^(water|waterway|landcover|landuse|park|transportation|building|place|boundary)$/.test(name)) return;
    p = anfang;
    felder(eb, (n, e2) => {
      if (n == 2) F.push([p, e2]); else if (n == 3) K.push(T.decode(d.subarray(p, e2)));
      else if (n == 4) { let w = null; felder(e2, (m, e3, v) => { w = m == 1 ? T.decode(d.subarray(p, e3)) : v }); W.push(w) }
    });
    for (const [von, bis] of F) {
      p = von;
      let tags = [], art = 0, g = null;
      felder(bis, (n, e2, v) => { if (n == 2) while (p < e2) tags.push(zahlV()); else if (n == 3) art = v; else if (n == 4) g = [p, e2] });
      if (!g) continue;
      const q = {}; for (let i = 0; i < tags.length; i += 2) q[K[tags[i]]] = W[tags[i + 1]];
      p = g[0];
      const zick = () => { const v = zahlV(); return v % 2 ? -(v + 1) / 2 : v / 2 };
      if (name == 'place') { zahlV(); if (/city|town|village|suburb|hamlet/.test(q.class)) aus.orte.push({ x: zick() / 4096, y: zick() / 4096, name: q['name:de'] || q.name, art: q.class, rang: q.rank || 20 }); continue }
      let fach, k;
      if (name == 'transportation') { k = { motorway: 'a', trunk: 'a', primary: 'b', secondary: 'c', tertiary: 'c', minor: 'd', service: 'd', rail: 'r' }[q.class]; fach = aus.linien }
      else if (name == 'waterway') k = 'w', fach = aus.linien;
      else if (name == 'boundary') { k = q.admin_level <= 4 && !q.maritime ? 'g' : 0; fach = aus.linien }
      else { fach = aus.flaechen; k = name == 'water' ? 'water' : name == 'building' ? 'haus' : name == 'park' ? 'park' : name == 'landcover' ? { wood: 'wald', grass: 'gruen', farmland: 'feld' }[q.class] : { residential: 'wohn', industrial: 'werk', commercial: 'werk' }[q.class] }
      if (!k || fach == aus.linien && art == 1) continue;
      const w = fach[k] ??= new Path2D;
      let x = 0, y = 0;
      while (p < g[1]) { const c = zahlV(), n = c >> 3; if ((c & 7) == 7) { w.closePath(); continue } for (let i = 0; i < n; i++) { x += zick(), y += zick(); (c & 7) == 1 ? w.moveTo(x, y) : w.lineTo(x, y) } }
    }
  });
  return aus;
}
async function kachel(z, x, y) {
  const k = z + '/' + x + '/' + y, a = KACHEL.da.get(k);
  if (a || !sicht.grund || KACHEL.fehler > 8) return;
  KACHEL.da.set(k, { stand: 0 });
  KACHEL.warte.push([z, x, y, k]);
  if (KACHEL.laden > 3) return;
  KACHEL.laden++;
  try {
    KACHEL.ort ??= holFremd('https://tiles.openfreemap.org/planet', 'json').then(j => { const u = j.tiles[0]; if (!u.startsWith('https://tiles.openfreemap.org/')) throw 0; return u });
    const u = await KACHEL.ort;
    for (let w; w = KACHEL.warte.pop();) {
      try { KACHEL.da.set(w[3], { stand: 1, ...lieskachel(await holFremd(u.replace('{z}', w[0]).replace('{x}', w[1]).replace('{y}', w[2]), 'arraybuffer')) }); KACHEL.fehler = 0 }
      catch { KACHEL.fehler++; KACHEL.da.delete(w[3]) }
      karteNeu();
      if (KACHEL.fehler > 8) break;
    }
  } catch { KACHEL.fehler = 99; KACHEL.ort = null }
  KACHEL.warte = [], KACHEL.laden--;
  while (KACHEL.da.size > 160) KACHEL.da.delete(KACHEL.da.keys().next().value);
  karteNeu();
}

// ---------------------------------------------------------------- Karte
const kv = $('karte'), dunkel = matchMedia('(prefers-color-scheme:dark)');
const FARBE = () => dunkel.matches
  ? { land: '#1f1a3c', water: '#17335f', wald: '#1f3b45', gruen: '#24403f', park: '#23413f', feld: '#25203f', wohn: '#2e2652', werk: '#33294f', haus: '#3d3268', rand: '#17122c', a: '#b07a4a', b: '#8a6f63', c: '#5b5089', d: '#453b70', r: '#544a80', w: '#2a5590', g: '#8d7cc0', ort: '#d9cdf4', hof: '#1a1433', gitter: '#3a3163' }
  : { land: '#f4f0e6', water: '#a8d2f2', wald: '#c2dfb2', gruen: '#d8ecc4', park: '#d3eac3', feld: '#f3ecd6', wohn: '#ebe2f0', werk: '#e6dce8', haus: '#dccfe6', rand: '#d8c9b4', a: '#ffc67d', b: '#ffe0a3', c: '#ffffff', d: '#ffffff', r: '#c7b9d6', w: '#8fc3ea', g: '#a58fc9', ort: '#4a3a66', hof: '#fffaf0', gitter: '#dcd2ea' };
let blick = null, neuZeichnen = true, kTreffer = [], gewaehlt = null, setzOrt = false, AP = [], hover = null;
const karteNeu = () => { neuZeichnen = true };
const welt = () => 512 * 2 ** blick.z, aufs = (lat, lon) => { const w = welt(); return [(X(lon) - blick.x) * w + kv.clientWidth / 2, (Y(lat) - blick.y) * w + kv.clientHeight / 2] };
const vomBild = (x, y) => { const w = welt(); return [LAT(blick.y + (y - kv.clientHeight / 2) / w), LON(blick.x + (x - kv.clientWidth / 2) / w)] };
function rahme(P, maxZ = 13) {
  if (!P.length || !kv.clientWidth) return;
  const x = P.map(p => X(p[1])), y = P.map(p => Y(p[0])), a = Math.min(...x), b = Math.max(...x), c = Math.min(...y), d = Math.max(...y), schmal = kv.clientWidth < 700;
  const rechts = 60, links = schmal ? 40 : 340, oben = schmal ? 150 : 90, unten = schmal ? 190 : 90, W = kv.clientWidth - links - rechts, H = kv.clientHeight - oben - unten;
  const z = Math.max(1, Math.min(maxZ, Math.log2(Math.min(Math.max(60, W) / Math.max(b - a, 1e-9), Math.max(60, H) / Math.max(d - c, 1e-9)) / 512))), w = 512 * 2 ** z;
  blick = { z, x: (a + b) / 2 - (links - rechts) / 2 / w, y: (c + d) / 2 - (oben - unten) / 2 / w };
  karteNeu();
}
// Ein verirrter Ort am anderen Ende der Welt soll nicht den ersten Blick bestimmen: Es zählt, was um die Mitte liegt
function ersterBlick() {
  const N = netz(); if (!N) return;
  const P = Object.values(N.K).filter(n => n.ort && sichtbar(n)).map(n => n.ort), m = i => P.map(p => p[i]).sort((a, b) => a - b)[P.length >> 1], M = meinOrt() || (P.length ? [m(0), m(1)] : null);
  if (M) { const D = P.map(p => kmZwischen(M, p)).sort((a, b) => a - b), g = Math.max(5, (D[Math.floor(D.length * .8)] || 0) * 1.6); rahme([M, ...P.filter(p => kmZwischen(M, p) <= g)]) } else rahme([[54.9, 6], [47.4, 15]]);
}
const kreis = (c, m, km) => { const [x, y] = aufs(...m); return [x, y, km / (40075 * Math.cos(m[0] * RAD)) * welt()] };
const SYMBOL = {}; for (const g of document.querySelectorAll('g[id^=s-]')) { const p = new Path2D; for (const t of g.children) if (t.tagName == 'path') p.addPath(new Path2D(t.getAttribute('d'))); else if (t.tagName == 'circle') { const q = new Path2D; q.arc(+t.getAttribute('cx'), +t.getAttribute('cy'), +t.getAttribute('r'), 0, 7); p.addPath(q) } SYMBOL[g.id.slice(2)] = p }
SYMBOL.wetter = new Path2D('M7 18h10a4 4 0 0 0 .5-8A6 6 0 0 0 6 9.500 4.300 4.300 0 0 0 7 18z'); SYMBOL.fahrt = new Path2D('M4 16v-4l2-5h12l2 5v4zM7 16v2M17 16v2M4 12h16');

function karteMalen() {
  const c = kv.getContext('2d'), q = Math.min(2, devicePixelRatio), W = kv.clientWidth, H = kv.clientHeight, N = netz();
  if (!W || !N) return;
  if (!blick) ersterBlick(); if (!blick) return;
  neuZeichnen = false;
  if (kv.width != Math.round(W * q) || kv.height != Math.round(H * q)) kv.width = Math.round(W * q), kv.height = Math.round(H * q);
  c.setTransform(q, 0, 0, q, 0, 0); c.lineCap = c.lineJoin = 'round';
  const F = FARBE(), w = welt(), schrift = (g, s) => { c.font = `${g} ${s}px ui-rounded,Nunito,"Segoe UI",sans-serif` };
  c.fillStyle = F.land; c.fillRect(0, 0, W, H);
  const orte = [], x0 = blick.x * w - W / 2, y0 = blick.y * w - H / 2;
  if (sicht.grund) {
    const tz = Math.max(0, Math.min(14, Math.floor(blick.z + .3))), n = 2 ** tz, g = w / n, breite = k => ({ a: 1.1, b: .8, c: .6, d: .35, r: .4, w: .5, g: .5 })[k] * Math.max(1.3, 2 ** (blick.z - 10.5));
    for (let ty = Math.max(0, Math.floor(y0 / g)); ty <= Math.min(n - 1, Math.floor((y0 + H) / g)); ty++) for (let tx = Math.floor(x0 / g); tx <= Math.floor((x0 + W) / g); tx++) {
      const ux = (tx % n + n) % n;
      kachel(tz, ux, ty);
      let z = tz, a = ux, b = ty, k; while (z >= 0 && !(k = KACHEL.da.get(z + '/' + a + '/' + b))?.stand) z--, a >>= 1, b >>= 1;
      if (!k?.stand) continue;
      const f = 2 ** (tz - z), G = g * f, px = tx * g - x0 - (ux - a * f) * g, py = ty * g - y0 - (ty - b * f) * g, s = G / 4096;
      c.save(); c.beginPath(); c.rect(tx * g - x0 - .5, ty * g - y0 - .5, g + 1, g + 1); c.clip(); c.translate(px, py); c.scale(s, s);
      for (const i of ['feld', 'wohn', 'werk', 'gruen', 'park', 'wald', 'water', 'haus']) if (k.flaechen[i] && (i != 'haus' || blick.z > 13.5)) c.fillStyle = F[i], c.fill(k.flaechen[i], 'evenodd');
      for (const i of ['w', 'r', 'd', 'c', 'b', 'a', 'g']) if (k.linien[i] && !(i == 'd' && blick.z < 11.5 || i == 'r' && blick.z < 9)) {
        const l = breite(i);
        if (i == 'g') c.setLineDash([9 / s, 7 / s]);
        if ('abc'.includes(i) && blick.z > 9.5 && !dunkel.matches) c.strokeStyle = F.rand, c.lineWidth = (l + 1.6) / s, c.stroke(k.linien[i]);
        c.strokeStyle = F[i], c.lineWidth = l / s, c.stroke(k.linien[i]), c.setLineDash([]);
      }
      c.restore();
      if (z == tz) for (const o of k.orte) orte.push({ ...o, x: px + o.x * G, y: py + o.y * G });
    }
  } else {  // ohne Hintergrund: ein Gitter
    c.strokeStyle = F.gitter; c.lineWidth = 1; const s = 80 * 2 ** (blick.z % 1);
    c.beginPath(); for (let x = -((x0 % s) + s) % s; x < W; x += s) c.moveTo(x, 0), c.lineTo(x, H); for (let y = -((y0 % s) + s) % s; y < H; y += s) c.moveTo(0, y), c.lineTo(W, y); c.stroke();
  }
  // Ringe: so weit reicht die weiteste sichere Verbindung einer Station
  const L = N.L.filter(s => s.km != null && (sicht.zeit == '0' || s.her <= +sicht.zeit) && sichtbar(N.K[s.a]) && sichtbar(N.K[s.b])), wahl = gewaehlt && N.K[gewaehlt], ringText = [];
  for (const n of Object.values(N.K)) {
    if (!n.ort || !sichtbar(n) || !(n == wahl || !wahl && (n.id == 'ich' || sicht.ringe))) continue;
    const r = reichweite(N, n.id); if (!r) continue;
    const [x, y, R] = kreis(c, n.ort, r.km), eig = n.id == 'ich' || n == wahl;
    c.beginPath(); c.arc(x, y, R, 0, 7); c.fillStyle = eig ? 'rgba(122,69,214,.10)' : 'rgba(122,69,214,.045)'; c.fill();
    c.strokeStyle = dunkel.matches ? 'rgba(180,139,255,.85)' : 'rgba(122,69,214,.75)'; c.lineWidth = eig ? 2 : 1; c.setLineDash(eig ? [7, 7] : [3, 7]); c.stroke(); c.setLineDash([]);
    if (eig && R > 40) ringText.push([x, y, R, kmText(r.km)]);
  }
  // Orte der Karte, die größten zuerst, ohne Überschneidung
  const belegt = [], frei = (x, y, b, h) => x + b / 2 > 0 && x - b / 2 < W && !belegt.some(q => Math.abs(q[0] - x) < (q[2] + b) / 2 && Math.abs(q[1] - y) < (q[3] + h) / 2);
  const P = {}; for (const n of Object.values(N.K)) if (n.ort && sichtbar(n)) { const p = P[n.id] = aufs(...n.ort); belegt.push([p[0], p[1] + 9, 60, 60]) }
  const gross = { city: 0, town: 1, village: 2, suburb: 3, hamlet: 4 }, bis = blick.z < 8 ? 0 : blick.z < 10 ? 1 : blick.z < 12 ? 2 : 4;
  c.textAlign = 'center';
  for (const o of orte.sort((a, b) => gross[a.art] - gross[b.art] || a.rang - b.rang)) {
    if (gross[o.art] > bis || !o.name) continue;
    schrift(o.art == 'city' ? 700 : 600, o.art == 'city' ? 17 : o.art == 'town' ? 15 : 13); const b = c.measureText(o.name).width + 14;
    if (!frei(o.x, o.y, b, 20)) continue;
    belegt.push([o.x, o.y, b, 20]); c.globalAlpha = .85; c.strokeStyle = F.hof; c.lineWidth = 4; c.strokeText(o.name, o.x, o.y + 5); c.fillStyle = F.ort; c.fillText(o.name, o.x, o.y + 5); c.globalAlpha = 1;
  }
  // Strecken. Farbe: wie gut man sich hört. Gestrichelt: bisher nur in eine Richtung gehört
  const R = wahl?.n ? routeVon(wahl.n) : null, rk = new Set; if (R) for (let i = 1; i < R.length; i++) { const s = strecke(N, R[i - 1], R[i]); if (s) rk.add(s) }
  const weitest = [...L].filter(s => s.sicher).sort((a, b) => b.km - a.km)[0], schilder = [];
  for (const s of L.sort((a, b) => rk.has(a) - rk.has(b))) {
    const [x, y] = P[s.a] || aufs(...N.K[s.a].ort), [u, v] = P[s.b] || aufs(...N.K[s.b].ort), an = !wahl || s.a == gewaehlt || s.b == gewaehlt || rk.has(s);
    if (Math.max(x, u) < -20 || Math.min(x, u) > W + 20 || Math.max(y, v) < -20 || Math.min(y, v) > H + 20) continue;
    c.globalAlpha = an ? s.sicher ? .95 : .5 : .12; const d = rk.has(s) ? 6 : 1.8 + Math.min(3, Math.log2(1 + s.mal) * .45);
    c.beginPath(); c.moveTo(x, y); c.lineTo(u, v); c.strokeStyle = dunkel.matches ? '#120d24' : '#fff'; c.lineWidth = d + 3; c.stroke();
    c.setLineDash(s.beide ? [] : [9, 8]); c.strokeStyle = gueteFarbe(s); c.lineWidth = d; c.stroke(); c.setLineDash([]); c.globalAlpha = 1;
    const l = Math.hypot(u - x, v - y); if (l > 70 && (s == hover || rk.has(s) || (wahl ? s.a == gewaehlt || s.b == gewaehlt : s == weitest || s.a == 'ich' || s.b == 'ich' || blick.z > 11.5))) schilder.push([(x + u) / 2, (y + v) / 2, s, rk.has(s) || s == weitest || s == hover]);
  }
  if (R && !R.every((id, i) => !i || rk.has(strecke(N, R[i - 1], id)))) {  // Lücken in der Route, wo jemand seinen Ort nicht nennt
    const O = R.map(id => N.K[id]?.ort).filter(Boolean); c.beginPath(); O.forEach((o, i) => c[i ? 'lineTo' : 'moveTo'](...aufs(...o))); c.strokeStyle = '#7a45d6'; c.lineWidth = 3; c.setLineDash([2, 9]); c.stroke(); c.setLineDash([]);
  }
  for (const [x, y, s, fett] of schilder.sort((a, b) => b[3] - a[3])) {
    schrift(700, 14); const t = kmText(s.km), b = c.measureText(t).width + 16; if (!fett && !frei(x, y, b, 24)) continue;
    belegt.push([x, y, b, 24]); c.beginPath(); c.roundRect(x - b / 2, y - 12, b, 24, 12); c.fillStyle = s == weitest ? '#7a45d6' : 'rgba(24,18,56,.88)'; c.fill(); c.fillStyle = '#fff'; c.textAlign = 'center'; c.fillText(t, x, y + 5);
  }
  kTreffer = [];
  const punkt = (x, y, r, f, sym, blass) => { c.globalAlpha = blass ? .35 : 1; c.beginPath(); c.arc(x, y, r, 0, 7); c.fillStyle = f; c.fill(); c.strokeStyle = '#25104a'; c.lineWidth = 3; c.stroke(); if (SYMBOL[sym]) { const k = r / 17; c.save(); c.translate(x - 12 * k, y - 12 * k); c.scale(k, k); c.lineWidth = 2.200; c.stroke(SYMBOL[sym]); c.restore() } c.globalAlpha = 1 };
  // Namen zuletzt, die wichtigen zuerst: Sie sollen weder einander noch fremde Punkte verdecken
  const namen = [], name = (t, x, y, r, rang, klein) => namen.push([t, x, y, r, rang, klein]), schreib = ([t, x, y0, r, rang, klein]) => {
    schrift(700, klein ? 13 : 14); t = t.length > 20 ? t.slice(0, 19) + '…' : t; const b = c.measureText(t).width + 8;
    const eng = y => belegt.some(q => q[4] && Math.abs(q[0] - x) < (q[2] + b) / 2 && Math.abs(q[1] - y) < (q[3] + 16) / 2) || kTreffer.some(q => (q[0] != x || q[1] != y0) && Math.abs(q[0] - x) < q[2] + b / 2 - 5 && Math.abs(q[1] - y) < q[2] + 4);
    const y = [y0 + r + 13, y0 - r - 12].find(y => !eng(y)) ?? (rang < 2 ? y0 + r + 13 : null); if (y == null) return; belegt.push([x, y, b, 18, 1]); c.textAlign = 'center'; c.strokeStyle = F.hof; c.lineWidth = 5; c.strokeText(t, x, y + 5); c.fillStyle = dunkel.matches ? '#fff' : '#2b1a45'; c.fillText(t, x, y + 5);
  };
  // APRS liegt unter dem eigenen Netz
  if (sicht.aprs) for (const a of AP) { if (a.lat == null) continue; const [x, y] = aufs(a.lat, a.lon); if (x < -20 || y < -20 || x > W + 20 || y > H + 20) continue; punkt(x, y, 11, '#6fe3ff', a.wetter ? 'wetter' : a.faehrt ? 'fahrt' : a.sym == 'r' || a.sym == '#' || a.sym == '&' ? 'funk' : 'leute', wahl); kTreffer.push([x, y, 15, 'aprs:' + a.name]); if (!wahl && blick.z > 8.5) name(a.temp != null ? `${a.name} ${zahl(a.temp)}°` : a.name, x, y, 11, 5, 1) }
  const inRoute = R && new Set(R);
  for (const n of Object.values(N.K).filter(n => P[n.id]).sort((a, b) => (a.id == 'ich') - (b.id == 'ich') || (b.n?.her || 0) - (a.n?.her || 0))) {
    const [x, y] = P[n.id], ich = n.id == 'ich', r = ich ? 20 : n.gibt ? 16 : 13; if (x < -40 || y < -40 || x > W + 40 || y > H + 40) continue;
    const blass = wahl && n != wahl && !inRoute?.has(n.id) && !strecke(N, n.id, gewaehlt); if (n == wahl) { c.beginPath(); c.arc(x, y, r + 7, 0, 7); c.fillStyle = 'rgba(122,69,214,.4)'; c.fill() }
    punkt(x, y, r, ich ? '#ffb347' : n.n.mqtt ? '#6fe3ff' : n.gibt ? '#fff4dc' : '#ffb3c8', ich ? 'haus' : { 2: 'funk', 3: 'haus', 4: 'regler' }[n.n.art] || 'leute', blass);
    kTreffer.push([x, y, r + 5, n.id]); if (!blass) name(n.name, x, y, r, n == wahl ? 0 : ich || inRoute?.has(n.id) ? 1 : nahe(n.n) ? 3 : 4);
  }
  namen.sort((a, b) => a[4] - b[4]).forEach(schreib);
  for (const [x, y, R, t] of ringText) {  // dort am Ring, wo Platz ist
    schrift(700, 14); const b = c.measureText('Reichweite ' + t).width + 10, w = [270, 90, 300, 240, 60, 120, 330, 210, 30, 150].map(g => [x + Math.cos(g * RAD) * R, y + Math.sin(g * RAD) * R]).find(([u, v]) => u > b / 2 && u < W - b / 2 && v > 60 && v < H - 50 && frei(u, v, b, 22) && !kTreffer.some(q => Math.abs(q[0] - u) < b / 2 + 16 && Math.abs(q[1] - v) < 28));
    if (w) c.textAlign = 'center', c.strokeStyle = F.hof, c.lineWidth = 6, c.strokeText('Reichweite ' + t, w[0], w[1] + 5), c.fillStyle = dunkel.matches ? '#cdb2ff' : '#6b3fd0', c.fillText('Reichweite ' + t, w[0], w[1] + 5);
  }
  // Maßstab
  const m = 40075 * Math.cos(LAT(blick.y) * RAD) / w * 110, z10 = 10 ** Math.floor(Math.log10(m)), km = [5, 2, 1].find(i => i * z10 <= m) * z10, lb = km / m * 110, mx = W - 74 - lb, my = H - (W < 700 ? 40 : 34);
  c.strokeStyle = F.hof; c.lineWidth = 6; c.beginPath(); c.moveTo(mx, my - 6); c.lineTo(mx, my); c.lineTo(mx + lb, my); c.lineTo(mx + lb, my - 6); c.stroke(); c.strokeStyle = F.ort; c.lineWidth = 2; c.stroke(); schrift(700, 13); c.textAlign = 'center'; c.strokeStyle = F.hof; c.lineWidth = 4; c.strokeText(kmText(km), mx + lb / 2, my - 8); c.fillStyle = F.ort; c.fillText(kmText(km), mx + lb / 2, my - 8);
}

// Die Tafel neben der Karte
function karteTafel() {
  if (sicht.ansicht != 'karte') return;
  const N = netz(), T = $('ktafel'); if (!N) return;
  const alle = Object.values(N.K).filter(n => n.n), mit = alle.filter(n => n.ort), L = N.L.filter(s => s.sicher && s.km).sort((a, b) => b.km - a.km), m = L.filter(s => s.a == 'ich' || s.b == 'ich')[0], andere = s => N.K[s.a == 'ich' ? s.b : s.a].name;
  const zeile = (t, s, w) => `<button data-kstrecke="${e(s.a + '>' + s.b)}"><small>${t}</small><b>${kmText(s.km)}</b><span>${w}</span></button>`;
  let h = '';
  if (setzOrt) h = '<h2>Wo steht deine Station?</h2><p>Tipp auf die Karte. Der Punkt bleibt auf deiner Basis.</p><div class="reihe"><button data-kzu="1">Abbrechen</button></div>';
  else {
    h = `<h2>Reichweite</h2>` + (L[0] ? zeile('Weiteste Verbindung', L[0], `${e(N.K[L[0].a].name)} – ${e(N.K[L[0].b].name)}`) : '') + (m ? zeile('Weiteste von dir', m, 'bis ' + e(andere(m))) : '');
    if (!L.length) h += `<p>${mit.length ? 'Noch keine Verbindung zwischen zwei Stationen, die beide ihren Ort nennen.' : 'Noch nennt keine Station ihren Ort. Sobald eine es tut, erscheint sie hier.'}</p>`;
    if (L.length) h += '<div class="kleg" aria-label="So gut hört man sich"><span><i style="background:#2fa36b"></i>gut</span><span><i style="background:#e0a020"></i>brauchbar</span><span><i style="background:#d9503f"></i>knapp</span></div>';
    h += `<p class="leise">${mit.length} von ${alle.length} ${alle.length == 1 ? 'Station nennt' : 'Stationen nennen'} ihren Ort.</p><div class="reihe">${L.length ? '<button data-kliste="1">Alle Strecken</button>' : ''}${meinOrt() ? '' : '<button class="v" data-kort="1">Meinen Ort setzen</button>'}</div>`;
  }
  if (sicht.grund == null) h += '<div class="kfrage"><b>Landkarte dazu laden?</b><p>Straßen und Orte kommen von OpenFreeMap. Der Dienst sieht dabei deine Internetadresse und welchen Ausschnitt du ansiehst.</p><div class="reihe"><button class="v" data-kgrund="1">Laden</button><button data-kgrund="">Ohne</button></div></div>';
  else if (sicht.grund && KACHEL.fehler > 8) h += '<p class="rot">Die Landkarte ist gerade nicht erreichbar.</p>';
  setz('ktafel', h); $('kquelle').hidden = !sicht.grund;
}
function kListe() {
  const N = netz(), L = N.L.filter(s => s.km).sort((a, b) => b.km - a.km), B = [[2, 'bis 2 km'], [5, '2 bis 5'], [10, '5 bis 10'], [20, '10 bis 20'], [50, '20 bis 50'], [1e9, 'über 50']], w = B.map(([m], i) => L.filter(s => s.km <= m && (!i || s.km > B[i - 1][0])).length), s0 = L.filter(s => s.sicher), D = s0.map(s => s.km).sort((a, b) => a - b);
  $('diat').textContent = 'Strecken und Reichweite';
  $('diai').innerHTML = zz([[D.length ? kmText(D.at(-1)) : '–', 'am weitesten'], [D.length ? kmText(D[D.length >> 1]) : '–', 'die Hälfte reicht weiter als'], [L.length, 'Strecken mit bekanntem Ort']]) + saeulen(B.map(b => b[1]), [{ n: 'Strecken', f: 'var(--d1)', w }]) +
    `<div class="rolle" style="max-height:320px"><table><tr><th>Strecke</th><th>Entfernung</th><th>Empfang (SNR)</th><th>Pakete</th><th>Gehört</th></tr>${L.slice(0, 80).map(s => `<tr><td>${e(N.K[s.a].name)} ${s.beide ? '↔' : s.hin ? '→' : '←'} ${e(N.K[s.b].name)}${s.sicher ? '' : ' <small>(erst einmal gehört)</small>'}</td><td>${kmText(s.km)}</td><td>${s.snr == null ? '–' : `<span style="color:${gueteFarbe(s)}">●</span> ${zahl(s.snr)} dB`}</td><td>${s.mal || '–'}</td><td>${s.her < 5 ? 'jetzt' : 'vor ' + her(s.her)}</td></tr>`).join('')}</table></div>`;
  if (!$('dia').open) $('dia').showModal();
}
function ortDialog(p) {
  const o = p || meinOrt(), D = S.dienst;
  $('diat').textContent = 'Dein Standort';
  $('diai').innerHTML = `<p>Auf der Karte steht deine Station bei <b>${zahl(o[0], 4)}° / ${zahl(o[1], 4)}°</b>. Genau so steht das nur auf deiner Basis.</p><label class="sch">Im Funknetz ungefähr zeigen<input type="checkbox" id="ozeig"${D.zeigen ? ' checked' : ''}></label><p class="leise" style="margin-top:8px">Dann nennt dein Repeater in seinem Hallo den Ort, auf etwa einen Kilometer gerundet. Andere sehen ihn auf ihren Karten, und wer Pakete ins Internet meldet, trägt ihn weiter.</p><div class="reihe"><button class="v" data-osp="1">Speichern</button>${p ? '' : '<button data-oneu="1">Verschieben</button><button data-oweg="1">Vergessen</button>'}<span id="otext" role="status"></span></div>`;
  const sp = async (lat, lon, z) => { const f = (await tu('/mesh-ort', { lat, lon, zeigen: z })).fehler; if (f) return $('otext').textContent = f; $('dia').close(); setzOrt = false; await hol(); karteNeu(); karteTafel() }, D2 = $('diai');
  D2.querySelector('[data-osp]').onclick = () => sp(Math.round(o[0] * 1e6), Math.round(o[1] * 1e6), $('ozeig').checked ? 1 : 0);
  if (!p) D2.querySelector('[data-oneu]').onclick = () => { $('dia').close(); setzOrt = true; karteTafel() }, D2.querySelector('[data-oweg]').onclick = () => sp('', '', 0);
  if (!$('dia').open) $('dia').showModal();
}
const waehle = id => { gewaehlt = id; karteNeu() };
function zurStrecke(k) { const N = netz(), s = N?.E[k]; if (!s) return; hover = s; rahme([N.K[s.a].ort, N.K[s.b].ort]) }
document.addEventListener('click', v => {
  const b = v.target.closest('button'); if (!b) return; const d = b.dataset;
  if (d.kstrecke) zurStrecke(d.kstrecke);
  if (d.kliste) kListe(); if (d.kort) { setzOrt = true; karteTafel(); karteNeu() } if (d.kzu) { setzOrt = false; karteTafel() }
  if (d.kgrund != null) { sicht.grund = d.kgrund; KACHEL.fehler = 0; merke() }
  if (d.um) { sicht[d.um] = sicht[d.um] ? '' : '1'; if (d.um == 'grund') KACHEL.fehler = 0; merke() }
  if (d.aufkarte) { $('dia').close(); sicht.ansicht = 'karte'; location.hash = 'funkland'; merke(); setTimeout(() => zeigAuf(d.aufkarte), 60) }
});
function zeigAuf(id) {
  if (id.startsWith('aprs:')) { const a = AP.find(q => 'aprs:' + q.name == id); if (a?.lat != null) { sicht.aprs = '1'; waehle(null); rahme([[a.lat, a.lon]], 11); aprsTipp(a, innerWidth / 2, innerHeight / 2); fest = 1 } return }
  const N = netz(), n = N?.K[id]; if (!n) return; waehle(id);
  const P = (routeVon(n.n) || [id]).map(i => N.K[i]?.ort).filter(Boolean); if (P.length) rahme(P);
}
// Schieben, Zoomen mit Rad, zwei Fingern, Knöpfen und Tasten
{
  const f = new Map; let bewegt = 0, abst = 0;
  const zoom = (d, x = kv.clientWidth / 2, y = kv.clientHeight / 2) => { if (!blick) return; const z = Math.max(1.5, Math.min(17.5, blick.z + d)), a = welt(), dx = x - kv.clientWidth / 2, dy = y - kv.clientHeight / 2; blick.x += dx / a, blick.y += dy / a, blick.z = z; const b = welt(); blick.x -= dx / b, blick.y -= dy / b; karteNeu() };
  const treffer = v => { const r = kv.getBoundingClientRect(), x = v.clientX - r.left, y = v.clientY - r.top; return kTreffer.filter(t => Math.hypot(t[0] - x, t[1] - y) < t[2] + (v.pointerType == 'touch' ? 8 : 0)).pop() };
  kv.addEventListener('wheel', v => { v.preventDefault(); const r = kv.getBoundingClientRect(); zoom(-Math.max(-60, Math.min(60, v.deltaY * (v.deltaMode ? 25 : 1))) / 150, v.clientX - r.left, v.clientY - r.top) }, { passive: false });
  kv.addEventListener('pointerdown', v => { if (v.button) return; try { kv.setPointerCapture(v.pointerId) } catch { } f.set(v.pointerId, [v.clientX, v.clientY]); if (f.size == 1) bewegt = 0; abst = 0 });
  kv.addEventListener('pointermove', v => {
    const a = f.get(v.pointerId);
    if (!a) { if (v.pointerType != 'touch') { const t = treffer(v); kv.style.cursor = setzOrt ? 'crosshair' : t ? 'pointer' : 'grab' } return }
    if (!blick) return;
    f.set(v.pointerId, [v.clientX, v.clientY]);
    if (f.size == 2) { const [p, q] = [...f.values()], d = Math.hypot(p[0] - q[0], p[1] - q[1]), r = kv.getBoundingClientRect(); if (abst) zoom(Math.log2(d / abst), (p[0] + q[0]) / 2 - r.left, (p[1] + q[1]) / 2 - r.top); abst = d; bewegt = 99 }
    const dx = v.clientX - a[0], dy = v.clientY - a[1]; bewegt += Math.hypot(dx, dy); if (bewegt < 5) return;
    blick.x -= dx / f.size / welt(), blick.y = Math.max(0, Math.min(1, blick.y - dy / f.size / welt())); tippWeg(); karteNeu();
  });
  const los = v => { f.delete(v.pointerId); abst = 0 }; for (const n of ['pointerup', 'pointercancel']) kv.addEventListener(n, los);
  kv.addEventListener('click', v => {
    if (bewegt > 6 || kontextmenue.eben) return; hover = null;
    const r = kv.getBoundingClientRect(), t = treffer(v);
    if (setzOrt) return ortDialog(vomBild(v.clientX - r.left, v.clientY - r.top));
    if (!t) { tippWeg(); return waehle(null) }
    if (t[3].startsWith('aprs:')) { waehle(null); aprsTipp(AP.find(a => 'aprs:' + a.name == t[3]), v.clientX, v.clientY) } else { waehle(t[3]); tipp(t[3], v.clientX, v.clientY, 1) } fest = 1;
  });
  kv.addEventListener('keydown', v => { const s = { ArrowLeft: [-60, 0], ArrowRight: [60, 0], ArrowUp: [0, -60], ArrowDown: [0, 60] }[v.key]; if (v.key == '+' || v.key == '-') zoom(v.key == '+' ? .5 : -.5); else if (s && blick) blick.x += s[0] / welt(), blick.y += s[1] / welt(), karteNeu(); else return; v.preventDefault() });
  $('kplus').onclick = () => zoom(.7); $('kminus').onclick = () => zoom(-.7); $('kalle').onclick = () => { waehle(null); ersterBlick() };
  var karteMenue = v => {
    const t = treffer(v), r = kv.getBoundingClientRect(), p = blick && vomBild(v.clientX - r.left, v.clientY - r.top);
    if (t && t[3] != 'ich' && !t[3].startsWith('aprs:')) { const m = stmenu(t[3], v.clientX, v.clientY); if (m) m.punkte.unshift(['Route auf der Karte', () => zeigAuf(t[3])]); return m }
    if (t?.[3].startsWith('aprs:')) { const a = AP.find(a => 'aprs:' + a.name == t[3]); return { titel: a.name, punkte: [['Details zeigen', () => { aprsTipp(a, v.clientX, v.clientY); fest = 1 }], ['Rufzeichen kopieren', () => kopiere(a.name)]] } }
    return { titel: t ? S.mesh.name : 'Karte', punkte: [...t || !p ? [] : [['Hier steht meine Station', () => ortDialog(p)]], ...meinOrt() ? [['Mein Standort …', () => ortDialog()]] : [], ['Alle Stationen zeigen', () => $('kalle').click()], ['Alle Strecken', kListe], [sicht.grund ? 'Landkarte ausblenden' : 'Landkarte laden', () => { sicht.grund = sicht.grund ? '' : '1'; KACHEL.fehler = 0; merke() }]] };
  };
  let W = 0; new ResizeObserver(() => { if (blick && W < 1 && kv.clientWidth) blick = null; W = kv.clientWidth; karteNeu() }).observe(kv);
  dunkel.addEventListener('change', karteNeu);
  (function lauf() { if (neuZeichnen && !kv.hidden && !$('funkland').hidden) karteMalen(); requestAnimationFrame(lauf) })();
}

// Was die Karte zu einer Stationskarte beiträgt: Entfernung, Reichweite, Route
function karteZu(id) {
  const N = netz(), n = N?.K[id], w = []; if (!n) return w;
  const m = N.K.ich.ort, r = reichweite(N, id);
  if (id != 'ich' && n.ort && m) w.push(['Luftlinie', `${kmText(kmZwischen(m, n.ort))} nach ${richtung(m, n.ort)}`]);
  if (r) w.push(['Reicht bis', `${N.K[r.a == id ? r.b : r.a].name}, ${kmText(r.km)}`]);
  return w;
}

// ---------------------------------------------------------------- Seite „Wege“
function wegAnalyse() {
  const N = netz(); if (!N) return null;
  const nb = {}; for (const s of N.L) (nb[s.a] ??= []).push(s.b), (nb[s.b] ??= []).push(s.a);
  // Wer ist erreichbar, wenn eine Station fehlt? Nur Repeater und Räume geben weiter
  const erreicht = ohne => { const d = new Set(['ich']), q = ['ich']; for (let x; x = q.pop();) for (const y of nb[x] || []) if (y != ohne && !d.has(y)) { d.add(y); if (N.K[y].gibt) q.push(y) } return d };
  const alle = erreicht(), eng = [];
  for (const id of alle) if (id != 'ich' && N.K[id].gibt && (nb[id] || []).length > 1) { const r = erreicht(id), weg = [...alle].filter(x => x != id && !r.has(x)); if (weg.length) eng.push({ id, weg }) }
  const R = S.mesh.nachbarn.filter(n => n.route != null).map(n => {
    const w = routeVon(n), h = w.slice(1).map((id, i) => strecke(N, w[i], id)), km = h.every(s => s?.km != null) ? h.reduce((a, s) => a + s.km, 0) : null, mies = s => s?.snr ?? 99;
    const i = h.reduce((a, s, k) => mies(s) < mies(h[a]) ? k : a, 0), g = h.map(s => (s?.snr == null ? 2 : s.snr >= 0 ? 4 : s.snr >= -5 ? 3 : s.snr >= -10 ? 2 : 1) - (!s?.beide || s.fehl > 1 ? 1 : 0));
    return { n, w, h, km, schwach: h[i]?.snr != null ? i : -1, guete: Math.max(1, Math.min(...g)), fehl: h.some(s => s?.fehl), einzeln: h.some(s => s && !s.beide), anders: n.weg && n.weg.toUpperCase() != n.route.toUpperCase() };
  });
  return { N, alle, eng: eng.sort((a, b) => b.weg.length - a.weg.length), R };
}
let wegSort = 'weit';
function wegeMalen() {
  if ($('wege').hidden) return;
  const A = wegAnalyse(); if (!A) return;
  const { N, alle, eng, R } = A, nm = id => N.K[id]?.name || 'Station ' + id.slice(1), kette = w => w.map(id => `<span>${e(id == 'ich' ? 'Ich' : nm(id))}</span>`).join('<i>›</i>');
  setz('wzahlen', zz([[alle.size - 1, 'erreichbar'], [R.length ? zahl(R.reduce((a, r) => a + r.h.length, 0) / R.length, 1) : '–', 'Sprünge im Mittel'], [N.L.filter(s => !s.beide).length, 'nur in eine Richtung gehört'], [eng.length, eng.length == 1 ? 'Engstelle' : 'Engstellen']]));
  setz('wengen', eng.slice(0, 6).map(g => `<li>${sym('funk')}<div><b>${e(nm(g.id))}</b><span>Fällt sie aus, erreichst du ${g.weg.length == 1 ? 'eine Station' : g.weg.length + ' Stationen'} nicht mehr: ${g.weg.slice(0, 3).map(x => e(nm(x))).join(', ')}${g.weg.length > 3 ? ' …' : ''}</span></div>${N.K[g.id].ort ? `<button data-aufkarte="${e(g.id)}">Karte</button>` : ''}</li>`).join('') || '<li><span>Keine. Zu jeder Station führt mehr als ein Weg, oder du hörst sie selbst.</span></li>');
  const L = R.sort({ weit: (a, b) => b.h.length - a.h.length || a.guete - b.guete, schwach: (a, b) => a.guete - b.guete || b.h.length - a.h.length, km: (a, b) => (b.km || 0) - (a.km || 0), name: (a, b) => stname(a.n).localeCompare(stname(b.n), 'de') }[wegSort]);
  setz('wliste', L.map(r => { const s = r.h[r.schwach], id = r.n.id.toUpperCase(); return `<li data-st="${e(r.n.id)}"><div><b>${e(stname(r.n))}</b><div class="kette">${kette(r.w)}</div><span>${r.h.length == 1 ? 'direkt' : r.h.length + ' Sprünge'}${r.km ? ', ' + kmText(r.km) : ''}${s ? `. ${r.h.length > 1 ? `Schwächster Sprung: ${e(r.w[r.schwach] == 'ich' ? 'Ich' : nm(r.w[r.schwach]))} – ${e(nm(r.w[r.schwach + 1]))}, ` : 'Empfang '}SNR ${zahl(s.snr)}` : ''}${r.einzeln ? '. Eine Strecke habe ich bisher nur in eine Richtung gehört' : ''}${r.fehl ? '. <em class="rot">Hier gingen zuletzt Pings verloren</em>' : ''}${r.anders ? `. Gelernt war: ${e(routeVon(r.n, 'weg').slice(1, -1).map(nm).join(' › ') || 'direkt')}` : ''}</span></div><span class="gu" title="${['', 'knapp', 'mäßig', 'brauchbar', 'gut'][r.guete]}">${[1, 2, 3, 4].map(k => `<u style="height:${3 + k * 4}px"${k <= r.guete ? ` class="g${r.guete}"` : ''}></u>`).join('')}</span><span class="wkn">${r.w.some(i => N.K[i]?.ort) ? `<button data-aufkarte="${e(id)}">Karte</button>` : ''}${kannPing(r.n) ? `<button data-wping="${e(r.n.id)}">Ping</button>` : ''}</span></li>` }).join('') || '<li><span>Noch keine Route. Dafür muss die Basis erst hören, wer wen erreicht.</span></li>');
}
$('wsort').onchange = v => { wegSort = v.target.value; wegeMalen() };
$('wliste').addEventListener('click', v => { const b = v.target.closest('[data-wping]'), n = b && stfind(b.dataset.wping); if (n) pingAuf(n, 2) });

// ---------------------------------------------------------------- APRS: aus den Zeilen der Stationen werden Ort und Werte
// Regeln: APRS Protocol Reference 1.0.1 und 1.1. Entschlüsselt werden offene und gepackte Orte, Mic-E, Objekte, Wetter und Messwerte
const APRSSYM = { '-': 'Haus', '>': 'Auto', '[': 'Zu Fuß', '_': 'Wetterstation', '#': 'Digipeater', '&': 'Gateway', r: 'Funkturm', k: 'Lastwagen', b: 'Fahrrad', O: 'Ballon', Y: 'Segelboot', s: 'Schiff', j: 'Geländewagen', v: 'Transporter', u: 'Lastwagen', '<': 'Motorrad', '^': 'Flugzeug', I: 'Netzstation' }, FAEHRT = '>[kbYsjvu<^';
function aprsLies([name, von, ziel, her, ort, wetter, status, mess, parm, unit, eqns]) {
  const a = { name, von, her, werte: [], text: '' }, utf = s => { try { return new TextDecoder('utf-8', { fatal: true }).decode(Uint8Array.from(s, c => c.charCodeAt())) } catch { return s } };
  const b91 = s => [...s].reduce((v, c) => v * 91 + c.charCodeAt() - 33, 0), dazu = (k, w) => a.werte.push([k, w]);
  let t = ort, rest = '';
  if (t[0] == ';') t = t.slice(18), a.objekt = 1; else if (t[0] == ')') t = t.slice(1).replace(/^[^!_]{3,9}[!_]/, ''), a.objekt = 1; else if (t[0] == '/' || t[0] == '@') t = t.slice(8); else if (t[0] == '!' || t[0] == '=') t = t.slice(1);
  let m = /^(\d\d)([\d ]{2}\.[\d ]{2})([NS])(.)(\d{3})([\d ]{2}\.[\d ]{2})([EW])(.)/.exec(t);
  if (m) {  // Leerzeichen heißt: absichtlich ungenau, dann gilt die Mitte
    const g = (d, q, h) => (+d + parseFloat(q.replace(' ', '5').replaceAll(' ', '0')) / 60) * (h == 'S' || h == 'W' ? -1 : 1);
    a.lat = g(m[1], m[2], m[3]); a.lon = g(m[5], m[6], m[7]); a.sym = m[8]; rest = t.slice(m[0].length);
    if (a.sym != '_' && (m = /^(\d{3})\/(\d{3})/.exec(rest))) { a.kurs = +m[1]; a.tempo = m[2] * 1.852; rest = rest.slice(7) }
  } else if (/^[`']/.test(t) && t.length > 8 && /^[0-9A-LP-Z]{6}/.test(ziel)) {  // Mic-E: Breite im Zielfeld, Länge, Kurs und Tempo gepackt
    const z = [...ziel.slice(0, 6)], d = z.map(c => /\d/.test(c) ? +c : c >= 'P' && c <= 'Y' ? c.charCodeAt() - 80 : c <= 'J' ? c.charCodeAt() - 65 : 5), hoch = c => c >= 'P', q = [...t.slice(1, 9)].map(c => c.charCodeAt());
    a.lat = (d[0] * 10 + d[1] + (d[2] * 10 + d[3] + (d[4] * 10 + d[5]) / 100) / 60) * (hoch(z[3]) ? 1 : -1);
    let g = q[0] - 28 + (hoch(z[4]) ? 100 : 0); if (g >= 180 && g <= 189) g -= 80; else if (g >= 190 && g <= 199) g -= 190;
    let mi = q[1] - 28; if (mi >= 60) mi -= 60;
    a.lon = (g + (mi + (q[2] - 28) / 100) / 60) * (hoch(z[5]) ? -1 : 1);
    let k = (q[3] - 28) * 10 + Math.floor((q[4] - 28) / 10), r = (q[4] - 28) % 10 * 100 + q[5] - 28; if (k >= 800) k -= 800; if (r >= 400) r -= 400;
    a.tempo = k * 1.852; a.kurs = r; a.sym = t[7]; rest = t.slice(9).replace(/^[ >\]`']/, '');
    if (m = /^(?:"?)([!-{]{3})\}/.exec(rest)) { a.hoehe = b91(m[1]) - 10000; rest = rest.slice(m[0].length) }
  } else if (/^[\/\\A-Za-j][!-{]{8}./.test(t)) {  // gepackt
    a.lat = 90 - b91(t.slice(1, 5)) / 380926; a.lon = -180 + b91(t.slice(5, 9)) / 190463; a.sym = t[9];
    const c = t.charCodeAt(10) - 33, s = t.charCodeAt(11) - 33, T = t.charCodeAt(12) - 33; rest = t.slice(13);
    if (c >= 0 && t[10] != ' ') { if ((T & 24) == 16) a.hoehe = 1.002 ** (c * 91 + s) * .3048; else if (c < 90) a.kurs = c * 4, a.tempo = (1.08 ** s - 1) * 1.852 }
  }
  if (!(Math.abs(a.lat) <= 90 && Math.abs(a.lon) <= 180) || !a.lat && !a.lon) a.lat = a.lon = null;
  // Wetter steht hinter dem Ort oder in einer eigenen Zeile
  const w = wetter ? wetter.slice(9) : a.sym == '_' ? rest : '';
  if (w) {
    a.wetter = 1; let r = w; const f = (k, n) => { const x = new RegExp(k + '(-?\\d{' + n + '})').exec(r); if (!x) return null; r = r.slice(0, x.index) + r.slice(x.index + x[0].length); return +x[1] };
    let x = /^(\d{3}|\.{3})\/(\d{3}|\.{3})/.exec(r); if (x) { r = r.slice(7); if (+x[2]) dazu('Wind', `${zahl(x[2] * 1.609)} km/h${+x[1] ? ' aus ' + x[1] + '°' : ''}`) }
    const wr = f('c', 3), ws = f('s', 3), g = f('g', 3), tp = f('t', '2,3'), re = f('r', 3), p24 = f('p', 3), P = f('P', 3), h = f('h', 2), b = f('b', 5), L = f('L', 3);
    if (ws) dazu('Wind', `${zahl(ws * 1.609)} km/h${wr ? ' aus ' + wr + '°' : ''}`); if (g) dazu('Böen', zahl(g * 1.609) + ' km/h');
    if (tp != null) a.temp = (tp - 32) / 1.8, a.werte.unshift(['Temperatur', zahl(a.temp, 1) + ' °C']); if (h != null) dazu('Luftfeuchte', (h || 100) + ' %'); if (b) dazu('Luftdruck', zahl(b / 10, 1) + ' hPa');
    if (re) dazu('Regen, 1 h', zahl(re * .254, 1) + ' mm'); if (p24) dazu('Regen, 24 h', zahl(p24 * .254, 1) + ' mm'); if (P) dazu('Regen seit Mitternacht', zahl(P * .254, 1) + ' mm'); if (L) dazu('Sonne', zahl(L) + ' W/m²');
    if (!wetter) rest = r.replace(/[gtrpPhbs#]\.{2,5}/g, '');
  }
  if (m = /\/A=(-?\d{5,6})/.exec(rest)) { a.hoehe = m[1] * .3048; rest = rest.replace(m[0], '') }
  // Messwerte: T#Nummer,fünf Werte,acht Schalter. PARM nennt sie, UNIT die Einheit, EQNS rechnet um
  let v = null; if (m = /^T#[^,]*,(.*)/.exec(mess)) v = m[1].split(',').slice(0, 5).map(x => x.trim() == '' ? NaN : +x);
  if (m = /\|([!-{]{4,14})\|/.exec(rest)) { v = m[1].slice(2).match(/../g).slice(0, 5).map(b91); rest = rest.replace(m[0], '') }
  if (v) { const P = parm.split(','), U = unit.split(','), Q = eqns.split(',').map(Number); v.forEach((x, i) => { if (!isFinite(x) || eqns && !P[i]) return; const [q, l, o] = Q.length >= i * 3 + 3 ? Q.slice(i * 3, i * 3 + 3) : [0, 1, 0]; dazu(utf(P[i] || 'Wert ' + (i + 1)), `${zahl(q * x * x + l * x + o, 2)} ${utf(U[i] || '')}`.trim()) }) }
  if (m = /\b(?:bat(?:t(?:ery)?)?|akku|u)\s*[=:]?\s*(\d{1,2}[.,]\d{1,2})\s*V/i.exec(rest)) dazu('Akku', m[1].replace('.', ',') + ' V');
  a.faehrt = FAEHRT.includes(a.sym || ' ') || a.tempo > 3; if (a.tempo > 1) dazu('Tempo', zahl(a.tempo) + ' km/h'); if (a.hoehe != null && Math.abs(a.hoehe) < 6e4) dazu('Höhe', zahl(a.hoehe) + ' m');
  a.text = utf((a.wetter ? rest : rest.replace(/!w..!/, '')).trim()); a.status = utf(status.replace(/^\d{6}z/, '')); a.art = APRSSYM[a.sym] || 'Station'; return a;
}
const aprsAb = a => { const m = meinOrt(); return m && a.lat != null ? kmZwischen(m, [a.lat, a.lon]) : null };
function aprsTipp(a, x, y) {
  if (!a) return; const k = aprsAb(a), w = [['Zuletzt gehört', a.her < 5 ? 'jetzt' : 'vor ' + her(a.her)], ...k != null ? [['Luftlinie', `${kmText(k)} nach ${richtung(meinOrt(), [a.lat, a.lon])}`]] : [], ...a.werte, ...a.von != a.name ? [['Gemeldet von', a.von]] : []], T = $('tipp');
  T.innerHTML = `<h2>${e(a.name)}</h2><small>APRS, ${e(a.art)}</small><dl>${w.map(([k, v]) => `<dt>${e(k)}</dt><dd>${e(v)}</dd>`).join('')}</dl>${a.text ? `<p class="w">${e(a.text)}</p>` : ''}${a.status ? `<p class="w"><b>Status</b>${e(a.status)}</p>` : ''}`;
  T.dataset.id = ''; T.hidden = false; T.classList.add('fest'); const r = T.getBoundingClientRect(); T.style.left = Math.max(10, Math.min(innerWidth - r.width - 10, x + 22 + r.width > innerWidth ? x - r.width - 22 : x + 22)) + 'px'; T.style.top = Math.max(10, Math.min(innerHeight - r.height - 10, y - r.height / 2)) + 'px';
}
let apZuletzt = -1e9;
async function holAprs() {
  if (!S?.dienst?.aprs?.lage || (sicht.ansicht != 'karte' || $('funkland').hidden || !sicht.aprs) && $('aprs').hidden) return;
  if (performance.now() - apZuletzt < 12000) return; apZuletzt = performance.now();
  try { AP = (await (await fetch('/aprs-stand')).json()).liste.map(z => { try { return aprsLies(z) } catch { return null } }).filter(Boolean); karteNeu(); aprsMalen() } catch { }
}
const APLAGE = ['Aus', 'Verbinde …', 'Verbunden', 'Server nicht erreichbar'];
function aprsMalen() {
  const q = S?.dienst?.aprs; if (!q || $('aprs').hidden) return; const an = !!q.ruf, m = meinOrt();
  setz('aplage', !an ? 'Noch aus. Trag rechts dein Rufzeichen ein.' : `<b class="${q.lage == 2 ? 'gut' : q.lage == 3 ? 'rot' : ''}">${APLAGE[q.lage]}</b> als ${e(q.ruf)}, ${e(q.host)}${q.lage == 2 ? q.darf ? `. ${zahl(q.gesendet)} ${q.gesendet == 1 ? 'Meldung' : 'Meldungen'} gesendet.` : q.code ? '. <span class="rot">Der Passcode passt nicht zum Rufzeichen, ich höre nur zu.</span>' : '. Ohne Passcode höre ich nur zu.' : ''}` + (an && !m && (q.umkreis || q.eigene) ? '<br><span class="rot">Für die Umgebung fehlt dein Ort. Setz ihn auf der Karte im Funkland.</span>' : ''));
  setz('apliste', [...AP].sort((a, b) => (aprsAb(a) ?? 1e9) - (aprsAb(b) ?? 1e9)).slice(0, 120).map(a => `<li>${sym(a.wetter ? 'regler' : a.faehrt ? 'leute' : 'funk')}<div><b>${e(a.name)}</b><span>${e(a.art)}${aprsAb(a) != null ? ', ' + kmText(aprsAb(a)) : ''}, ${a.her < 5 ? 'jetzt' : 'vor ' + her(a.her)}</span><div class="apw">${a.werte.map(([k, v]) => `<span><small>${e(k)}</small>${e(v)}</span>`).join('')}</div></div>${a.lat != null ? `<button data-aufkarte="aprs:${e(a.name)}">Karte</button>` : ''}</li>`).join('') || `<li><span>${q.lage == 2 ? 'Noch niemand in der Umgebung.' : 'Sobald die Verbindung steht, erscheinen hier die Stationen der Umgebung mit ihren Werten.'}</span></li>`);
  if (!ab.aprs) { ab.aprs = 1; $('apmein').checked = false; $('aphost').value = q.host; $('apport').value = q.port; $('apruf').value = q.ruf; $('apcode').placeholder = q.code ? 'gespeichert' : 'ohne: nur zuhören'; $('apkm').value = q.umkreis; $('apich').checked = q.eigene; $('apmesh').checked = q.mesh; $('apteil').checked = q.teilnehmer; apPruef() }
  $('apaus').hidden = !an;
}
// Rufzeichen wie in mesh/aprs.cpp (Aprs::rufzeichen). Der Passcode ergibt sich aus dem Rufzeichen ohne Zusatz, das Verfahren ist öffentlich (z. B. callpass in Xastir)
const apGut = r => /^(?=[A-Z]*[0-9])(?=[0-9]*[A-Z])[A-Z0-9]{3,6}(-[A-Z0-9]{1,2})?$/.test(r), apStamm = r => r.split('-')[0];
const apPasscode = r => [...apStamm(r)].reduce((c, z, i) => c ^ z.charCodeAt() << (i & 1 ? 0 : 8), 0x73e2) & 0x7fff;
const apRuf = () => $('apruf').value.trim().toUpperCase();
let apFuer = '';	// für welches Rufzeichen der Passcode im Feld erstellt wurde
const apBleibt = () => { const q = S.dienst.aprs; return q.code && apStamm(q.ruf) == apStamm(apRuf()) };	// der gespeicherte gilt nur für sein Rufzeichen
function apPruef() {
  const r = apRuf(), gut = apGut(r), c = $('apcode');
  if (apFuer && apFuer != apStamm(r)) c.value = apFuer = '';
  $('apruf').classList.toggle('falsch', !!r && !gut);
  $('aprufinfo').textContent = !r || gut ? '' : 'Es sieht aus wie DL1ABC oder DL1ABC-10.';
  $('apneu').disabled = !gut || !$('apmein').checked;
  c.placeholder = apBleibt() ? 'gespeichert' : 'ohne: nur zuhören';
  $('apcodeinfo').textContent = apFuer ? `Erstellt für ${apFuer}. Jetzt noch speichern.` : c.value ? '' : apBleibt() ? 'Dein Passcode ist gespeichert.' : 'Trag deinen ein, oder setz das Häkchen und lass ihn erstellen.';
}
$('apruf').oninput = $('apmein').onchange = apPruef;
$('apcode').oninput = () => { apFuer = ''; apPruef() };
$('apneu').onclick = () => { const r = apRuf(); if (!apGut(r) || !$('apmein').checked) return; $('apcode').value = apPasscode(r); apFuer = apStamm(r); $('aptext').textContent = ''; apPruef() };
const apSende = (f = {}) => { const c = $('apcode').value.trim(); return tu('/mesh-aprs', { host: $('aphost').value.trim(), port: $('apport').value, ruf: apRuf(), code: c || (apBleibt() ? '*' : ''), umkreis: $('apkm').value, eigene: +$('apich').checked, mesh: +$('apmesh').checked, teilnehmer: +$('apteil').checked, ...f }) };
$('apform').onsubmit = async v => { v.preventDefault(); const r = await apSende(); $('aptext').textContent = r.fehler || 'Gespeichert.'; if (!r.fehler) $('apcode').value = apFuer = '', ab.aprs = 0; await hol(); aprsMalen() };
$('apaus').onclick = async () => { const r = await apSende({ ruf: '', code: '' }); $('aptext').textContent = r.fehler || 'Abgeschaltet.'; AP = []; $('apcode').value = apFuer = ''; ab.aprs = 0; await hol(); aprsMalen(); karteNeu() };

// Nach jedem Abruf und jedem Seitenwechsel
function karteStand() { karteTafel(); karteNeu(); wegeMalen(); aprsMalen(); holAprs() }
addEventListener('hashchange', karteStand);
