#include "logique_pb.h"

_Static_assert((int)LOG_RES_OK == (int)recystation_comm_CycleResult_RESULT_OK && (int)LOG_RES_OBSTACLE == (int)recystation_comm_CycleResult_RESULT_OBSTACLE
               && (int)LOG_RES_DELAI == (int)recystation_comm_CycleResult_RESULT_TIMEOUT && (int)LOG_RES_ABANDON == (int)recystation_comm_CycleResult_RESULT_ABORTED
               && (int)LOG_RES_AUCUN == (int)recystation_comm_CycleResult_RESULT_NONE, "logique_resultat_t different de CycleResult");

#define T(x) recystation_comm_CommandType_##x
#define P(x) recystation_comm_Command_##x##_tag

bool logique_pb_vers_cmd(const recystation_comm_Command *c, logique_cmd_t *out, uint64_t *epoch_s)
{
    logique_cmd_t r = { .base = { .type = SEC_CMD_NONE, .param = 0 }, .valeur = 0, .duree_ms = 0 };
    pb_size_t attendu = 0;
    switch (c->type) {
    case T(CMD_START_COMPACTION): attendu = P(start_compaction); r.base.param = (int)c->params.start_compaction.bac; break;
    case T(CMD_SORT_WASTE):       attendu = P(sort_waste);       r.base.param = (int)c->params.sort_waste.bac; break;
    case T(CMD_SET_MODE):         attendu = P(set_mode);         r.base.param = (int)c->params.set_mode.mode; break;
    case T(CMD_TEST_ACTUATOR):    attendu = P(test_actuator);
        r.base.param = (int)c->params.test_actuator.actuator; r.valeur = c->params.test_actuator.value; r.duree_ms = c->params.test_actuator.duration_ms; break;
    case T(CMD_SET_OUTPUT):       attendu = P(set_output);
        r.base.param = (int)c->params.set_output.output; r.valeur = c->params.set_output.enabled ? 1 : 0; break;
    case T(CMD_SET_CHARGE_PORT):  attendu = P(set_charge_port);
        r.base.param = (int)c->params.set_charge_port.port_id; r.valeur = c->params.set_charge_port.enabled ? 1 : 0; break;
    case T(CMD_SET_LED):          attendu = P(set_led);
        if (c->params.set_led.red > 255u || c->params.set_led.green > 255u || c->params.set_led.blue > 255u) return false;   /* composant hors 0..255 : jamais tronque en silence */
        r.base.param = (int)c->params.set_led.led_id;
        r.valeur = (int32_t)(((c->params.set_led.red & 0xFFu) << 16) | ((c->params.set_led.green & 0xFFu) << 8) | (c->params.set_led.blue & 0xFFu)); break;
    case T(CMD_SET_TIME):         attendu = P(set_time); if (epoch_s) *epoch_s = c->params.set_time.epoch_seconds_utc; break;
    case T(CMD_EMERGENCY_STOP):   attendu = P(emergency_stop); break;
    case T(CMD_CLEAR_EMERGENCY):  attendu = P(clear_emergency); break;
    case T(CMD_HOME):             attendu = P(home); break;
    case T(CMD_ABORT_CYCLE):      attendu = P(abort_cycle); break;
    case T(CMD_READ_SENSORS):     attendu = P(read_sensors); break;
    default: return false;
    }
    if (c->which_params != attendu) return false;
    r.base.type = (sec_cmd_t)c->type;
    *out = r;
    return true;
}

recystation_comm_AckStatus logique_pb_ack(sec_ack_t a)
{
    switch (a) {
    case SEC_ACK_OK:                 return recystation_comm_AckStatus_ACK_OK;
    case SEC_ACK_REFUSED_EMERGENCY:  return recystation_comm_AckStatus_ACK_REFUSED_EMERGENCY;
    case SEC_ACK_INVALID:            return recystation_comm_AckStatus_ACK_INVALID;
    case SEC_ACK_BUSY:               return recystation_comm_AckStatus_ACK_BUSY;
    case SEC_ACK_REFUSED_MODE:       return recystation_comm_AckStatus_ACK_REFUSED_MODE;
    case SEC_ACK_REFUSED_NOT_HOMED:  return recystation_comm_AckStatus_ACK_REFUSED_NOT_HOMED;
    default:                         return recystation_comm_AckStatus_ACK_INVALID;
    }
}

