# Écarts entre le contrat StamPLC ↔ CM5 et le firmware — à signaler à la CEO (28/11/2026)

Document de travail du CTO. Les décisions déjà prises par le CTO sont indiquées ; chaque ligne « Décision demandée » attend la CEO (ou le CM5). Source : `ContratCM5RPI/contrat.proto`, firmware `firmware_m5stack/` (commit du 28/11), `docs/Specification_CM5_RecyOS_v0.6.md`.

## 1. Écarts qui demandent une décision

| # | Sujet | Contrat / spec CM5 | Firmware StamPLC | Décision demandée |
|---|---|---|---|---|
| 1 | Angle du servo (`TEST_ACTUATOR`) | 0 à 180° | 0 à 90° (butées logicielles ; course mécanique de la trappe) | Fixer la plage réelle de la trappe (contrat ou firmware à aligner) |
| 2 | Fin d'un essai de maintenance | Le CM5 attend `duration_ms` puis suppose l'essai fini | Aucun message de fin d'essai (décision du CTO) ; l'essai s'arrête seul, ou par abort / urgence | Le CM5 doit se fier à `duration_ms`, ou le contrat doit ajouter un message de fin |
| 3 | Chocs et vandalisme (MPU6050) | Seul `tilt_deg` existe | MPU6050 écarté pour le moment ; un choc violent rendrait l'inclinaison invalide plutôt que de le signaler | Ajouter un champ ou une alerte « choc » si la détection de vandalisme est voulue |
| 4 | `fault_flags` (décision P10) | Bits « à définir » | Proposition appliquée : bit 0 bus I2C, bit 1 INA226, bit 2 LM75B (carte), bit 3 batterie basse | Valider ou remplacer ces bits |
| 5 | Démarrage du CM5 | Spec v0.6 : 90 s | **120 s, décision du CTO (28/11)** | Aligner la spec CM5 sur 120 s |
| 6 | Garde du tri | Garde CM5 de 35 s | Limite avant défaut 32,7 s (marge 2,3 s) | Confirmer que la marge convient |
| 7 | Lissage du niveau | Spec CM5 : 2,5 s | Environ 7,5 s (un bac mesuré par 500 ms) | Accepter 7,5 s ou changer la cadence |
| 8 | Ventilateur DO1 | `SET_OUTPUT` peut citer `OUTPUT_FAN` | **Refusé en `ACK_INVALID`** : seul le StamPLC commande le ventilateur (décision du 17/11) | Reporter dans la spec v0.7 : `SET_OUTPUT` ne sert qu'à DO2 (éclairage) |
| 9 | Seuil de batterie basse | `ALERT_BATTERY_LOW` | Seuil 1,5 V (décision du CTO) : ne se déclenche presque jamais sur un bus à 24 V | Fixer le vrai seuil avec le type de batterie |

## 2. Éléments du contrat sans source de mesure aujourd'hui

| Élément | Cause | Ce qui le débloque |
|---|---|---|
| `bus_current_a` (`VALID_COURANT_BUS`) | Résistance du shunt de l'INA226 inconnue | Valeur du shunt (fiche K141 ou mesure) |
| `ALERT_MOTOR_OVERCURRENT`, `ALERT_COMPACTION_OBSTACLE`, `RESULT_OBSTACLE` | Il leur faut le courant et un seuil | Le shunt, puis un seuil décidé |
| `trapdoor_closed` (`VALID_TRAPPE`), `ALERT_TRAPDOOR_JAMMED` | Aucun capteur de position de la trappe : la position n'est que commandée | Un capteur de position et une entrée libre |
| `temperature_c`, `humidity_pct` | BME680 jamais vu sur le bus (pilote prêt) | Câblage à contrôler : 5V_OUT, pull-ups, adresse 0x76 / 0x77 |
| `tilt_deg` | MPU6050 écarté pour le moment (pilote prêt, `MPU6050_ACTIF = 0`) | Réactivation après validation des autres composants |
| `COMPACTION_FAULT` | Jamais utilisé : un compactage interrompu est un résultat, pas un état | Aucune action |

Un capteur absent n'est jamais rendu comme « 0 » : son bit de `valid_mask` reste à 0.

## 3. Comportements précisés pendant ce chantier (à intégrer à la spec CM5 v0.7)
- `ALERT_NOT_HOMED` (WARNING) : émise après un homing échoué du pilote et après l'effacement de l'urgence ; **pas** pour un essai de maintenance, ni pour un homing arrêté par l'urgence, un `ABORT_CYCLE` ou le silence du CM5.
- Ventilateur : régulé par le StamPLC d'après le BME680 de la zone technique ; **éteint** si le BME680 est muet (décision du CTO, 28/11) ; le CM5 ne met jamais la borne hors service pour cause de température.
- `SET_LED` : LED interne du StamPLC, `led_id` = 0 ; composantes > 255 refusées (`INVALID`) ; priorité urgence (rouge) > CM5 muet (magenta) > demande du CM5.
- Vérins : IN1 + IN2 = plastique, IN3 + IN4 = non recyclable, sens 1 sur le premier relais (vérifié à vide le 28/11) ; `START_COMPACTION` reste refusée (`INVALID`) tant que les courses des vérins ne sont pas mesurées.
- Intervalle minimum de 1 s entre deux excitations d'un même relais (refus temporaire, jamais de coupure retardée).

## 4. Rappel : reste au banc (CTO)
Sens réel des vérins avec charge, courses (`verin N S`), signal réel sur une DI, localisation du BME680, mise à jour OTA réelle, test avec un vrai CM5 (le sens StamPLC → CM5 n'a jamais été vérifié).
