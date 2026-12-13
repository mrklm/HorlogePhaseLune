// Capteur DHT22 simulé : température et humidité d'une pièce de maison, déterministes en fonction
// de l'heure locale. Le même modèle fournit la mesure instantanée, les échantillons de 15 min
// (fichiers AAMMJJ.TXT de la carte SD) et les moyennes journalières (EEPROM).

import { JOUR_MS, minuit } from './temps';

const ECHANTILLON_MS = 15 * 60_000;

// Bruit pseudo-aléatoire lissé (valeurs aux nœuds, interpolation cosinus), entre -1 et 1
function hash(n: number): number {
  const v = Math.sin(n * 127.1 + 311.7) * 43758.5453;
  return (v - Math.floor(v)) * 2 - 1;
}
function bruit(x: number, graine: number): number {
  const i = Math.floor(x), f = x - i;
  const a = hash(i + graine * 1013), b = hash(i + 1 + graine * 1013);
  const k = (1 - Math.cos(Math.PI * f)) / 2;
  return a + (b - a) * k;
}
const bosse = (h: number, centre: number, largeur: number) => Math.exp(-(((h - centre) / largeur) ** 2));

function modele(localMs: number): { t: number; h: number } {
  const jours = localMs / JOUR_MS;
  const heure = ((localMs % JOUR_MS) + JOUR_MS) % JOUR_MS / 3_600_000;
  // saison : plus froid fin janvier, plus chaud fin juillet
  const saison = -Math.cos((2 * Math.PI * (jours - 25)) / 365.25);           // -1 hiver, +1 été
  // cycle du jour (minimum vers 6 h, maximum en fin d'après-midi) et cuisine (midi et soir)
  const jour = Math.cos((2 * Math.PI * (heure - 17)) / 24);
  const cuisine = bosse(heure, 12.5, 0.8) + 1.3 * bosse(heure, 19.5, 0.9);
  const meteo = 1.6 * bruit(jours / 3.5, 1) + 0.6 * bruit(jours / 1.1, 2);
  const fin = 0.15 * bruit(localMs / 1_200_000, 3);

  const t = 21 + 2.4 * saison + 1.1 * jour + 0.7 * cuisine + meteo + fin;
  const h = 54 + 6 * saison - 3 * jour + 6 * cuisine + 7 * bruit(jours / 2.5, 4) + 2 * bruit(localMs / 1_800_000, 5);
  return { t, h: Math.min(95, Math.max(20, h)) };
}

// Lecture « DHT22 » : 0,1 °C et 1 % de résolution
export function lireCapteur(localMs: number): { temp: number; hum: number } {
  const m = modele(localMs);
  return { temp: Math.round(m.t * 10) / 10, hum: Math.round(m.h) };
}

// Une source d'historique : moyenne température / humidité sur [debut, fin[ (heures locales naïves)
export type Moyenne = { t: number; h: number };
export type FnMoyenne = (debut: number, fin: number) => Moyenne | null;

// Données fictives : échantillons de 15 minutes du modèle (fichiers AAMMJJ.TXT de la carte SD)
export const moyenneFictive: FnMoyenne = (debut, fin) => {
  let st = 0, sh = 0, n = 0;
  for (let t = Math.ceil(debut / ECHANTILLON_MS) * ECHANTILLON_MS; t < fin; t += ECHANTILLON_MS) {
    const m = lireCapteur(t);
    st += m.temp; sh += m.hum; n++;
  }
  return n ? { t: st / n, h: sh / n } : null;
};

// 10 moyennes, du plus ancien (index 0) au plus récent (index 9). Une période sans mesure prend la valeur
// de la plus proche qui en a ; sans aucune mesure, la valeur de repli (comme l'EEPROM vierge du Mega).
function dixMoyennes(bornes: [number, number][], moy: FnMoyenne, repli: Moyenne | null): { t: number[]; h: number[] } | null {
  const m = bornes.map(([a, b]) => moy(a, b));
  if (m.every((x) => x === null)) {
    if (!repli) return null;
    return { t: m.map(() => repli.t), h: m.map(() => repli.h) };
  }
  const plein = m.map((x, i) => {
    if (x) return x;
    for (let d = 1; d < 10; d++) { const v = m[i + d] ?? m[i - d]; if (v) return v; }
    return repli!;
  });
  return { t: plein.map((x) => x.t), h: plein.map((x) => x.h) };
}

// tempDailyAvg / humDailyAvg : les 10 derniers jours complets (index 9 = hier)
export function historique10Jours(localMs: number, moy: FnMoyenne, repli: Moyenne | null = null) {
  const auj = minuit(localMs);
  return dixMoyennes(Array.from({ length: 10 }, (_, i) => {
    const d = auj - (10 - i) * JOUR_MS;
    return [d, d + JOUR_MS] as [number, number];
  }), moy, repli);
}

// buildBinnedMeansFromSD : 10 paquets de spanDays jours, se terminant maintenant
export function paquets(localMs: number, spanDays: number, moy: FnMoyenne, repli: Moyenne | null = null) {
  const L = spanDays * JOUR_MS;
  return dixMoyennes(Array.from({ length: 10 }, (_, i) => [localMs - (10 - i) * L, localMs - (9 - i) * L] as [number, number]), moy, repli);
}

// tryDelta24h7jCalcIfNeeded : moyenne des dernières 24 h moins celle des 7 jours d'avant, arrêtées à 9 h
export function delta24h7j(localMs: number, moy: FnMoyenne): number | null {
  let fin = minuit(localMs) + 9 * 3_600_000;
  if (localMs < fin) fin -= JOUR_MS;
  const m24 = moy(fin - JOUR_MS, fin);
  const m7 = moy(fin - 8 * JOUR_MS, fin - JOUR_MS);
  return m24 && m7 ? m24.t - m7.t : null;
}
