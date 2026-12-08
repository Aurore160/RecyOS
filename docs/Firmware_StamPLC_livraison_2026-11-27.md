# Firmware StamPLC M5Stack K141 — dossier de livraison (état du 27/11/2026)

Projet `firmware_m5stack/` (ESP-IDF 5.5.6, ESP32-S3), dépôt RecyOS, branche `M5stack`. Auteur : CTO Recystation. Ce document décrit ce que fait le firmware vu du CM5 et ce qu'il faut régler ou vérifier avant de le livrer.

## 1. Principe
Le CM5 décide **quand** ; le StamPLC décide **comment** et peut **refuser**. Liaison UART1 921 600 bauds (TX = G9, RX = G11), trames COBS + Protobuf + CRC16, contrat v3. Heartbeat 2 s dans les deux sens ; SensorReport et ActivityStatus toutes les 500 ms.
Le CM5 muet (aucun heartbeat pendant 120 s après le démarrage, décision du 28/11, 5 s ensuite) : reset du CM5 par G41, écran « HORS SERVICE », LED magenta, actionneurs interdits.

## 2. Comportement des commandes (Ack)
| Commande | Règle |
|---|---|
| EMERGENCY_STOP | toujours acceptée, verrouille l'urgence |
| CLEAR_EMERGENCY | OK ; refusée tant que DI1 n'est pas rétablie (si le bouton est câblé) ; refait perdre le HOME |
| READ_SENSORS, SET_TIME, SET_LED | acceptées ; READ_SENSORS : BUSY si moins d'une seconde après la précédente ; SET_LED : composantes > 255 = INVALID, `led_id` = 0 ; SET_TIME : INVALID hors 2000–2099 |
| Autres commandes en urgence | REFUSED_EMERGENCY ; CM5 muet : REFUSED_MODE |
| SET_MODE | INVALID hors 1–3 ; BUSY si cycle actif ; retour en NORMAL depuis la maintenance sans HOME : REFUSED_NOT_HOMED |
| HOME | BUSY si cycle actif |
| SORT_WASTE (1–3), START_COMPACTION (1 ou 3) | NORMAL seulement (REFUSED_MODE), HOME fait (REFUSED_NOT_HOMED), BUSY si cycle actif ; compactage : INVALID si course non mesurée ou plafond de cycles (2) atteint, BUSY si le vérin doit refroidir |
| ABORT_CYCLE | arrête cycle ou essai |
| SET_CHARGE_PORT | port 1 seul (un relais DO3 pour les deux convertisseurs USB) |
| SET_OUTPUT | sortie 2 (barre LED, DO2) seule ; refusée en VIDAGE ; le ventilateur (DO1) n'obéit qu'au StamPLC |
| TEST_ACTUATOR | maintenance seulement ; chariot ≤ 100 mm à 25 mm/s, servo 0–90°, vérins via la garde, un essai à la fois, 5 s maximum ; arrêtés par abort, urgence ou silence du CM5 |

Alertes émises : BATTERY_LOW (WARNING), NOT_HOMED (WARNING : homing échoué, ou urgence effacée), MOTOR_FAULT, urgence, DEGRADED_MODE. Sans source (pas de capteur) : TRAPDOOR_JAMMED, MOTOR_OVERCURRENT, COMPACTION_OBSTACLE ; `trapdoor_closed` reste invalide. (voir `logique_pb.c`).

## 3. Mesures (SensorReport)
Une mesure absente ou périmée n'est jamais « 0 » : son bit de `valid_mask` est à 0.
| Mesure | Source | Remarque |
|---|---|---|
| Présence | RCWL-0516 via PCF8574T | filtre 3 lectures, maintien 5 s |
| Niveaux ×3 | JSN-SR04T via PCF8574T | un bac par 500 ms, valeur périmée au-delà de 5 s ; corrigée par la température de l'air si le BME680 répond |
| Tension / courant | INA226 (0x40) | courant invalide tant que `INA226_R_SHUNT_MOHM = 0` |
| Température / humidité (zone technique) | BME680 (un seul, 0x76 ou 0x77, alimenté en 5V_OUT) | **absent du bus à ce jour** : invalide, pas un défaut |
| Inclinaison de la borne | MPU6050 — **ÉCARTÉ pour le moment** (`MPU6050_ACTIF = 0`, décision du 28/11 : à intégrer avec les autres composants une fois le test validé) | idem |
| DI1–DI8, charge USB, urgence | AW9523B | |
`fault_flags` [PROPOSITION, décision P10] : bit 0 bus I2C, bit 1 INA226, bit 2 LM75B (température de la carte, hors SensorReport), bit 3 batterie basse.

