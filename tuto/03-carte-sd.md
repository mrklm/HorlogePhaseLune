# 3. La carte SD : images de la lune et marées

Formatez la carte en **FAT16 ou FAT32** et copiez-y à la racine le contenu du dossier
[`arduino/260227HorlogeluneV30/sd/`](../arduino/260227HorlogeluneV30/sd/). Tout est à la racine, sans dossier.

```
CA26.TXT                        marées de l'année
P1.RAW … P8.RAW                 phases de la lune, 100 × 100 (écran général)
P1ZOOM.RAW … P8ZOOM.RAW         phases de la lune, 200 × 200 (écran lune)
AAMMJJ.TXT                      mesures du jour, créées par l'horloge
```

## Les images de la lune (fichiers RAW)

La bibliothèque UTFT ne lit pas les JPEG. Les images sont donc stockées « brutes » : 2 octets par pixel au format
**RGB565, octet de poids fort en premier**, ligne par ligne, sans en-tête. Une image de 100 × 100 pèse donc
exactement 20 000 octets.

Les images sources sont dans [`arduino/260227HorlogeluneV30/phases/`](../arduino/260227HorlogeluneV30/phases/) :
de `P1.jpg` (nouvelle lune) à `P8.jpg` (dernier croissant). Pour les convertir, utilisez le script fourni (il faut la bibliothèque Python `Pillow`) :

```
cd arduino/260227HorlogeluneV30
pip install pillow
python3 jpg2raw.py phases sd
```

Il produit les 16 fichiers RAW (petits et zoom) dans `sd/`.

## Les marées

Le fichier des marées s'appelle `XXAA.TXT` : un code de 2 lettres pour la localité et les 2 derniers chiffres de
l'année (`CA26.TXT` pour Cancale en 2026). Une ligne par pleine ou basse mer, en **heure locale** :

```
# Format: YYYY-MM-DD;HH:MM;H|L;hauteur_m;coef
2026-02-14;05:12;H;9.91;45
2026-02-14;12:03;L;4.31;
```

- `H` = pleine mer, `L` = basse mer.
- La hauteur est en mètres ; le coefficient n'est donné que pour les pleines mers.
- Les lignes qui commencent par `#` sont ignorées.
- Les lignes doivent être dans l'ordre chronologique.

Le sketch connaît 4 localités : Saint Cast (`SC`), Saint Malo (`SM`), Cancale (`CA`, par défaut) et Granville
(`GR`). Seul `CA26.TXT` est fourni. Pour une autre localité ou une autre année, produisez le fichier à partir de la
source de prévisions de votre choix, en respectant ses conditions d'utilisation. Pour une nouvelle année, pensez
aussi à changer les noms de fichiers dans `TIDE_LOC_FILES` (`260227HorlogeluneV30.ino`).

[← Le câblage](02-cablage.md) · [Suite : le téléversement →](04-televersement.md)
