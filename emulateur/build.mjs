// Build de l'émulateur : un seul fichier dist/index.html autonome (fonctionne en file:// et sur GitHub Pages).
//   node build.mjs           build
//   node build.mjs --watch   rebuild à chaque modification
//   node build.mjs --test    tests (marées, phase de lune, heure d'été)

import { readFileSync, writeFileSync, readdirSync, mkdirSync, existsSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { execFileSync } from 'node:child_process';
import { gzipSync } from 'node:zlib';
import * as esbuild from 'esbuild';

const ici = dirname(fileURLToPath(import.meta.url));
const DONNEES = join(ici, '..', 'donnees');
const GEN = join(ici, 'src', 'generated');
const DIST = join(ici, 'dist');
const ESP32 = join(ici, '..', 'esp32', 'HorlogeLuneWifi');
const args = process.argv.slice(2);

// --- 1. Module généré : marées (DONNEES/XXAA.TXT), images des phases (DONNEES/phases/P1..P8.jpg)
//        et carte des localités (DONNEES/LOCAL.jpg)
function genererDonnees() {
  const marees = {};
  for (const f of readdirSync(DONNEES).sort()) {
    const m = /^([A-Z]{2})\d{2}\.TXT$/i.exec(f);
    if (!m) continue;
    const code = m[1].toUpperCase();
    (marees[code] ??= []).push(readFileSync(join(DONNEES, f), 'utf8'));
  }
  const lunes = [];
  for (let i = 1; i <= 8; i++) {
    const b64 = readFileSync(join(DONNEES, 'phases', `P${i}.jpg`)).toString('base64');
    lunes.push(`data:image/jpeg;base64,${b64}`);
  }
  const carte = `data:image/jpeg;base64,${readFileSync(join(DONNEES, 'LOCAL.jpg')).toString('base64')}`;
  mkdirSync(GEN, { recursive: true });
  writeFileSync(join(GEN, 'donnees.ts'),
    '// Fichier généré par build.mjs : ne pas modifier.\n' +
    `export const MAREES: Record<string, string[]> = ${JSON.stringify(marees)};\n` +
    `export const LUNES: string[] = ${JSON.stringify(lunes)};\n` +
    `export const CARTE: string = ${JSON.stringify(carte)};\n`);
  console.log(`Données : marées ${Object.entries(marees).map(([k, v]) => `${k}×${v.length}`).join(', ') || 'aucune'}, 8 phases`);
}

// --- 2. Bundle + injection dans le gabarit HTML
const ecrireHtml = {
  name: 'html',
  setup(build) {
    build.onEnd((res) => {
      if (res.errors.length) return;
      const js = res.outputFiles.find((f) => f.path.endsWith('.js')).text;
      const gabarit = readFileSync(join(ici, 'src', 'index.html'), 'utf8');
      const version = JSON.parse(readFileSync(join(ici, 'package.json'), 'utf8')).version;
      const html = gabarit.replace('<!--VERSION-->', version).replace('<!--SCRIPT-->', () => `<script>\n${js.replace(/<\/script/gi, '<\\/script')}</script>`);
      mkdirSync(DIST, { recursive: true });
      writeFileSync(join(DIST, 'index.html'), html);
      console.log(`dist/index.html : ${(html.length / 1024).toFixed(0)} Ko`);
      ecrirePageEsp32(html);
    });
  },
};

// --- 3. Page compressée pour l'ESP32 (esp32/HorlogeLuneWifi/page.h)
function ecrirePageEsp32(html) {
  if (!existsSync(ESP32)) return;
  const gz = gzipSync(Buffer.from(html, 'utf8'), { level: 9 });
  const lignes = [];
  for (let i = 0; i < gz.length; i += 24) lignes.push('  ' + [...gz.subarray(i, i + 24)].map((b) => `0x${b.toString(16).padStart(2, '0')}`).join(','));
  writeFileSync(join(ESP32, 'page.h'),
    '// Fichier généré par emulateur/build.mjs (npm run build) : ne pas modifier.\n' +
    '// Page de l\'émulateur, compressée en gzip.\n#pragma once\n#include <Arduino.h>\n' +
    `const size_t PAGE_GZ_LEN = ${gz.length};\nconst uint8_t PAGE_GZ[] PROGMEM = {\n${lignes.join(',\n')}\n};\n`);
  console.log(`esp32/HorlogeLuneWifi/page.h : ${(gz.length / 1024).toFixed(0)} Ko compressés`);
}

genererDonnees();

if (args.includes('--test')) {
  const out = join(ici, 'node_modules', '.cache', 'tests.mjs');
  await esbuild.build({ entryPoints: [join(ici, 'tests', 'tests.ts')], bundle: true, platform: 'node', format: 'esm', outfile: out, logLevel: 'warning' });
  execFileSync(process.execPath, [out], { stdio: 'inherit' });
} else {
  const options = {
    entryPoints: [join(ici, 'src', 'main.ts')],
    bundle: true, minify: true, format: 'iife', target: 'es2020',
    outfile: join(DIST, 'app.js'), write: false, plugins: [ecrireHtml], logLevel: 'warning',
  };
  if (args.includes('--watch')) {
    const c = await esbuild.context(options);
    await c.watch();
    console.log('Surveillance des modifications… (Ctrl+C pour arrêter)');
  } else {
    await esbuild.build(options);
  }
}

if (!existsSync(join(DONNEES, 'phases'))) console.warn('Attention : dossier donnees/phases introuvable');
