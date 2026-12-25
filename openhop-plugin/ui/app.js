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

async function laden() {
  config = (await api(`settings?id=${ID}`)).config || {};
  for (const k of ['companion_host', 'companion_port', 'basis', 'code', 'je_stunde']) form[k].value = config[k] ?? '';
  form.senden.checked = config.senden !== false;
  $('freunde').replaceChildren();
  (Array.isArray(config.freunde) ? config.freunde : []).forEach(freundZeile);
  probeListe(config.probe || '');
}

async function zustand() {
  const r = (await api(`runtime?id=${ID}`)).runtime || {};
  if (!r.funk) { $('zustand').replaceChildren(); hinweis('Das Plugin läuft noch nicht. Unter System, Plugins einschalten.'); return; }
  const zeilen = [
    ['openHop', r.funk.verbunden ? `verbunden als ${r.funk.name}` : r.funk.fehler || 'verbindet …'],
    ['Tafflyn-Basis', !r.basis.gekoppelt ? 'nicht gekoppelt' : r.basis.verbunden ? 'verbunden' : r.basis.fehler || 'verbindet …'],
    ['Wartet auf Versand', r.wartet_versand], ['Wartet auf Abholung', r.wartet_abholung],
    ['Gesendet, letzte Stunde', `${r.letzte_stunde} von höchstens ${r.je_stunde}`],
    ['MeshCore-Knoten gehört', r.knoten || 0],
    ['Letzte Probe', r.probe || 'keine'],
  ];
  if (r.basis.gekoppelt) zeilen.splice(2, 0, ['Freunde von der Basis', (r.freunde_basis || []).length]);
  if (String(r.freunde_basis || []) !== String(vonBasis)) { vonBasis = r.freunde_basis || []; probeListe(form.probe.value || config.probe || ''); }
  if (!r.senden) zeilen.push(['Senden', 'ausgeschaltet']);
  if (r.verworfen) zeilen.push(['Verworfen', `${r.verworfen} (keine Post von Freunden)`]);
  $('zustand').replaceChildren(...zeilen.flatMap(([a, b]) => {
    const dt = document.createElement('dt'), dd = document.createElement('dd');
    dt.textContent = a; dd.textContent = b;
    return [dt, dd];
  }));
  $('knoten').textContent = r.funk.knoten || 'noch unbekannt';
  $('kopieren').disabled = !r.funk.knoten;
  hinweis((r.fehler || []).join(' '));
}

$('neu').onclick = () => freundZeile();
$('kopieren').onclick = async () => {
  try { await navigator.clipboard.writeText($('knoten').textContent); $('kopieren').textContent = 'Kopiert'; }
  catch { getSelection().selectAllChildren($('knoten')); }   // ohne HTTPS gibt es keine Zwischenablage: markieren
};
form.onsubmit = async (e) => {
  e.preventDefault();
  const neu = { ...config, freunde: freunde(), senden: form.senden.checked, probe: form.probe.value,
    companion_port: Number(form.companion_port.value), je_stunde: Number(form.je_stunde.value) };
  for (const k of ['companion_host', 'basis', 'code']) neu[k] = form[k].value.trim();
  try {
    await api('settings', { method: 'POST', body: JSON.stringify({ id: ID, config: neu, restart: true }) });
    await laden();
    form.code.value = config.code = '';   // das Plugin verwahrt ihn beim Neustart selbst
    hinweis('Gespeichert.');
  } catch (x) { hinweis(x.message); }
};

laden().then(zustand).catch((x) => hinweis(x.message));
setInterval(() => { if (!document.hidden) zustand().catch((x) => hinweis(x.message)); }, 5000);
