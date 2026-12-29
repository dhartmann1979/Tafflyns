// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Menü der LED-Matrix-Uhr (docs/63-matrix-uhr.md), eine Datei für TafflynOS und Mini-Basis. Es gibt sie nur mit gekoppelter Uhr.
//   const m = matrixuhr(element, tu);  m.zeige(uhren);  tu(was, felder) schickt „setze“, „finden“ oder „weg“ an die Basis
// uhren: [{id, name, fw, da, vor, offen, hell, nacht, von, bis, zeigt, gedreht, spass, neu, prozent}], neu und prozent nur, wenn Firmware aussteht (-1: noch nicht unterwegs), Bits von zeigt wie UhrZeigt in matrixfunk.hpp
globalThis.matrixuhr = (() => {
  // Schrift und Bilder wie in firmware/matrixuhr/matrixuhr.cpp
  const GROSS = { 0: [6, 9, 9, 9, 9, 9, 6], 1: [2, 6, 2, 2, 2, 2, 7], 2: [6, 9, 1, 2, 4, 8, 15], 3: [6, 9, 1, 6, 1, 9, 6], 4: [9, 9, 9, 15, 1, 1, 1], 5: [15, 8, 14, 1, 1, 9, 6], 6: [6, 9, 8, 14, 9, 9, 6], 7: [15, 1, 1, 2, 2, 4, 4], 8: [6, 9, 9, 6, 9, 9, 6], 9: [6, 9, 9, 7, 1, 9, 6] };
  const WACH = [0x81, 0xFF, 0xFF, 0x99, 0x99, 0xFF, 0xC3, 0x7E], ZU = [0x81, 0xFF, 0xFF, 0xFF, 0x99, 0xFF, 0xC3, 0x7E], SCHLAF = [0x81, 0xFF, 0xFF, 0xFF, 0x99, 0xFF, 0xE7, 0x7E];
  const ZEIGT = [
    [0, 'Datum', 'Wochentag und Tag', [0x00000000, 0x45c7709c, 0x6d415184, 0x5547709c, 0x45445090, 0x45c775dc, 0x00000000, 0x00000000]],
    [1, 'Wetter', 'Vom Ort deiner Basis', [0x00012cc0, 0x0c012d20, 0x1e012100, 0x3f01e100, 0x7f802100, 0x3f002120, 0x000020c0, 0x24800000]],
    [2, 'Hunger', 'Wenn ein Tafflyn dich braucht', [0x81000000, 0xff556776, 0x99555445, 0xff755566, 0xc3555545, 0xc3575775, 0xc3000000, 0x7e000000]],
    [3, 'Post', 'Wenn ein Brief angekommen ist', [0x00000000, 0x7f83bbb8, 0x6182aa10, 0x5283ab90, 0x4c822890, 0x40823b90, 0x7f800000, 0x00000000]],
    [4, 'Besuch', 'Wenn ein Tafflyn dazukommt', [0x20400204, 0x3fc363fc, 0x3fc7f3fc, 0x2647f264, 0x2643e264, 0x3fc1c3fc, 0x30c0830c, 0x1f8001f8]],
    [5, 'Ei', 'Zeit bis zum Schlüpfen', [0x0c000000, 0x1e0e3bb0, 0x3b022128, 0x370e3928, 0x77880928, 0x7b8e3930, 0x3f000000, 0x1e000000]]];
  const SPASS = [0x81000000, 0xff000000, 0x99000880, 0x99044f91, 0xff07ca9f, 0xe7054f95, 0xe707c71f, 0x7e03800e];
  const kannSpass = (u) => { const [a, b] = String(u.fw).split('.').map(Number); return u.spass !== undefined && (a > 1 || (a === 1 && b >= 22)); };  // ältere Uhren überlesen den Schalter
  const zwei = (n) => String(n).padStart(2, '0');
  const nachts = (u, h) => u.von !== u.bis && (u.von < u.bis ? h >= u.von && h < u.bis : h >= u.von || h < u.bis);

  function uhrzeit(d, schlaeft) {
    const b = Array(8).fill(0), setz = (z, breit, x, y) => { b[y] = (b[y] | z * 2 ** (32 - x - breit)) >>> 0; };
    const kopf = schlaeft ? SCHLAF : d.getTime() % 4700 < 260 ? ZU : WACH;
    kopf.forEach((z, y) => setz(z, 8, 0, y));
    let x = 10;
    for (const c of `${zwei(d.getHours())}:${zwei(d.getMinutes())}`) {
      if (c === ':') { setz(1, 1, x, 2); setz(1, 1, x, 4); x += 2; continue; }
      GROSS[c].forEach((z, y) => setz(z, 4, x, y));
      x += 5;
    }
    return b;
  }
  // an: 0 = dunkel bis 1 = volle Helligkeit
  function punkte(b, an, gross) {
    let o = '';
    for (let y = 0; y < 8; y++) for (let x = 0; x < 32; x++) {
      const p = Math.floor(b[y] / 2 ** (31 - x)) & 1;
      if (p && an) o += `<rect x="${x * 10 + 1}" y="${y * 10 + 1}" width="8" height="8" rx="2.500" fill="#ff5a2c" opacity="${an}"/>`;
      else if (gross) o += `<rect x="${x * 10 + 1}" y="${y * 10 + 1}" width="8" height="8" rx="2.500" fill="#2a1512"/>`;
    }
    return `<svg viewBox="-6 -6 332 92" aria-hidden="true"><rect x="-6" y="-6" width="332" height="92" rx="9" fill="#120909"/>${o}</svg>`;
  }

  const CSS = `.mu{--mk:var(--k,var(--flaeche));--ma:var(--a,var(--akzent));--mt:var(--t,var(--text));--ml:var(--l,var(--leise));--mr:var(--r,var(--linie));display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;align-items:start}
.mu *{box-sizing:border-box}.mu>div{background:var(--mk);border:1px solid var(--mr);border-radius:20px;padding:20px 24px}.mu .kopf{grid-column:1/-1;display:grid;grid-template-columns:minmax(0,520px) minmax(230px,1fr);gap:20px 32px;align-items:center}.mu .kopf>svg{width:100%;display:block}
.mu h2{font-size:21px;margin:0 0 4px}.mu h3{font-size:18px;margin:0 0 8px}.mu p{margin:0 0 10px}.mu .leise,.mu small{color:var(--ml);font-size:15px}.mu small{display:block;font-weight:400}.mu .gut{color:var(--gut)}.mu .rot{color:var(--rot,var(--schlecht))}
.mu .reihe{display:flex;flex-wrap:wrap;gap:10px;align-items:center;margin-top:12px}.mu button{all:unset;box-sizing:border-box;cursor:pointer;font-weight:650;border-radius:12px;padding:9px 16px;min-height:44px;display:inline-flex;align-items:center;background:color-mix(in srgb,var(--mt) 9%,transparent)}.mu button:hover{background:color-mix(in srgb,var(--ma) 18%,transparent)}.mu button[aria-pressed=true]{background:var(--ma);color:var(--auf,var(--akzent-text))}.mu :focus-visible{outline:3px solid var(--ma);outline-offset:2px}
.mu .zeile{display:flex;align-items:center;gap:14px;padding:9px 0;border-top:1px solid var(--mr);min-height:52px;font-weight:600;margin:0;cursor:pointer}.mu .zeile:first-of-type{border-top:0}.mu .zeile>span{flex:1;min-width:0}.mu .zeile>svg{width:112px;flex:none}.mu .zeile>svg{transition:opacity .15s}.mu .zeile:has(input:not(:checked))>svg{opacity:.35}
.mu input[type=checkbox]{appearance:none;width:52px;height:31px;min-height:0;border:0;border-radius:20px;background:var(--ml);position:relative;flex:none;cursor:pointer;margin:0;padding:0}.mu input[type=checkbox]:after{content:"";position:absolute;left:3px;top:3px;width:25px;height:25px;border-radius:50%;background:#fff;transition:left .15s}.mu input[type=checkbox]:checked{background:var(--ma)}.mu input[type=checkbox]:checked:after{left:24px}
.mu input[type=range]{width:100%;max-width:none;accent-color:var(--ma);min-height:44px;margin:0;padding:0;border:0;background:none}.mu select{font:inherit;color:inherit;min-height:44px;padding:8px 12px;border:1.500px solid var(--mr);border-radius:10px;background:transparent;width:auto}.mu option{background:var(--mk);color:var(--mt)}.mu b.wert{float:right;font-variant-numeric:tabular-nums}
@media(max-width:1100px){.mu{grid-template-columns:minmax(0,1fr)}}@media(max-width:760px){.mu>div{padding:16px}.mu .kopf{grid-template-columns:minmax(0,1fr);gap:14px}.mu .zeile>svg{width:88px}}@media(prefers-reduced-motion:reduce){.mu *,.mu *:after{transition:none!important}}`;

  return (el, tu) => {
    let uhren = [], nr = 0, eigen = null, fehler = '', gemalt = '';  // eigen: geändert, die Basis weiß es noch nicht
    const e = (t) => String(t).replace(/[&<>"]/g, (z) => `&#${z.charCodeAt()};`), stunden = (w) => Array.from({ length: 24 }, (_, i) => `<option value="${i}"${i === w ? ' selected' : ''}>${i} Uhr</option>`).join('');
    const ist = () => ({ ...uhren[nr], ...eigen });
    if (!document.getElementById('mu-css')) document.head.insertAdjacentHTML('beforeend', `<style id="mu-css">${CSS}</style>`);
    el.classList.add('mu');
    const dauer = (s) => (s < 90 ? 'gerade eben' : s < 5400 ? `vor ${Math.round(s / 60)} Minuten` : s < 172800 ? `vor ${Math.round(s / 3600)} Stunden` : `vor ${Math.round(s / 86400)} Tagen`);

    function bild() {
      const u = ist(), d = new Date(), n = nachts(u, d.getHours());
      return punkte(uhrzeit(d, n), !u.da ? 0 : n ? (u.nacht ? 0 : .3) : .6 + .4 * u.hell / 15, true);
    }
    function lage() {
      const u = ist();
      if (fehler) return `<span class="rot">${e(fehler)}</span>`;
      if (!u.da) return `<span class="rot">Nicht erreichbar.</span> ${u.vor < 0 ? 'Seit dem Neustart der Basis noch nicht gehört.' : `Zuletzt gehört ${dauer(u.vor)}.`}`;
      if (u.prozent >= 0) return `Neue Firmware ${e(u.neu)} kommt per Funk, ${e(u.prozent)} %. Danach startet die Uhr neu.`;
      return u.offen || eigen ? 'Ich gebe es an die Uhr weiter …' : '<span class="gut">Verbunden.</span> Alles übernommen.';
    }
    function male() {
      const u = ist();
      if (!u.id) { el.innerHTML = gemalt = ''; return; }
      const bau = [uhren.map((x) => x.id + x.name), u.id, u.fw, u.da].join();
      if (bau !== gemalt) {
        gemalt = bau;
        const kasten = (k, t, h, w) => `<label class="zeile"><span>${t}${h ? `<small>${h}</small>` : ''}</span>${w ?? ''}<input type="checkbox" role="switch" data-k="${k}"></label>`;
        el.innerHTML = `<div class="kopf"><svg></svg><div><h2>${e(u.name || 'Matrix-Uhr')}</h2><p data-lage role="status"></p><p class="leise">Sie hat sich von selbst mit dieser Basis gekoppelt. Firmware ${e(u.fw)}, Kennung ${e(u.id)}</p>
          <div class="reihe">${uhren.length > 1 ? uhren.map((x, i) => `<button data-uhr="${i}" aria-pressed="${i === nr}">${e(x.name || x.id)}</button>`).join('') : ''}${u.da ? '<button data-tu="finden">Uhr blinken lassen</button>' : '<button data-tu="weg">Entfernen</button>'}</div></div></div>
          <div><h3>Im Wechsel mit der Uhrzeit</h3>${ZEIGT.map(([bit, t, h, b]) => kasten('z' + bit, t, h, punkte(b, 1))).join('')}${kannSpass(u) ? kasten('spass', 'Überraschungen', 'Ab und zu passiert etwas, wann, weiß niemand', punkte(SPASS, 1)) : ''}</div>
          <div><h3>Helligkeit</h3><label for="mu-hell">Am Tag <b class="wert" data-hell></b></label><input type="range" id="mu-hell" min="0" max="15" step="1">
          <h3 style="margin-top:18px">In der Nacht</h3><p class="leise">Dann zeigt sie nur die Uhrzeit, und der Kopf schläft.</p><div class="reihe"><button data-nacht="0">Gedimmt</button><button data-nacht="1">Ganz aus</button></div>
          <div class="reihe"><label>von <select data-k="von"></select></label><label>bis <select data-k="bis"></select></label></div>
          <div style="margin-top:14px">${kasten('gedreht', 'Bild auf den Kopf stellen', 'Falls die Uhr andersherum steht')}</div></div>`;
      }
      const q = (s) => el.querySelector(s);
      q('.kopf>svg').outerHTML = bild();
      const l = lage();
      if (q('[data-lage]').innerHTML !== l) q('[data-lage]').innerHTML = l;
      for (const [bit] of ZEIGT) q(`[data-k=z${bit}]`).checked = !!(u.zeigt & 1 << bit);
      q('[data-k=gedreht]').checked = !!u.gedreht;
      if (q('[data-k=spass]')) q('[data-k=spass]').checked = !!u.spass;
      if (document.activeElement !== q('#mu-hell')) q('#mu-hell').value = u.hell;
      q('[data-hell]').textContent = `${u.hell + 1} von 16`;
      for (const k of ['von', 'bis']) { const s = q(`select[data-k=${k}]`); if (document.activeElement !== s && s.dataset.w !== String(u[k])) s.innerHTML = stunden(u[k]), s.dataset.w = u[k]; }
      el.querySelectorAll('[data-nacht]').forEach((b) => b.setAttribute('aria-pressed', String(+b.dataset.nacht === u.nacht)));
    }
    async function aendern(x) {
      eigen = { ...eigen, ...x }, fehler = '';
      male();
      const u = ist(), id = u.id, meins = eigen;
      const f = await tu('setze', { id, hell: u.hell, nacht: u.nacht, von: u.von, bis: u.bis, zeigt: u.zeigt, gedreht: u.gedreht ? 1 : 0, spass: u.spass === false ? 0 : 1 });
      if (eigen !== meins) return;  // inzwischen kam die nächste Änderung
      if (!f) Object.assign(uhren[nr], eigen, { offen: true });
      eigen = null, fehler = f || '';
      male();
    }
    el.addEventListener('input', (v) => { if (v.target.id === 'mu-hell') eigen = { ...eigen, hell: +v.target.value }, male(); });
    el.addEventListener('change', (v) => {
      const t = v.target, k = t.dataset.k, u = ist();
      if (t.id === 'mu-hell') aendern({ hell: +t.value });
      else if (k === 'gedreht' || k === 'spass') aendern({ [k]: t.checked });
      else if (k === 'von' || k === 'bis') t.dataset.w = t.value, aendern({ [k]: +t.value });
      else if (k) aendern({ zeigt: u.zeigt & ~(1 << k.slice(1)) | (t.checked ? 1 << k.slice(1) : 0) });
    });
    el.addEventListener('click', async (v) => {
      const b = v.target.closest('button');
      if (!b) return;
      if (b.dataset.nacht) aendern({ nacht: +b.dataset.nacht });
      else if (b.dataset.uhr) nr = +b.dataset.uhr, eigen = null, fehler = '', male();
      else { b.disabled = true; fehler = await tu(b.dataset.tu, { id: ist().id }) || ''; b.disabled = false; male(); }
    });
    setInterval(() => { const s = el.querySelector('.kopf>svg'); if (s && el.offsetParent && !document.hidden) s.outerHTML = bild(); }, 250);
    return { zeige(l) { const id = uhren[nr]?.id; uhren = l.map((u) => ({ ...u })); nr = Math.max(0, uhren.findIndex((u) => u.id === id)); male(); } };
  };
})();
