# 6. L'utilisation : écrans et boutons

Le bouton **Menu** passe à l'écran suivant, dans cet ordre et en boucle :

**Général → Courbes → Marées → Lune → Température → Général…**

Vous pouvez essayer ces écrans sans rien fabriquer dans l'[émulateur en ligne](../emulateur/README.md).

## 1. Écran général

![Écran général](images/15-v30-ecran-general.jpg)

- L'heure en 7 segments et la date.
- La lune du jour et le nom de sa phase.
- La température (à gauche) et l'humidité (à droite), avec leur mini-courbe sur 10 jours. La couleur des courbes
  dépend de la valeur actuelle : température bleue sous 15 °C, verte jusqu'à 25 °C, orange jusqu'à 35 °C, rouge
  au-delà ; humidité grise sous 33 %, bleue jusqu'à 65 %, violette jusqu'à 89 %, rouge au-delà.
- En haut à gauche, la marée précédente ; en haut à droite, la suivante (flèche vers le haut : pleine mer ; vers le
  bas : basse mer).

## 2. Courbes

![Courbes sur 10 jours](images/17-v30-courbes-lissees.jpg)

Les moyennes journalières de température (orange) et d'humidité (vert).

- **− :** dézoome (10 jours → 1 mois → 3 mois → 6 mois → 1 an).
- **+ :** rezoome.
- En bas à gauche, « D: » compare la moyenne des dernières 24 h à celle des 7 jours d'avant (calcul chaque jour à
  9 h) : vert si l'écart est faible (≤ 0,5 °C), orange s'il fait plus chaud, bleu s'il fait plus froid.

## 3. Marées

![Marégramme](images/16-v30-maregramme-navigation.jpg)

La hauteur d'eau de 18 h avant à 18 h après. La ligne rouge marque maintenant. En haut : le coefficient, la localité
et la hauteur actuelle.

- **+ / − :** passe à la marée suivante ou précédente ; le titre devient « Maree N ».
- **+ et − maintenus ensemble :** choix de la localité ; + et − pour changer, Menu pour valider.

![Choix de la localité](images/18-localite-cancale.jpg)

*Fond de carte : © les contributeurs d'OpenStreetMap.*

## 4. Lune

L'image de la phase en grand (200 × 200).

## 5. Température

![Température plein écran](images/11-v20-temperature-aa.jpg)

La température en très grands chiffres, avec sa décimale, dans la couleur correspondant à sa valeur.

## Réglage de l'heure et de la date

![Réglages](images/12-v21-reglages.jpg)

Sur tous les écrans sauf Marées, **maintenez + et − ensemble** :

1. Le champ en cours clignote (heure, minutes, jour, mois, année).
2. **+ / −** changent la valeur ; **Menu** passe au champ suivant.
3. **+ et − maintenus ensemble** enregistrent et quittent.

Sans action pendant 5 minutes, l'horloge quitte le réglage sans enregistrer. Le passage à l'heure d'été et à l'heure
d'hiver est automatique.

[← Le boîtier](05-boitier.md) · [Suite : l'histoire du projet →](07-historique.md)
