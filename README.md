# 🎨 Machine de triage par couleur à base d'Arduino

Projet de fin de cycle – Licence Électronique, Université Mohamed Seddik Ben Yahia – Jijel (2024-2025).

Prototype qui détecte la couleur (rouge, vert ou bleu) d'objets avec un capteur **TCS230/TCS3200**, les trie avec **3 servomoteurs SG90**, allume une **LED** de la couleur détectée et affiche le comptage sur un **LCD 16×2 I2C**.

> *English summary: Arduino UNO colour-sorting prototype (TCS230/TCS3200 sensor, 3 SG90 servos, I2C LCD, indicator LEDs). Sketch in `color_sorter/color_sorter.ino`, list of fixes in `docs/CORRECTIONS.md`.*

## Photos du prototype

<p align="center">
  <img src="images/test-tri-cubes.jpg" height="380" alt="Test de tri : cubes bleu, vert et rouge dans leurs bacs">
  <img src="images/vue-3d-prototype.jpg" height="380" alt="Vue d'ensemble du prototype">
</p>

| Vue | Description |
|---|---|
| ![Test de tri](images/test-tri-cubes.jpg) | **Test de tri** : cubes bleu, vert et rouge triés dans leurs compartiments, LEDs de signalisation sur le capot. |
| ![Vue d'ensemble](images/vue-3d-prototype.jpg) | **Vue d'ensemble** : tapis roulant, capteur TCS230 dans son tunnel noir, 3 servos avec bras déflecteurs. |
| ![Vue de dessus](images/vue-dessus-fermee.jpg) | **Vue de dessus (capots fermés)**. |
| ![Électronique](images/vue-dessus-electronique.jpg) | **Électronique** : Arduino UNO, breadboard, condensateurs, et boîtier de piles (4 × AA) pour l'alimentation du moteur du tapis. |

## Auteurs
- Keddam Yahia
- Bousendal Chouaib
- Bouhanika Idris

**Encadrement :** Riad Remmouche, Toufik Benkedidah, Morad Grimes (Université de Jijel)

## Matériel
| Composant | Quantité |
|---|---|
| Arduino UNO R3 | 1 |
| Capteur de couleur TCS230 / TCS3200 | 1 |
| Servomoteur SG90 | 3 |
| LCD 16×2 + module I2C PCF8574 | 1 |
| LED rouge, verte, bleue + résistances 220 Ω | 3 |
| Bouton poussoir (calibration) | 1 |
| Alimentation externe 5 V (≥ 1 A) pour les servos | 1 |
| Condensateurs (≈ 470 µF) pour les servos | 1-3 |

## Câblage

| Composant | Broche Arduino |
|---|---|
| TCS230 S0 / S1 | D2 / D3 |
| TCS230 S2 / S3 | D4 / D8 |
| TCS230 OUT | D9 |
| TCS230 VCC / GND | 5V / GND |
| Servo Rouge | D5 |
| Servo Vert | D6 |
| Servo Bleu | D7 |
| LED Rouge / Verte / Bleue | D11 / D12 / D13 (via résistance, cathodes à GND) |
| Bouton de calibration | D10 → GND (pull-up interne) |
| LCD I2C SDA / SCL | A4 / A5 |
| LCD VCC / GND | 5V / GND |

⚠️ **Alimentation des servos** : alimentez-les avec une source 5 V externe, **GND commun** avec l'Arduino. Les alimenter depuis la broche 5V de l'Arduino provoque des resets et des lectures instables.

## Installation
1. Installer l'[IDE Arduino](https://www.arduino.cc/en/software).
2. Menu *Outils → Gérer les bibliothèques* : installer **LiquidCrystal I2C** (Frank de Brabander).
3. Ouvrir `color_sorter/color_sorter.ino`, choisir *Arduino Uno*, téléverser.
4. Si l'écran reste vide, remplacer l'adresse `0x27` par `0x3F` (ou lancer un scanner I2C).

## Utilisation
1. Mettre sous tension : l'écran affiche *Place WHITE and press button*.
2. Placer un objet **blanc** devant le capteur et appuyer sur le bouton (calibration).
3. Présenter les objets : la LED correspondante s'allume, le servo trie l'objet, le LCD affiche le comptage `R1:3  G1:0 / B1:2` (lettre + n° de pile + nombre d'objets dans la pile, 12 par pile).
4. Ouvrir le moniteur série (9600 bauds) pour voir les intensités R/G/B et ajuster les seuils.

## Réglage des seuils (en haut du `.ino`)
| Paramètre | Rôle |
|---|---|
| `MIN_INTENSITY` | en dessous, on considère qu'il n'y a pas d'objet |
| `DOMINANCE_RATIO` | le canal dominant doit dépasser le second d'au moins ce facteur |
| `CONFIRM_READINGS` | nombre de lectures identiques avant de trier |
| `SERVO_ACTIVE_POS` | angle de chaque servo en position de tri |

## Limites connues (voir le rapport)
- Sensibilité à la lumière ambiante : prévoir un carter qui isole le capteur.
- Le TCS3200 distingue difficilement les teintes proches (vert / rouge) : placer l'objet toujours à la même distance (≈ 1-2 cm).
- Pistes d'amélioration : capteur TCS34725, éclairage contrôlé, calibration multi-références, commande du tapis roulant.

## Structure du dépôt
```
color_sorter/color_sorter.ino   Code Arduino corrigé
images/                         Photos du prototype
docs/CORRECTIONS.md             Erreurs du code d'origine et corrections
LICENSE                         Licence MIT
```

## Licence
MIT – voir [LICENSE](LICENSE).
