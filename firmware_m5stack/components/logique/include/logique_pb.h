#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "contrat.pb.h"
#include "logique.h"

/* Traduction contrat Protobuf <-> logique (sans materiel, testable sur PC : test/test_logique_pb.c). */

/* Command du contrat -> logique_cmd_t. Rend false si le type est inconnu / non specifie ou contredit le "params" rempli (reponse : ACK_INVALID).
 * Champs : SORT_WASTE / START_COMPACTION : base.param = bac ; SET_MODE : mode ; TEST_ACTUATOR : param = actuator, valeur = value, duree_ms ;
 * SET_OUTPUT : param = output, valeur = enabled ; SET_CHARGE_PORT : param = port_id, valeur = enabled ;
 * SET_LED : param = led_id, valeur = 0xRRGGBB ; SET_TIME : *epoch_s recoit l'heure UTC (sinon inchange) et valeur = 0. */
bool logique_pb_vers_cmd(const recystation_comm_Command *c, logique_cmd_t *out, uint64_t *epoch_s);
/* sec_ack_t -> AckStatus du contrat (les valeurs sont identiques ; fonction explicite pour que le compilateur verifie). */
recystation_comm_AckStatus logique_pb_ack(sec_ack_t a);

typedef struct {
    recystation_comm_AlertSeverity severite;
    recystation_comm_AlertCode code;
    const char *detail;
} logique_pb_alerte_t;
#define LOGIQUE_PB_ALERTES_MAX 8
/* Evenements SEC_EVT_* -> alertes a envoyer au CM5 (une par evenement qui en a une). Rend le nombre ecrit dans out[]. */
int logique_pb_alertes(uint32_t evt, logique_pb_alerte_t out[LOGIQUE_PB_ALERTES_MAX]);

/* logique_activite_t -> message ActivityStatus du contrat. COMPACTION_FAULT n'est pas utilise : un compactage interrompu est un resultat
 * (RESULT_ABORTED), pas un etat ; RESULT_OBSTACLE viendra avec le courant du bus (INA226, pas encore pilote). */
void logique_pb_activite(const logique_activite_t *a, recystation_comm_ActivityStatus *out);
