// Les 5 écrans de l'horloge, portés depuis le script Arduino V30 (mêmes coordonnées).

import {
  Glcd, CENTER, SCREEN_W, SCREEN_H, RGB, NOIR, ORANGE, VGA_BLUE, VGA_GREEN, VGA_LIME, VGA_RED,
  VGA_SILVER, VGA_WHITE, SEVEN_W, SEVEN_H, pixel7Seg, arduinoMap, mapFloatToInt, pad2,
} from './glcd';
import { PHASES, JOUR_MS, champs } from './temps';
import { Maree, LOCALITES, evenementDecale, evenementsAutour, hauteurInterpolee } from './marees';
import { historique10Jours, paquets, delta24h7j, FnMoyenne } from './capteur';
import type { Elements } from './interface';

export interface Etat {
  utc: number;
  local: number;
  phase: number;
  temp: number | null;   // null : pas de données (capteur absent)
  hum: number | null;
  historique: FnMoyenne | null;   // source des moyennes (courbes) ; null : pas de données
  versionHistorique: string;      // change quand l'historique change (cache des courbes)
  marees: Maree[];
  prev: Maree | null;
  next: Maree | null;
  localite: number;
  zoomCourbes: number;
  decalageMarees: number;
  lunes: (HTMLImageElement | null)[];
  elements: Elements;    // éléments de l'écran général à afficher
}

const IMG_W = 100, IMG_H = 100, OFFSET_Y = 15;
const IMG_X = (SCREEN_W - IMG_W) / 2, IMG_Y = 70 + OFFSET_Y;
const TEMP_X = 40, TEMP_Y = 120, HUM_X = 240, HUM_Y = 120;
const GRAPH_W = 48, GRAPH_H = 16;
const GRAPH_TEMP_X = TEMP_X - 16, GRAPH_TEMP_Y = TEMP_Y + 16 + 6;
const GRAPH_HUM_X = HUM_X, GRAPH_HUM_Y = HUM_Y + 16 + 6;
const BLEU_MAREE: RGB = [120, 200, 255];
const BLEU_COURBE: RGB = [0, 180, 255];

// 01_utils_graphics.ino
export function couleurTemp(t: number): RGB {
  if (t < 15) return VGA_BLUE;
  if (t < 25) return VGA_GREEN;
  if (t < 35) return ORANGE;
  return VGA_RED;
}
export function couleurHum(h: number): RGB {
  if (h < 33) return [130, 130, 130];
  if (h <= 65) return [0, 0, 180];
  if (h <= 89) return [160, 0, 220];
  return VGA_RED;
}

function drawTideArrow(g: Glcd, haute: boolean, x: number, y: number): void {
  const cx = x + 4;
  if (haute) {
    g.drawLine(cx, y + 2, cx, y + 10);
    g.drawLine(cx, y, cx - 3, y + 3);
    g.drawLine(cx, y, cx + 3, y + 3);
  } else {
    g.drawLine(cx, y, cx, y + 8);
    g.drawLine(cx, y + 10, cx - 3, y + 7);
    g.drawLine(cx, y + 10, cx + 3, y + 7);
  }
}

function drawWaveIcon(g: Glcd, x: number, y: number): void {
  g.drawLine(x, y + 4, x + 3, y + 2); g.drawLine(x + 3, y + 2, x + 6, y + 4);
  g.drawLine(x + 6, y + 4, x + 9, y + 2); g.drawLine(x + 9, y + 2, x + 12, y + 4);
  g.drawLine(x + 1, y + 8, x + 4, y + 6); g.drawLine(x + 4, y + 6, x + 7, y + 8);
  g.drawLine(x + 7, y + 8, x + 10, y + 6); g.drawLine(x + 10, y + 6, x + 13, y + 8);
}

const heureMaree = (e: Maree) => { const c = champs(e.t); return `${pad2(c.heure)}H${pad2(c.minute)}`; };
const LARGEUR_MAREE = 14 + 2 + 12 + 2 + 5 * 8;

