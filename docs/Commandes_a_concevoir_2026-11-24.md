# Commandes du contrat v3 dont l'exécution n'est pas encore conçue (24/11/2026)

Source des champs : `ContratCM5RPI/contrat.proto` (v3, 8 novembre 2026). Aujourd'hui `logique.c` les transmet à `logique_ops_t.commande_autre` ; sans cette fonction, elles répondent `ACK_INVALID` (décision CTO du 24/11 : le contrat n'a pas de code « non supporté »).

**Correction d'une erreur de ma part (24/11)** : j'avais écrit que SET_LED pilotait la barre LED en DO2. Le contrat dit : `CMD_SET_LED` = LED RGB interne du StamPLC ; DO 2 = éclairage (`CMD_SET_OUTPUT`, `OUTPUT_LIGHT`). Le tableau ci-dessous suit le contrat.

## Prérequis communs

- Pilote I2C réel avec mutex (bus partagé G15/G13) : prochaine étape du TODO, section 2. Responsable : CTO.
- Table de vérité des relais (vérins) : ouverte. Responsable : CTO.
- Spec CM5 v0.7 (comportement attendu côté CM5 de chaque commande). Responsable : CEO.

## Tableau

| Commande | Champs réels du contrat | Matériel | Déjà tranché par le contrat | Décisions à prendre | Responsable |
|---|---|---|---|---|---|
| `CMD_SET_LED` | `led_id`, `red`, `green`, `blue` (0 à 255) ; « couleurs unies » | LED RGB interne du StamPLC | Pas de motif : couleur fixe | Nombre de LED et valeurs de `led_id` valides ; refus (INVALID) si `led_id` inconnu ou composante > 255 ; priorité entre la couleur d'état du firmware (Hors service, urgence) et la couleur demandée par le CM5 ; couleur par défaut au démarrage et quand le CM5 est muet | CTO (priorité, refus) ; CEO (sens des couleurs) |
| `CMD_SET_OUTPUT` | `output` (`OUTPUT_FAN` = 1 refusé INVALID, `OUTPUT_LIGHT` = 2), `enabled` | DO 2 : éclairage. DO 1 : ventilateur piloté par le BME680, jamais par le CM5 | Ventilateur refusé ; déjà vérifié dans `securite.c` | État de l'éclairage quand le CM5 est muet ou en arrêt d'urgence (éteint ? inchangé ?) ; autorisé dans tous les modes ? ; capacité de la sortie DO 2 | CTO (état sûr) ; CEO (usage de l'éclairage) |
| `CMD_SET_CHARGE_PORT` | `port_id`, `enabled` ; le rapport capteurs n'a que le bit 0 de `charge_port_mask` (DO 3) | DO 3 : convertisseurs USB | Rien sur la durée ni la limite de courant | Valeurs de `port_id` valides (un seul port physique : un seul identifiant ?) ; durée maximale d'une charge ; coupure auto sur arrêt d'urgence, CM5 muet, batterie basse (seuil `BATTERY_LOW` ouvert) ; mode MAINTENANCE / VIDAGE autorisés ? | CEO (règle de service) ; CTO (énergie, seuils) |
| `CMD_SET_TIME` | `epoch_seconds_utc` (uint64) ; « règle l'heure du RTC au démarrage (P13) » | RTC du StamPLC, bus I2C partagé (référence du composant et adresse à confirmer dans la fiche StamPLC) | UTC ; l'enveloppe n'utilise que l'uptime | Plage plausible (refus INVALID hors plage, par exemple avant 2026 ou après 2100) ; accepté seulement après le démarrage ou à tout moment ? ; usage de l'heure par le firmware (journaux, rien ?) ; échec I2C : quel ack ? | CTO |
| `CMD_TEST_ACTUATOR` | `actuator` (1 chariot : `value` = déplacement relatif en mm, signé ; 2 servo : angle 0 à 180 ; 3 vérin plastique et 4 vérin non recyclable : 1 descendre, -1 monter, 0 arrêter), `value` (sint32), `duration_ms` (1 à 5000) | Chariot (Nema 23), servo MG996R, 2 vérins YH-523D | MAINTENANCE seulement (REFUSED_MODE sinon) ; durée bornée ; vitesses réduites en maintenance (spec CM5) | Déplacement relatif maximal du chariot et vitesse réduite (valeur) ; angle du servo : mêmes butées que `config_tri.h` ; arrêt et retour du servo à la fin de la durée ? ; sens 1 / sens 2 des vérins = « descendre / monter » (dépend de la table de vérité des relais) ; passage par la garde des vérins (déjà imposé) ; la référence est perdue après un essai de chariot (déjà fait dans `securite.c`) | CTO ; concepteur de la trappe (butées, course, vitesse) |
| `CMD_READ_SENSORS` | aucun champ | Capteurs de niveau JSN-SR04M-2, présence, INA226, BME680, MPU6050 | « Lecture immédiate, hors cycle de 500 ms » ; pas d'ack propre : le résultat est le `SensorReport` | Rend-on les dernières valeurs ou lance-t-on de nouvelles mesures ? ; délai minimal entre deux mesures du JSN (point ouvert) ; pendant un tri : valeurs d'avant le tri (point ouvert « capteurs de niveau pendant un tri ») ; limitation de fréquence | CTO ; développeur RecyOS (CM5) pour l'usage |

## Constat qui change la conception

`TestActuator.duration_ms` est limité à 5 000 ms par le contrat. Cette commande ne peut donc pas servir à mesurer la course d'un vérin (60 à 100 s). La course se mesure au banc, vérin alimenté seul, au chronomètre, puis se renseigne dans `SEC_VERIN_COURSE_PLASTIQUE_MS` / `SEC_VERIN_COURSE_NON_RECYCLABLE_MS` (`config_securite.h`) ou par `securite_set_course()`.

## Ordre de travail proposé

1. Pilote I2C avec mutex (débloque SET_TIME, READ_SENSORS, les relais, l'éclairage si DO 2 passe par un expandeur).
2. Table de vérité des relais, puis TEST_ACTUATOR des vérins.
3. SET_OUTPUT, SET_LED, SET_CHARGE_PORT : décisions du CEO et du CTO ci-dessus.
4. READ_SENSORS avec la tâche de niveau.

## Version claire : quel composant pour quelle commande (précisions CTO du 24/11, soir)

| Commande | Composant concret | À quoi ça sert | Décision à prendre |
|---|---|---|---|
| `CMD_SET_OUTPUT` (`OUTPUT_LIGHT`) | **Barre LED en DO 2**, qui éclaire la trappe pour la caméra du CM5 | Allumer / éteindre l'éclairage. `OUTPUT_FAN` (DO 1, ventilateur) n'existe que pour être **refusé** : le ventilateur n'obéit qu'au StamPLC (BME680). | État de la barre quand le CM5 est muet ou en arrêt d'urgence (éteinte ?) ; DO 2 est tout ou rien : pas de réglage d'intensité |
| `CMD_SET_LED` | **LED RGB interne du StamPLC** (voyant d'état), pas la barre | Couleur d'état visible sur la borne | Le contrat v3 dit LED interne. Si l'on veut plutôt régler la barre (intensité, couleur), il faut changer le contrat (v4). Priorité entre la couleur d'état du firmware (Hors service, urgence) et celle du CM5 |
| `CMD_SET_CHARGE_PORT` | **Convertisseurs USB, DO 3** ; 2 ports de charge | Démarrer / arrêter la charge d'un téléphone | DO 3 est une seule sortie et `charge_port_mask` n'a qu'un bit : les 2 ports seraient commandés ensemble. Veut-on 2 commandes séparées (matériel + contrat v4) ? Durée : voir la règle proposée ci-dessous |
| `CMD_SET_TIME` | **RTC interne du StamPLC** (puce sur le bus I2C partagé G15/G13 ; référence et adresse à confirmer dans la fiche) | Donner l'heure réelle au StamPLC, qui ne connaît que le temps écoulé depuis son démarrage | Faut-il l'implémenter au pilote ? Aujourd'hui rien dans le firmware n'utilise l'heure |
| `CMD_TEST_ACTUATOR` | **4 actionneurs** : chariot (moteur Nema 23), servo de la trappe (MG996R), vérin plastique, vérin non recyclable (YH-523D) | Essai manuel par un technicien, en mode MAINTENANCE, 5 s maximum | Un essai par actionneur : déplacement et vitesse max du chariot, butées du servo, sens des vérins (table des relais) |
| `CMD_READ_SENSORS` | **Capteurs** : 3 niveaux JSN-SR04M-2, présence RCWL-0516, INA226 (courant et batterie), BME680 (température, humidité), MPU6050 (inclinaison) | Le CM5 demande un `SensorReport` tout de suite | Voir la proposition ci-dessous |

### Règle de durée de charge (proposition)
Le CM5 connaît les points échangés, donc c'est lui qui décide QUAND couper : il envoie `enabled = false` à la fin du temps acheté. Le StamPLC garde un minuteur de sécurité (plafond fixe) qui coupe de lui-même si le CM5 se tait, et coupe aussi sur arrêt d'urgence. Variante : ajouter un champ `max_duration_s` au contrat v4 pour que le StamPLC coupe à l'heure exacte même sans le CM5.

### READ_SENSORS (proposition)
Renvoyer immédiatement les dernières valeurs mesurées (au plus 500 ms d'âge) avec `valid_mask`, sans lancer de nouvelle mesure ultrasonore (les 3 JSN partagent la ligne d'écho : un seul à la fois), limité à 1 réponse par seconde ; pendant un tri, niveaux déclarés invalides.

## Décisions du CTO (24/11, 23 h) et propositions qui en découlent

**Décidé par le CTO**
- `SET_OUTPUT` (`OUTPUT_LIGHT`, barre LED en DO 2) : éteinte quand le CM5 est muet ou en arrêt d'urgence ; allumée seulement s'il y a un déchet dans la trappe ou si l'utilisateur lance une procédure (le CM5 en décide et envoie la commande).
- `SET_CHARGE_PORT` : deux ports de charge, commandés séparément. Le contrat le permet déjà (`port_id` et `charge_port_mask` sur 32 bits) : pas de contrat v4 nécessaire. Reste le matériel : DO 3 est une seule sortie. La durée dépend des points échangés : le CM5 envoie `enabled = false` à l'échéance.

**Propositions (à valider)**
- `SET_LED` : la spec CM5 v0.6 ne dit pas ce que le CM5 demande. Proposition : couleur d'état de la borne (vert = normal, orange = vidage, bleu = maintenance, rouge = défaut) décidée par le CM5 ; le firmware impose rouge en arrêt d'urgence et sa couleur « Hors service » quand le CM5 est muet.
- `SET_TIME` : la spec CM5 v0.6 impose `SET_TIME` à chaque démarrage de la liaison (heartbeat StamPLC → `SET_TIME` → `HOME` → mode normal). Étape 1 (maintenant) : accepter l'heure (plage plausible), la garder en mémoire vive (décalage heure − uptime) et répondre OK. Étape 2 (avec le pilote I2C et un journal local) : écrire la RTC (RX8130CE d'après `FonctionnementGlobal.md`, à confirmer).
- `TEST_ACTUATOR` (durées) : voir le message du 24/11. Chariot : |déplacement| ≤ 100 mm à 25 mm/s (durée mini = déplacement / 25), arrêt à l'échéance, référence perdue ensuite. Servo : angle limité à 0–90° (butées de `config_tri.h`), maintien `duration_ms`, retour à 0° (fond fermé). Vérins : marche `duration_ms` (≤ 5 s) à travers la garde, puis arrêt.
- `READ_SENSORS` : réponse immédiate à partir de la table des dernières mesures (voir le message du 24/11) ; pas de nouvelle mesure forcée.

## Décisions du CTO (25/11, 0 h)
- `SET_LED` : couleurs d'état validées par le CTO, à remonter à la CEO (adaptation du CM5, spec v0.7).
- `SET_TIME` : peut attendre.
- `TEST_ACTUATOR` : règles de durée acceptées (chariot, servo, vérins).
- `TEST_ACTUATOR` (26/11) : chariot autorisé sans HOME (position inconnue, sans butée logicielle) ; angle de servo > 90° refusé (ACK_INVALID, jamais borné) ; pas de message de fin d'essai (le CM5 attend `duration_ms`) ; vérins en ACK_INVALID tant que leurs relais ne sont pas pilotés. Détail et réalisation : `docs/TEST_ACTUATOR_propositions_2026-11-26.md`.
- `READ_SENSORS` : réponse immédiate à partir des dernières valeurs, acceptée.
- `SET_CHARGE_PORT` : 2 ports séparés, un canal libre du module de 8 relais « si cela le permet ». À vérifier : d'après le câblage retenu, les 8 broches du PCF8574T sont prises (P0 radar, P1 à P3 TRIG des JSN, P4 à P7 relais des vérins) ; les 4 autres canaux du module n'auraient donc aucune broche de commande (second expandeur ou GPIO libre à prévoir).
- `SET_OUTPUT` (barre LED, DO 2) : la spec CM5 v0.6 (ligne 36) et `securite.c` le limitent au mode MAINTENANCE. Cela contredit la règle du CTO (barre allumée en fonctionnement normal quand il y a un déchet dans la trappe ou une procédure utilisateur). À corriger : `securite.c`, `test_securite.c`, `faux_m5stack.py`, `test_regles_v3.py`, spec CM5 v0.7.

## Appliqué le 25/11 (décisions du CTO, 0 h 30)
- **Barre LED (DO 2)** : `SET_OUTPUT(OUTPUT_LIGHT)` autorisé en NORMAL et MAINTENANCE, refusé en VIDAGE (`REFUSED_MODE`) ; `OUTPUT_FAN` et toute autre valeur : `INVALID`. Éteinte au démarrage, à l'arrêt d'urgence, CM5 muet et au passage en VIDAGE (elle ne se rallume pas seule). Durée maximale d'allumage `ECLAIRAGE_DUREE_MAX_MS` = 5 min **[PROPOSITION, à confirmer]**. Fonction `eclairage()` dans `logique_ops_t` (écriture au changement, ré-essayée si elle échoue).
- **Charge USB (DO 3)** : GPIO épuisés : les deux convertisseurs sont commandés **ensemble par un seul relais**. Un seul port logique : `port_id = 1` accepté, tout autre : `INVALID`. Coupée en arrêt d'urgence et CM5 muet ; plafond de sécurité `CHARGE_DUREE_MAX_MS` = 1 h **[PROPOSITION, à confirmer]**. Conséquence pour la CEO (spec v0.7) : un seul ordre de charge ; si deux citoyens chargent en même temps, le CM5 ne coupe qu'à la fin de la dernière session.
- Code : `securite.c`, `logique.c/.h` (`logique_cmd_t` porte `valeur` et `duree_ms`), `faux_m5stack.py`, tests `test_securite.c` (26 730 / 26 732), `test_logique.c` (88), `test_regles_v3.py` (15). Pilotes réels (AW9523B par I2C) : à faire avec le pilote I2C.

## Appliqué le 25/11 (suite) : transport UART, ActivityStatus, SensorReport, AW9523B

- **À remonter à la CEO (spec CM5 v0.7)** : TX StamPLC = G9, RX StamPLC = G11 (le CM5 s'aligne : son RX sur G9, son TX sur G11) ; renvoi des alertes du StamPLC sans Ack sous 1 s, 2 fois au plus, même contenu, nouveau `message_id` (validé par le CTO) ; `SET_OUTPUT` (DO2) permis en NORMAL et MAINTENANCE, refusé en VIDAGE ; une seule commande de charge (port 1, un relais pour les deux convertisseurs) ; `SET_LED` = LED RGB interne ; `fault_flags` bit 0 = bus I2C en défaut ; alerte `MOTOR_FAULT` quand le chariot dépasse son délai ; `READ_SENSORS` : réponse immédiate, valeurs jusqu'à 1,5 s, 1 par seconde.
- **Capteurs invalides pour l'instant** : tant que les pilotes manquent, le CM5 reçoit des niveaux, un courant, une tension, une température, une humidité et une inclinaison invalides (bits de `valid_mask` à 0). Il ne doit pas en déduire « bac vide ».
