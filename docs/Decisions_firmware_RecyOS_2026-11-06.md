# RecyOS — décisions firmware (6 novembre 2026)

Décisions du CTO du 06/11 : P4, P8, P14 et PCA9548A tranchés.
Source : « RecyOS – points à trancher et ajustements » (16 points) et « Prérequis firmware ».
Légende : **Proposé** = recommandation appliquée ou prête, à valider par le CTO. **À trancher** = décision du CTO, avec ce qu'il faut pour décider.

## A. Matériel et sécurité

| Réf. | Sujet | Statut | Décision / ce qu'il faut |
|---|---|---|---|
| P1 | Broche de reset du CM5 | **Décidé le 08/11** | Deux couches : (1) chien de garde matériel de Linux sur le CM5 (côté CM5) ; (2) reset par le StamPLC après 5 s sans heartbeat, sur GPIO.EXT broche 16 (G41) (corrigé le 17/11 : la broche 10 = G14 est l'interruption des puces I2C du StamPLC, non libre), en collecteur ouvert avec un petit transistor, haute impédance par défaut, jamais au 3,3 V. Limite de 3 resets en 10 minutes, puis « Hors service » avec événement et nouvelle tentative après 30 minutes. Le repli du déclencheur des JSN-SR04T sur une broche GPIO.EXT est abandonné (repli : VL53L0X). La carte porteuse du CM5 doit donner accès à la broche de reset (GLOBAL_EN, à confirmer dans la fiche technique). Niveau de tension à vérifier au banc. |
| P2 | Ligne d'arrêt d'urgence CM5 ↔ StamPLC | **Décidé le 08/11** | Pas de broche dédiée en V1 : arrêt d'urgence = DI1 (contact NF) + commande UART `CMD_EMERGENCY_STOP`. Le contact NF du bouton est aussi câblé en série avec l'alimentation des actionneurs (coupure matérielle, indépendante du firmware). Bouton accessible au technicien depuis l'intérieur du coffret. Sa mise en place est décidée et réalisée à la fin de la conception, sans bloquer le firmware. |
| P3 | Comportement de l'arrêt d'urgence | **Décidé le 08/11** (appliqué au contrat) | Arrêt verrouillé ; DO4 coupe la puissance pour les arrêts décidés par le logiciel ; redémarrage seulement après réarmement physique de DI1 ET `CMD_CLEAR_EMERGENCY` du CM5 ; retour à la référence (homing) obligatoire avant tout tri ; un cycle de compactage interrompu compte comme avorté. |
| P4 | Mode dégradé si le CM5 ne répond plus | **Décidé le 06/11 : accepté** | Le StamPLC arrête les actionneurs, affiche « Hors service » sur son LCD 1,14″ (dans le coffret), reset le CM5 après 5 s puis attend. Conséquence : le citoyen ne voit rien sur le grand écran (piloté par le CM5). Le CTO accepte. Le texte « écran 12″ allumé avec Hors service » n'a pas été retrouvé dans les documents actuels (BOM v8.0, rapport BOM v7.4, mapping v1.3) : il vient d'une ancienne version. |
| P5 | Montage du Nema 23 | **Décidé le 08/11** | Un seul firmware pour le MKS SERVO57A (nominal, encodeur intégré, entrées 3,3 V) et le DM542 (secours). Réglages de configuration dans `config_nema.h` : polarité de EN, fréquence STEP maximale (20 kHz), largeur d'impulsion et délai DIR → STEP. Étage de décalage 3,3 V → 5 V pour le DM542 seulement si le secours est utilisé. G2 réservée à une éventuelle alarme du MKS (selon la fiche). M18 de homing conservé sur DI6 (l'encodeur ne donne pas de repère absolu). Origine : côté moteur, contre la paroi entre la zone technique et la zone des bacs, donc côté ouverture de dépôt (position 0). |
| P6 | Séquence mécanique de tri | **Partiellement décidé le 06/11** | Rôle du servo MG996R (CTO) : ouvrir le bas de la trappe pour laisser tomber le déchet dans le bac. Séquence : chariot sous l'ouverture, chariot au-dessus du bon bac, servo ouvre le fond, déchet tombe, servo referme, retour. Séquence confirmée par le CTO le 06/11 et codée (`logique/tri.c`) ; valeurs provisoires dans `config_tri.h`, à valider ou changer par le CTO puis à mesurer au banc. Reste à fournir par le concepteur : angles ouvert/fermé et butées, durée d'ouverture, ratio pas par mm, course utile validée (≈ 92 cm sur rail de 1 050 mm), vitesse max. |
| P7 | Fin de course et blocage des vérins | **Décidé le 06/11** | Fins de course internes aux YH-523D (hypothèse confirmée par le CTO) : DI2 à DI5 libres, un seul M18 pour le homing. Protection : durée maximale par cycle (paramètre) + courant du bus. Courant à rotor bloqué à mesurer au banc. |
| P8 | Courant par moteur | **Décidé le 06/11 : courant du bus** | Pas de courant par moteur en V1 (INA226 = bus global). Champ `bus_current_a` dans le contrat v2. |