// Marée (vague + flèche + HHhMM) ; dy = décalage de la flèche par rapport au texte
function dessinerMaree(g: Glcd, e: Maree, x: number, yTexte: number, yVague: number, yFleche: number): void {
  drawWaveIcon(g, x, yVague);
  drawTideArrow(g, e.type === 'H', x + 16, yFleche);
  g.print(heureMaree(e), x + 32, yTexte);
}

// ===========================================================================
// 1. Écran général (10_general_screen.ino, 03_mini_graphs.ino)
// ===========================================================================
export function ecranGeneral(g: Glcd, e: Etat): void {
  const c = champs(e.local);
  const aff = e.elements;
  g.clrScr();
  g.setBackColor(NOIR);

  const lune = e.lunes[e.phase];
  if (lune && aff.imageLune) g.drawImage(lune, IMG_X, IMG_Y, IMG_W, IMG_H);

  // Heure en 7 segments
  g.setColor(VGA_WHITE);
  if (aff.heure) {
    g.setFont('seven');
    const charW = 32, charH = 50, timeY = 5;
    let startX = (SCREEN_W - (charW * 4 + 8)) / 2;
    if (c.heure >= 10 && c.heure < 20) startX -= 4;
    g.print(pad2(c.heure), startX, timeY);
    const colonX = startX + charW * 2, colonY = timeY + charH / 2;
    g.fillRect(colonX, colonY - 8, colonX + 3, colonY - 4);
    g.fillRect(colonX, colonY + 4, colonX + 3, colonY + 8);
    g.print(pad2(c.minute), colonX + 8, timeY);
  }

  // Date
  g.setFont('small');
  if (aff.date) {
    const date = `${pad2(c.jour)}/${pad2(c.mois)}/${String(c.annee).padStart(4, '0')}`;
    g.print(date, Math.trunc((SCREEN_W - 8 * date.length) / 2) + 8 - 5, 45 + OFFSET_Y);
  }

  // Température (1 décimale) et humidité : updateTempHumGeneral()
  g.setFont('big');
  if (aff.temp) {
    let tempStr = '--.-';
    if (e.temp !== null) { const t10 = Math.round(e.temp * 10); tempStr = `${Math.trunc(t10 / 10)}.${Math.abs(t10 % 10)}`; }
    const xTemp = TEMP_X - 16 - 8;
    g.print(tempStr, xTemp, TEMP_Y);
    g.fillCircle(xTemp + 16 * tempStr.length + 7, TEMP_Y + 8 - 3, 3);
  }
  if (aff.hum) {
    const humStr = e.hum === null ? '--' : String(e.hum);
    g.print(humStr, HUM_X, HUM_Y);
    const px = HUM_X + 16 * humStr.length + 8, py = HUM_Y + 8 - 2;
    g.drawLine(px, py + 3, px + 6, py - 3);
    g.fillCircle(px + 1, py - 3, 2);
    g.fillCircle(px + 5, py + 3, 2);
  }

  // Nom de la phase
  g.setFont('small');
  if (aff.phaseLune) {
    const nom = PHASES[e.phase];
    g.print(nom, Math.trunc((SCREEN_W - 8 * nom.length) / 2), IMG_Y + IMG_H + 25);
  }

  // Mini-courbes sur 10 jours (chacune suit sa valeur : température ou humidité)
  const repli = e.temp !== null && e.hum !== null ? { t: e.temp, h: e.hum } : null;
  const hist = e.historique && (aff.temp || aff.hum) ? historique10Jours(e.local, e.historique, repli) : null;
  const cadreVide = (x: number, y: number) => { g.setColor([120, 120, 120]); g.drawRect(x, y, x + GRAPH_W, y + GRAPH_H); };
  const avecCourbes = hist && e.temp !== null && e.hum !== null;
  if (aff.temp) {
    if (avecCourbes) miniCourbe(g, GRAPH_TEMP_X, GRAPH_TEMP_Y, hist.t, 1, couleurTemp(e.temp!));
    else cadreVide(GRAPH_TEMP_X, GRAPH_TEMP_Y);
  }
  if (aff.hum) {
    if (avecCourbes) miniCourbe(g, GRAPH_HUM_X, GRAPH_HUM_Y, hist.h, 2, couleurHum(e.hum!));
    else cadreVide(GRAPH_HUM_X, GRAPH_HUM_Y);
  }

  // Marées précédente (haut gauche) et suivante (haut droite)
  if (aff.marees) {
    g.setColor(BLEU_MAREE);
    if (e.prev) dessinerMaree(g, e.prev, 2, 2, 4, 2);
    if (e.next) dessinerMaree(g, e.next, SCREEN_W - LARGEUR_MAREE - 2, 2, 4, 2);
  }
}

