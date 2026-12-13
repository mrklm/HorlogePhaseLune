# 2. Le câblage

![Schéma de câblage](images/14-cablage.jpg)

L'écran se branche sur le shield, et le shield sur le Mega. Le shield occupe une grande partie des broches, y compris
certaines qu'il n'utilise pas. Pour récupérer le +5 V, la masse, les broches A7, A8, A9, la broche 12 et les broches
SDA / SCL, il faut **souder les fils sous le Mega**, côté composants opposé au shield.

## Raccordements

| Élément | Broche du module | Broche du Mega |
| --- | --- | --- |
| Écran TFT (via le shield) | — | 38, 39, 40, 41 (tactile : 6, 5, 4, 3, 2) |
| Lecteur SD (sur le shield) | CS | 53 |
| RTC DS1307 | VCC | +5 V |
| | GND | GND |
| | SDA | 20 (SDA) |
| | SCL | 21 (SCL) |
| DHT22 | VCC (+) | +5 V |
| | DATA | 12 |
| | GND (−) | GND |
| Bouton Menu | une patte / l'autre | A7 / GND |
| Bouton + | une patte / l'autre | A8 / GND |
| Bouton − | une patte / l'autre | A9 / GND |
| ESP32 (option) | RX2 (GPIO16), via un pont diviseur | 18 (TX1) — voir [l'option ESP32](08-esp32.md) |

## Remarques

- **Boutons :** ils relient simplement la broche à la masse. Le sketch active la résistance de tirage interne
  (`INPUT_PULLUP`), il n'y a donc aucune résistance à ajouter.
- **DHT22 :** la plupart des modules sur petite carte ont déjà leur résistance de tirage. Si vous utilisez le
  capteur nu (4 pattes), ajoutez une résistance de 10 kΩ entre DATA et +5 V.
- **RTC :** sur le Mega, l'I2C est sur les broches 20 et 21, pas sur A4 / A5 comme sur un Uno.
- **Capteur dans le boîtier :** placez le DHT22 loin du régulateur du Mega et de l'écran, qui chauffent. Dans
  l'original, il est derrière une grille d'aération en façade. Une correction de −0,6 °C est appliquée dans le sketch
  (`TEMP_CAL_OFFSET`) : ajustez-la avec un thermomètre de référence.

[← Le matériel](01-materiel.md) · [Suite : la carte SD →](03-carte-sd.md)
