# Horloge phase de lune : sketch V30

Le sketch de l'horloge pour Arduino Mega 2560. Pour le montage pas à pas, consultez le [tutoriel](../../tuto/README.md).

## Fonctions

- Date et heure (RTC DS1307, heure d'été / d'hiver France), température et humidité (DHT22).
- Phase de la lune, avec son image et son nom.
- Marées : la précédente et la suivante sur l'écran général, plus un écran marégramme.
- Courbes de température et d'humidité sur 10 jours, 1 mois, 3 mois, 6 mois ou 1 an (échantillons toutes les
  15 min sur la carte SD).
- Température en plein écran, menu de réglage de l'heure (boutons Menu, + et −).

## Fichiers

| Fichier | Contenu |
| --- | --- |
| `260227HorlogeluneV30.ino` | Déclarations, `setup()`, `loop()` et gestion des boutons |
| `01_utils_graphics.ino` | Couleurs de température / humidité, icônes de marée |
| `02_time_calendar_misc.ino` | Heure d'été, heure locale, phase de la lune, images RAW |
| `03_mini_graphs.ino` | Mini-courbes de l'écran général |
| `04_marees_screen.ino` | Écran marégramme et choix de la localité |
| `05_sevenseg_temp_screen.ino` | Température plein écran (7 segments agrandis) |
| `06_navigation_screens.ino` | Passage d'un écran à l'autre |
| `07_graph_historique_and_sd.ino` | Écran des courbes, historique (EEPROM et carte SD), lecture du capteur |
| `08_tides_sd_parse.ino` | Lecture du fichier des marées |
| `09_setup_menu.ino` | Sauvegarde quotidienne et menu de réglage |
| `10_general_screen.ino` | Écran général |
| `TideTypes.h` | Structure d'un événement de marée |
| `jpg2raw.py` | Conversion des images JPEG en RAW RGB565 |

## Matériel et raccordement

| Élément | Raccordement (dans le sketch) |
| --- | --- |
| Arduino Mega 2560 | — |
| Shield TFT + écran TFT 3,2" 320 × 240 ITDB32S (UTFT) | écran : 38, 39, 40, 41 ; tactile : 6, 5, 4, 3, 2 |
| Lecteur de carte SD (sur le shield) | CS sur la broche 53 |
| Horloge RTC DS1307 | I2C (SDA 20, SCL 21) |
| Capteur DHT22 | broche 12 |
| 3 boutons poussoirs (Menu, +, −) vers la masse | A7, A8, A9 (pull-up interne) |
| ESP32 (option, passerelle Wi-Fi) | TX1 (broche 18), 9600 bauds, ligne `T=21.3;H=54` |

Bibliothèques : UTFT, URTouch, SD, RTClib, DHT sensor library (Adafruit).

## Carte SD (dossier `sd/`, à copier à la racine de la carte, FAT32)

- `CA26.TXT` : marées 2026 de Cancale, `SC26.TXT`, `SM26.TXT`, `GR26.TXT` : décembre 2026 des autres localités (format `AAAA-MM-JJ;HH:MM;H|L;hauteur_m;coef`, heures locales).
- `CA27.TXT`, `SC27.TXT`, `SM27.TXT`, `GR27.TXT` : marées 2027 (janvier à novembre) des 4 localités.
  L'horloge choisit le fichier d'après son année (`XXAA.TXT`) : chaque année, déposez simplement les nouveaux
  fichiers sur la carte.
- `P1.RAW` … `P8.RAW` (100 × 100) et `P1ZOOM.RAW` … `P8ZOOM.RAW` (200 × 200) : phases de la lune, de la nouvelle
  lune (P1) au dernier croissant (P8), en RGB565 gros-boutiste sans en-tête.
- Les fichiers journaliers `AAMMJJ.TXT` (historique des mesures) sont créés par l'horloge.

Pour régénérer les images après une modification des JPEG du dossier `phases/` :

```
python3 jpg2raw.py phases sd
```

Fichiers non fournis :

- `LOCAL.RAW` : carte 320 × 240 de l'écran de choix de la localité.
Sans lui, l'écran de choix de la localité affiche « RAW missing » ; le reste de l'horloge fonctionne normalement.
Sans fichier de marées pour l'année en cours, l'écran marées affiche « MAREES: SD? ».
