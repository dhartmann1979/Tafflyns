// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Alle Skripte einer Seite teilen sich ihre Namen. Hängt sie aneinander und sucht Schreibfehler und doppelte Namen: node seiten.js
const fs = require('fs'), vm = require('vm'), D = __dirname + '/';
let schlecht = 0;
for (const f of fs.readdirSync(D).filter(f => f.endsWith('.html'))) {
  let t = '';
  for (const m of fs.readFileSync(D + f, 'utf8').matchAll(/<script(?: src="\/([^"]+)")?>([^]*?)<\/script>/g)) t += (m[1] ? fs.existsSync(D + m[1]) ? fs.readFileSync(D + m[1], 'utf8') : '' : m[2]) + '\n;';
  try { new vm.Script(t, {filename: f}) } catch (e) { schlecht++, console.error(f + ': ' + e.message) }
}
process.exitCode = schlecht ? 1 : 0;