function miniCourbe(g: Glcd, x0: number, y0: number, v: number[], ecartMin: number, coul: RGB): void {
  g.setColor([120, 120, 120]);
  g.drawRect(x0, y0, x0 + GRAPH_W, y0 + GRAPH_H);
  let mn = Math.min(...v), mx = Math.max(...v);
  if (mx - mn < ecartMin) { mn -= ecartMin; mx += ecartMin; }
  const stepX = Math.trunc(GRAPH_W / 9);
  g.setColor(coul);
  for (let i = 0; i < 9; i++) {
    g.drawLine(x0 + i * stepX, mapFloatToInt(v[i], mn, mx, y0 + GRAPH_H, y0),
      x0 + (i + 1) * stepX, mapFloatToInt(v[i + 1], mn, mx, y0 + GRAPH_H, y0));
  }
}

// ===========================================================================
// Cadre commun (courbes et marées) : titre en 3 parties, grille 242 × 150 à (39, 40)
// ===========================================================================
const GX = 39, GY = 40, GW = 242, GH = 150;

function titre3(g: Glcd, gauche: string, cg: RGB, milieu: string, cm: RGB, droite: string, cd: RGB): void {
  const fw = 8, wL = gauche.length * fw, wM = milieu.length * fw, wR = droite.length * fw;
  let xL = 6, xR = SCREEN_W - wR - 6, xM: number;
  const espace = xR - (xL + wL);
  if (espace > wM) xM = xL + wL + Math.trunc((espace - wM) / 2);
  else {
    xL = Math.max(0, Math.trunc((SCREEN_W - (wL + wM + wR)) / 2));
    xM = xL + wL; xR = xM + wM;
  }
  g.setColor(cg); g.print(gauche, xL, 10);
  g.setColor(cm); g.print(milieu, xM, 10);
  g.setColor(cd); g.print(droite, xR, 10);
}

// ===========================================================================
// 2. Courbes sur 10 jours / 1 mois / 3 mois / 6 mois / 1 an (07_graph_historique_and_sd.ino)
// ===========================================================================
export const ZOOM_SPAN = [1, 3, 9, 18, 37];
const ZOOM_TXT = [' - Sur 10 Jours - ', ' - Sur 1 Mois - ', ' - Sur 3 Mois - ', ' - Sur 6 Mois - ', ' - Sur 1 An - '];

function lisser(s: number[]): number[] {
  return s.map((v, i) => {
    if (i === 0 || i === 9) return v;
    if (i === 1 || i === 8) return (s[i - 1] + 2 * v + s[i + 1]) / 4;
    return (s[i - 2] + 2 * s[i - 1] + 3 * v + 2 * s[i + 1] + s[i + 2]) / 9;
  });
}

let cacheCourbes: { cle: string; t: number[]; h: number[] } | null = null;

