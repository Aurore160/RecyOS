# Spécification du logiciel CM5 (RecyOS) — interface avec le StamPLC

Version 0.7 du 28/11/2026 (alignement sur le firmware StamPLC tel qu'il est écrit : plafond de 2 cycles de compactage, démarrage du CM5 à 120 s, un bac de niveau par période de 500 ms, commandes `SET_OUTPUT`, `SET_LED`, `TEST_ACTUATOR`, `SET_TIME` précisées, capteurs absents, règle du ventilateur, §11 et §12 : décisions demandées à la CEO et mesures sans source ; v0.6 : ajout de la règle de réveil et de mise en veille de l'écran à partir de `presence_detected` ; v0.5 : temps maximal d'un tri, valeur à fixer après le banc ; v0.4 : seuil de compactage 80 %, décision de la CEO, et alerte rouge au-dessus de 70 % après compactage) — auteur : Emmanuel Gilwandji (CTO BilengeTech). Destinataire : Aurore N'sasi (CEO), qui développe le logiciel du CM5 et l'IA.
Référence de contrat : `ContratCM5RPI/contrat.proto` **v3** (`protocol_version = 3`). En cas de divergence, le fichier `.proto` fait foi.
Le firmware du StamPLC K141 (ESP-IDF) est développé séparément ; ce document décrit ce que le CM5 doit faire et ce qu'il peut attendre du StamPLC.

## 1. Principe de responsabilité

**Le CM5 décide QUAND. Le StamPLC décide COMMENT, et refuse.**

| Le CM5 décide | Le StamPLC décide / refuse |
|---|---|
| Quel bac pour un déchet (IA) ; quand compacter (seuils) ; quand alerter le videur ; ce qui part au cloud | Pas, vitesses, rampes, fins de course ; durées maximales d'un cycle ; courant du bus ; 2 cycles de compactage maximum par séquence |
| Passage en mode vidage / maintenance | Refus si arrêt d'urgence actif, mauvais mode, chariot non référencé, cycle en cours |
| Reprise après arrêt d'urgence (`CLEAR_EMERGENCY`) | Réarmement physique de DI1 obligatoire en plus |

Le CM5 n'envoie jamais de pas moteur, d'angle de servo ni de durée de vérin : il envoie des intentions (`SORT_WASTE`, `START_COMPACTION`). Un ack négatif n'est pas une erreur du CM5 : il doit le traiter et le journaliser.

## 2. Liaison série

- UART 921 600 baud. Trame : `0x00 | COBS(Protobuf + CRC-16/CCITT-FALSE) | 0x00`. Protobuf ≤ 256 octets. Une trame au CRC faux est ignorée.
- Enveloppe : `protocol_version` (3), `message_id` (incrémental par émetteur), `session_id` (tiré au démarrage), `device_uptime_ms`, un seul `payload`.
- Une valeur d'énumération 0 (`UNSPECIFIED`) est toujours refusée. Ne jamais réutiliser un numéro de champ.
- Le code de référence côté Python : `RecyOS/transport.py` et le simulateur `ContratCM5RPI/faux_m5stack.py` (classe `EtatSimule`, qui applique les règles de refus). Développer et tester contre ce simulateur ; le test `ContratCM5RPI/test_regles_v3.py` décrit les règles.

## 3. Commandes (CM5 → StamPLC) et réponses

Chaque commande reçoit un `Ack` (`acked_message_id` + statut). Une commande sans ack sous 1 s est renvoyée au plus 2 fois avec le **même** contenu et un nouveau `message_id`.

| Commande | Rôle | Refus possibles |
|---|---|---|
| `SORT_WASTE{bac}` | Amener le dépôt au bac et le déposer (bacs 1, 2, 3) | `REFUSED_EMERGENCY`, `REFUSED_MODE`, `REFUSED_NOT_HOMED`, `BUSY`, `INVALID` |
| `START_COMPACTION{bac}` | Compacter (plastique ou non recyclable seulement) | idem ; papier → `INVALID` ; `INVALID` aussi si la course du vérin n'est pas mesurée ou si le plafond de 2 cycles est atteint ; `BUSY` si le vérin doit refroidir |
| `HOME` | Référencement du chariot (capteur M18). Un homing qui échoue lève l'alerte `NOT_HOMED` | `REFUSED_EMERGENCY`, `BUSY` |
| `SET_MODE{mode}` | NORMAL, VIDAGE, MAINTENANCE | `BUSY` si cycle en cours |
| `TEST_ACTUATOR{actionneur, valeur, durée}` | Essai d'un actionneur, **mode maintenance uniquement**, un seul essai à la fois, 5 s au plus. Chariot : déplacement relatif ≤ 100 mm à 25 mm/s. Servo : 0 à 90°. Vérins : par la garde du StamPLC. Arrêté par `ABORT_CYCLE`, arrêt d'urgence ou silence du CM5. **Aucun message de fin d'essai** : le CM5 se fie à `duration_ms` | `REFUSED_MODE`, `BUSY`, `INVALID` |
| `SET_OUTPUT{sortie, état}` | Seule la sortie 2 (barre LED, DO2) est acceptée, en NORMAL et en MAINTENANCE ; le ventilateur (sortie 1) n'obéit qu'au StamPLC : `INVALID` | `REFUSED_MODE` (VIDAGE), `INVALID` |
| `ABORT_CYCLE` | Abandonner le cycle (résultat `ABORTED`) | — |
| `EMERGENCY_STOP` | Arrêt logiciel (coupe DO4 quand le contacteur est installé ; absent du pilote) ; toujours accepté ; impose un nouveau `HOME` | — |
| `CLEAR_EMERGENCY` | Levée logicielle ; ne suffit pas sans réarmement physique de DI1 **quand le bouton est câblé** (absent du pilote : la levée logicielle suffit) ; impose un nouveau `HOME` | `REFUSED_EMERGENCY` |
| `READ_SENSORS`, `SET_TIME{epoch}`, `SET_LED`, `SET_CHARGE_PORT` | Lecture immédiate (un `SensorReport` tout de suite), mise à l'heure du RTC, LED interne du StamPLC (`led_id` = 0), charge USB (port 1 seul : un relais pour les deux convertisseurs) | `READ_SENSORS` : `BUSY` si moins d'une seconde après la précédente ; `SET_TIME` : `INVALID` hors 2000–2099 ; `SET_LED` : `INVALID` si une composante dépasse 255, ou `led_id` ≠ 0 ; `SET_CHARGE_PORT` : `INVALID` si port ≠ 1 |

`SET_TIME` doit être envoyé à chaque démarrage de la liaison : la RTC du StamPLC perd l'heure à la coupure d'alimentation (vérifié le 26/11 : « heure perdue » après une coupure USB), l'heure n'est fiable qu'après ce premier `SET_TIME`. Séquence de démarrage : attendre le heartbeat StamPLC → `SET_TIME` → `HOME` (si `homed = false`) → mode NORMAL.

Après `ACK_OK` d'un tri, suivre l'avancement par `ActivityStatus` (§4) ; le résultat final est `last_sort_result` (`OK`, `OBSTACLE`, `TIMEOUT`, `ABORTED`). Le CM5 n'envoie pas deux tris à la suite sans état `SORT_IDLE`.

## 4. Messages StamPLC → CM5

- **SensorReport** toutes les 500 ms : niveaux des 3 bacs (`fill_level_pct`), courant du bus, tension batterie, trappe fermée, arrêt d'urgence, présence, température, humidité, inclinaison, masque des DI, ports USB, drapeaux de défaut (`fault_flags` : bit 0 bus I2C, bit 1 INA226 muet, bit 2 température de la carte muette, bit 3 batterie basse ; proposition, voir §11), **`valid_mask`**. Une valeur dont le bit de `valid_mask` est à 0 est inutilisable (capteur absent) : ne jamais l'interpréter comme 0 %.
- **ActivityStatus** : mode, `homed`, état du tri (`SORT_IDLE/MOVING/OPENING/DROPPING/CLOSING/RETURNING/FAULT`), bac en cours, état du compactage (`IDLE/RUNNING/FAULT`), numéro de cycle (1 à 2), derniers résultats. Envoyé à chaque changement d'état.
- **Alert** (émises aujourd'hui : `EMERGENCY_TRIGGERED`, `EMERGENCY_CLEARED`, `NOT_HOMED` (warning : homing échoué ou urgence effacée ; jamais pour un essai de maintenance ni un homing arrêté par urgence, `ABORT_CYCLE` ou silence du CM5), `MOTOR_FAULT` (délai du chariot dépassé), `BATTERY_LOW`, `DEGRADED_MODE` ; **jamais émises faute de capteur** : `MOTOR_OVERCURRENT`, `TRAPDOOR_JAMMED`, `COMPACTION_OBSTACLE`, voir §12) : sévérité + code (`MOTOR_OVERCURRENT`, `TRAPDOOR_JAMMED`, `BATTERY_LOW`, `EMERGENCY_TRIGGERED`, `EMERGENCY_CLEARED`, `COMPACTION_OBSTACLE`, `MOTOR_FAULT`, `CYCLE_TIMEOUT`, `NOT_HOMED`, `DEGRADED_MODE`) + texte ≤ 64 caractères. Toute alerte `CRITICAL` est publiée au cloud.
- **Heartbeat** toutes les 2 s dans **les deux sens** (champ `source` : STAMPLC ou CM5). Contenu StamPLC : arrêt d'urgence, autotest, version du firmware, mode. Contenu CM5 : mode et `cm5_reset_count`.

## 5. Surveillance mutuelle et mode dégradé

- Le CM5 envoie son heartbeat toutes les 2 s sans exception, y compris pendant un calcul d'IA (tâche dédiée, priorité haute).
- **CM5 silencieux 5 s** : le StamPLC arrête les actionneurs, affiche « Hors service » et commande le reset du CM5 (alerte `DEGRADED_MODE` à la reprise). Maximum 3 resets en 10 minutes ; au-delà il attend 30 minutes avant de réessayer. Après chaque reset, et aussi après la mise sous tension du StamPLC, la règle des 5 s est suspendue pendant le délai de démarrage du CM5 (**120 s**, décision du CTO du 28/11 en attendant la mesure sur le vrai CM5 ; v0.6 : 90 s) : sans cela, le StamPLC relancerait le CM5 en boucle pendant son démarrage (voir §10).
- Au redémarrage le CM5 lit `cm5_reset_count` côté StamPLC, journalise le motif et remonte l'incident au cloud ; il ne reprend les dépôts qu'après `HOME` réussi.
- **StamPLC silencieux 5 s** (aucun heartbeat) : le CM5 passe en « borne hors service » (écran, plus de dépôt accepté), alerte `CRITICAL` au cloud, retente la liaison toutes les 5 s.
- Système de fichiers du CM5 en lecture seule en exploitation, watchdog Linux actif ; les données à conserver (file d'attente, journaux) sont dans une partition séparée.

## 6. Règles métier du CM5

1. **Type de déchet** : l'IA (vision, CPU) classe le déchet en PLASTIQUE, PAPIER ou NON_RECYCLABLE. Un déchet de type inconnu ou de faible pureté est classé NON_RECYCLABLE directement. La borne ne pèse pas.
2. **RecyCoins** = catégorie × pureté, calculés par l'IA. NON_RECYCLABLE ne donne **aucun** RecyCoin. Le firmware StamPLC ne connaît ni la pureté ni les points.
3. **Pureté / fraude** : déchet sale, mal trié ou fraude → pas de RecyCoins pour ce dépôt ; l'événement est enregistré. (Seuils de pureté : valeurs supposées à confirmer avec la CEO.)
4. **Bac plein** : la borne ne refuse jamais un dépôt. Elle affiche un message et déclenche les alertes.
5. **Seuils d'alerte au videur** (plastique et non recyclable) : 70 %, 80 %, 95 % (95 % = vidage urgent). Le papier suit des seuils distincts (valeurs supposées à confirmer). Une seule alerte par seuil et par remplissage : le compactage fait baisser puis remonter le niveau, mais les alertes ne sont réarmées qu'au vidage du bac (niveau ≤ 5 %).
6. **Compactage** : déclenché par le CM5 quand le niveau atteint 80 % (décision de la CEO, configurable), seulement en mode NORMAL et sans dépôt en cours ; **2 cycles maximum par séquence** (plafond décidé par le CTO le 17/11, confirmé le 23/11 ; la v0.6 disait 3), jamais pour le papier. Le StamPLC refuse un troisième cycle (`INVALID`). Chaque vérin dispose de 120 s de marche par fenêtre de 20 minutes : un cycle consomme presque tout ce budget, donc le 2e cycle du même bac vient environ 20 minutes après le 1er (`BUSY` d'ici là). Tant que les courses des vérins ne sont pas mesurées au banc, `START_COMPACTION` répond `INVALID`. À la fin de la séquence, si le niveau reste au-dessus de 70 %, le CM5 lance l'alerte rouge (vidage nécessaire) ; cette alerte est distincte de l'alerte de vidage urgent à 95 % (règle 5).
7. **Niveaux** : le StamPLC calcule le pourcentage de remplissage (un seul bac mesuré par période de 500 ms, médiane glissante sur 5 mesures par bac, compensation en température de l'air si le BME680 répond ; chaque bac est donc rafraîchi toutes les 1,5 s et le lissage est d'environ 7,5 s ; une valeur de plus de 5 s est déclarée invalide). Le CM5 utilise `fill_level_pct` tel quel, sans refiltrer, et ignore un bac dont le bit de `valid_mask` est à 0 (tri ou compactage en cours dans ce bac, capteur absent, hors plage). Ce n'est pas une alerte.
   **Bac vidé** : un bac est considéré vidé quand son niveau repasse à **≤ 5 %** ; le CM5 remet alors ses compteurs d'alertes à zéro et le notifie.
8. **Modes** (le StamPLC applique, le CM5 demande).

   - NORMAL : dépôts acceptés.
   - VIDAGE : activé quand le videur scanne le QR de la borne avec l'application mobile et que le backend valide. Le CM5 envoie `SET_MODE(VIDAGE)` : tri et compactage refusés, dépôts suspendus avec un message à l'écran, délai maximal. Sortie à la validation du vidage par le videur (retour en NORMAL ; `HOME` si `homed = false`).
   - MAINTENANCE : accès local authentifié depuis l'écran du CM5 uniquement (pas d'entrée à distance). Dépôts suspendus, vitesses réduites, tests limités dans le temps, sortie automatique, arrêt d'urgence toujours prioritaire. Retour en NORMAL seulement après `HOME`.
   - Le badge NFC du technicien est prévu pour la version suivante.
9. **Arrêt d'urgence** : tout arrêt impose un nouvel `HOME` avant le prochain tri. Le CM5 affiche l'état et alerte le cloud.

10. **Réveil et veille de l'écran** (décision du CTO du 13/11 : le réveil se fait côté CM5, à partir de `presence_detected` envoyé par le StamPLC).
    - Le StamPLC ne pilote pas l'écran 12″. Il lit le capteur de présence (RCWL-0516 en PoC, cellule photoélectrique M18 plus tard), filtre le signal (3 lectures consécutives pour activer, maintien de 5 s après la dernière détection ; valeurs provisoires) et publie `presence_detected` et le bit `VALID_PRESENCE` dans le `SensorReport` toutes les 500 ms.
    - Le CM5 allume l'écran et affiche l'accueil avec le QR quand `presence_detected` passe à vrai. Il retourne en veille quand il n'y a plus de présence, ni session de dépôt, ni dépôt en cours, depuis un délai de **60 s (supposé, configurable, à régler au banc)**.
    - Si `VALID_PRESENCE` est absent (capteur muet), le CM5 ne se fie pas au capteur : l'écran reste allumé sur l'accueil et le CM5 le journalise. L'écran ne reste jamais éteint par défaut.
    - Le radar donne des faux positifs : un réveil inutile n'a pas de conséquence mécanique (le tri ne dépend que du dépôt). La caméra du CM5 n'est pas utilisée pour le réveil dans cette version.
    - Pendant un dépôt, une session ouverte ou un mode VIDAGE ou MAINTENANCE, l'écran ne passe pas en veille. Le retour à l'accueil reste 10 s après la dernière activité (besoins de la borne).

11. **Ventilateur et température** (décisions du CTO des 17/11 et 28/11). Le ventilateur 24 V (DO1) n'obéit qu'au StamPLC, d'après le BME680 de la zone technique : allumé à 35 °C ou 85 % d'humidité, éteint à 30 °C et 75 % (valeurs provisoires), 60 s au moins de marche et d'arrêt ; **éteint** si le BME680 est muet, en cas d'urgence ou de CM5 muet. Le CM5 ne peut pas le commander (`SET_OUTPUT` sortie 1 : `INVALID`) et ne met jamais la borne hors service pour cause de température. `temperature_c` et `humidity_pct` sont ceux de la zone technique, pas ceux des bacs.
12. **Mesure absente** : un capteur absent, muet ou périmé a son bit de `valid_mask` à 0 et n'est jamais rendu comme « 0 ». Aujourd'hui sont **valides** : arrêt d'urgence, présence (si le radar est branché), DI1 à DI8, charge USB, tension de la batterie ; les niveaux dès que les capteurs sont en portée. Sont **invalides** : courant du bus (résistance du shunt inconnue), trappe (aucun capteur de position), température et humidité (BME680 non localisé sur le bus), inclinaison (MPU6050 écarté pour le moment). Le CM5 ne déclenche aucune alerte ni décision sur une mesure invalide.

## 7. Hors ligne et cloud

- Les dépôts se déroulent normalement sans réseau. Chaque événement (dépôt, alerte, télémétrie, vidage) est écrit dans une file locale persistante (SQLite) et rejoué dans l'ordre quand la connexion revient. Capacité visée : 7 jours.
- Télémétrie : un message par borne toutes les 15 minutes (niveaux, tension, température, état, version).
- Transport : MQTT (Mosquitto) pour les événements et la télémétrie, REST pour les requêtes et l'administration. Les formats et sujets définitifs suivent le fichier d'écarts `Ecarts_API_Backend_vs_decisions_v0.9` ; en cas de conflit, le contrat API récent fait foi.
- Identifiants uniques par événement (UUID) pour que le backend déduplique les rejeux.
- Pas de portes ni de serrures intelligentes : le CM5 n'envoie aucune commande de verrouillage et ne gère aucun capteur de porte.

## 8. Mise à jour du firmware du StamPLC
- PoC et banc : par câble USB, sans intervention du CM5. La version du firmware est dans chaque heartbeat du StamPLC (`firmware_version`, format `0xMMmmpppp`) ; le CM5 la journalise et la remonte au cloud.
- Mise à jour par le CM5 : **pas en V1**, après le banc. Elle se fera par messages de transfert ajoutés au contrat (début, blocs, fin avec SHA-256), seulement en mode maintenance. Le CM5 n'a rien à implémenter pour l'instant.

## 9. Livrables attendus et tests

- Module de pont série (`RecyOS/m5stack_bridge.py`) : envoi des commandes avec ack/renvoi, réception, heartbeat bidirectionnel, machine d'état de la liaison (§5).
- Tests automatisés contre `faux_m5stack.py` : démarrage nominal, refus (non référencé, urgence, mode, occupé), perte de heartbeat dans les deux sens, trames corrompues, redémarrage du StamPLC (nouveau `session_id`).
- Point ouvert côté CM5 : durées exactes des cycles et valeurs de seuils de pureté ; le StamPLC fournit en attendant des valeurs provisoires.

## 10. Délais et non-chevauchement

Ces valeurs sont cohérentes entre elles ; si le développeur en change une, il doit vérifier les règles de la dernière colonne.

| Minuterie | Valeur | Cohérence |
|---|---|---|
| Heartbeat du StamPLC et du CM5 | 2 s chacun | Le silence se déclare à 5 s : il faut avoir manqué deux heartbeats de suite |
| Silence déclaré (dans les deux sens) | 5 s | StamPLC : arrêt des actionneurs puis reset du CM5. CM5 : borne « hors service » |
| Ack d'une commande | 1 s, 2 renvois (3 s au plus) | Moins que les 5 s : un renvoi ne déclenche jamais le mode dégradé ; c'est le heartbeat qui détecte la perte de liaison |
| Délai de démarrage du CM5 après un reset ou une mise sous tension | **120 s** (décision du CTO du 28/11, à mesurer ; v0.6 : 90 s) | La règle des 5 s est suspendue pendant ce délai ; sinon 3 resets seraient consommés en 15 s |
| Resets du CM5 | 3 par 10 min, puis pause de 30 min | On compte les resets, pas les silences de 5 s ; avec le délai de 120 s, 3 resets prennent au moins 6 min |
| Temps maximal d'un tri (de `SORT_WASTE` accepté à `sort_state = IDLE` avec résultat OK) | **Valeur à fixer après le banc.** Valeurs provisoires calculées : 6,7 s (plastique), 12,9 s (papier), 19,1 s (non recyclable) | Pendant ce temps la borne est occupée : le CM5 n'envoie aucun second tri (`BUSY`). Le tri mécanique est distinct de l'analyse par l'IA (moins de 500 ms) |
| Limite du StamPLC pour un tri avant défaut | Environ 32,7 s (15 s par déplacement, plus 2,7 s de trappe) ; provisoire | Au-delà : défaut de la séquence (`CYCLE_TIMEOUT` ou `MOTOR_FAULT`), résultat TIMEOUT |
| Délai de garde du CM5 pour un tri | 35 s (supposé, à fixer après le banc) | Supérieur à la limite du StamPLC : le CM5 attend le résultat annoncé par le StamPLC avant de conclure à une panne |
| Rapport capteurs | 500 ms | Un bac mesuré par période de 500 ms (pire cas 270 ms) ; médiane glissante sur 5 mesures par bac, soit un lissage d'environ 7,5 s (v0.6 : 2,5 s), donc pas de filtre supplémentaire côté CM5 |
| Télémétrie vers le cloud | 15 min | Indépendante des alertes, qui partent tout de suite |
| Intervalle minimal entre deux excitations d'un même relais | 1 s (proposition) | Refus temporaire d'une commande trop rapprochée, jamais de coupure retardée |
| Durée maximale du mode VIDAGE | 30 min (supposé, configurable) | Sortie automatique vers NORMAL si le videur ne valide pas |
| Durée maximale du mode MAINTENANCE | 15 min d'inactivité (supposé, configurable) | Sortie automatique ; l'arrêt d'urgence reste prioritaire |

Règles complémentaires :

- **Mode après un reset du CM5** : le StamPLC conserve son mode (VIDAGE reste un état sûr). Au redémarrage, le CM5 lit le mode dans le heartbeat et dans `ActivityStatus` et se resynchronise ; il ne suppose jamais NORMAL.
- **Demande de mode pendant un cycle** : le StamPLC répond `ACK_BUSY`. Le CM5 cesse d'accepter de nouveaux dépôts, attend la fin du cycle (`SORT_IDLE` et `COMPACTION_IDLE`), puis renvoie `SET_MODE`.
- **Pendant un compactage ou un tri**, le niveau du bac concerné est invalide (`valid_mask`) : aucune alerte ni décision ne doit s'appuyer sur ce bac pendant ce temps.
- **Heartbeat en dégradé** : le heartbeat du CM5 continue d'être envoyé pendant toute la séquence de reset et de reprise.

## 11. Décisions demandées à la CEO (écarts entre ce document, le contrat et le firmware)

Les lignes ci-dessous attendent une réponse de la CEO ou une adaptation du CM5. Le firmware est écrit avec la valeur de la colonne « Firmware » ; un changement ne demande pas de modifier le contrat, sauf mention.

| # | Sujet | Contrat / spec CM5 | Firmware StamPLC | Décision demandée |
|---|---|---|---|---|
| 1 | Angle du servo (`TEST_ACTUATOR`) | 0 à 180° | 0 à 90° (butées logicielles ; course mécanique de la trappe) | Fixer la plage réelle de la trappe (contrat ou firmware à aligner) |
| 2 | Fin d'un essai de maintenance | Le CM5 attend `duration_ms` puis suppose l'essai fini | Aucun message de fin d'essai (décision du CTO) ; l'essai s'arrête seul, ou par abort / urgence | Le CM5 se fie à `duration_ms`, ou le contrat ajoute un message de fin |
| 3 | Chocs et vandalisme | Seul `tilt_deg` existe | MPU6050 écarté pour le moment ; un choc violent rendrait l'inclinaison invalide plutôt que de le signaler | Ajouter un champ ou une alerte « choc » si la détection de vandalisme est voulue |
| 4 | `fault_flags` (décision P10) | Bits « à définir » | Proposition appliquée : bit 0 bus I2C, bit 1 INA226, bit 2 température de la carte, bit 3 batterie basse | Valider ou remplacer ces bits |
| 5 | Démarrage du CM5 | v0.6 : 90 s | 120 s (décision du CTO, 28/11) | Confirmer 120 s en attendant la mesure sur le vrai CM5 |
| 6 | Cycles de compactage | v0.6 : 3 cycles | 2 cycles par séquence (décision du CTO, 17/11) | Confirmer 2 cycles, ou demander 3 (une constante du firmware) |
| 7 | Garde du tri | Garde CM5 de 35 s | Limite avant défaut 32,7 s (marge de 2,3 s) | Confirmer que la marge convient |
| 8 | Lissage du niveau | v0.6 : 2,5 s | Environ 7,5 s (un bac mesuré par 500 ms) | Accepter 7,5 s ou changer la cadence |
| 9 | Ventilateur DO1 et `SET_OUTPUT` | `SET_OUTPUT` pouvait citer le ventilateur | Refusé (`INVALID`) : seul le StamPLC commande le ventilateur ; la sortie 2 (barre LED) seule est acceptée | Reporter cette règle dans la spec |
| 10 | Seuil de batterie basse | `ALERT_BATTERY_LOW` | Seuil de 1,5 V (décision du CTO, 28/11) : sur un bus de 24 à 29 V, l'alerte ne se déclenche presque jamais | Fixer le vrai seuil avec le type de batterie |
| 11 | Dépôt pendant un compactage | Règle 4 : la borne ne refuse jamais un dépôt | Le StamPLC répond `BUSY` pendant le compactage (jusqu'à 120 s) | Décider de la règle (file d'attente, message à l'écran) |
| 12 | Sens StamPLC → CM5 | — | Jamais vérifié avec un vrai CM5 ni un adaptateur USB-série | Prévoir un essai commun (liaison, heartbeats, `SET_TIME`) |

## 12. Mesures du contrat sans source aujourd'hui

| Élément | Cause | Ce qui le débloque |
|---|---|---|
| `bus_current_a` (`VALID_COURANT_BUS`) | Résistance du shunt de l'INA226 inconnue | Valeur du shunt (fiche du K141 ou mesure) |
| `MOTOR_OVERCURRENT`, `COMPACTION_OBSTACLE`, `RESULT_OBSTACLE` | Il leur faut le courant et un seuil | Le shunt, puis un seuil décidé |
| `trapdoor_closed` (`VALID_TRAPPE`), `TRAPDOOR_JAMMED` | Aucun capteur de position de la trappe : la position n'est que commandée | Un capteur de position et une entrée libre |
| `temperature_c`, `humidity_pct` | BME680 jamais vu sur le bus (pilote prêt) | Câblage à contrôler (5V_OUT, pull-up, adresse 0x76 / 0x77) |
| `tilt_deg` | MPU6050 écarté pour le moment (pilote prêt, désactivé) | Réactivation après validation des autres composants ; axe vertical et calibrage à fixer au montage |
| Niveaux des bacs | Bac vide à 900 mm dans la configuration, portée du JSN-SR04M-2 de 600 mm d'après la fiche | Monter le capteur à 600 mm du fond au plus (ou capteur plus long), mesure au banc |
| `COMPACTION_FAULT` | Jamais utilisé : un compactage interrompu est un résultat, pas un état | Aucune action |

