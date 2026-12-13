// Émulateur de l'horloge phase de lune : boucle principale, navigation et entrées.

import { Glcd, SCREEN_W, SCREEN_H } from './glcd';
import { maintenantUtc, versLocal, phaseDepuisUtc, fixerHeureDepart } from './temps';
import { LOCALITES, LOCALITE_DEFAUT, parseFichiers, precedenteSuivante } from './marees';
import { lireCapteur } from './capteur';
import { Etat, ecranGeneral, ecranCourbes, ecranMarees, ecranLune, ecranTemperature, ZOOM_SPAN } from './ecrans';
import { MAREES, LUNES } from './generated/donnees';

// Écrans, dans l'ordre du bouton Menu (06_navigation_screens.ino)
enum Ecran { General, Courbes, Marees, Lune, Temperature }
const NB_ECRANS = 5;

// Rafraîchissements (ms) quand l'écran reste affiché
const RAFRAICHIR: Record<Ecran, number> = {
  [Ecran.General]: 10_000,          // zone temp / hum toutes les 10 s, tout l'écran chaque minute
  [Ecran.Courbes]: 15 * 60_000,
  [Ecran.Marees]: 10 * 60_000,
  [Ecran.Lune]: 60 * 60_000,
  [Ecran.Temperature]: 30_000,
};
const ANTI_REBOND_MS = 160;

const params = new URLSearchParams(location.search);
fixerHeureDepart(params.get('t'));

// --------------------------------------------------------------------------
// Canvas net : échelle entière en pixels physiques
// --------------------------------------------------------------------------
const canvas = document.getElementById('ecran') as HTMLCanvasElement;
const ctx = canvas.getContext('2d', { alpha: false })!;
const glcd = new Glcd(ctx);

function dimensionner(): void {
  const dpr = window.devicePixelRatio || 1;
  const echelle = Math.max(1, Math.floor(Math.min((innerWidth * dpr) / SCREEN_W, (innerHeight * dpr) / SCREEN_H)));
  canvas.width = SCREEN_W * echelle;
  canvas.height = SCREEN_H * echelle;
  canvas.style.width = `${canvas.width / dpr}px`;
  canvas.style.height = `${canvas.height / dpr}px`;
  ctx.setTransform(echelle, 0, 0, echelle, 0, 0);
  ctx.imageSmoothingEnabled = false;
  dessiner();
}

// --------------------------------------------------------------------------
// Données intégrées au build
// --------------------------------------------------------------------------
const lunes: (HTMLImageElement | null)[] = LUNES.map((src) => {
  const img = new Image();
  img.onload = () => dessiner();
  img.src = src;
  return img;
});
const imagePrete = (i: HTMLImageElement | null) => (i && i.complete && i.naturalWidth ? i : null);

const mareesParLocalite = LOCALITES.map((l) => parseFichiers(MAREES[l.code] ?? []));

// --------------------------------------------------------------------------
// État de l'horloge
// --------------------------------------------------------------------------
let ecran: Ecran = Number(params.get('ecran')) % NB_ECRANS || Ecran.General;
let zoomCourbes = 0;
let decalageMarees = 0;
const localite = LOCALITE_DEFAUT;
let dernierDessin = 0;
let derniereMinute = -1;
let dernierT10 = NaN;

function etat(): Etat {
  const utc = maintenantUtc();
  const local = versLocal(utc);
  const marees = mareesParLocalite[localite];
  const { prev, next } = precedenteSuivante(marees, local);
  const { temp, hum } = lireCapteur(local);
  return {
    utc, local, phase: phaseDepuisUtc(utc), temp, hum, marees, prev, next, localite,
    zoomCourbes, decalageMarees, lunes: lunes.map(imagePrete),
  };
}

function dessiner(): void {
  const e = etat();
  switch (ecran) {
    case Ecran.General: ecranGeneral(glcd, e); break;
    case Ecran.Courbes: ecranCourbes(glcd, e); break;
    case Ecran.Marees: ecranMarees(glcd, e); break;
    case Ecran.Lune: ecranLune(glcd, e); break;
    case Ecran.Temperature: ecranTemperature(glcd, e); dernierT10 = Math.round(e.temp * 10); break;
  }
  dernierDessin = performance.now();
  derniereMinute = Math.floor(e.local / 60_000);
}