export function ecranCourbes(g: Glcd, e: Etat): void {
  g.clrScr();
  g.setBackColor(NOIR);
  g.setFont('small');
  const zoom = e.zoomCourbes, span = ZOOM_SPAN[zoom];

  const repli = e.temp !== null && e.hum !== null ? { t: e.temp, h: e.hum } : null;
  const cle = `${e.versionHistorique}:${zoom}:${Math.floor(e.local / 900_000)}`;
  if (e.historique && (!cacheCourbes || cacheCourbes.cle !== cle)) {
    const s = zoom > 0 ? paquets(e.local, span, e.historique, repli) : historique10Jours(e.local, e.historique, repli);
    cacheCourbes = s ? { cle, t: s.t, h: s.h } : null;
  }
  if (!e.historique || !cacheCourbes || cacheCourbes.cle !== cle) {
    titre3(g, 'Temperature', ORANGE, ZOOM_TXT[zoom], VGA_WHITE, 'Humidite', VGA_LIME);
    g.setColor(VGA_SILVER);
    g.drawRect(GX, GY, GX + GW, GY + GH);
    g.setColor(VGA_WHITE);
    g.print('Pas de donnees', CENTER, GY + GH / 2 - 6);
    return;
  }

  // Séries (cache par tranche de 15 min, comme graphCacheSlot)
  const sT = cacheCourbes.t, sH = cacheCourbes.h;
  const sTS = lisser(sT), sHS = lisser(sH);

  titre3(g, 'Temperature', ORANGE, ZOOM_TXT[zoom], VGA_WHITE, 'Humidite', VGA_LIME);

  // Quadrillage
  g.setColor(VGA_SILVER);
  g.drawRect(GX, GY, GX + GW, GY + GH);
  for (let i = 1; i <= 8; i++) { const x = GX + Math.trunc((GW * i) / 9); g.drawLine(x, GY, x, GY + GH); }
  for (let i = 0; i <= 5; i++) { const y = GY + GH - Math.trunc((GH * i) / 5); g.drawLine(GX, y, GX + GW, y); }

  // Échelle automatique
  let tMin = 9999, tMax = -9999, hMin = 9999, hMax = -9999;
  for (let i = 0; i < 10; i++) {
    const t = sT[i], h = Math.round(sH[i]);
    if (!Number.isNaN(t) && t > -50 && t < 80) { tMin = Math.min(tMin, t); tMax = Math.max(tMax, t); }
    if (h >= 0 && h <= 100) { hMin = Math.min(hMin, h); hMax = Math.max(hMax, h); }
  }
  if (tMin > 9000 || tMax < -9000) { tMin = 15; tMax = 30; }
  if (hMin > 9000 || hMax < -9000) { hMin = 35; hMax = 60; }
  tMin -= 1; tMax += 1; hMin -= 3; hMax += 3;
  if (tMax - tMin < 0.5) { tMin -= 1; tMax += 1; }
  if (hMax - hMin < 3) { hMin -= 5; hMax += 5; }

  const tWanted = (tMax - tMin) / 5;
  const tStep = tWanted <= 1 ? 1 : tWanted <= 2 ? 2 : tWanted <= 5 ? 5 : tWanted <= 10 ? 10 : tWanted <= 20 ? 20 : 50;
  const hWanted = Math.trunc((hMax - hMin + 4) / 5);
  const hStep = hWanted <= 5 ? 5 : hWanted <= 10 ? 10 : hWanted <= 20 ? 20 : 50;
  const tMinI = Math.floor(tMin / tStep) * tStep;
  let tMaxI = Math.ceil(tMax / tStep) * tStep;
  const hMinI = Math.trunc(hMin / hStep) * hStep;
  let hMaxI = Math.trunc((hMax + hStep - 1) / hStep) * hStep;
  if (tMaxI - tMinI < tStep * 5) tMaxI = tMinI + tStep * 5;
  if (hMaxI - hMinI < hStep * 5) hMaxI = hMinI + hStep * 5;

  // Échelle °C (gauche) et % (droite)
  for (let i = 0; i <= 5; i++) {
    const val = tMinI + tStep * i, y = GY + GH - Math.trunc((GH * i) / 5);
    g.setColor(couleurTemp(val));
    const s = String(val);
    g.print(s, GX - 25, y - 4);
    g.fillCircle(GX - 25 + s.length * 8, y - 6, 2);
  }
  g.setColor(VGA_LIME);
  for (let i = 0; i <= 5; i++) {
    const val = hMinI + hStep * i, y = GY + GH - Math.trunc((GH * i) / 5);
    g.print(`${val}%`, GX + GW + 10 + (val === 100 ? -8 : 0), y - 4);
  }

  // Courbes
  const pas = Math.trunc(GW / 9);
  const courbe = (s: number[], vMin: number, vMax: number, couleur: (mid: number) => RGB) => {
    for (let i = 0; i < 9; i++) {
      g.setColor(couleur((s[i] + s[i + 1]) / 2));
      const x1 = GX + i * pas, x2 = GX + (i + 1) * pas;
      const borne = (v: number) => Math.min(vMax, Math.max(vMin, v));
      const y1 = mapFloatToInt(borne(s[i]), vMin, vMax, GY + GH, GY);
      const y2 = mapFloatToInt(borne(s[i + 1]), vMin, vMax, GY + GH, GY);
      if (zoom === 0) {
        // Catmull-Rom bornée, 3 points intermédiaires
        const p0 = s[i === 0 ? 0 : i - 1], p1 = s[i], p2 = s[i + 1], p3 = s[Math.min(9, i + 2)];
        const segMin = Math.min(p1, p2), segMax = Math.max(p1, p2);
        let prevX = x1, prevY = y1;
        for (let k = 1; k <= 3; k++) {
          const t = 0.25 * k, t2 = t * t, t3 = t2 * t;
          let v = 0.5 * (2 * p1 + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3);
          v = Math.min(segMax, Math.max(segMin, v));
          const x = x1 + Math.round((x2 - x1) * t);
          const vi = Math.min(vMax, Math.max(vMin, Math.round(v)));
          const y = arduinoMap(vi, vMin, vMax, GY + GH, GY);
          g.drawLine(prevX, prevY, x, y);
          prevX = x; prevY = y;
        }
        g.drawLine(prevX, prevY, x2, y2);
      } else {
        g.drawLine(x1, y1 + 1, x2, y2 + 1);
      }
    }
  };
  courbe(sTS, tMinI, tMaxI, (m) => (m <= 15 ? VGA_BLUE : m <= 35 ? ORANGE : VGA_RED));
  courbe(sHS, hMinI, hMaxI, () => VGA_LIME);

  // Numéros de jour
  g.setColor(VGA_WHITE);
  for (let i = 0; i < 10; i++) {
    const jour = champs(e.local - (9 - i) * span * JOUR_MS).jour;
    g.print(pad2(jour), GX + i * pas + 8 - 6, GY + GH + 12 + 2);
  }

  // Δ 24 h / 7 j
  const d = delta24h7j(e.local, e.historique);
  if (d !== null) {
    g.setColor(Math.abs(d) <= 0.5 ? VGA_GREEN : d > 0 ? ORANGE : VGA_BLUE);
    const gauche = `D:${d >= 0 ? '+' : '-'}${Math.abs(d).toFixed(1)}`;
    const yD = GY + GH + 12 + 22, xD = 6, xApres = xD + gauche.length * 8;
    g.print(gauche, xD, yD);
    g.fillCircle(xApres + 2, yD + 3, 2);
    g.print('C (24h/7j)', xApres + 6, yD);
  }

  // Triangle rouge
  const triY = GY + GH + 12 + 30, triX = GX + 9 * pas + 8;
  g.setColor(VGA_RED);
  g.drawLine(triX - 5, triY, triX, triY - 6);
  g.drawLine(triX + 5, triY, triX, triY - 6);
  g.drawLine(triX - 5, triY, triX + 5, triY);
}

