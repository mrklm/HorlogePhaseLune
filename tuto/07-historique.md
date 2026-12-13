# 7. L'histoire du projet, version par version

L'horloge s'est construite par étapes. Voici le chemin parcouru : il peut aussi servir de progression si vous
débutez avec l'écran TFT.

## Premiers essais : afficher des chiffres

La police `SevenSegNumFont` de UTFT imite un afficheur 7 segments. Premier test : « 1234 » au centre de l'écran.

```cpp
#include <UTFT.h>
extern uint8_t SevenSegNumFont[];
UTFT myGLCD(ITDB32S, 38, 39, 40, 41);

void setup() {
  myGLCD.InitLCD();
  myGLCD.clrScr();
  myGLCD.setFont(SevenSegNumFont);
  myGLCD.setColor(255, 0, 0);
  myGLCD.print("1234", CENTER, 100);
}
void loop() {}
```

![Test 1234](images/01-test-7seg-1234.jpg)

Cette police ne contient que des chiffres : le « : » de l'heure se dessine donc avec deux petits rectangles.

![Les deux points dessinés](images/02-test-deux-points.jpg)

Puis la date, en `BigFont` :

![Test de la date](images/03-test-date.jpg)

## V1 : la lune

Le module RTC donne l'heure, et un calcul astronomique simple donne l'une des 8 phases de la lune. L'image
correspondante est lue sur la carte SD au format RAW (voir [la carte SD](03-carte-sd.md)).

![V1](images/04-v1-premiere-lune.jpg)

## V15 : mise en page et mini-courbes

Mise en page revue. Deux mini-courbes montrent l'évolution de la température et de l'humidité.

![V15](images/05-v15-mini-courbes.jpg)

## V16 : courbes sur 10 jours

Les mesures sont enregistrées toutes les 15 minutes sur la carte SD. Un écran affiche les moyennes des 10 derniers
jours.

![V16](images/06-v16-courbes-10-jours.jpg)

Les courbes sont lissées par une **moyenne glissante** : chaque point est remplacé par la moyenne des points voisins,
ce qui atténue les pics et garde la tendance. La V30 utilise une moyenne pondérée sur 5 points (1-2-3-2-1), puis une
légère spline sur la vue 10 jours.

## V17 à V19 : les marées

Les prévisions de l'année sont dans un fichier texte sur la carte SD. L'écran général affiche la marée précédente et
la suivante.

![V17](images/07-v17-marees-ecran-general.jpg)

La V19 ajoute un marégramme : la courbe de hauteur d'eau, interpolée entre pleines et basses mers par une
demi-sinusoïde.

![V19](images/09-v19-maregramme.jpg)

## V20 : la température en grand

UTFT ne sait pas agrandir une police. Les chiffres sont donc agrandis à la main, ×3, par répétition de pixels. Cela
crée un effet d'escalier sur les bords biseautés.

![Sans anti-crénelage](images/10-v20-temperature-sans-aa.jpg)

On l'adoucit avec un anti-crénelage maison : chaque pixel éteint qui touche un pixel allumé reçoit un petit point.

![Avec anti-crénelage](images/11-v20-temperature-aa.jpg)

## V21 : le menu de réglage

Trois boutons (Menu, +, −) et un menu caché, accessible en maintenant + et −, pour régler l'heure sans ordinateur.

![V21](images/12-v21-reglages.jpg)

![Logique du réglage](images/13-v21-logique-reglages.jpg)

## V30 : la version actuelle

Navigation entre 5 écrans, zoom des courbes jusqu'à 1 an, navigation dans les marées, choix de la localité et
capteur DHT22, plus précis que le DHT11 du début.

![V30](images/15-v30-ecran-general.jpg)

[← L'utilisation](06-utilisation.md) · [Suite : option ESP32 →](08-esp32.md)
