// Mesures de l'ESP32 de l'horloge. La page doit être servie par l'ESP32 (http://horloge.local) :
// elle lit alors mesures.json et historique.json à la même adresse.

import { versLocal } from './temps';
import type { FnMoyenne } from './capteur';

const PERIME_S = 5 * 60;   // au-delà, la mesure est considérée comme perdue

interface Heure { t: number; temp: number; hum: number }   // t : début de l'heure, local naïf (ms)

export const esp = {
  joignable: false,
  temp: null as number | null,
  hum: null as number | null,
  ageS: Infinity,          // âge de la dernière mesure reçue par l'ESP32, en secondes
  heures: [] as Heure[],   // moyennes horaires, triées
  version: 0,              // incrémenté à chaque nouvel historique
};

// { "temp": 21.3, "hum": 54, "age": 12 }  (temp et hum à null si l'ESP32 n'a rien reçu)
export async function lireMesures(): Promise<boolean> {
  try {
    const r = await fetch('mesures.json', { cache: 'no-store' });
    if (!r.ok) throw new Error(String(r.status));
    const j = await r.json();
    esp.joignable = true;
    esp.ageS = typeof j.age === 'number' ? j.age : Infinity;
    const frais = esp.ageS <= PERIME_S;
    esp.temp = frais && typeof j.temp === 'number' ? j.temp : null;
    esp.hum = frais && typeof j.hum === 'number' ? Math.round(j.hum) : null;
  } catch {
    esp.joignable = false;
    esp.temp = esp.hum = null;
  }
  return esp.joignable;
}

// { "heures": [[heureUnix, temp×10, hum], ...] }  (heureUnix = secondes UTC / 3600)
export async function lireHistorique(): Promise<void> {
  try {
    const r = await fetch('historique.json', { cache: 'no-store' });
    if (!r.ok) return;
    const j = await r.json();
    const heures: Heure[] = [];
    for (const [h, t10, hum] of j.heures ?? []) {
      if (typeof h === 'number' && typeof t10 === 'number' && typeof hum === 'number') {
        heures.push({ t: versLocal(h * 3_600_000), temp: t10 / 10, hum });
      }
    }
    heures.sort((a, b) => a.t - b.t);
    esp.heures = heures;
    esp.version++;
  } catch { /* on garde l'historique précédent */ }
}

// Moyenne des heures dont le début est dans [debut, fin[
export const moyenneEsp: FnMoyenne = (debut, fin) => {
  const H = esp.heures;
  let lo = 0, hi = H.length;
  while (lo < hi) { const m = (lo + hi) >> 1; if (H[m].t >= debut) hi = m; else lo = m + 1; }
  let st = 0, sh = 0, n = 0;
  for (let i = lo; i < H.length && H[i].t < fin; i++) { st += H[i].temp; sh += H[i].hum; n++; }
  return n ? { t: st / n, h: sh / n } : null;
};
