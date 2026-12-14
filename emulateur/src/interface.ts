// Panneau Paramètres (taille de l'affichage, éléments affichés, Temp/hum, aide).
// Ouverture : appui long (téléphone, tablette) ou clic droit (ordinateur).

export type SourceTH = 'aucune' | 'fictives' | 'esp32';

// Éléments de l'écran général que l'on peut masquer
export const ELEMENTS = ['heure', 'date', 'temp', 'hum', 'imageLune', 'phaseLune', 'marees'] as const;
export type ElementAffiche = typeof ELEMENTS[number];
export type Elements = Record<ElementAffiche, boolean>;

export const TAILLES = [50, 60, 70, 80, 90, 100];
const CLE_TAILLE = 'horloge-lune.taille';
const CLE_ELEMENTS = 'horloge-lune.elements';

const CLE_TH = 'horloge-lune.temp-hum';
const SOURCES: SourceTH[] = ['aucune', 'fictives', 'esp32'];

const INFO_TH: Record<SourceTH, string> = {
  aucune: 'La température et l\'humidité ne sont pas affichées.',
  fictives: 'Valeurs simulées d\'une pièce de maison : saison, heure du jour, repas et météo.',
  esp32: 'Mesures du capteur de l\'horloge, transmises en Wi-Fi par son ESP32. Ouvrez la page depuis l\'horloge '
    + '(http://horloge.local) pour les recevoir.',
};

function lireSource(): SourceTH | null {
  try {
    const v = localStorage.getItem(CLE_TH) as SourceTH | null;
    if (v && SOURCES.includes(v)) return v;
  } catch { /* stockage indisponible */ }
  return null;
}

function lireTaille(): number {
  try { const t = Number(localStorage.getItem(CLE_TAILLE)); if (TAILLES.includes(t)) return t; } catch { /* */ }
  return 100;
}

function lireElements(): Elements {
  const e = Object.fromEntries(ELEMENTS.map((k) => [k, true])) as Elements;
  try {
    const m = JSON.parse(localStorage.getItem(CLE_ELEMENTS) ?? '{}') as Partial<Elements>;
    for (const k of ELEMENTS) if (typeof m[k] === 'boolean') e[k] = m[k]!;
  } catch { /* stockage indisponible ou valeur illisible */ }
  return e;
}

function memoriser(cle: string, valeur: string): void {
  try { localStorage.setItem(cle, valeur); } catch { /* sans importance */ }
}

const memorisee = lireSource();
export const reglages = {
  th: memorisee ?? 'fictives' as SourceTH,
  taille: lireTaille(),          // % de la plus grande taille possible
  elements: lireElements(),
};

// Source par défaut quand l'utilisateur n'a rien choisi (ESP32 si la page vient de l'horloge)
export function sourceParDefaut(s: SourceTH): void {
  if (memorisee || reglages.th === s) return;
  reglages.th = s;
  const choix = document.getElementById('choix-th') as HTMLSelectElement | null;
  if (choix) choix.value = s;
  afficherInfo();
}

let etatEsp = '';
function afficherInfo(): void {
  const info = document.getElementById('info-th');
  if (info) info.textContent = INFO_TH[reglages.th] + (reglages.th === 'esp32' && etatEsp ? ` ${etatEsp}` : '');
}

// Ligne d'état de l'ESP32 affichée dans les paramètres
export function etatEsp32(texte: string): void {
  etatEsp = texte;
  afficherInfo();
}

const $ = <T extends HTMLElement>(id: string) => document.getElementById(id) as T;

// Vrai si la cible fait partie d'un panneau : les gestes de l'écran l'ignorent
export function estDansInterface(cible: EventTarget | null): boolean {
  return cible instanceof Element && !!cible.closest('.panneau');
}

export function panneauOuvert(): boolean {
  return !!document.querySelector('.panneau:not([hidden])');
}

export function fermerPanneaux(): void {
  document.querySelectorAll<HTMLElement>('.panneau').forEach((p) => { p.hidden = true; });
}

export function ouvrirParametres(): void {
  const p = $('panneau-param');
  if (!p.hidden) return;
  p.hidden = false;
  p.querySelector('.boite')?.scrollTo(0, 0);
}

// surChangement : réglage modifié (redessiner) ; surTaille : taille de l'affichage modifiée
export function initInterface(surChangement: () => void, surTaille: () => void): void {

  // Fermeture : bouton Fermer ou clic à côté de la boîte
  document.querySelectorAll<HTMLElement>('.panneau').forEach((p) => {
    p.addEventListener('click', (ev) => {
      if (ev.target === p || (ev.target as Element).closest('.fermer')) fermerPanneaux();
    });
  });

  // Temp/hum
  const choix = $<HTMLSelectElement>('choix-th');
  choix.value = reglages.th;
  afficherInfo();
  choix.addEventListener('change', () => {
    reglages.th = choix.value as SourceTH;
    afficherInfo();
    memoriser(CLE_TH, reglages.th);
    surChangement();
  });

  // Taille de l'affichage
  const taille = $<HTMLSelectElement>('choix-taille');
  taille.innerHTML = TAILLES.map((t) => `<option value="${t}">${t} %</option>`).join('');
  taille.value = String(reglages.taille);
  taille.addEventListener('change', () => {
    reglages.taille = Number(taille.value);
    memoriser(CLE_TAILLE, taille.value);
    surTaille();
  });

  // Éléments affichés
  document.querySelectorAll<HTMLInputElement>('#elements input[type=checkbox]').forEach((c) => {
    const k = c.value as ElementAffiche;
    c.checked = reglages.elements[k];
    c.addEventListener('change', () => {
      reglages.elements[k] = c.checked;
      memoriser(CLE_ELEMENTS, JSON.stringify(reglages.elements));
      surChangement();
    });
  });
}
