#include <stdio.h>
#include <string.h>
#include "logique_pb.h"
static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
int main(void)
{
    recystation_comm_Command c = recystation_comm_Command_init_zero; logique_cmd_t o; uint64_t ep = 0;
    c.type = recystation_comm_CommandType_CMD_SORT_WASTE; c.which_params = recystation_comm_Command_sort_waste_tag; c.params.sort_waste.bac = recystation_comm_Bac_BAC_PAPIER;
    CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.base.type == SEC_CMD_SORT_WASTE && o.base.param == (int)recystation_comm_Bac_BAC_PAPIER);
    c.which_params = recystation_comm_Command_start_compaction_tag;                       /* type et params se contredisent */
    CHECK(!logique_pb_vers_cmd(&c, &o, &ep));
    c.type = recystation_comm_CommandType_CMD_UNSPECIFIED; CHECK(!logique_pb_vers_cmd(&c, &o, &ep));
    c.type = (recystation_comm_CommandType)10; CHECK(!logique_pb_vers_cmd(&c, &o, &ep));  /* ancien open_trapdoor */
    c = (recystation_comm_Command)recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_TEST_ACTUATOR; c.which_params = recystation_comm_Command_test_actuator_tag;
    c.params.test_actuator.actuator = recystation_comm_Actuator_ACTUATOR_CARRIAGE; c.params.test_actuator.value = -40; c.params.test_actuator.duration_ms = 2500;
    CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.base.param == 1 && o.valeur == -40 && o.duree_ms == 2500);
    c = (recystation_comm_Command)recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_SET_OUTPUT; c.which_params = recystation_comm_Command_set_output_tag;
    c.params.set_output.output = recystation_comm_OutputId_OUTPUT_LIGHT; c.params.set_output.enabled = true;
    CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.base.param == 2 && o.valeur == 1);
    c = (recystation_comm_Command)recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_SET_CHARGE_PORT; c.which_params = recystation_comm_Command_set_charge_port_tag; c.params.set_charge_port.port_id = 1; c.params.set_charge_port.enabled = true;
    CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.base.param == 1 && o.valeur == 1);
    c = (recystation_comm_Command)recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_SET_LED; c.which_params = recystation_comm_Command_set_led_tag; c.params.set_led.red = 255; c.params.set_led.green = 0x10; c.params.set_led.blue = 0x01;
    CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.valeur == 0xFF1001);
    c.params.set_led.blue = 255; CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.valeur == 0xFF10FF);
    c.params.set_led.blue = 256; CHECK(!logique_pb_vers_cmd(&c, &o, &ep));                    /* composant > 255 : refuse, jamais tronque */
    c.params.set_led.blue = 1; c.params.set_led.red = 0xFFFFFFFFu; CHECK(!logique_pb_vers_cmd(&c, &o, &ep));
    c.params.set_led.red = 255; c.params.set_led.green = 1000; CHECK(!logique_pb_vers_cmd(&c, &o, &ep));
    c = (recystation_comm_Command)recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_SET_TIME; c.which_params = recystation_comm_Command_set_time_tag; c.params.set_time.epoch_seconds_utc = 1795000000ull;
    CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.base.type == SEC_CMD_SET_TIME && ep == 1795000000ull);
    c = (recystation_comm_Command)recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_EMERGENCY_STOP; c.which_params = recystation_comm_Command_emergency_stop_tag;
    CHECK(logique_pb_vers_cmd(&c, &o, &ep) && o.base.type == SEC_CMD_EMERGENCY_STOP);
    c.which_params = 0; CHECK(!logique_pb_vers_cmd(&c, &o, &ep));                          /* params absent */
    CHECK(logique_pb_ack(SEC_ACK_REFUSED_NOT_HOMED) == recystation_comm_AckStatus_ACK_REFUSED_NOT_HOMED && logique_pb_ack(SEC_ACK_BUSY) == recystation_comm_AckStatus_ACK_BUSY);
    CHECK(logique_pb_ack((sec_ack_t)99) == recystation_comm_AckStatus_ACK_INVALID);
    logique_pb_alerte_t a[LOGIQUE_PB_ALERTES_MAX];
    CHECK(logique_pb_alertes(0, a) == 0);
    CHECK(logique_pb_alertes(SEC_EVT_CM5_SILENCE | SEC_EVT_CM5_RESET | SEC_EVT_MODE_CHANGE | SEC_EVT_ARRET_CYCLE, a) == 0);
    CHECK(logique_pb_alertes(SEC_EVT_URGENCE_DECLENCHEE, a) == 1 && a[0].code == recystation_comm_AlertCode_ALERT_EMERGENCY_TRIGGERED && a[0].severite == recystation_comm_AlertSeverity_CRITICAL);
    CHECK(logique_pb_alertes(SEC_EVT_URGENCE_EFFACEE | SEC_EVT_CM5_REPRISE | SEC_EVT_CM5_PAUSE, a) == 4);      /* effacee + NOT_HOMED + reprise + pause */
    CHECK(logique_pb_alertes(SEC_EVT_URGENCE_EFFACEE, a) == 2 && a[0].code == recystation_comm_AlertCode_ALERT_EMERGENCY_CLEARED && a[1].code == recystation_comm_AlertCode_ALERT_NOT_HOMED && a[1].severite == recystation_comm_AlertSeverity_WARNING);
    CHECK(logique_pb_alertes(LOGIQUE_EVT_HOMING_ECHEC, a) == 1 && a[0].code == recystation_comm_AlertCode_ALERT_NOT_HOMED);
    CHECK(logique_pb_alertes(SEC_EVT_URGENCE_DECLENCHEE, a) == 1);                                           /* l'urgence seule : pas de NOT_HOMED en plus */
    CHECK(logique_pb_alertes(LOGIQUE_EVT_BATTERIE_BASSE, a) == 1 && a[0].code == recystation_comm_AlertCode_ALERT_BATTERY_LOW && a[0].severite == recystation_comm_AlertSeverity_WARNING);
    CHECK(logique_pb_alertes(LOGIQUE_EVT_CHARIOT_DELAI, a) == 1 && a[0].code == recystation_comm_AlertCode_ALERT_MOTOR_FAULT);
    logique_activite_t act; memset(&act, 0, sizeof act);
    act.mode = SEC_MODE_NORMAL; act.homed = true; act.tri_etat = TRI_CHUTE; act.tri_bac = TRI_BAC_NON_RECYCLABLE; act.compactage = COMPACTAGE_RENTREE;
    act.compactage_bac = 1; act.compactage_cycle = 2; act.dernier_tri = LOG_RES_DELAI; act.dernier_compactage = LOG_RES_ABANDON;
    recystation_comm_ActivityStatus as;
    logique_pb_activite(&act, &as);
    CHECK(as.mode == recystation_comm_OperatingMode_MODE_NORMAL && as.homed && as.sort_state == recystation_comm_SortState_SORT_DROPPING && as.sort_bac == recystation_comm_Bac_BAC_NON_RECYCLABLE);
    CHECK(as.compaction_state == recystation_comm_CompactionState_COMPACTION_RUNNING && as.compaction_bac == recystation_comm_Bac_BAC_PLASTIQUE && as.compaction_cycle == 2);
    CHECK(as.last_sort_result == recystation_comm_CycleResult_RESULT_TIMEOUT && as.last_compaction_result == recystation_comm_CycleResult_RESULT_ABORTED);
    memset(&act, 0, sizeof act); act.mode = SEC_MODE_VIDAGE;
    logique_pb_activite(&act, &as);
    CHECK(as.sort_state == recystation_comm_SortState_SORT_IDLE && as.compaction_state == recystation_comm_CompactionState_COMPACTION_IDLE && as.sort_bac == recystation_comm_Bac_BAC_UNSPECIFIED && !as.homed);
    act.tri_etat = TRI_DEFAUT; logique_pb_activite(&act, &as); CHECK(as.sort_state == recystation_comm_SortState_SORT_FAULT);
    printf("test_logique_pb %s (%d verifications)\n", fails ? "ECHEC" : "OK", checks);
    return fails ? 1 : 0;
}