int logique_pb_alertes(uint32_t evt, logique_pb_alerte_t out[LOGIQUE_PB_ALERTES_MAX])
{
    int n = 0;
    if (evt & SEC_EVT_URGENCE_DECLENCHEE) out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_CRITICAL, recystation_comm_AlertCode_ALERT_EMERGENCY_TRIGGERED, "arret d'urgence" };
    if (evt & SEC_EVT_URGENCE_EFFACEE)    out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_INFO, recystation_comm_AlertCode_ALERT_EMERGENCY_CLEARED, "urgence effacee" };
    /* Reference du chariot perdue : alerte WARNING pour les pertes que le CM5 ne peut pas deviner (homing echoue) et apres l'effacement de l'urgence (le CM5 doit relancer HOME).
     * Pas pour les essais de maintenance (commandes par le technicien), ni pour l'urgence ou le CM5 muet (deja signales). [PROPOSITION de gravite] */
    if (evt & SEC_EVT_URGENCE_EFFACEE)    out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_WARNING, recystation_comm_AlertCode_ALERT_NOT_HOMED, "reference perdue : HOME necessaire" };
    if (evt & LOGIQUE_EVT_HOMING_ECHEC)   out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_WARNING, recystation_comm_AlertCode_ALERT_NOT_HOMED, "homing echoue : HOME necessaire" };
    if (evt & LOGIQUE_EVT_CHARIOT_DELAI)  out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_CRITICAL, recystation_comm_AlertCode_ALERT_MOTOR_FAULT, "chariot : delai de deplacement depasse" };   /* [PROPOSITION] gravite */
    if (evt & LOGIQUE_EVT_BATTERIE_BASSE) out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_WARNING, recystation_comm_AlertCode_ALERT_BATTERY_LOW, "tension du bus sous le seuil" };   /* [PROPOSITION] gravite */
    if (evt & SEC_EVT_CM5_PAUSE)          out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_CRITICAL, recystation_comm_AlertCode_ALERT_DEGRADED_MODE, "resets CM5 epuises, pause 30 min" };
    if (evt & SEC_EVT_CM5_REPRISE)        out[n++] = (logique_pb_alerte_t){ recystation_comm_AlertSeverity_WARNING, recystation_comm_AlertCode_ALERT_DEGRADED_MODE, "reprise apres silence du CM5" };
    /* SEC_EVT_CM5_SILENCE et SEC_EVT_CM5_RESET : le CM5 est muet ou en train d'etre reinitialise, il ne peut pas recevoir : pas d'alerte (la reprise le dira). */
    return n;
}

void logique_pb_activite(const logique_activite_t *a, recystation_comm_ActivityStatus *o)
{
    static const recystation_comm_SortState tri[] = {
        [TRI_REPOS] = recystation_comm_SortState_SORT_IDLE, [TRI_ALLER_BAC] = recystation_comm_SortState_SORT_MOVING,
        [TRI_OUVERTURE_FOND] = recystation_comm_SortState_SORT_OPENING, [TRI_CHUTE] = recystation_comm_SortState_SORT_DROPPING,
        [TRI_FERMETURE_FOND] = recystation_comm_SortState_SORT_CLOSING, [TRI_RETOUR] = recystation_comm_SortState_SORT_RETURNING,
        [TRI_DEFAUT] = recystation_comm_SortState_SORT_FAULT };
    *o = (recystation_comm_ActivityStatus)recystation_comm_ActivityStatus_init_zero;
    o->mode = (recystation_comm_OperatingMode)a->mode;
    o->homed = a->homed;
    o->sort_state = ((unsigned)a->tri_etat <= TRI_DEFAUT) ? tri[a->tri_etat] : recystation_comm_SortState_SORT_UNSPECIFIED;
    o->sort_bac = (recystation_comm_Bac)a->tri_bac;
    o->compaction_state = (a->compactage == COMPACTAGE_REPOS) ? recystation_comm_CompactionState_COMPACTION_IDLE : recystation_comm_CompactionState_COMPACTION_RUNNING;
    o->compaction_bac = (recystation_comm_Bac)a->compactage_bac;
    o->compaction_cycle = (uint32_t)a->compactage_cycle;
    o->last_sort_result = (recystation_comm_CycleResult)a->dernier_tri;
    o->last_compaction_result = (recystation_comm_CycleResult)a->dernier_compactage;
}
