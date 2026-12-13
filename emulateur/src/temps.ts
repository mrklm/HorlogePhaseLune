// Heure, date et phase de la lune : fonctions de 02_time_calendar_misc.ino, telles quelles.
// Une « heure locale » est représentée comme dans le script (DateTime naïf) : des millisecondes
// dont les champs se lisent avec getUTC*().

export const HEURE_MS = 3_600_000;
export const JOUR_MS = 86_400_000;

export const PHASES = [
  'Nouvelle Lune', 'Premier Croissant', 'Premier Quartier', 'Gibbeuse Croissante',
  'Pleine Lune', 'Gibbeuse Decroissante', 'Dernier Quartier', 'Dernier Croissant',
];

// Division entière du C (troncature vers zéro)
const idiv = (a: number, b: number): number => Math.trunc(a / b);

// Heure d'été France (règle du script)
export function isHeureEte(jour: number, mois: number, annee: number): boolean {
  if (mois < 3 || mois > 10) return false;
  if (mois > 3 && mois < 10) return true;
  if (mois === 3) return jour >= 31 - ((5 + idiv(annee * 5, 4)) % 7);
  return jour < 31 - ((2 + idiv(annee * 5, 4)) % 7);
}

// nowLocal() : RTC en UTC + 1 h (hiver) ou + 2 h (été)
export function versLocal(utcMs: number): number {
  const u = new Date(utcMs);
  const off = isHeureEte(u.getUTCDate(), u.getUTCMonth() + 1, u.getUTCFullYear()) ? 2 : 1;
  return utcMs + off * HEURE_MS;
}

export function calculerPhaseLunePrecise(d: number, m: number, y: number, h: number, min: number, s: number): number {
  const offset = isHeureEte(d, m, y) ? 2 : 1;
  const heureLocale = h + min / 60 + s / 3600 + offset;
  if (m < 3) { y--; m += 12; }
  m++;
  let jd = 365.25 * y + 30.6 * m + d - 694039.09 + heureLocale / 24;
  jd /= 29.5305882;
  let phase = jd - Math.floor(jd);
  if (phase < 0) phase += 1;
  return Math.trunc(phase * 8 + 0.5) % 8;
}

export function phaseDepuisUtc(utcMs: number): number {
  const u = new Date(utcMs);
  return calculerPhaseLunePrecise(u.getUTCDate(), u.getUTCMonth() + 1, u.getUTCFullYear(),
    u.getUTCHours(), u.getUTCMinutes(), u.getUTCSeconds());
}

// Champs d'une heure locale naïve
export function champs(localMs: number) {
  const d = new Date(localMs);
  return {
    annee: d.getUTCFullYear(), mois: d.getUTCMonth() + 1, jour: d.getUTCDate(),
    heure: d.getUTCHours(), minute: d.getUTCMinutes(), seconde: d.getUTCSeconds(),
  };
}

// Minuit (local naïf) du jour contenant localMs
export const minuit = (localMs: number): number => Math.floor(localMs / JOUR_MS) * JOUR_MS;

// ---------------------------------------------------------------------------
// Horloge de l'émulateur : horloge système, décalable par ?t=AAAA-MM-JJTHH:MM (tests)
// ---------------------------------------------------------------------------
let decalageMs = 0;

export function fixerHeureDepart(iso: string | null): void {
  if (!iso) return;
  const t = Date.parse(iso);
  if (!Number.isNaN(t)) decalageMs = t - Date.now();
}

export const maintenantUtc = (): number => Date.now() + decalageMs;
