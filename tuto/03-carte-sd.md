# 3. La carte SD : images de la lune et marées

Formatez la carte en **FAT16 ou FAT32** et copiez-y à la racine le contenu du dossier
[`arduino/260227HorlogeluneV30/sd/`](../arduino/260227HorlogeluneV30/sd/). Tout est à la racine, sans dossier.

```
CA26.TXT, CA27.TXT, SC27.TXT…   marées, un fichier par localité et par année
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
(`GR`). Sont fournis `CA26.TXT` (février à décembre 2026), `SC26.TXT`, `SM26.TXT`, `GR26.TXT` (décembre 2026) et, pour 2027 (janvier à novembre), `CA27.TXT`, `SC27.TXT`, `SM27.TXT` et
`GR27.TXT`. Pour une autre localité ou une autre année, produisez le fichier à partir de la
source de prévisions de votre choix, en respectant ses conditions d'utilisation.

Le convertisseur [`outils/marees.py`](../outils/marees.py) (Python 3, sans bibliothèque à installer) s'en charge :

```
python3 outils/marees.py
```

Choisissez la localité et l'année, collez les horaires copiés depuis un site ou un annuaire (ou ouvrez un fichier
`.txt`, `.csv` ou `.pdf`), puis **Ajouter aux marées**. On peut ajouter un mois après l'autre. Un aperçu du
marégramme permet de vérifier la lecture, et les contrôles signalent les jours manquants ou les incohérences.
**Enregistrer** produit le fichier `XXAA.TXT`. Un annuaire de plusieurs localités (document `.odt` où chaque
localité commence par une ligne `------- Saint Malo`, puis mois, jours et lignes `Marée haute 02h02 9.28m`) est
reconnu : toutes ses localités sont lues d'un coup, et **Enregistrer toutes les localités** écrit un fichier par
localité. Il accepte les dates (`14/02/2026`, `samedi 14 février 2026`, en-tête
de mois puis `Sam. 14`…), les heures (`05:12`, `05h12`), les types (`PM`/`BM`, pleine/basse mer ; sinon déduits des
hauteurs), les hauteurs (`9,91 m`) et les coefficients. En ligne de commande :

```
python3 outils/marees.py --code CA --annee 2027 source.txt -o CA27.TXT
python3 outils/marees.py --annuaire "marees 2027.odt" --annee 2027 -d donnees
```

L'horloge choisit le fichier d'après son année : `CA27.TXT` en 2027, `CA28.TXT` en 2028… Pour une nouvelle année,
il suffit de déposer les nouveaux fichiers sur la carte, sans toucher au sketch. Le soir du 31 décembre, la
première marée de l'année suivante n'est pas encore connue : l'écran ne montre pas de marée suivante jusqu'à
minuit.

[← Le câblage](02-cablage.md) · [Suite : le téléversement →](04-televersement.md)
