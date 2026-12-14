// Émulateur de l'horloge phase de lune : boucle principale, navigation et entrées.

import { Glcd, SCREEN_W, SCREEN_H } from './glcd';
import { maintenantUtc, versLocal, phaseDepuisUtc, fixerHeureDepart } from './temps';
import { LOCALITES, LOCALITE_DEFAUT, parseFichiers, precedenteSuivante } from './marees';
import { lireCapteur, moyenneFictive } from './capteur';
import { esp, lireMesures, lireHistorique, moyenneEsp } from './esp32';
import { Etat, ecranGeneral, ecranCourbes, ecranMarees, ecranLocalite, ecranLune, ecranTemperature, ZOOM_SPAN } from './ecrans';
import { MAREES, LUNES, CARTE } from './generated/donnees';
import {
  reglages, initInterface, estDansInterface, panneauOuvert, fermerPanneaux, ouvrirParametres, sourceParDefaut, etatEsp32,
} from './interface';

// Écrans, dans l'ordre du bouton Menu (06_navigation_screens.ino)
// (la localité, choisie sur l'horloge par + et − maintenus, est ici un écran de la boucle)
enum Ecran { General, Courbes, Marees, Localite, Lune, Temperature }
const NB_ECRANS = 6;

// Rafraîchissements (ms) quand l'écran reste affiché
const RAFRAICHIR: Record<Ecran, number> = {
  [Ecran.General]: 10_000,          // zone temp / hum toutes les 10 s, tout l'écran chaque minute
  [Ecran.Courbes]: 15 * 60_000,
  [Ecran.Marees]: 10 * 60_000,
  [Ecran.Localite]: 60 * 60_000,
  [Ecran.Lune]: 60 * 60_000,
  [Ecran.Temperature]: 30_000,
};
const ANTI_REBOND_MS = 160;

const params = new URLSearchParams(location.search);
fixerHeureDepart(params.get('t'));

// --------------------------------------------------------------------------
// Canvas net : à 100 %, échelle entière en pixels physiques ; en dessous, réduction de cette taille
// (le canvas garde une échelle entière, le navigateur le réduit en lissant)
// --------------------------------------------------------------------------
const canvas = document.getElementById('ecran') as HTMLCanvasElement;
const ctx = canvas.getContext('2d', { alpha: false })!;
const glcd = new Glcd(ctx);

