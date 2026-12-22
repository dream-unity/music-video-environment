// Build only the small loading effect into the online player.
// Run inside the assembled studio, before testing a new release.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const file = path.resolve(__dirname, '../../player.js');
const player = fs.readFileSync(file, 'utf8');
const compact = name => fs.readFileSync(path.join(__dirname, name + '.css'), 'utf8')
  .replace(/\/\*[\s\S]*?\*\//g, '')
  .replace(/\s+/g,' ')
  .replace(/\s*([{},;])\s*/g,'$1')
  .trim();
// Assemble in the disposable workspace after all three pins have resolved.
const overlay = ['inlet','flock','pulse'].map(compact).join('');
if (Buffer.byteLength(overlay) > 4096) throw Error('Recovery layers exceed 4 KiB');
const css = compact('standby') + overlay;
if (!css || /[\\`]|\$\{|url\s*\(|@import|<\/style/i.test(css)) {
  throw Error('The standby effect must be self-contained CSS safe for a template literal');
}
const slot = /\/\* standby:generated \*\/[\s\S]*?\/\* standby:end \*\//g;
if (player.match(slot)?.length !== 1) throw Error('Expected one standby slot');
const updated = player.replace(slot, () => '/* standby:generated */\n'+css+'\n/* standby:end */');
if (process.argv.includes('--check')) {
  if (updated !== player) throw Error('Rebuild the standby effect from the pinned Environment source');
} else {
  fs.writeFileSync(file, updated);
}