function tic(): void {
  const maintenant = performance.now();
  const minute = Math.floor(versLocal(maintenantUtc()) / 60_000);
  const ecoule = maintenant - dernierDessin;
  let redessiner = ecoule >= RAFRAICHIR[ecran];
  if (ecran === Ecran.General && minute !== derniereMinute) redessiner = true;
  if (ecran === Ecran.Temperature && redessiner) {
    // ne redessine que si la valeur affichée (au dixième) change
    redessiner = Math.round(lireCapteur(versLocal(maintenantUtc())).temp * 10) !== dernierT10;
    if (!redessiner) dernierDessin = maintenant;
  }
  if (redessiner) dessiner();
}

// --------------------------------------------------------------------------
// Boutons : Menu (écran suivant), + et −
// --------------------------------------------------------------------------
type Bouton = 'menu' | 'plus' | 'moins';
let dernierAppui = 0;

function appui(b: Bouton): void {
  const t = performance.now();
  if (t - dernierAppui <= ANTI_REBOND_MS) return;
  dernierAppui = t;

  if (b === 'menu') {
    ecran = (ecran + 1) % NB_ECRANS;
    if (ecran === Ecran.Courbes) zoomCourbes = 0;    // retour sur « 10 jours » à chaque entrée
    if (ecran === Ecran.Marees) decalageMarees = 0;  // retour sur « maintenant »
  } else if (ecran === Ecran.Courbes) {
    // − dézoome, + rezoome
    zoomCourbes = Math.min(ZOOM_SPAN.length - 1, Math.max(0, zoomCourbes + (b === 'moins' ? 1 : -1)));
  } else if (ecran === Ecran.Marees) {
    decalageMarees = Math.max(-2000, Math.min(2000, decalageMarees + (b === 'plus' ? 1 : -1)));
  } else {
    return;
  }
  dessiner();
}

// Ordinateur : boutons semi-transparents en haut de l'écran, et clavier
document.querySelectorAll<HTMLButtonElement>('[data-bouton]').forEach((el) => {
  el.addEventListener('click', (ev) => { ev.stopPropagation(); appui(el.dataset.bouton as Bouton); });
});

addEventListener('keydown', (ev) => {
  if (ev.repeat) return;
  const k = ev.key;
  if (k === 'Enter' || k === 'm' || k === 'M' || k === ' ') appui('menu');
  else if (k === 'ArrowRight' || k === '+') appui('plus');
  else if (k === 'ArrowLeft' || k === '-') appui('moins');
  else return;
  ev.preventDefault();
});

// Téléphone et tablette : glisser à gauche = +, glisser à droite = −, double tap = Menu
const SEUIL_GLISSER = 40;    // px
const DOUBLE_TAP_MS = 350;
let debutTouche: { x: number; y: number; t: number } | null = null;
let dernierTap = { x: 0, y: 0, t: 0 };

addEventListener('touchstart', (ev) => {
  if (ev.touches.length !== 1) { debutTouche = null; return; }
  const p = ev.touches[0];
  debutTouche = { x: p.clientX, y: p.clientY, t: performance.now() };
}, { passive: true });

addEventListener('touchend', (ev) => {
  if (!debutTouche || ev.changedTouches.length !== 1) return;
  const p = ev.changedTouches[0];
  const dx = p.clientX - debutTouche.x, dy = p.clientY - debutTouche.y;
  const t = performance.now();
  debutTouche = null;
  ev.preventDefault();   // évite le zoom au double tap et le clic simulé

  if (Math.abs(dx) >= SEUIL_GLISSER && Math.abs(dx) > 1.5 * Math.abs(dy)) {
    appui(dx < 0 ? 'plus' : 'moins');
    dernierTap.t = 0;
    return;
  }
  if (Math.hypot(dx, dy) < 15) {
    if (t - dernierTap.t < DOUBLE_TAP_MS && Math.hypot(p.clientX - dernierTap.x, p.clientY - dernierTap.y) < 40) {
      appui('menu');
      dernierTap.t = 0;
    } else {
      dernierTap = { x: p.clientX, y: p.clientY, t };
    }
  }
}, { passive: false });

// Garder l'écran allumé (tablette posée) quand le navigateur le permet
type WakeLockNav = Navigator & { wakeLock?: { request(type: 'screen'): Promise<unknown> } };
async function garderAllume(): Promise<void> {
  try { await (navigator as WakeLockNav).wakeLock?.request('screen'); } catch { /* refusé : sans importance */ }
}
document.addEventListener('visibilitychange', () => {
  if (document.visibilityState === 'visible') { garderAllume(); dessiner(); }
});

// --------------------------------------------------------------------------
addEventListener('resize', dimensionner);
dimensionner();
garderAllume();
setInterval(tic, 250);
