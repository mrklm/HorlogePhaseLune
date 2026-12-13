# Horloge phase de lune

Une horloge de table à base d'Arduino Mega et d'écran TFT 3,2", dans un boîtier en bois. Elle affiche l'heure, la
date, la phase de la lune, la température, l'humidité et les marées.

![L'horloge](tuto/images/15-v30-ecran-general.jpg)

<!-- Photos du boîtier à venir -->

## Le projet

- **[Tutoriel](tuto/README.md) :** matériel, câblage, carte SD, téléversement, boîtier et utilisation, pour
  reconstruire l'horloge.
- **[Émulateur](emulateur/README.md) :** l'écran de l'horloge dans le navigateur, à l'heure réelle, sur ordinateur,
  téléphone ou tablette. **[Essayer en ligne](https://mrklm.github.io/HorlogePhaseLune/)**
- **[Sketch Arduino](arduino/260227HorlogeluneV30/) :** le programme de l'horloge (version 30).

## Les écrans

| Écran | Contenu |
| --- | --- |
| Général | Heure, date, lune, température, humidité, marée précédente et suivante |
| Courbes | Température et humidité sur 10 jours, 1 mois, 3 mois, 6 mois ou 1 an |
| Marées | Marégramme sur 36 heures, coefficient et hauteur d'eau |
| Lune | La phase en grand |
| Température | La température en très grands chiffres |

## Matériel principal

Arduino Mega 2560, shield et écran TFT 3,2" 320 × 240, module RTC DS1307, capteur DHT22, carte micro SD, 3 boutons
poussoirs, contreplaqué de 5 mm. Liste complète dans le [tutoriel](tuto/01-materiel.md).

## Arborescence

```
arduino/     sketch Arduino, conversion des images, contenu de la carte SD
boitier/     fichiers 3D du boîtier (à venir)
donnees/     marées et images des phases (utilisées par l'émulateur)
emulateur/   émulateur web en TypeScript
tuto/        tutoriel de fabrication
```

## Versions

Voir le [CHANGELOG](CHANGELOG.md).
