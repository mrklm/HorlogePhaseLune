# 1. Le matériel

## Électronique

| Qté | Élément | Remarques |
| --- | --- | --- |
| 1 | Arduino Mega 2560 | Le sketch dépasse la mémoire d'un Uno. |
| 1 | Shield TFT pour Mega (type « TFT LCD Mega Shield ») | Il accueille l'écran et le lecteur de carte SD. |
| 1 | Écran TFT 3,2" 320 × 240, contrôleur compatible `ITDB32S` | Écran tactile ; le tactile n'est pas obligatoire. |
| 1 | Module horloge temps réel DS1307 avec sa pile CR2032 | Il garde l'heure quand l'horloge est débranchée. |
| 1 | Capteur de température et d'humidité DHT22 (AM2302) | Plus précis que le DHT11 utilisé au début du projet. |
| 1 | Carte micro SD (FAT16 ou FAT32) | Elle contient les images, les marées et l'historique. |
| 3 | Boutons poussoirs de 25 mm, montage par écrou | Menu, + et − (dans l'original : noir, rouge, noir). |
| — | Fils Dupont, fils souples, gaine thermo | Une partie se soude sous le Mega (voir le câblage). |
| 1 | Alimentation 5 V USB (ou bloc 7–12 V sur la prise jack) | 2 A avec l'option ESP32. |
| 1 | *Option :* ESP32-WROOM, résistances de 1 kΩ et 2 kΩ | Écran sur tablette par le Wi-Fi ([chapitre 8](08-esp32.md)). |

## Boîtier

| Qté | Élément | Remarques |
| --- | --- | --- |
| — | Contreplaqué de 5 mm | Peint en noir dans l'original. |
| 1 | Cache capteur (température et humidité) imprimé en 3D | Fichier `.stl` fourni dans le dossier [`boitier/`](../boitier/) *(à venir)*. |
| 4 | Pieds ronds de 2 cm de diamètre | |
| — | Colle à bois, vis, peinture | |

## Outils

- Fer à souder et étain.
- Scie (scie à chantourner ou à onglet), perceuse avec une mèche ou une scie cloche de 25 mm pour les boutons.
- Un ordinateur avec l'[IDE Arduino](https://www.arduino.cc/en/software) et Python 3 (pour convertir les images).

[Suite : le câblage →](02-cablage.md)
