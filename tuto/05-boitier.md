# 5. Le boîtier

Le boîtier est en **contreplaqué de 5 mm**, peint en noir. Sa façade est inclinée pour que l'écran soit lisible
depuis une table ou une étagère.

> Les cotes ci-dessous ont été relevées sur photo. Vérifiez-les sur vos propres composants (écran, shield, boutons)
> avant de couper.

## Encombrement

- Largeur : 15 cm
- Profondeur : 11 cm
- Hauteur : 10 cm à l'arrière, 4 cm en façade

## Profil (vu de côté, façade à gauche)

```
 hauteur (cm)
 10 |            ______________
    |           /   dessus     |
    |          /    plat 4 cm  |
    |  pente  /                |
    |  9,2 cm/                 | dos
    | (écran)                  | 10 cm
  4 |______/                   |
    |bandeau                   |
    | 4 cm                     |
  0 |__________________________|
    0      7                  11   profondeur (cm)
```

Points du profil (profondeur depuis la façade, hauteur) : (0, 0) → (11, 0) → (11, 10) → (7, 10) → (0, 4).

Les deux flancs reprennent ce profil. Le dessus, le dos, le fond, la pente et le bandeau sont des rectangles de 15 cm
de large, moins deux fois l'épaisseur du contreplaqué s'ils se logent entre les flancs.

- **Bandeau vertical en bas de la façade :** 4 cm de haut. Il porte la grille d'aération du capteur, imprimée en 3D
  et en saillie de 2 cm, montée sur une platine vissée. Le fichier du cache capteur sera disponible dans le dossier
  [`boitier/`](../boitier/) *(à venir)*.
- **Pente :** 9,2 cm, de (0, 4) à (7, 10). Elle porte l'écran.
- **Dessus plat :** 4 cm de profondeur, de 7 à 11 cm depuis la façade.

## Écran

- Fenêtre visible de 8 × 6 cm, centrée sur la largeur et au milieu de la pente.
- Plaque noire autour de la fenêtre : 8,4 × 6,4 cm.

## Boutons

- 3 boutons de 25 mm de diamètre sur le dessus, chacun fixé par un écrou.
- À 9 cm de la façade, à 3,5 / 7,5 / 11,5 cm du bord gauche (vu de face).
- Le bouton du milieu est rouge, les deux autres noirs.

## Pieds

- 4 pieds ronds de 2 cm de diamètre, à 1,5 cm des bords, d'une hauteur de 0,8 cm.

## Conseils

- Prévoyez le dos **démontable** (vis) pour accéder à la carte SD et au port USB.
- Percez quelques trous d'aération en haut du dos : l'électronique chauffe légèrement et fausserait la mesure.

[← Le téléversement](04-televersement.md) · [Suite : l'utilisation →](06-utilisation.md)
