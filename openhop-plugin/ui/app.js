// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Alle Rechte vorbehalten. Siehe LICENSE.
'use strict';
const ID = 'tafflyns.post';
const $ = (id) => document.getElementById(id);
const form = $('form');
let config = {}, vonBasis = [];

async function api(pfad, optionen = {}) {
  let marke = '';
  try { marke = localStorage.getItem('pymc_jwt_token') || ''; } catch { /* Speicher gesperrt */ }
  const kopf = { Accept: 'application/json', ...(optionen.body && { 'Content-Type': 'application/json' }), ...(marke && { Authorization: `Bearer ${marke}` }) };
  const r = await fetch(`/api/plugins/${pfad}`, { ...optionen, headers: kopf });
  if (r.status === 401) throw new Error('Bitte zuerst im openHop-Dashboard anmelden und diese Seite neu laden.');
  const j = await r.json().catch(() => ({}));
  if (!r.ok || j.success === false) throw new Error(j.error || `openHop antwortet mit Fehler ${r.status}`);
  return j;
}

const hinweis = (t) => { $('hinweis').textContent = t; };
const el = (art, eigenschaften = {}, ...kinder) => { const e = Object.assign(document.createElement(art), eigenschaften); e.append(...kinder.filter(Boolean)); return e; };
function marke(id, text, art) { $(id).textContent = text; $(id).className = `marke ${art}`; }

function freundZeile(f = {}) {
  const z = document.createElement('div');
  z.className = 'freund';
  z.innerHTML = '<label>Name<input data-f="name" maxlength="31"></label><label>Schlüssel des Knotens<input data-f="knoten" pattern="\\s*[0-9a-fA-F]{64}\\s*" title="64 Zeichen, 0 bis 9 und a bis f" required></label><button type="button">Entfernen</button>';
  z.querySelector('[data-f=name]').value = f.name || '';
  z.querySelector('[data-f=knoten]').value = f.knoten || '';
  z.querySelector('button').onclick = () => { z.remove(); probeListe(); };
  z.oninput = () => probeListe();
  $('freunde').append(z);
}

const freunde = () => [...document.querySelectorAll('.freund')].map((z) => ({
  name: z.querySelector('[data-f=name]').value.trim(), knoten: z.querySelector('[data-f=knoten]').value.trim().toLowerCase() }));

function probeListe(wahl = form.probe.value) {
  const hier = freunde().filter((f) => f.knoten);
  const alle = [...hier, ...vonBasis.filter((k) => !hier.some((f) => f.knoten === k)).map((k) => ({ name: `Freund der Basis ${k.slice(0, 8)}`, knoten: k }))];
  form.probe.replaceChildren(new Option('niemand', ''), ...alle.map((f) => new Option(f.name || f.knoten.slice(0, 8), f.knoten)));
  form.probe.value = wahl;
  if (form.probe.selectedIndex < 0) form.probe.value = '';
}

// Das Plugin ändert seine Einstellungen auch selbst, darum vor jedem Schreiben frisch lesen
async function schreiben(neu, restart) {
  const alt = (await api(`settings?id=${ID}`)).config || {};
  config = { ...alt, ...neu };
  await api('settings', { method: 'POST', body: JSON.stringify({ id: ID, config, restart }) });
}

async function laden() {
  config = (await api(`settings?id=${ID}`)).config || {};
  for (const [k, vorgabe] of Object.entries({ companion_host: '127.0.0.1', companion_port: 5000, je_stunde: 60 })) form[k].value = config[k] ?? vorgabe;
  form.senden.checked = config.senden !== false;
  $('freunde').replaceChildren();
  (Array.isArray(config.freunde) ? config.freunde : []).forEach(freundZeile);
  probeListe(config.probe || '');
}

// ---- Basis: suchen, Zahl bestätigen, verbunden

let wartetAuf = 0;   // bis dahin ist ein Auftrag unterwegs, das Plugin sieht einmal je Sekunde nach