// ===========================================================================
// 3. Marégramme (04_marees_screen.ino)
// ===========================================================================
export function ecranMarees(g: Glcd, e: Etat): void {
  g.clrScr();
  g.setBackColor(NOIR);
  const nomLoc = LOCALITES[e.localite].nom;
  const fichier = `${LOCALITES[e.localite].code}${String(champs(e.local).annee % 100).padStart(2, '0')}.TXT`;

  const erreur = (avecFichier: boolean) => {
    g.clrScr();
    g.setFont('big'); g.setColor(VGA_RED); g.print('MAREES: SD?', CENTER, 20);
    if (avecFichier) { g.setFont('small'); g.setColor([200, 200, 200]); g.print(fichier, CENTER, 50); }
  };

  let centre = e.local;
  let sel: Maree | null = null;
  if (e.decalageMarees !== 0) {
    sel = evenementDecale(e.marees, e.local, e.decalageMarees);
    if (!sel) { erreur(false); return; }
    centre = sel.t;
  }

  const ev = evenementsAutour(e.marees, centre, 18, 18);
  if (ev.length < 2) { erreur(true); return; }

  const debut = centre - 18 * 3_600_000, fin = centre + 18 * 3_600_000;
  const PAS = 600_000;

  // Hauteur au centre et min / max (échantillonnage toutes les 10 min)
  let hNow = 0, hNowOk = false;
  if (sel) { hNow = sel.hauteur; hNowOk = true; }
  let minH = 999, maxH = -999;
  const points: [number, number][] = [];
  let seg = 0;
  for (let t = debut; t <= fin; t += PAS) {
    while (seg + 1 < ev.length && t > ev[seg + 1].t) seg++;
    if (seg + 1 >= ev.length) break;
    const a = ev[seg], b = ev[seg + 1];
    const h = hauteurInterpolee(t, a.t, a.hauteur, b.t, b.hauteur);
    minH = Math.min(minH, h); maxH = Math.max(maxH, h);
    if (!hNowOk && t <= centre && centre <= b.t) {
      hNow = hauteurInterpolee(centre, a.t, a.hauteur, b.t, b.hauteur);
      hNowOk = true;
    }
    points.push([t, h]);
  }
  if (minH > maxH) { minH = 0; maxH = 12; }
  minH -= 0.3; maxH += 0.3;
  if (minH < 0) minH = 0;

  // Coefficient
  let coef = 0;
  if (sel && sel.coef > 0) coef = sel.coef;
  else if (e.next && e.next.coef > 0) coef = e.next.coef;
  else if (e.prev && e.prev.coef > 0) coef = e.prev.coef;

  g.setFont('small');
  const milieu = e.decalageMarees !== 0 ? `Maree ${e.decalageMarees} ${nomLoc}` : `Marees ${nomLoc}`;
  titre3(g, `Coef:${coef}`, BLEU_COURBE, milieu, VGA_WHITE, hNowOk ? `H:${hNow.toFixed(2)}m` : 'H:--', BLEU_COURBE);

  // Grille (6 h par colonne) et hauteurs
  g.setColor(VGA_SILVER);
  g.drawRect(GX, GY, GX + GW, GY + GH);
  for (let i = 1; i <= 5; i++) { const x = GX + Math.trunc((GW * i) / 6); g.drawLine(x, GY, x, GY + GH); }
  for (let i = 0; i <= 5; i++) {
    const y = GY + GH - Math.trunc((GH * i) / 5);
    g.drawLine(GX, y, GX + GW, y);
    g.setColor(VGA_WHITE);
    g.print((minH + ((maxH - minH) * i) / 5).toFixed(1), GX - 36, y - 8);
    g.setColor(VGA_SILVER);
  }

  // Heures : début, maintenant (ligne rouge), fin
  const hm = (t: number) => { const c = champs(t); return `${pad2(c.heure)}H${pad2(c.minute)}`; };
  g.setColor(VGA_WHITE);
  g.print(hm(debut), GX, GY + GH + 6);
  g.print(hm(fin), GX + GW - 40, GY + GH + 6);
  const xNow = GX + GW / 2;
  g.setColor(VGA_RED);
  g.drawLine(xNow, GY, xNow, GY + GH);
  g.setColor(VGA_WHITE);
  g.print(hm(centre), xNow - 20, GY + GH + 6);

  // Courbe
  g.setColor(BLEU_COURBE);
  let lx = -1, ly = -1;
  for (const [t, h] of points) {
    const x = GX + Math.trunc(((t - debut) / (fin - debut)) * GW);
    const fy = Math.min(1, Math.max(0, (h - minH) / (maxH - minH)));
    const y = GY + GH - Math.trunc(fy * GH);
    if (lx >= 0) g.drawLine(lx, ly, x, y);
    lx = x; ly = y;
  }

  // Bas : date, dernière et prochaine marée
  const yText = SCREEN_H - 12 - 2;
  g.setColor(NOIR);
  g.fillRect(0, SCREEN_H - 18, SCREEN_W - 1, SCREEN_H - 1);
  g.setColor([200, 200, 200]);
  const c = champs(centre);
  g.print(`${pad2(c.jour)}/${pad2(c.mois)}/${c.annee}`, CENTER, yText);
  g.setColor(BLEU_MAREE);
  if (e.prev) dessinerMaree(g, e.prev, 6, yText, yText + 1, yText - 1);
  if (e.next) dessinerMaree(g, e.next, SCREEN_W - LARGEUR_MAREE - 6, yText, yText + 1, yText - 1);
}