## 4. Sorties
- **Ventilateur DO1** : régulé seul d'après le BME680 (`config_ventilateur.h`) ; éteint sans mesure valide, en urgence ou CM5 muet.
- **Barre LED DO2** et **charge USB DO3** : commandées par le CM5 selon les règles ci-dessus ; intervalle minimum de 1 s entre deux excitations d'un même relais.
- **Contacteur DO4** et **bouton d'urgence DI1** : câblés dans le code mais inactifs (`SEC_CONTACTEUR_PRESENT = 0`, `SEC_BOUTON_URGENCE_PRESENT = 0`).
- **Vérins** (relais IN1–IN4 du PCF8574T) : IN1+IN2 plastique, IN3+IN4 non recyclable, premier relais de chaque paire = sens 1 ; jamais les deux relais d'une paire, jamais deux vérins ensemble ; garde : 60 s par marche, 120 s par fenêtre de 20 min, 300 ms de pause avant inversion.
- **LED RGB interne** : urgence rouge > CM5 muet magenta > demande du CM5.

## 4 bis. Réglages à faire avant la livraison (fichiers de configuration)
| Constante | Fichier | Valeur actuelle | À faire |
|---|---|---|---|
| `SEC_VERIN_COURSE_PLASTIQUE_MS`, `_NON_RECYCLABLE_MS` | `config_securite.h` | 0 (compactage refusé) | mesurer avec `verin N S` au banc |
| `SEC_VERIN_MARCHE_MAX_MS` | `config_securite.h` | 60 s | relever si une course dépasse 60 s (décision de sécurité) |
| `INA226_R_SHUNT_MOHM` | `config_ina226.h` | 0 | fiche K141 ou mesure |
| `BATTERY_LOW_SEUIL_V` | `config_periodes.h` | 1,5 V (décision du 28/11) | à confirmer : le bus est à 24 V, 1,5 V ne se déclenche presque jamais |
| `VENTILO_*` | `config_ventilateur.h` | proposition ; BME680 muet = ventilateur éteint (décision du 28/11) | valider les seuils |
| `SEC_BOUTON_URGENCE_PRESENT`, `DI1_PRESENT_QUAND_FERME` | `config_securite.h`, `config_sorties.h` | 0 / 1 | au câblage du bouton |
| `SEC_CONTACTEUR_PRESENT`, `DO4_EXCITE_POUR_ALIMENTER` | idem | 0 / 1 | au câblage du contacteur |
| `BME680_ADRESSE_*`, `MPU6050_ADRESSE_*` | `config_bme680.h`, `config_mpu6050.h` | 0x76/0x77, 0x68/0x69 | une fois les puces localisées |

## 5. Construire et vérifier
1. Tests PC : `bash test/lancer_tous.sh` (depuis `firmware_m5stack/`) — doit finir par « TOUT EST VERT ».
2. Build de banc (console active) : `idf.py build 2>&1 | Tee-Object -FilePath build.log`, flash : `idf.py -p COM12 flash 2>&1 | Tee-Object -FilePath flash.log`.
3. **Build de livraison** (console désactivée) : `outils/build_livraison.ps1`, puis flasher ; vérifier qu'`etat` n'existe plus et que le démarrage est identique.

## 6. Check-list banc avant livraison
- [x] (vérifié le 28/11) Relais des vérins à vide : `cm5 1`, `mode 3`, `essai 3 1 2000`, `essai 3 -1 2000`, `essai 4 1 2000`, `essai 4 -1 2000` ; noter quel relais IN1–IN4 claque ; corriger la table si le sens est inversé.
- [ ] Courses des vérins mesurées (`verin N S`), reportées dans la configuration.
- [ ] DI : signal réel 5–36 V ; polarité confirmée.
- [ ] BME680 et MPU6050 localisés sur le bus (balayage I2C) ; ventilateur essayé en chauffant.
- [ ] Seuil de batterie, shunt INA226.
- [ ] Mise à jour OTA réelle (jamais essayée), rollback.
- [ ] Silence du CM5 : reset G41 observé, écran HORS SERVICE, retour à la normale quand le CM5 revient.
- [ ] Test avec un vrai CM5 (direction StamPLC → CM5 jamais vérifiée).