async function auftrag(tu, basis) {
  wartetAuf = Date.now() + 4000;
  basisZeichnen(letzter);
  try { await schreiben({ auftrag: { nr: Date.now(), tu, ...(basis && { basis }) } }, false); }
  catch (x) { wartetAuf = 0; hinweis(x.message); }
  setTimeout(aktualisieren, 1200);
}

const knopf = (text, tun, haupt) => el('button', { type: 'button', textContent: text, onclick: tun, className: haupt ? 'haupt' : '' });
const webseite = (ip) => el('a', { href: `http://${ip}/#post`, target: '_blank', rel: 'noopener', textContent: 'Webinterface der Basis öffnen' });

let letzter = null, gezeigt = '';
function basisZeichnen(r) {
  letzter = r;
  if (!r) return;
  const b = r.basis, s = r.suche || {}, k = r.koppeln || {}, unterwegs = Date.now() < wartetAuf;
  const jetzt = JSON.stringify([b, s, k, unterwegs]);
  if (jetzt === gezeigt) return;       // sonst verlöre ein Knopf mitten im Tippen den Fokus
  gezeigt = jetzt;
  const wo = $('basis'), name = b.name ? `${b.name} (${b.adresse})` : b.adresse;
  if (b.verbunden) {
    marke('basis-marke', 'verbunden', 'gut');
    wo.replaceChildren(el('p', { textContent: `Verbunden mit ${name}. Freunde und Briefe verwaltest du dort auf der Seite „Post“.` }), webseite(b.adresse));
    return;
  }
  if (k.zahl) {
    marke('basis-marke', 'wartet auf dich', 'wartet');
    wo.replaceChildren(
      el('p', {}, 'Vergleiche diese Zahl im Webinterface der Basis unter ', el('b', { textContent: 'Zuhause, Post' }), ' und bestätige sie dort:'),
      el('div', { className: 'zahl', ariaLabel: `Zahl ${[...k.zahl].join(' ')}` }, ...[...k.zahl].map((z) => el('span', { textContent: z }))),
      el('p', { className: 'klein', textContent: 'Du hast zwei Minuten Zeit.' }), webseite(k.adresse), ' ', knopf('Abbrechen', () => auftrag('abbrechen')));
    return;
  }
  const fehler = k.fehler || (b.gekoppelt ? b.fehler : '');
  marke('basis-marke', s.laeuft ? 'sucht …' : fehler ? 'Fehler' : b.gekoppelt ? 'verbindet …' : 'nicht gekoppelt', fehler && !s.laeuft ? 'schlecht' : 'wartet');
  const funde = s.gefunden || [];
  wo.replaceChildren(...[
    fehler && el('p', { className: 'kasten warnt', textContent: fehler }),
    !fehler && !s.laeuft && !s.gefunden && el('p', { textContent: b.gekoppelt ? `Verbindet sich mit ${name} …` : 'Gekoppelt wird mit deiner Tafflyn-Basis, nicht mit einer Poststelle. Das Plugin findet sie im Heimnetz.' }),
    s.laeuft && el('p', { textContent: 'Sucht im Heimnetz, das dauert ein paar Sekunden …' }),
    !s.laeuft && s.hinweis && el('p', { className: 'kasten warnt', textContent: s.hinweis }),
    !s.laeuft && funde.length && el('ul', { className: 'funde' }, ...funde.map((f) => el('li', {},
      el('span', {}, el('b', { textContent: f.name || 'Tafflyn-Basis' }), el('small', { textContent: `${f.adresse}${f.stand ? `, Firmware ${f.stand}` : ''}${f.zahl ? '' : ', Firmware noch ohne Zahl'}` })),
      f.zahl ? knopf('Koppeln', () => auftrag('koppeln', f.adresse), true)
        : knopf('Mit Code koppeln', () => { $('hand').open = true; $('code-form').basis.value = f.adresse; $('code-form').code.focus(); })))),
    knopf(s.gefunden ? 'Noch einmal suchen' : 'Basis im Netzwerk suchen', () => auftrag('suchen'), !funde.length),
  ].filter(Boolean));
  wo.querySelectorAll('button').forEach((x) => { x.disabled = unterwegs || s.laeuft; });
}

