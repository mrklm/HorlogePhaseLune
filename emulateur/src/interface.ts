// Icônes Paramètres (roue crantée) et Aide (?), et leurs panneaux.

export type SourceTH = 'aucune' | 'fictives' | 'esp32';

const CLE_TH = 'horloge-lune.temp-hum';
const SOURCES: SourceTH[] = ['aucune', 'fictives', 'esp32'];

const INFO_TH: Record<SourceTH, string> = {
  aucune: 'La température et l\'humidité ne sont pas affichées.',
  fictives: 'Valeurs simulées d\'une pièce de maison : saison, heure du jour, repas et météo.',
  esp32: 'Mesures d\'un capteur relié à un ESP32 en Wi-Fi. La connexion n\'est pas encore disponible : '
    + 'en attendant, aucune donnée n\'est affichée.',
};

function lireSource(): SourceTH {
  try {
    const v = localStorage.getItem(CLE_TH) as SourceTH | null;
    if (v && SOURCES.includes(v)) return v;
  } catch { /* stockage indisponible */ }
  return 'fictives';
}

export const reglages = { th: lireSource() };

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
  const info = $('info-th');
  choix.value = reglages.th;
  info.textContent = INFO_TH[reglages.th];
  choix.addEventListener('change', () => {
    reglages.th = choix.value as SourceTH;
    info.textContent = INFO_TH[reglages.th];
    try { localStorage.setItem(CLE_TH, reglages.th); } catch { /* sans importance */ }
    surChangement();
  });
}
