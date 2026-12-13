// Icônes Paramètres (roue crantée) et Aide (?), et leurs panneaux.

export type SourceTH = 'aucune' | 'fictives' | 'esp32';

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

const memorisee = lireSource();
export const reglages = { th: memorisee ?? 'fictives' as SourceTH };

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

// Vrai si l'élément fait partie de l'interface (icônes ou panneaux) : les gestes de l'écran l'ignorent
export function estDansInterface(cible: EventTarget | null): boolean {
  return cible instanceof Element && !!cible.closest('.icones, .panneau');
}

export function panneauOuvert(): boolean {
  return !!document.querySelector('.panneau:not([hidden])');
}

export function fermerPanneaux(): void {
  document.querySelectorAll<HTMLElement>('.panneau').forEach((p) => { p.hidden = true; });
}

export function initInterface(surChangement: () => void): void {
  const ouvrir = (id: string) => { fermerPanneaux(); $(id).hidden = false; };
  $('btn-aide').addEventListener('click', () => ouvrir('panneau-aide'));
  $('btn-param').addEventListener('click', () => ouvrir('panneau-param'));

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
    try { localStorage.setItem(CLE_TH, reglages.th); } catch { /* sans importance */ }
    surChangement();
  });
}
