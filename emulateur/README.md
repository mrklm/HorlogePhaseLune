# Émulateur de l'écran

Une page web qui affiche ce que montre l'écran de l'horloge, à l'heure réelle : heure, date, phase de la lune,
marées de 4 localités, et température et humidité simulées.

**En ligne :** <https://mrklm.github.io/HorlogePhaseLune/>

Le dessin est un portage en TypeScript du sketch Arduino V30, avec les mêmes coordonnées sur un écran virtuel de
320 × 240 pixels, agrandi sans flou.

## Commandes

| Action | Ordinateur | Téléphone / tablette |
| --- | --- | --- |
| Menu (écran suivant) | double clic, ou Entrée / M / Espace | glisser vers la gauche ou la droite |
| + | flèche droite ou + | — |
| − | flèche gauche ou − | — |

- Sur l'écran **Courbes**, − dézoome (10 jours → 1 an) et + rezoome (clavier uniquement pour l'instant).
- Sur l'écran **Marées**, + et − passent à la marée suivante ou précédente (clavier uniquement pour l'instant).
- Sur l'écran **Localité**, cliquez (ou touchez) une ville pour choisir les marées affichées ; + et − passent aussi
  d'une ville à l'autre. Le choix est mémorisé dans le navigateur.

Ordre des écrans : Général → Courbes → Marées → Localité → Lune → Température.

**Paramètres :** clic droit sur l'écran (ordinateur) ou appui long (téléphone, tablette).

- **Taille de l'affichage :** de 50 % à 100 % de la plus grande taille possible (par pas de 10 %).
- **Éléments affichés :** cases à décocher pour masquer, sur l'écran général, l'heure, la date, la température,
  l'humidité, l'image de la lune, le nom de la phase ou les horaires des marées.
  Si la température et l'humidité sont toutes deux décochées, les écrans Courbes et Température sont retirés de la
  boucle ; si les horaires des marées sont décochés, les écrans Marées et Localité aussi.
- **Temp/hum :** la source de la température et de l'humidité :
  - *Pas de données* : rien n'est affiché (« --.- », « -- », courbes vides) ;
  - *Données fictives* (par défaut) : valeurs simulées ;
  - *ESP32* : mesures du capteur de l'horloge, quand la page est servie par son ESP32 (`http://horloge.local`,
    voir le [tutoriel](../tuto/08-esp32.md)). Ce choix est automatique quand la page vient de l'ESP32.
- **Aide :** en bas du panneau, résumé des commandes.

Les réglages sont mémorisés dans le navigateur.

L'heure vient de l'appareil : il n'y a rien à régler. Sur tablette, la page demande au navigateur de garder l'écran
allumé.

## Différences avec l'horloge

- **Température et humidité :** pas de capteur. En mode *Données fictives*, elles sont simulées (modèle d'une pièce
  de maison : saison, cycle du jour, repas, météo), et les courbes sur 10 jours à 1 an viennent du même modèle.
- **Réglage de l'heure :** pas de combo + et − ; l'heure vient de l'appareil.
- **Choix de la localité :** sur l'horloge, il s'ouvre en maintenant + et − sur l'écran Marées ; ici, c'est un écran
  de la boucle, avec la carte (fond © les contributeurs d'OpenStreetMap).
- **Marées :** Cancale de février 2026 à novembre 2027 (`donnees/CA26.TXT`, `CA27.TXT`), Saint Cast, Saint Malo
  et Granville de janvier à novembre 2027 (`SC27.TXT`, `SM27.TXT`, `GR27.TXT`). En dehors de ces périodes, l'écran
  Marées affiche « MAREES: SD? », comme l'horloge.

## Installation et build

Il faut [Node.js](https://nodejs.org/) 20 ou plus récent.

```
cd emulateur
npm install
npm run build        # produit dist/index.html
```

Le build produit aussi `esp32/HorlogeLuneWifi/page.h` (la page compressée pour l'ESP32).

`dist/index.html` est autonome : les marées et les images y sont intégrées. Il s'ouvre directement dans un
navigateur (double-clic, en `file://`), sans serveur.

Autres commandes :

```
npm test             # tests (marées, phase de lune, heure d'été, capteur simulé)
npm run typecheck    # vérification TypeScript
npm run watch        # rebuild automatique pendant le développement
```

### Paramètres d'URL (tests)

- `?ecran=0` à `5` : écran affiché au démarrage (0 = général, 1 = courbes, 2 = marées, 3 = localité, 4 = lune,
  5 = température).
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
| `src/interface.ts` | Panneau Paramètres : taille, éléments affichés, Temp/hum, aide | — |
| `src/esp32.ts` | Lecture de `mesures.json` et `historique.json` servis par l'ESP32 | — |
| `build.mjs` | Intègre `donnees/` (marées, phases, carte `LOCAL.jpg`) et produit `dist/index.html` | — |

## Publication sur GitHub Pages

Le workflow `.github/workflows/pages.yml` construit et publie l'émulateur à chaque push sur `main`. À activer une
fois : **Settings → Pages → Source : GitHub Actions**.
