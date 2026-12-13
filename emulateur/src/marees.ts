// Marées : 08_tides_sd_parse.ino. Les heures du fichier sont locales (heure naïve, lue en UTC).

export interface Maree {
  t: number;          // heure locale naïve (ms)
  type: 'H' | 'L';
  hauteur: number;    // m
  coef: number;       // 0 si absent (basses mers)
}

// Localités et position de leur point sur la carte LOCAL (TIDE_LOC_X / TIDE_LOC_Y)
export const LOCALITES = [
  { nom: 'Saint Cast', code: 'SC', x: 57, y: 170 },
  { nom: 'Saint Malo', code: 'SM', x: 117, y: 160 },
  { nom: 'Cancale', code: 'CA', x: 157, y: 146 },
  { nom: 'Granville', code: 'GR', x: 227, y: 76 },
];
export const LOCALITE_DEFAUT = 2;

// parseTideLine : AAAA-MM-JJ;HH:MM;H|L;hauteur_m;coef
export function parseTideLine(ligne: string): Maree | null {
  ligne = ligne.replace(/\r$/, '');
  if (!ligne || ligne[0] === '#') return null;
  const [date, heure, type, hauteur, coef] = ligne.split(';');
  if (!date || !heure || !type || !hauteur) return null;
  const d = /^(\d+)-(\d+)-(\d+)$/.exec(date.trim());
  const h = /^(\d+):(\d+)$/.exec(heure.trim());
  if (!d || !h) return null;
  const ty = type.trim()[0];
  if (ty !== 'H' && ty !== 'L') return null;
  return {
    t: Date.UTC(+d[1], +d[2] - 1, +d[3], +h[1], +h[2]),
    type: ty,
    hauteur: parseFloat(hauteur) || 0,
    coef: coef ? parseInt(coef, 10) || 0 : 0,
  };
}

// Plusieurs fichiers (CA26, CA27…) : fusion, tri chronologique, doublons retirés
export function parseFichiers(textes: string[]): Maree[] {
  const tout: Maree[] = [];
  for (const txt of textes) for (const l of txt.split('\n')) {
    const e = parseTideLine(l);
    if (e) tout.push(e);
  }
  tout.sort((a, b) => a.t - b.t);
  return tout.filter((e, i) => i === 0 || e.t !== tout[i - 1].t);
}

const MINUTE = 60_000;

// getPrevNextTideFromSD : suivante = premier événement ≥ maintenant (à la minute), précédente = celui d'avant
export function indexSuivante(ev: Maree[], localMs: number): number {
  const cle = Math.floor(localMs / MINUTE) * MINUTE;
  let lo = 0, hi = ev.length;
  while (lo < hi) { const m = (lo + hi) >> 1; if (ev[m].t >= cle) hi = m; else lo = m + 1; }
  return lo;   // ev.length si aucune
}

export function precedenteSuivante(ev: Maree[], localMs: number): { prev: Maree | null; next: Maree | null } {
  const i = indexSuivante(ev, localMs);
  return { prev: i > 0 ? ev[i - 1] : null, next: i < ev.length ? ev[i] : null };
}

// getTideEventFromClosestWithOffset : événement le plus proche de maintenant, décalé de n événements
export function evenementDecale(ev: Maree[], localMs: number, decalage: number): Maree | null {
  const i = indexSuivante(ev, localMs);
  const p = i - 1, n = i;
  let proche: number;
  if (p < 0 && n >= ev.length) return null;
  if (p < 0) proche = n;
  else if (n >= ev.length) proche = p;
  else proche = (localMs - ev[p].t <= ev[n].t - localMs) ? p : n;
  const j = proche + decalage;
  return j >= 0 && j < ev.length ? ev[j] : null;
}

// loadTideEventsAround : événements de [centre - avant - 8 h, centre + après + 8 h]
export function evenementsAutour(ev: Maree[], centre: number, hAvant: number, hApres: number): Maree[] {
  const debut = centre - (hAvant + 8) * 3_600_000, fin = centre + (hApres + 8) * 3_600_000;
  return ev.filter((e) => e.t >= debut && e.t <= fin).slice(0, 32);
}

// tideHeightInterpolated : demi-cosinus entre deux événements
export function hauteurInterpolee(t: number, t0: number, h0: number, t1: number, h1: number): number {
  if (t1 <= t0) return h0;
  let frac = (t - t0) / (t1 - t0);
  if (frac < 0) frac = 0;
  if (frac > 1) frac = 1;
  return (h0 + h1) * 0.5 + (h0 - h1) * 0.5 * Math.cos(Math.PI * frac);
}