// ===========================================================================
// Choix de la localité (drawTideLocScreen) : carte, nom en BigFont, cercle rouge
// ===========================================================================
export function ecranLocalite(g: Glcd, e: Etat, carte: HTMLImageElement | null, avecDonnees: boolean[]): void {
  g.clrScr();
  if (carte) g.drawImage(carte, 0, 0, SCREEN_W, SCREEN_H);
  g.setBackColor(NOIR);

  // Les autres localités : petit point blanc (repère pour cliquer)
  g.setColor(VGA_WHITE);
  LOCALITES.forEach((l, i) => { if (i !== e.localite) g.fillCircle(l.x, l.y, 2); });

  const loc = LOCALITES[e.localite];
  g.setFont('big');
  g.setColor(VGA_WHITE);
  g.print(loc.nom, CENTER, 8);
  g.setColor(VGA_RED);
  g.drawCircle(loc.x, loc.y, 8);
  g.drawCircle(loc.x, loc.y, 9);

  g.setFont('small');
  if (!avecDonnees[e.localite]) {
    g.setColor(VGA_RED);
    g.print(`Pas de fichier ${loc.code}${String(champs(e.local).annee % 100).padStart(2, '0')}.TXT`, CENTER, 28);
  }
  g.setColor([200, 200, 200]);
  g.print('Choisissez une ville', CENTER, 226);
}

