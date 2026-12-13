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

// Échantillons enregistrés toutes les 15 minutes, dans [debut, fin[
function* echantillons(debut: number, fin: number) {
  for (let t = Math.ceil(debut / ECHANTILLON_MS) * ECHANTILLON_MS; t < fin; t += ECHANTILLON_MS) {
    const m = lireCapteur(t);
    yield { t, temp: m.temp, hum: m.hum };
  }
}

export function moyenne(debut: number, fin: number): { t: number; h: number } | null {
  let st = 0, sh = 0, n = 0;
  for (const e of echantillons(debut, fin)) { st += e.temp; sh += e.hum; n++; }
  return n ? { t: st / n, h: sh / n } : null;
}

// tempDailyAvg / humDailyAvg : les 10 derniers jours complets (index 9 = hier)
export function historique10Jours(localMs: number): { t: number[]; h: number[] } {
  const t: number[] = [], h: number[] = [];
  const auj = minuit(localMs);
  for (let i = 0; i < 10; i++) {
    const d = auj - (10 - i) * JOUR_MS;
    const m = moyenne(d, d + JOUR_MS)!;
    t.push(m.t); h.push(m.h);
  }
  return { t, h };
}

// buildBinnedMeansFromSD : 10 paquets de spanDays jours, se terminant maintenant
export function paquets(localMs: number, spanDays: number, base: { t: number[]; h: number[] }): { t: number[]; h: number[] } {
  const debut = localMs - spanDays * 10 * JOUR_MS;
  const sT = new Array(10).fill(0), sH = new Array(10).fill(0), n = new Array(10).fill(0);
  for (const e of echantillons(debut, localMs)) {
    const joursAvant = Math.floor((localMs - e.t) / JOUR_MS);
    const idx = 9 - Math.floor(joursAvant / spanDays);
    if (idx >= 0 && idx < 10) { sT[idx] += e.temp; sH[idx] += e.hum; n[idx]++; }
  }
  return {
    t: base.t.map((v, i) => (n[i] ? sT[i] / n[i] : v)),
    h: base.h.map((v, i) => (n[i] ? sH[i] / n[i] : v)),
  };
}

// tryDelta24h7jCalcIfNeeded : moyenne des dernières 24 h moins celle des 7 jours d'avant, arrêtées à 9 h
export function delta24h7j(localMs: number): number | null {
  let fin = minuit(localMs) + 9 * 3_600_000;
  if (localMs < fin) fin -= JOUR_MS;
  const m24 = moyenne(fin - JOUR_MS, fin);
  const m7 = moyenne(fin - 8 * JOUR_MS, fin - JOUR_MS);
  return m24 && m7 ? m24.t - m7.t : null;
}