async function zustand() {
  const r = (await api(`runtime?id=${ID}`)).runtime || {};
  if (!r.funk) { hinweis('Das Plugin läuft nicht. Schalte es in openHop unter System, Plugins ein.'); return; }
  const gestartet = r.suche !== undefined;
  hinweis([...(r.fehler || []), gestartet ? '' : 'Es läuft noch eine ältere Fassung. Starte das Plugin unter System, Plugins neu.'].filter(Boolean).join(' '));
  if (r.koppeln?.zahl || r.suche?.laeuft) wartetAuf = 0;
  basisZeichnen(r);
  marke('funk-marke', r.funk.verbunden ? 'verbunden' : r.funk.fehler ? 'Fehler' : 'verbindet …', r.funk.verbunden ? 'gut' : r.funk.fehler ? 'schlecht' : 'wartet');
  $('funk').textContent = r.funk.verbunden ? `Companion „${r.funk.name}“` : r.funk.fehler
    ? `${r.funk.fehler} Lege unter „Räume, Companions“ einen eigenen Companion für die Post an und trag seinen Port unten ein (jetzt ${config.companion_port}).` : '';
  const zeilen = [
    ['Wartet auf Versand', r.wartet_versand], ['Wartet auf Abholung', r.wartet_abholung],
    ['Gesendet, letzte Stunde', `${r.letzte_stunde} von höchstens ${r.je_stunde}`],
    ['MeshCore-Knoten gehört', r.knoten || 0],
    ['Letzte Probe', r.probe || 'keine'],
  ];
  if (r.basis.gekoppelt) zeilen.unshift(['Freunde von der Basis', (r.freunde_basis || []).length]);
  if (String(r.freunde_basis || []) !== String(vonBasis)) { vonBasis = r.freunde_basis || []; probeListe(form.probe.value || config.probe || ''); }
  if (!r.senden) zeilen.push(['Senden', 'ausgeschaltet']);
  if (r.verworfen) zeilen.push(['Verworfen', `${r.verworfen} (keine Post von Freunden)`]);
  $('zustand').replaceChildren(...zeilen.flatMap(([a, b]) => [el('dt', { textContent: a }), el('dd', { textContent: b })]));
  $('knoten').textContent = r.funk.knoten || 'noch unbekannt';
  $('kopieren').disabled = !r.funk.knoten;
}
const aktualisieren = () => zustand().catch((x) => hinweis(x.message));

$('neu').onclick = () => freundZeile();
$('kopieren').onclick = async () => {
  try { await navigator.clipboard.writeText($('knoten').textContent); $('kopieren').textContent = 'Kopiert'; }
  catch { getSelection().selectAllChildren($('knoten')); }   // ohne HTTPS gibt es keine Zwischenablage: markieren
};
$('code-form').onsubmit = async (e) => {
  e.preventDefault();
  const f = e.target;
  try {
    await schreiben({ basis: f.basis.value.trim().replace(/^https?:\/\//, '').replace(/\/.*$/, ''), code: f.code.value.trim() }, true);
    f.code.value = '';                  // das Plugin verwahrt ihn beim Neustart selbst
    gezeigt = '';
    setTimeout(aktualisieren, 2500);
  } catch (x) { hinweis(x.message); }
};
form.onsubmit = async (e) => {
  e.preventDefault();
  const sage = (t) => { $('gespeichert').textContent = t; };
  sage('Speichert …');
  try {
    await schreiben({ freunde: freunde(), senden: form.senden.checked, probe: form.probe.value, companion_host: form.companion_host.value.trim(),
      companion_port: Number(form.companion_port.value), je_stunde: Number(form.je_stunde.value) }, true);
    sage('Gespeichert. Das Plugin startet neu, ob es verbunden ist, steht oben.');
  } catch (x) { sage(`Nicht gespeichert: ${x.message}`); }
};

laden().then(zustand).catch((x) => hinweis(x.message));
setInterval(() => { if (!document.hidden) aktualisieren(); }, 2000);