// ===========================================================================
// 4. Lune zoom : image 200 × 200 centrée, y = 20
// ===========================================================================
export function ecranLune(g: Glcd, e: Etat): void {
  g.clrScr();
  const img = e.lunes[e.phase];
  if (img) g.drawImage(img, (SCREEN_W - 200) / 2, 20, 200, 200);
}

// ===========================================================================
// 5. Température plein écran (05_sevenseg_temp_screen.ino)
// ===========================================================================
function printSevenSegScaled(g: Glcd, s: string, x: number, y: number, scale: number, coul: RGB): void {
  const ctx = g.ctx;
  let cx = x;
  for (const ch of s) {
    const n = ch.charCodeAt(0) - 48;
    if (n < 0 || n > 9) { cx += SEVEN_W * scale; continue; }
    g.setColor(coul);
    g.glyphe7(n, cx, y, scale);
    // anti-aliasing : point (de la même couleur) sur les pixels éteints voisins d'un pixel allumé
    ctx.fillStyle = `rgb(${coul[0]},${coul[1]},${coul[2]})`;
    for (let row = 0; row < SEVEN_H; row++) for (let col = 0; col < SEVEN_W; col++) {
      if (pixel7Seg(n, row, col)) continue;
      let voisin = false;
      for (let dy = -1; dy <= 1 && !voisin; dy++) for (let dx = -1; dx <= 1; dx++) {
        const r = row + dy, c = col + dx;
        if ((dx || dy) && r >= 0 && r < SEVEN_H && c >= 0 && c < SEVEN_W && pixel7Seg(n, r, c)) { voisin = true; break; }
      }
      if (!voisin) continue;
      const px = cx + col * scale, py = y + row * scale;
      const d = scale >= 3 ? 1 : 0, taille = scale >= 3 ? Math.max(1, scale - 2) : 1;
      ctx.fillRect(px + d, py + d, taille, taille);
    }
    cx += SEVEN_W * scale;
  }
}