## B. Contrat de communication (appliqué dans `contrat.proto` v3)

| Réf. | Sujet | Statut | Décision |
|---|---|---|---|
| P9 | Cadrage UART | **Validé le 08/11** | Garder COBS + 0x00 ; ajouter un CRC-16 par trame des deux côtés et une taille maximale (le message le plus gros fait 116 octets ; plafond à fixer, par ex. 256). **Pas encore implémenté** dans `transport.py`. |
| P10 | Contenu du rapport capteurs | **Validé le 08/11** (appliqué) | Rapport complet à 500 ms : 3 bacs, courant du bus, tension batterie, trappe, arrêt d'urgence, présence, température, humidité, inclinaison, DI, ports USB, drapeaux de défaut, `valid_mask` (un capteur absent n'est pas « 0 % »). À valider champ par champ. |
| P11 | Capteurs de niveau en PoC | **Décidé le 09/11 (T6)** | Couche capteur de niveau à deux pilotes (JSN-SR04T pour le PoC, VL53L0X pour la V1) ; ne coder que le JSN-SR04T. Cycle ultrason bac par bac, pas « 10 ms ». |
| P12 | Identifiants des bacs | **Validé le 08/11** (appliqué) | Énumération `BAC_PLASTIQUE`, `BAC_PAPIER`, `BAC_NON_RECYCLABLE` ; la compaction du papier est refusée (`ACK_INVALID`). |
| P13 | Horodatage | **Validé le 08/11** (appliqué) | Temps de fonctionnement dans l'enveloppe ; le CM5 envoie l'heure au démarrage (`CMD_SET_TIME`) pour régler le RTC. |

## C. Organisation

| Réf. | Sujet | Statut | Décision / ce qu'il faut |
|---|---|---|---|
| P14 | Où vit le firmware | **Décidé le 06/11 : `firmware_m5stack/`** | Même dépôt, un seul `contrat.proto`. Le dossier garde le nom `firmware_m5stack/`. |
| P15 | Mise à jour du firmware | **Décidé le 09/11 (T7)** | V1 : table de partitions avec double partition OTA (flash 8 Mo) ; mise à jour par le CM5 via l'UART repoussée après le banc. |
| P16 | Calendrier | **À trancher** | La date du 6 novembre est atteinte. À fixer après les décisions P6, P10. |

## Autres décisions à prendre (documents « Prérequis »)

