# TEST_ACTUATOR — décisions et réalisation (26/11/2026)

**Statut : décisions du CTO du 26/11 appliquées. Chariot et servo : écrits et testés sur PC, à compiler puis à essayer sur la carte. Vérins : logique écrite et testée sur PC, mais refusés (`ACK_INVALID`) sur la carte tant que leurs relais ne sont pas pilotés.**
Fichiers : `components/logique/essai.c/.h` + `config_essai.h` (règles et constantes), `logique.c` (exécution), `components/drivers/chariot.c` (`chariot_deplacer_relatif_mm`), `main/chariot_esp.c`, `main/tache_logique.c` (branchement). Tests : `test_essai.c` (127), `test_logique.c` (222), `test_chariot.c` (76), `ContratCM5RPI/test_regles_v3.py` (16).

## 1. Décisions du CTO
| # | Décision | Date |
|---|---|---|
| D1 | Mode MAINTENANCE seulement (`ACK_REFUSED_MODE` sinon). | 25/11 |
| D2 | Chariot : \|déplacement\| ≤ 100 mm à 25 mm/s, arrêt à l'échéance, référence perdue ensuite. | 25/11 |
| D3 | Servo : 0 à 90°, maintien `duration_ms`, retour à 0° (fond fermé). | 25/11 |
| D4 | Vérins : marche `duration_ms` (≤ 5 s) à travers la garde, puis arrêt. | 25/11 |
| D5 | **Chariot autorisé sans HOME** (position inconnue, sans butée logicielle). | 26/11 |
| D6 | **Angle de servo > 90° refusé** (`ACK_INVALID`), jamais borné en silence. | 26/11 |
| D7 | **Pas de message de fin d'essai** : le CM5 attend `duration_ms`. À signaler à la CEO. | 26/11 |
| D8 | **Vérins en `ACK_INVALID`** tant que la table de vérité des relais manque. | 26/11 |

## 2. Comportement réalisé
- **Ordre des réponses** (le code existant, inchangé) : urgence → CM5 hors service → mode → actionneur 1 à 4 → paramètres (`INVALID`) → actionneur non piloté (`INVALID`) → essai ou cycle en cours (`BUSY`) → `OK`. *Correction : la première version de ce document plaçait le mode avant l'urgence ; le code, comme pour les autres commandes, répond d'abord `REFUSED_EMERGENCY`.*
- **`duration_ms`** : 1 à 5000 ms pour les 4 actionneurs (sauf l'arrêt d'un vérin, où elle est ignorée).
- **Chariot** : valeur ≠ 0, \|valeur\| ≤ 100 mm. Durée minimale = d / 25 mm/s **+ 125 ms de rampe + 100 ms de marge** (100 mm : 4 225 ms ; 10 mm : 625 ms). *Écart avec D2 « d / 25 » : le profil trapézoïdal ajoute 125 ms d'accélération, et sans cela l'essai serait coupé quelques millimètres avant la fin alors que sa durée était jugée suffisante. Mesuré au simulateur : 100 mm = 4,05 à 4,20 s.* Durée trop courte → `INVALID`, rien ne bouge, la référence est conservée.
- **Chariot, butée** : référence connue → la cible doit rester dans [0, 920 mm], sinon `INVALID` ; référence inconnue → aucune butée (D5). La vitesse (25 mm/s) est propre au mouvement : la vitesse réduite du banc n'est pas touchée, **rien à restaurer** (la proposition T-A5 devient sans objet).
- **Chariot, fin** : arrivée à la cible (fin sans arrêt forcé) ou échéance (arrêt immédiat). La référence est retirée **seulement quand l'essai est accepté** (`securite.c` ne le fait plus ; avant, un essai refusé la perdait quand même).
- **Servo** : angle maintenu `duration_ms`, puis retour à 0°. Refusé en `BUSY` si le tri doit encore refermer le fond après un défaut.
- **Vérins** : 1 = descendre = sens 1 (comme la sortie du compactage), -1 = monter = sens 2 *[à confirmer avec la table de vérité]*. Passage par la garde : inversion avant 300 ms, autre vérin en marche ou budget de marche épuisé → `BUSY` (temporaire). `0` arrête tout de suite, même pendant un essai ; sans essai en cours c'est un succès sans effet. Branché dès que `appliquer_verins` ≠ NULL.
- **Un seul essai à la fois** : `BUSY`. Aussi `BUSY` pendant un tri, un compactage ou un homing, et `SET_MODE` / `HOME` sont `BUSY` pendant un essai.
- **Interruptions** : urgence, silence du CM5, `ABORT_CYCLE` et sortie de MAINTENANCE coupent l'essai. Chariot : arrêt immédiat. Vérins : coupés (la garde coupe déjà). Servo : retour à 0° tout de suite, **sauf si les actionneurs sont interdits** (urgence, CM5 muet) : le fond reste en place, comme pendant un tri, et le tri le referme dès que possible (`fond_a_fermer`).
- **Défaut de tri** (`TRI_DEFAUT`) : l'essai du chariot reste possible (diagnostic).
- **Les vérins ne font pas perdre la référence**, le servo non plus.

## 3. Ce qui reste ouvert
1. **Table de vérité des relais** (PCF8574T) : sans elle `appliquer_verins` reste NULL et les essais de vérin répondent `INVALID` sur la carte. Le sens 1 / -1 ci-dessus est à confirmer à ce moment.
2. **Contrat** : aucun code d'ack « non implémenté » ; `INVALID` est le moins mauvais choix pour les vérins (D8), à discuter avec la CEO. Écart contrat / mécanique sur l'angle (contrat 0–180, firmware 0–90). Absence de message de fin d'essai (D7).
3. **Essais sur la carte** : chariot (butée, sens, 25 mm/s, arrêt à l'échéance) et servo (retour à 0°) — après compilation. Le pilote d'essais réels sous tension attend le stabilisateur 24 V (T15) et le moteur.
4. Le faux StamPLC Python accepte les vérins avec des paramètres valides (il ne sait pas si les relais sont pilotés) : la carte réelle répond `INVALID` pour l'instant.

## 4. Essai sur la carte sans CM5 (console de banc)
Trois commandes (compilées seulement si `RECYSTATION_BANC_CONSOLE = 1`) : `cm5 1` (simule les heartbeats : sans cela la carte passe « hors service » 120 s après le démarrage et refuse tout), `mode 3` (maintenance), puis `essai ACT VAL MS`. La commande passe par les vraies règles de sécurité et de la logique ; l'Ack s'écrit dans le journal (« console : Ack = OK / INVALID / BUSY / REFUSED_... »). Suivre le résultat avec `etat` (position du chariot, angle du servo). Séquence : `cm5 1`, `mode 3`, `essai 2 60 1500` (servo à 60° puis retour à 0° après 1,5 s), `essai 1 50 3000` (chariot 50 mm, sans moteur : comptage seulement), `essai 1 100 2000` (doit répondre INVALID), `essai 2 91 1000` (INVALID), `essai 3 1 1000` (INVALID : vérins non pilotés).

