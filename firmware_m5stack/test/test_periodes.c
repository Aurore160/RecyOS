#include <stdio.h>
#include <assert.h>
#include "config_securite.h"
#include "config_periodes.h"
#include "config_tri.h"
#include "config_niveau.h"
#include "config_jsn.h"
#include "config_nema.h"

/* Coherence des delais entre eux (analyse du 23/11). Toute valeur changee dans un config_*.h doit rester
 * compatible : ce test echoue a la compilation ou a l'execution sinon. */
#define VERIF(c, msg) _Static_assert(c, msg)

/* Heartbeat : un heartbeat perdu (ecart 2 periodes) ne doit pas declarer le silence ; marge d'au moins 500 ms */
VERIF(2UL * HEARTBEAT_PERIODE_MS + 500UL <= SEC_CM5_SILENCE_MS, "un heartbeat perdu declencherait le silence");
/* ... mais deux heartbeats perdus doivent le declencher (sinon la detection serait trop lente) */
VERIF(3UL * HEARTBEAT_PERIODE_MS > SEC_CM5_SILENCE_MS, "deux heartbeats perdus ne declenchent pas le silence");
/* OTA : la validation doit venir APRES le delai du chien de garde des taches (5 s, sdkconfig) : une boucle figee n'est jamais declaree saine */
VERIF(OTA_VALIDATION_APRES_MS > 5000UL, "la validation OTA viendrait avant le chien de garde");
/* Ack : delai total d'une commande (1 + renvois) inferieur au silence : un renvoi ne declenche jamais le mode degrade */
VERIF((1UL + ACK_RENVOIS_MAX) * ACK_DELAI_MS < SEC_CM5_SILENCE_MS, "les renvois depassent le silence");
/* La tache de securite doit voir le silence a peu pres a l'heure */
VERIF(SECURITE_PAS_PERIODE_MS * 10UL <= SEC_CM5_SILENCE_MS, "pas de securite trop lent");
/* Resets : 3 resets doivent tenir dans la fenetre de 10 min, sinon la limite ne joue jamais */
VERIF(SEC_CM5_DEMARRAGE_INITIAL_MS + (SEC_CM5_RESETS_MAX - 1UL) * (SEC_CM5_RESET_IMPULSION_MS + SEC_CM5_DEMARRAGE_MS) < SEC_CM5_FENETRE_RESETS_MS,
       "3 resets ne tiennent pas dans la fenetre");
/* Pause apres les resets plus longue que la fenetre : le compte repart a zero apres la pause */
VERIF(SEC_CM5_PAUSE_MS >= SEC_CM5_FENETRE_RESETS_MS, "pause plus courte que la fenetre");
/* Tri : limite du StamPLC avant defaut (2 deplacements + trappe) < delai de garde du CM5 */
#define TRI_LIMITE_MS (2UL * TRI_DELAI_DEPLACEMENT_MS + 2UL * TRI_SERVO_DUREE_MOUVEMENT_MS + TRI_DUREE_CHUTE_MS)
VERIF(TRI_LIMITE_MS < CM5_GARDE_TRI_MS, "le CM5 conclurait a une panne avant le defaut du StamPLC");
/* Niveau : le pire cycle d'un bac tient dans la periode (idem _Static_assert de niveau.h) */
VERIF((NIVEAU_ECHANTILLONS * JSN_MESURE_PIRE_US) / 1000 + (NIVEAU_ECHANTILLONS - 1) * NIVEAU_PAUSE_MESURE_MS <= NIVEAU_PERIODE_CYCLE_MS, "cycle de niveau trop long");
/* Verins : un cycle de compactage consomme exactement le budget (120 s par fenetre de 20 min) : il ne doit pas le depasser */
VERIF(SEC_COMPACTION_RESERVE_MS < SEC_VERIN_MARCHE_FENETRE_MS, "la reserve depasse le budget de marche");
VERIF(SEC_VERIN_MARCHE_MAX_MS <= SEC_VERIN_MARCHE_FENETRE_MS - SEC_COMPACTION_RESERVE_MS, "la marche continue max depasse le budget utile");
/* Vitesse de pas dans la limite du reglage */
VERIF((unsigned long)TRI_VITESSE_MAX_MM_S * TRI_PAS_PAR_MM <= NEMA_STEP_MAX_HZ, "frequence STEP au-dessus de la limite");

int main(void) { puts("test_periodes OK"); return 0; }
