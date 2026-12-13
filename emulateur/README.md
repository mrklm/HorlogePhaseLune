# Émulateur de l'écran

Une page web qui affiche ce que montre l'écran de l'horloge, à l'heure réelle : heure, date, phase de la lune,
marées de Cancale, et température et humidité simulées.

**En ligne :** <https://mrklm.github.io/HorlogePhaseLune/>

Le dessin est un portage en TypeScript du sketch Arduino V30, avec les mêmes coordonnées sur un écran virtuel de
320 × 240 pixels, agrandi sans flou.

## Commandes

| Action | Ordinateur | Téléphone / tablette |
| --- | --- | --- |
| Menu (écran suivant) | bouton ☰ en haut au centre, ou Entrée / M / Espace | double tap |
| + | bouton ▶ en haut à droite, ou flèche droite / + | glisser vers la gauche |
| − | bouton ◀ en haut à gauche, ou flèche gauche / − | glisser vers la droite |

- Sur l'écran **Courbes**, − dézoome (10 jours → 1 an) et + rezoome.
- Sur l'écran **Marées**, + et − passent à la marée suivante ou précédente.

L'heure vient de l'appareil : il n'y a rien à régler. Sur tablette, la page demande au navigateur de garder l'écran
allumé.

## Différences avec l'horloge

- **Température et humidité :** simulées (modèle d'une pièce de maison : saison, cycle du jour, repas, météo). Les
  courbes sur 10 jours à 1 an viennent du même modèle.
- **Réglage de l'heure et choix de la localité :** pas de combo + et −. Ils viendront avec les futurs boutons
  Paramètres et Aide.
- **Marées :** seules celles de Cancale sont fournies (`donnees/CA26.TXT`, jusqu'au 31/12/2026).

## Installation et build

Il faut [Node.js](https://nodejs.org/) 20 ou plus récent.

```
cd emulateur
npm install
npm run build        # produit dist/index.html
```

`dist/index.html` est autonome : les marées et les images y sont intégrées. Il s'ouvre directement dans un
navigateur (double-clic, en `file://`), sans serveur.

Autres commandes :

```
npm test             # tests (marées, phase de lune, heure d'été, capteur simulé)
npm run typecheck    # vérification TypeScript
npm run watch        # rebuild automatique pendant le développement
```

### Paramètres d'URL (tests)

- `?ecran=0` à `4` : écran affiché au démarrage (0 = général, 1 = courbes, 2 = marées, 3 = lune, 4 = température).
- `?t=2026-08-15T14:30` : démarre l'horloge à cette date et heure (au fuseau de l'appareil), puis elle avance
  normalement.

## Ajouter des marées

Déposez le fichier dans `donnees/` sous le nom `XXAA.TXT` (par exemple `CA27.TXT`), au format décrit dans le
[tutoriel](../tuto/03-carte-sd.md#les-marées), puis relancez `npm run build`. Les fichiers d'une même localité sont
fusionnés : l'émulateur passe d'une année à l'autre sans coupure.

## Organisation du code

| Fichier | Rôle | Source Arduino |
| --- | --- | --- |
| `src/glcd.ts` | Émulation UTFT : couleurs, polices, lignes, cercles, 7 segments | bibliothèque UTFT |
| `src/temps.ts` | Heure d'été, heure locale, phase de la lune | `02_time_calendar_misc.ino` |
| `src/marees.ts` | Lecture des marées, précédente / suivante, interpolation | `08_tides_sd_parse.ino` |
| `src/capteur.ts` | DHT22 simulé, historique, Δ 24 h / 7 j | `07_graph_historique_and_sd.ino` |
| `src/ecrans.ts` | Les 5 écrans | `10_…`, `07_…`, `04_…`, `05_…` |
| `src/main.ts` | Boucle, navigation, boutons et gestes | `260227HorlogeluneV30.ino`, `06_…` |
| `build.mjs` | Intègre `donnees/` et produit `dist/index.html` | — |

## Publication sur GitHub Pages

Le workflow `.github/workflows/pages.yml` construit et publie l'émulateur à chaque push sur `main`. À activer une
fois : **Settings → Pages → Source : GitHub Actions**.