| Sujet | Qui décide | Ce qu'il faut |
|---|---|---|
| PCA9548A (BOM ×2, TD-01 ×2, spec ×1) | CTO | **Décidé le 06/11 : 0 en PoC, 1 en V1.** BOM v8.0, TD-01, mapping v1.3 et rapports alignés (la spec disait déjà ×1). |
| Tension max de la MKS SERVO57A (12-24 V, bus à 25,6 V nominal, ≈ 29 V en charge) | CTO | **Décidé le 06/11** : le CTO conçoit un stabilisateur 24 V avant la réception du moteur ; à valider au banc avant mise sous tension du Nema 23 (repli : DM542). **Précisé le 08/11 (T8)** : stabilisateur maison autour d'un LM2596-ADJ réglé à 23,4 V (charge maximale 2,5 A, MKS réglé d'abord à 1,5 A), module DC-DC du commerce en repli si les essais au banc échouent ; schéma et liste d'achat dans `06_HARDWARE/Alimentation_24V_MKS`. |
| Seuils et machine à états (60/70/75/80/95 %, cycles max) | CTO + CEO | **Décidé par la CEO (réponse du 17/10, reprise dans le fichier d'écarts, ligne T6, et vérifiée le 09/11)** : alertes au videur à 70, 80 et 95 % pour les bacs compactés ; compactage à 80 % ; 3 cycles maximum ; alerte rouge si le niveau reste au-dessus de 70 % après compactage ; aucun refus de dépôt. Papier : valeurs supposées 70/85/95 %, à confirmer. |
| Catégories et règle de crédit sans pesée | CEO | Écrit de la CEO sur les 3 bacs et le papier. En attendant : dépôt = catégorie + horodatage, sans poids. |
| MQTT et backend | CTO | Une page : Mosquitto, Node.js / Express, topics, QoS, télémétrie, authentification. Sans effet sur le firmware du StamPLC. |

## Modifications faites le 6 novembre sur la branche `M5stack`

- `ContratCM5RPI/contrat.proto` : version 2 (valeurs 0 = `UNSPECIFIED` refusées, énumération `Bac`, rapport capteurs refondu, `CMD_CLEAR_EMERGENCY`, `CMD_SET_TIME`, version du firmware dans le heartbeat). Anciens numéros réservés.
- `contrat_pb2.py` et le code nanopb régénérés.
- `faux_mstack.py` : `session_id` tiré au sort, compteur d'Ack propre, refus des commandes invalides ; `test_client_recyos.py` adapté.
- Pas encore fait : CRC-16 (P9), `transport.py` par blocs et série, `.gitignore`, README, paquets Python, nettoyage de `Test/`, commandes du chariot et des vérins (P6, P7).

## Contrat v3 (08/11)
- `protocol_version` = 3. Ajouts : commandes `SORT_WASTE`, `HOME`, `SET_MODE`, `TEST_ACTUATOR`, `SET_OUTPUT`, `ABORT_CYCLE` ; message `ActivityStatus` (mode, référencé, états de tri et de compactage, résultats) ; statuts `ACK_REFUSED_MODE` et `ACK_REFUSED_NOT_HOMED` ; alertes `MOTOR_FAULT`, `CYCLE_TIMEOUT`, `NOT_HOMED`, `DEGRADED_MODE` ; heartbeat bidirectionnel (source, mode, compteur de resets du CM5).
- `CMD_OPEN_TRAPDOOR` retirée (numéro réservé). Principe : le CM5 décide quand, le StamPLC décide comment et refuse.
- Simulateur de référence : `ContratCM5RPI/faux_m5stack.py` (classe `EtatSimule`), tests dans `test_regles_v3.py`.

## BOM v8.1 (09/11, T9)
- Un seul M18 de homing (DI6), repris des 3 inductifs déjà achetés ; capacitif M18 retiré ; stabilisateur 24 V (LM2596) et module de repli ajoutés ; bouton d'arrêt d'urgence et contacteur de puissance DC 24 V ajoutés (à concevoir à la fin) ; leviers en stock affectés à l'interrupteur de porte, sur la bobine du contacteur. Fichier : `09_VALIDATIONS/BOM_RecyStation_v8.1.xlsx` de l'espace CTO.

## Capteurs de niveau (09/11, T6)
- Interface `capteur_niveau_ops_t` (composant `drivers`) avec deux pilotes : JSN-SR04T codé (PoC) et VL53L0X en coquille vide (V1, TD-01), choisis par `NIVEAU_CAPTEUR_TYPE` dans `config_niveau.h`.
- Module `niveau` (composant `logique`, testable sur PC) : 3 mesures par bac et par cycle, médiane, médiane glissante sur 5 cycles, compensation en température (BME680, 25 °C par défaut), mesure invalide (jamais « 0 % ») si pas d'écho, hors plage (zone aveugle de 20 cm) ou bac occupé par un tri ou un compactage. Un bac est vide à 5 % ou moins.
- Distances à vide et à plein : constantes provisoires (900 et 250 mm), calibration par commande en mode maintenance plus tard. Broches du JSN : `config_jsn.h`, à affecter d'après le mapping (-1 = non câblé).
- Le pilote JSN n'a pas pu être compilé avec ESP-IDF ici (seulement vérifié en syntaxe) : à compiler et essayer au banc. Reste à brancher la tâche de mesure au rapport capteurs (`valid_mask`).

## Mise à jour du firmware (09/11, T7)
- Flash de 8 Mo (fiche StamPLC v3.2). `firmware_m5stack/partitions.csv` : deux emplacements de 2 Mo (`ota_0`, `ota_1`), `otadata`, `nvs`, `phy_init` et 1 Mo de stockage. Retour arrière automatique activé dans `sdkconfig.defaults` : un nouveau firmware n'est validé (appel à `esp_ota_mark_app_valid_cancel_rollback`) qu'après démarrage, liaison avec le CM5 retrouvée et autotest réussi (`self_test_ok`). Cet appel reste à écrire avec le transport.
- PoC et banc : mise à jour par câble USB (`idf.py flash`).
- Mise à jour par le CM5 : après le banc. Elle demandera des messages de transfert (début, blocs, fin avec SHA-256) à ajouter au contrat ; seulement en mode maintenance, sans cycle en cours, arrêt d'urgence prioritaire (refus `ACK_REFUSED_MODE` sinon). Les numéros de champ à utiliser seront choisis à ce moment, sans réutiliser un numéro existant.
- Signature des firmwares (secure boot) et chiffrement de la flash : hors V1, irréversible, à décider avant un déploiement à grande échelle.
- Version : format `0xMMmmpppp` déjà utilisé dans le heartbeat (0x00010000 = 1.0.0).

## Délais du mode dégradé (09/11, vérification de non-chevauchement)
- Après un reset du CM5, la règle des 5 s sans heartbeat est suspendue pendant le délai de démarrage du CM5 (90 s, valeur supposée à mesurer), sinon le StamPLC relancerait le CM5 en boucle pendant son démarrage et épuiserait les 3 resets autorisés en 10 minutes. À implémenter dans `securite` (constante de configuration). On compte les resets, pas les silences.
- Le StamPLC conserve son mode (NORMAL, VIDAGE ou MAINTENANCE) pendant un reset du CM5 ; le CM5 se resynchronise sur le mode annoncé. Valeurs supposées : mode vidage 30 min au plus, mode maintenance 15 min d'inactivité. Détail dans `Specification_CM5_RecyOS_v0.3.md`.

## Fonctionnement global et durées (09/11)
- Création de `FonctionnementGlobal` et `SpecificiteSysteme` (`01_ARCHITECTURE/System`) : référence vivante du fonctionnement et des valeurs capitales.
- Décision du CTO : l'exigence « moins de 500 ms » des besoins concerne l'analyse par l'IA, pas le tri mécanique. La durée du tri mécanique repose sur le calcul (6,7 / 12,9 / 19,1 s, limite avant défaut environ 32,7 s) jusqu'au test physique ; valeur officielle à fixer après le banc. Ajoutée à la spécification CM5 v0.5 avec un délai de garde du CM5 de 35 s (supposé).
- Mapping v1.4 : alignement sur P1 (reset du CM5 ; broche corrigée le 17/11 : GPIO.EXT 16 / G41, voir Spécification StamPLC v3.3 annexe A), T8 (Nema 23 via le stabilisateur), P2/P3/T3/T9 (arrêt d'urgence et interrupteur de porte sur la bobine du contacteur).

## Présence et réveil de l'écran (13/11)
- Décision du CTO : le réveil de l'écran se fait côté CM5, à partir de `presence_detected` envoyé par le StamPLC (le StamPLC ne pilote pas l'écran).
- Firmware : module `presence` (filtre 3 lectures consécutives, maintien 5 s, valeurs provisoires) et interface de pilote `capteur_presence` (RCWL-0516 en PoC, cellule M18 en V1). Capteur muet : présence invalide (`VALID_PRESENCE`), jamais « personne ».
- Spécification CM5 v0.6, règle 10 : écran allumé sur `presence_detected`, veille après 60 s (supposé) sans présence ni session ni dépôt ; capteur muet : l'écran reste allumé. Caméra non utilisée pour le réveil en V1. FonctionnementGlobal et SpecificiteSysteme passent en v0.2.

## Module de sécurité du StamPLC (17/11)
- Décidé par le CTO : compactage de 1 à 2 cycles par séquence pour le pilote (`SEC_COMPACTION_CYCLES_MAX = 2`, plafond de la spec CM5 : 3) ; 60 s par sens et par course de vérin.
- Tranché sur délégation du CTO : entrée en vidage ou en maintenance permise sans chariot référencé (retour en NORMAL depuis la maintenance : HOME exigé) ; simulateur `faux_m5stack.py` aligné sur le contrat (`CLEAR_EMERGENCY` exige DI1 réarmé si le bouton est présent, plafond de cycles, règle de la maintenance).
- Conséquence de la fiche du vérin (10 %) : 2e cycle du même bac accepté environ 20 min après le 1er (course de 300 mm). Détails, propositions (fin de séquence, codes de refus) et points restants : `docs/Securite_StamPLC_2026-11-17.md`.
- À reporter dans la spec CM5 v0.7 : ligne 14 du §1 et règle 6.
- Ventilateur (DO1) : commandé par le StamPLC seul d'après le BME680 ; `SET_OUTPUT` / `OUTPUT_FAN` refusé (`ACK_INVALID`). Température et humidité remontées au CM5 pour la supervision seulement : le CM5 ne met jamais la borne hors service pour cause de température. BME680 muet : le ventilateur reste à l'arrêt (décision du CTO). Seuils de marche et d'arrêt : à définir. À reporter dans la spec CM5 v0.7.

## Note du 23/11/2026 (analyse des délais ; décision du CTO : coder les recommandations, valeurs laissées ouvertes)
- Capteur de niveau réel : JSN-SR04M-2 (repères RX = TRIG, TX = ÉCHO), et non le SR04T cité plus haut ; TRIG sur P1 à P3 du PCF8574T, écho commun sur G40 (le « repli du déclencheur sur une broche GPIO.EXT » reste abandonné). Portée de 600 mm d'après la fiche : calibration à revoir (OUVERT).
- Délai de démarrage du CM5 : 120 s proposés à la place de 90 s (un CM5 plus lent était réinitialisé en boucle) ; à mesurer.
- Niveau : un bac par période de 500 ms, à tour de rôle (proposition) ; PCF8574 : un seul propriétaire, repos 0xF1 ; tri : sortie de TRI_DEFAUT par HOME ou ABORT_CYCLE.
- Détail : `docs/Securite_StamPLC_2026-11-17.md` §6 et FonctionnementGlobal v0.7, section 13 bis.
