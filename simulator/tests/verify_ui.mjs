import fs from 'node:fs';
import vm from 'node:vm';

// The original workspace checker, with paths adapted to this repository layout.
const file = new URL('../ui/smart-lamp-simulator.html', import.meta.url);
const launcher = new URL('../open_ui.cmd', import.meta.url);
if (!fs.existsSync(file)) throw new Error('simulator HTML does not exist');
if (!fs.existsSync(launcher)) throw new Error('simulator launcher does not exist');
const html = fs.readFileSync(file, 'utf8');

for (const marker of [
  'id="lamp"', 'id="lux"', 'id="presence"', 'id="modeAuto"',
  'id="manualBrightness"', 'id="bhFault"', 'id="radarFault"',
  'id="advance120"', 'id="triggerAlarm"', 'id="eventLog"',
]) {
  if (!html.includes(marker)) throw new Error(`missing UI marker: ${marker}`);
}
const scripts = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(match => match[1]);
if (scripts.length !== 1) throw new Error('expected exactly one inline script');
new vm.Script(scripts[0], { filename: 'smart-lamp-simulator.inline.js' });
if (/(?:src|href)=["']https?:\/\//i.test(html)) {
  throw new Error('simulator must remain fully offline');
}
console.log('Visual simulator static checks passed.');
