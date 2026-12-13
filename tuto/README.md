# Tutoriel : fabriquer l'horloge phase de lune

Ce tutoriel explique comment reconstruire l'horloge : un petit boîtier en bois avec un écran TFT 3,2", un capteur de
température et d'humidité et trois boutons. À l'intérieur se trouve un Arduino Mega équipé d'un shield pour l'écran.

![Écran général de l'horloge](images/15-v30-ecran-general.jpg)

## Ce qu'affiche l'horloge

- L'heure et la date, tenues par un module RTC.
- La température et l'humidité, avec leur évolution sur 10 jours.
- La phase de la lune, avec son image et son nom.
- Les marées : l'heure de la précédente et de la suivante, et un marégramme sur 36 heures.
- Les courbes de température et d'humidité sur 10 jours, 1 mois, 3 mois, 6 mois ou 1 an.
- La température en grand, lisible de loin.

## Étapes

1. [Le matériel](01-materiel.md)
2. [Le câblage](02-cablage.md)
3. [La carte SD : images de la lune et marées](03-carte-sd.md)
4. [Les bibliothèques et le téléversement](04-televersement.md)
5. [Le boîtier](05-boitier.md)
6. [L'utilisation : écrans et boutons](06-utilisation.md)
7. [L'histoire du projet, version par version](07-historique.md)
8. [Option : l'écran sur tablette par le Wi-Fi (ESP32)](08-esp32.md)

## Niveau et durée

- **Niveau :** intermédiaire. Il faut savoir téléverser un sketch avec l'IDE Arduino et faire quelques soudures.
- **Durée :** un week-end pour l'électronique et le logiciel, un autre pour le boîtier.
