# Changelog

## 0.8.2 — 15/12/2026

- Marées de décembre 2026 pour Saint Cast, Saint Malo et Granville (`donnees/`, `sd/`).
- Outil marées : lit aussi les en-têtes « Cancale décembre 2026 : » (localité et mois sur une ligne).

## 0.8.1 — 14/12/2026

- Sketch : le fichier de marées est choisi d'après l'année de l'horloge (`CA27.TXT` en 2027), plus de noms à
  changer chaque année.

## 0.8.0 — 14/12/2026

- Marées 2027 (janvier à novembre) de Cancale, Saint Cast, Saint Malo et Granville (`donnees/`, `sd/`).
- Outil marées : lecture d'un annuaire `.odt` de plusieurs localités, un fichier par localité.
- Émulateur : les 4 localités ont leurs marées.

## 0.7.0 — 14/12/2026

- Outil `outils/marees.py` : convertit des horaires de marées copiés (texte, CSV, PDF) en fichier `XXAA.TXT`, avec
  aperçu du marégramme et contrôles (jours manquants, alternance, hauteurs).

## 0.6.3 — 14/12/2026

- Paramètres : titre « Horloge phase de lune » et numéro de version en haut du panneau.

## 0.6.2 — 14/12/2026

- Émulateur : sans température ni humidité, les écrans Courbes et Température sont sautés ; sans marées, les écrans
  Marées et Localité aussi.

## 0.6.1 — 14/12/2026

- Images des phases de lune en 400 × 400 (au lieu de 199 × 200), découpées dans l'image haute qualité d'origine ;
  fichiers RAW de la carte SD régénérés.

## 0.6.0 — 14/12/2026

- Émulateur : Paramètres au clic droit (ordinateur) ou à l'appui long (téléphone, tablette) ; icônes retirées.
- Paramètres : taille de l'affichage (50 % à 100 %), éléments affichés de l'écran général, aide en dernière section.

## 0.5.0 — 13/12/2026

- Passerelle Wi-Fi ESP32 : reçoit les mesures du Mega (série), garde 400 jours de moyennes horaires et sert l'écran sur http://horloge.local.
- Sketch Mega : envoi de la température et de l'humidité sur TX1 (broche 18).
- Émulateur : source « ESP32 » (mesures et vraies courbes), choisie automatiquement quand la page vient de l'ESP32.
- Émulateur : Aide dans le coin haut gauche, Paramètres dans le coin haut droit.
- Tutoriel : chapitre 8, option ESP32.

## 0.4.0 — 13/12/2026

- Émulateur : icônes Paramètres (roue crantée) et Aide (?) en haut à droite.
- Paramètres : réglage « Temp/hum » (Pas de données, Données fictives, ESP32 à venir), mémorisé.
- Aide : résumé des commandes.

## 0.3.0 — 13/12/2026

- Émulateur : écran Localité ajouté à la boucle (après Marées), avec la carte ; clic ou tap sur une ville pour changer les marées affichées, choix mémorisé.

## 0.2.0 — 13/12/2026

- Émulateur : boutons à l'écran retirés ; Menu au double clic (ordinateur) ou en glissant à gauche ou à droite (téléphone, tablette).
- README : photo retirée en attendant la nouvelle.

## 0.1.0 — 13/12/2026

- Émulateur web des 5 écrans (général, courbes, marées, lune, température), porté du sketch V30.
- Boutons à l'écran et clavier sur ordinateur, gestes (glisser, double tap) sur téléphone et tablette.
- Capteur DHT22 simulé, marées de Cancale 2026 intégrées, page autonome (`file://`).
- Publication automatique sur GitHub Pages.
- Tutoriel de fabrication : matériel, câblage, carte SD, téléversement, boîtier, utilisation, historique.
