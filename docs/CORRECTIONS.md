# Corrections apportées au code d'origine

| # | Problème dans le code d'origine | Correction |
|---|---|---|
| 1 | **Logique de classification inversée** : `pulseIn()` renvoie une *période* (courte = lumière forte), mais le code testait `normalizedR > 0.7` et `R > G + 0.2` comme s'il s'agissait d'une intensité. Un objet rouge donnait donc un R *faible* et n'était jamais reconnu correctement. C'est très probablement la cause principale de la confusion vert/rouge. | Conversion en intensité relative `période_blanc / période_mesurée`, puis canal dominant avec un rapport `DOMINANCE_RATIO`. |
| 2 | **Étiquettes LCD inversées** : l'indice 1 (vert) était affiché « B » et l'indice 2 (bleu) « G ». | Affichage R / G / B cohérent avec les indices. |
| 3 | **Bouton de calibration sur D10 jamais configuré** (`pinMode` absent) et absent du tableau de câblage → broche flottante, calibration aléatoire. | `pinMode(PIN_BUTTON, INPUT_PULLUP)`, bouton entre D10 et GND, ajouté au câblage. |
| 4 | **Échelle de fréquence à 100 %** (`S0=S1=HIGH`) avec un commentaire « 100 » ; périodes très courtes donc peu précises avec `pulseIn`. | Échelle 20 % (`S0=HIGH, S1=LOW`), recommandée pour Arduino. |
| 5 | **`pulseIn()` sans timeout** : blocage 1 s si le capteur ne répond pas, et valeur 0 → division par zéro. | Timeout de 30 ms ; 0 traité comme « très sombre » ; protection des divisions. |
| 6 | **Un même objet compté en boucle** tant qu'il restait devant le capteur. | Détection de présence + verrou `objectHandled` jusqu'à ce que l'objet parte. |
| 7 | **Pas de confirmation** : une seule lecture bruitée déclenchait un tri. | `CONFIRM_READINGS` lectures identiques consécutives. |
| 8 | Pas de temps de stabilisation après changement de filtre S2/S3. | `delay(FILTER_SETTLE_MS)` dans `readChannel()`. |
| 9 | Constantes `BLACKLEVELTHRESHOLD`, `COLORDIFFTHRESHOLD`, `colorThresholds[]` définies mais **jamais utilisées**. | Supprimées, remplacées par `MIN_INTENSITY` et `DOMINANCE_RATIO`. |
| 10 | Compteur de pile : `counts` repassait à 0 au 12ᵉ objet, donc 12 n'était jamais affiché. | Compteur de 1 à 12, nouvelle pile au 13ᵉ objet. |
| 11 | Erreurs de syntaxe dans le rapport : `#include` sans `#`, `LiquidCrystalI2C.h` au lieu de `LiquidCrystal_I2C.h`, tableaux `= 5, 6, 7 ;` sans accolades, `pos–` au lieu de `pos--`, `&&` / `||` manquants, `#define` collés (`SAMPLECOUNT7`). | Code reécrit proprement (les erreurs viennent en partie de la mise en page LaTeX). |
| 12 | Table 3.1 : le servo en D7 est nommé « Gate Servo » alors que le code et le texte parlent de 3 servos par couleur (R, G, B). | Documenté : D5 = rouge, D6 = vert, D7 = bleu. |
| 13 | Table 2.3 du rapport : colonnes S1/S0 inversées pour 2 % et 20 %. D'après la fiche technique : `S0=H,S1=L` → 20 % ; `S0=L,S1=H` → 2 %. | À corriger dans le rapport. |
| 14 | Servos alimentés par le 5 V de l'Arduino (risque de reset). | Recommandation d'alimentation externe + GND commun + condensateurs. |
| 15 | Mouvement du servo avec boucles dupliquées. | Fonction unique `sweepServo()`. |

> Le code n'a pas pu être testé sur le matériel ici : les seuils (`MIN_INTENSITY`, `DOMINANCE_RATIO`) sont à ajuster avec le moniteur série.
