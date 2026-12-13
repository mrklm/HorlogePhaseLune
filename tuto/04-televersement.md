# 4. Les bibliothèques et le téléversement

## Bibliothèques

Dans l'IDE Arduino, installez :

| Bibliothèque | Où la trouver |
| --- | --- |
| UTFT | Site de Rinky-Dink Electronics (archive ZIP à installer avec *Croquis → Inclure une bibliothèque → Ajouter la bibliothèque .ZIP*) |
| URTouch | Même site, même méthode |
| RTClib (Adafruit) | Gestionnaire de bibliothèques |
| DHT sensor library (Adafruit) | Gestionnaire de bibliothèques (accepter aussi *Adafruit Unified Sensor*) |
| SD, Wire, EEPROM | Fournies avec l'IDE |

## Ouvrir le sketch

Ouvrez `arduino/260227HorlogeluneV30/260227HorlogeluneV30.ino`. L'IDE ouvre automatiquement les autres fichiers
`.ino` du dossier sous forme d'onglets : ils forment un seul programme.

Choisissez la carte **Arduino Mega or Mega 2560** et le bon port, puis téléversez.

## Régler l'heure la première fois

Le module RTC garde l'heure en **UTC** (temps universel) ; l'horloge ajoute elle-même 1 h en hiver ou 2 h en été.
Deux méthodes :

- **Avec les boutons (recommandé) :** maintenez + et − ensemble, réglez l'heure locale, puis maintenez à nouveau + et −
  pour enregistrer (voir [l'utilisation](06-utilisation.md)).
- **Dans le code :** dans `setup()`, décommentez la ligne `rtc.adjust(DateTime(…));` avec l'heure **UTC**,
  téléversez, puis recommentez-la et téléversez de nouveau. Sinon, l'horloge reviendrait à cette heure à chaque
  démarrage.

## En cas de problème

| Symptôme | Cause probable |
| --- | --- |
| « Erreur SD » en rouge | Carte absente ou mal formatée (FAT16 / FAT32). |
| « RAW missing » | Fichiers `P*.RAW` absents de la racine de la carte. |
| « MAREES: SD? » | Fichier de marées absent pour la localité ou l'année. |
| Écran blanc | Mauvais modèle dans `UTFT myGLCD(ITDB32S, …)` : essayez un autre contrôleur de la liste UTFT. |
| Température figée | Vérifiez le câblage du DHT22 (broche 12) ; voir le moniteur série à 115 200 bauds. |

[← La carte SD](03-carte-sd.md) · [Suite : le boîtier →](05-boitier.md)