function dimensionner(): void {
  const dpr = window.devicePixelRatio || 1;
  const pleine = Math.max(1, Math.floor(Math.min((innerWidth * dpr) / SCREEN_W, (innerHeight * dpr) / SCREEN_H)));
  const affichee = pleine * reglages.taille / 100;                 // pixels physiques par pixel de l'écran
  const echelle = Math.max(1, Math.ceil(affichee));
  const entiere = affichee === echelle;
  canvas.width = SCREEN_W * echelle;
  canvas.height = SCREEN_H * echelle;
  canvas.style.width = `${(SCREEN_W * affichee) / dpr}px`;
  canvas.style.height = `${(SCREEN_H * affichee) / dpr}px`;
  canvas.style.imageRendering = entiere ? 'pixelated' : 'auto';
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
const avecDonnees = mareesParLocalite.map((m) => m.length > 0);

const carte = new Image();
carte.onload = () => dessiner();
carte.src = CARTE;

// --------------------------------------------------------------------------
// État de l'horloge
// --------------------------------------------------------------------------
// Écrans masqués selon les éléments affichés : sans température ni humidité, pas de Courbes ni de Température ;
// sans marées, pas de Marées ni de Localité
function ecranVisible(n: Ecran): boolean {
  const el = reglages.elements;
  if (n === Ecran.Courbes || n === Ecran.Temperature) return el.temp || el.hum;
  if (n === Ecran.Marees || n === Ecran.Localite) return el.marees;
  return true;
}

let ecran: Ecran = Number(params.get('ecran')) % NB_ECRANS || Ecran.General;
if (!ecranVisible(ecran)) ecran = Ecran.General;
let zoomCourbes = 0;
let decalageMarees = 0;
const CLE_LOCALITE = 'horloge-lune.localite';
let localite = LOCALITE_DEFAUT;
try {
  const l = Number(localStorage.getItem(CLE_LOCALITE));
  if (localStorage.getItem(CLE_LOCALITE) !== null && l >= 0 && l < LOCALITES.length) localite = l;
} catch { /* stockage indisponible (file://) : localité par défaut */ }

function choisirLocalite(i: number): void {
  if (i === localite) return;
  localite = i;
  decalageMarees = 0;
  try { localStorage.setItem(CLE_LOCALITE, String(i)); } catch { /* sans importance */ }
  dessiner();
}
let dernierDessin = 0;
let derniereMinute = -1;
let dernierT10 = NaN;

// Température et humidité selon le réglage Temp/hum
function lireTH(local: number): { temp: number | null; hum: number | null } {
  if (reglages.th === 'fictives') return lireCapteur(local);
  if (reglages.th === 'esp32') return { temp: esp.temp, hum: esp.hum };
  return { temp: null, hum: null };
}

function sourceHistorique() {
  if (reglages.th === 'fictives') return { historique: moyenneFictive, versionHistorique: 'fictives' };
  if (reglages.th === 'esp32' && esp.heures.length) return { historique: moyenneEsp, versionHistorique: `esp${esp.version}` };
  return { historique: null, versionHistorique: 'aucune' };
}

function etat(): Etat {
  const utc = maintenantUtc();
  const local = versLocal(utc);
  const marees = mareesParLocalite[localite];
  const { prev, next } = precedenteSuivante(marees, local);
  const { temp, hum } = lireTH(local);
  return {
    utc, local, phase: phaseDepuisUtc(utc), temp, hum, marees, prev, next, localite,
    zoomCourbes, decalageMarees, lunes: lunes.map(imagePrete), elements: reglages.elements, ...sourceHistorique(),
  };
}

function dessiner(): void {
  const e = etat();
  switch (ecran) {
    case Ecran.General: ecranGeneral(glcd, e); break;
    case Ecran.Courbes: ecranCourbes(glcd, e); break;
    case Ecran.Marees: ecranMarees(glcd, e); break;
    case Ecran.Localite: ecranLocalite(glcd, e, imagePrete(carte), avecDonnees); break;
    case Ecran.Lune: ecranLune(glcd, e); break;
    case Ecran.Temperature: ecranTemperature(glcd, e); dernierT10 = e.temp === null ? NaN : Math.round(e.temp * 10); break;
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
    const t = lireTH(versLocal(maintenantUtc())).temp;
    redessiner = t !== null && Math.round(t * 10) !== dernierT10;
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
    do ecran = (ecran + 1) % NB_ECRANS; while (!ecranVisible(ecran));
    if (ecran === Ecran.Courbes) zoomCourbes = 0;    // retour sur « 10 jours » à chaque entrée
    if (ecran === Ecran.Marees) decalageMarees = 0;  // retour sur « maintenant »
  } else if (ecran === Ecran.Courbes) {
    // − dézoome, + rezoome
    zoomCourbes = Math.min(ZOOM_SPAN.length - 1, Math.max(0, zoomCourbes + (b === 'moins' ? 1 : -1)));
  } else if (ecran === Ecran.Localite) {
    choisirLocalite((localite + (b === 'plus' ? 1 : LOCALITES.length - 1)) % LOCALITES.length);
    return;
  } else if (ecran === Ecran.Marees) {
    decalageMarees = Math.max(-2000, Math.min(2000, decalageMarees + (b === 'plus' ? 1 : -1)));
  } else {
    return;
  }
  dessiner();
}

// Écran localité : clic ou tap sur une ville
function toucherEcran(clientX: number, clientY: number): void {
  if (ecran !== Ecran.Localite) return;
  const r = canvas.getBoundingClientRect();
  const x = ((clientX - r.left) / r.width) * SCREEN_W, y = ((clientY - r.top) / r.height) * SCREEN_H;
  let meilleur = -1, dMin = 22;   // rayon de prise : 22 px de l'écran virtuel
  LOCALITES.forEach((l, i) => { const d = Math.hypot(l.x - x, l.y - y); if (d < dMin) { dMin = d; meilleur = i; } });
  if (meilleur >= 0) choisirLocalite(meilleur);
}
canvas.addEventListener('click', (ev) => toucherEcran(ev.clientX, ev.clientY));

// Ordinateur : double clic = Menu ; clavier : Entrée / M / Espace = Menu, flèches = + et −
addEventListener('dblclick', (ev) => {
  if (estDansInterface(ev.target) || panneauOuvert()) return;
  ev.preventDefault();
  appui('menu');
});

addEventListener('keydown', (ev) => {
  if (ev.repeat) return;
  if (panneauOuvert()) { if (ev.key === 'Escape') fermerPanneaux(); return; }
  const k = ev.key;
  if (k === 'Enter' || k === 'm' || k === 'M' || k === ' ') appui('menu');
  else if (k === 'ArrowRight' || k === '+') appui('plus');
  else if (k === 'ArrowLeft' || k === '-') appui('moins');
  else return;
  ev.preventDefault();
});

// Ordinateur : clic droit = Paramètres (et appui long sur les navigateurs qui le traduisent en menu contextuel)
addEventListener('contextmenu', (ev) => {
  if (estDansInterface(ev.target)) return;
  ev.preventDefault();
  ouvrirParametres();
});

// Téléphone et tablette : glisser à gauche ou à droite = Menu, appui long = Paramètres
const SEUIL_GLISSER = 40;    // px
const APPUI_LONG_MS = 600;
const TOLERANCE_APPUI = 15;  // px de déplacement tolérés pendant l'appui long
let debutTouche: { x: number; y: number } | null = null;
let minuterieAppui = 0;
let appuiLong = false;

function annulerAppuiLong(): void { clearTimeout(minuterieAppui); minuterieAppui = 0; }

addEventListener('touchstart', (ev) => {
  annulerAppuiLong();
  appuiLong = false;
  if (ev.touches.length !== 1 || estDansInterface(ev.target)) { debutTouche = null; return; }
  debutTouche = { x: ev.touches[0].clientX, y: ev.touches[0].clientY };
  minuterieAppui = window.setTimeout(() => {
    minuterieAppui = 0;
    appuiLong = true;
    debutTouche = null;
    ouvrirParametres();
  }, APPUI_LONG_MS);
}, { passive: true });

addEventListener('touchmove', (ev) => {
  if (!debutTouche || !minuterieAppui) return;
  const p = ev.touches[0];
  if (Math.hypot(p.clientX - debutTouche.x, p.clientY - debutTouche.y) > TOLERANCE_APPUI) annulerAppuiLong();
}, { passive: true });

addEventListener('touchcancel', () => { annulerAppuiLong(); debutTouche = null; });

addEventListener('touchend', (ev) => {
  annulerAppuiLong();
  if (appuiLong) { appuiLong = false; ev.preventDefault(); return; }   // pas de clic simulé sur le panneau
  if (!debutTouche || ev.changedTouches.length !== 1) return;
  const p = ev.changedTouches[0];
  const dx = p.clientX - debutTouche.x, dy = p.clientY - debutTouche.y;
  debutTouche = null;
  ev.preventDefault();   // évite le zoom au double tap et le clic simulé
  if (Math.abs(dx) >= SEUIL_GLISSER && Math.abs(dx) > 1.5 * Math.abs(dy)) appui('menu');
  else if (Math.hypot(dx, dy) < 15) toucherEcran(p.clientX, p.clientY);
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
initInterface(() => {
  if (!ecranVisible(ecran)) ecran = Ecran.General;   // écran masqué par le réglage : retour à l'écran général
  if (reglages.th === 'esp32') interrogerEsp(true);
  dessiner();
}, dimensionner);

// ESP32 : mesures toutes les 10 s, historique toutes les 15 min
let dernierHistorique = 0;
async function interrogerEsp(forcerHistorique = false): Promise<void> {
  const avant = `${esp.temp}|${esp.hum}`;
  await lireMesures();
  etatEsp32(!esp.joignable ? '(ESP32 injoignable depuis cette page.)'
    : esp.temp === null ? '(ESP32 joint, mais aucune mesure récente du capteur.)'
      : `(Dernière mesure il y a ${Math.round(esp.ageS)} s.)`);
  const maintenant = performance.now();
  if (esp.joignable && (forcerHistorique || maintenant - dernierHistorique > 15 * 60_000)) {
    dernierHistorique = maintenant;
    await lireHistorique();
    if (ecran === Ecran.Courbes || ecran === Ecran.General) dessiner();
  }
  if (reglages.th === 'esp32' && `${esp.temp}|${esp.hum}` !== avant && ecran !== Ecran.Temperature) dessiner();
}
setInterval(() => { if (reglages.th === 'esp32') interrogerEsp(); }, 10_000);

// Au démarrage : si la page vient de l'horloge (mesures.json répond), l'ESP32 devient la source par défaut
if (location.protocol.startsWith('http')) {
  lireMesures().then((ok) => {
    if (ok) sourceParDefaut('esp32');
    if (reglages.th === 'esp32') interrogerEsp(true);
  });
}
addEventListener('resize', dimensionner);
dimensionner();
garderAllume();
setInterval(tic, 250);
