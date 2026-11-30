# Banc de test StamPLC K141 (24/11/2026)

Quatre petits projets ESP-IDF **indépendants du firmware** (`firmware_m5stack/` n'est pas touché), à téléverser un par un dans le StamPLC pour lire le moniteur série. Écrits pour ESP-IDF v5.5.6 (API I2C « i2c_master »). **Non compilés avec ESP-IDF** : seule la syntaxe a été contrôlée avec des en-têtes factices ; coller les erreurs éventuelles.

| Projet | Sert à | Écrit sur le matériel ? |
|---|---|---|
| `t1_i2c` | Balayage I2C : **adresse du PCF8574T** (attendue 0x20), 5 puces internes, INA226 (tension d'alimentation), LM75B (température) ; niveau de G9, G11, G40, G41 | Non (lecture seule) |
| `t2_pcf` | PCF8574T : repos 0xF1, test des 3 broches RX des JSN (P1 à P3), lecture de P0 (RCWL-0516) | Oui : RX des JSN seulement ; **relais P4 à P7 jamais excités** (bit forcé à 1) |
| `t3_jsn` | **JSN-SR04M-2** : délai et largeur d'écho, distance, médiane, par capteur | RX seulement |
| `t4_reset` | État des broches au démarrage ; impulsion de reset du CM5 sur G41 (**désarmée par défaut**) | Seulement si `BANC_RESET_ARME` = 1 |

## Utilisation (dans un terminal ESP-IDF, pour chaque projet)
```
cd ...\RecyOS\banc_test\t1_i2c
idf.py set-target esp32s3
idf.py -p COMx flash monitor
```
`COMx` = le port du StamPLC (USB-C). Quitter le moniteur : Ctrl+]. Le projet `firmware_m5stack` n'est pas modifié : on reflashera le vrai firmware ensuite.
Chemin long (Windows) : si CMake se plaint de chemins de plus de 250 caractères, copier le dossier du projet vers un chemin court (ex. `C:\bt\t1_i2c`).

## Ordre conseillé
1. **T1** (le plus important) : recopier la ligne `RESULTAT`. Si le PCF8574T n'est pas à 0x20, le dire : le miroir et le câblage v0.33 sont à corriger.
2. **T2** : toutes les broches RX « OK » ? Un « KO : reste à 0 » avec le capteur branché signifie que l'entrée RX du JSN tire la ligne (le PCF8574 ne donne que ~100 µA à l'état haut) : à corriger avant T3.
3. **T3** avec un mur plat : mesurer à 30, 50, 60, 70, 90 cm et noter la distance réelle. Si rien au-delà de 60 cm : la fiche (600 mm) est juste. Essayer aussi `BANC_PAUSE_MS` = 60 (pause supposée par le firmware).
4. **T4** : relever l'état de G41 au démarrage ; n'armer le reset que CM5 branché, quand on veut chronométrer le redémarrage.

## Ce qu'on en tire (à reporter dans `docs/TODO_firmware_2026-11-24.md` §5)
- Adresse du PCF8574T (P18) → `config` du miroir.
- Portée réelle, pause entre mesures, largeur de l'impulsion sur RX, détection du front sur TX (niveau ≈ 2,7 V marginal) → `config_jsn.h`, `config_niveau.h`.
- État de G41 / G40 au démarrage ; durée d'impulsion et délai de démarrage du CM5 → `config_securite.h`.

## Tests moteurs (ajoutés le 25/11/2026) — à faire APRÈS T1–T4

| Projet | Contenu | Brochage |
|---|---|---|
| `t5_nema` | Nema 23 + MKS SERVO57A seuls : EN libre/bloqué, quart de tour aller-retour, rampe de fréquence | STEP Port A G1, DIR Port C G4, EN Port C G5 |
| `t6_servo` | Servo MG996R seul : étalonnage 1000–2000 µs, balayage, positions ferme/ouvert | signal Port A G2 |
| `t7_nema_servo` | Les deux : phase 1 séquentielle, phase 2 simultanée (pire cas, surveille le redémarrage/brownout) | G1, G4, G5, G2 |

Alimentation : MKS « 5V » de J3 et servo sur le 5 V logique (XL4016), JAMAIS sur le 5V_OUT du StamPLC ; VIN du MKS sur le module 23,4 V mesuré à vide avant ; GND commun ; condensateur 470–1000 µF au servo.
Réglages en tête de `banc_moteur.h` : `BANC_EN_ACTIF` (0, polarité NON vérifiée MK2), `BANC_MICROPAS` (16, SUPPOSÉ).
Usage identique : `idf.py set-target esp32s3` puis `idf.py -p COMx flash monitor`. Non compilé avec ESP-IDF (vérification de syntaxe seulement).

## Résultats (25/11/2026)
- **T1 réussi** : balayage I2C = 0x20 (PCF8574T, A0 à A2 côté 0), 0x32, 0x40, 0x43, 0x48, 0x59 (6 périphériques) ; INA226 ≈ 4,47 V (alimentation USB), LM75B ≈ 31 °C. Point P18 clos. Reste à faire : T2, T3 (portée JSN), T4 (G41), puis T5 à T7.