export function ecranTemperature(g: Glcd, e: Etat): void {
  g.clrScr();
  if (e.temp === null) {
    g.setFont('big'); g.setBackColor(NOIR); g.setColor(VGA_WHITE);
    const x = Math.trunc((SCREEN_W - 16 * 4) / 2), y = Math.trunc((SCREEN_H - 16) / 2);
    g.print('--.-', x, y);
    g.drawCircle(x + 3 * 16 + 8, y - 2, 6); g.drawCircle(x + 3 * 16 + 8, y - 2, 5); g.drawCircle(x + 3 * 16 + 8, y - 2, 7);
    return;
  }
  const t10 = Math.round(e.temp * 10);
  const whole = Math.trunc(t10 / 10), frac = Math.abs(t10 % 10);
  const wholeStr = String(whole), fracStr = String(frac);
  const coul = couleurTemp(e.temp);
  g.setColor(coul);

  for (let scale = 3; scale >= 2; scale--) {
    const fs = Math.max(1, Math.trunc(scale / 2));
    const wWhole = wholeStr.length * SEVEN_W * scale, wFrac = SEVEN_W * fs;
    const hWhole = SEVEN_H * scale, hFrac = SEVEN_H * fs;
    const dotR = scale + 2, dotW = 2 * dotR, gap = scale, rDeg = scale * 2 + 2;
    const totalW = wWhole + gap + dotW + gap + wFrac + gap + 2 * rDeg;
    if (totalW > SCREEN_W) continue;
    const x = Math.trunc((SCREEN_W - totalW) / 2);
    const yWhole = Math.trunc((SCREEN_H - hWhole) / 2), yFrac = yWhole + (hWhole - hFrac);
    printSevenSegScaled(g, wholeStr, x, yWhole, scale, coul);
    g.setColor(coul);
    g.fillCircle(x + wWhole + gap + dotR, yWhole + hWhole - dotR - 2, dotR);
    const xFrac = x + wWhole + gap + dotW + gap;
    printSevenSegScaled(g, fracStr, xFrac, yFrac, fs, coul);
    g.setColor(coul);
    const degX = xFrac + Math.trunc(wFrac / 2), degY = yFrac - rDeg - scale * 30;
    g.drawCircle(degX, degY, rDeg); g.drawCircle(degX, degY, rDeg - 1); g.drawCircle(degX, degY, rDeg + 1);
    return;
  }

  // Repli BigFont
  const s = `${whole}.${frac}`;
  g.setFont('big');
  g.setBackColor(NOIR);
  const x = Math.trunc((SCREEN_W - 16 * s.length) / 2), y = Math.trunc((SCREEN_H - 16) / 2);
  g.print(s, x, y);
  const degX = x + (wholeStr.length + 1) * 16 + 8;
  g.drawCircle(degX, y - 2, 6); g.drawCircle(degX, y - 2, 5); g.drawCircle(degX, y - 2, 7);
}
