/* Test PC de protocole.c : trames, versions, Ack, heartbeat, alertes avec renvoi. Pilote le protocole comme le ferait le CM5. */
#include <stdio.h>
#include <string.h>
#include "protocole.h"
#include "pb_decode.h"
#include "pb_encode.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

/* ---- UART simule : tout ce que le StamPLC ecrit est decode et range ---- */
#define MAX_SORTIES 32
static recystation_comm_Envelope sorties[MAX_SORTIES]; static int nb_sorties;
static bool ecriture_ko; static uint32_t horloge; static int verrous, deverrous;

static bool h_ecrire(const uint8_t *o, size_t n)
{
    if (ecriture_ko) return false;
    if (n < 3 || o[0] != 0x00 || o[n - 1] != 0x00) return false;
    uint8_t proto[TRAME_TAILLE_MAX_PROTOBUF];
    int m = trame_decoder_corps(o + 1, n - 2, proto, sizeof proto);
    if (m < 0) return false;
    recystation_comm_Envelope e = recystation_comm_Envelope_init_zero;
    pb_istream_t s = pb_istream_from_buffer(proto, (size_t)m);
    if (!pb_decode(&s, recystation_comm_Envelope_fields, &e)) return false;
    if (nb_sorties < MAX_SORTIES) sorties[nb_sorties++] = e;
    return true;
}
static uint32_t h_heure(void) { return horloge; }
static void h_verr(void) { verrous++; }
static void h_deverr(void) { deverrous++; }
static const protocole_hal_t HAL = { h_ecrire, h_heure, h_verr, h_deverr };

/* ---- gestionnaires ---- */
static protocole_t P;
static int nb_cmd, nb_hb; static uint32_t derniere_cmd_id; static recystation_comm_Command derniere_cmd; static recystation_comm_AckStatus reponse = recystation_comm_AckStatus_ACK_OK;
static void g_cmd(void *ctx, uint32_t id, const recystation_comm_Command *c) { (void)ctx; nb_cmd++; derniere_cmd_id = id; derniere_cmd = *c; protocole_repondre(&P, id, reponse); }
static void g_hb(void *ctx, const recystation_comm_Heartbeat *h) { (void)ctx; (void)h; nb_hb++; }
static const protocole_gestionnaires_t GEST = { g_cmd, g_hb, 0 };

/* ---- CM5 simule ---- */
static size_t trame_de(const recystation_comm_Envelope *e, uint8_t *trame)
{
    uint8_t proto[TRAME_TAILLE_MAX_PROTOBUF];
    pb_ostream_t s = pb_ostream_from_buffer(proto, sizeof proto);
    if (!pb_encode(&s, recystation_comm_Envelope_fields, e)) return 0;
    int n = trame_encoder(proto, s.bytes_written, trame, TRAME_TAILLE_MAX);
    return n > 0 ? (size_t)n : 0;
}
static void injecter_octets(const uint8_t *o, size_t n) { for (size_t i = 0; i < n; i++) protocole_octet_recu(&P, o[i]); }
static void injecter(const recystation_comm_Envelope *e) { uint8_t t[TRAME_TAILLE_MAX]; size_t n = trame_de(e, t); injecter_octets(t, n); }

static recystation_comm_Envelope cmd_sort(uint32_t id, uint32_t version, recystation_comm_Bac bac)
{
    recystation_comm_Envelope e = recystation_comm_Envelope_init_zero;
    e.protocol_version = version; e.message_id = id; e.session_id = 777;
    e.which_payload = recystation_comm_Envelope_command_tag;
    e.payload.command.type = recystation_comm_CommandType_CMD_SORT_WASTE;
    e.payload.command.which_params = recystation_comm_Command_sort_waste_tag;
    e.payload.command.params.sort_waste.bac = bac;
    return e;
}
static recystation_comm_Envelope hb_cm5(recystation_comm_HeartbeatSource src)
{
    recystation_comm_Envelope e = recystation_comm_Envelope_init_zero;
    e.protocol_version = 3; e.message_id = 5; e.session_id = 777;
    e.which_payload = recystation_comm_Envelope_heartbeat_tag;
    e.payload.heartbeat.source = src; e.payload.heartbeat.mode = recystation_comm_OperatingMode_MODE_NORMAL;
    return e;
}
static void raz(void) { nb_sorties = 0; nb_cmd = nb_hb = 0; ecriture_ko = false; horloge = 1000; verrous = deverrous = 0;
    reponse = recystation_comm_AckStatus_ACK_OK; protocole_init(&P, &HAL, &GEST, 0xABCD1234u); }

int main(void)
{
    /* 1. commande valide : le gestionnaire recoit la commande, l'Ack part avec le bon identifiant */
    raz();
    recystation_comm_Envelope c = cmd_sort(42, 3, recystation_comm_Bac_BAC_PLASTIQUE);
    injecter(&c);
    CHECK(nb_cmd == 1 && derniere_cmd_id == 42 && derniere_cmd.type == recystation_comm_CommandType_CMD_SORT_WASTE);
    CHECK(derniere_cmd.params.sort_waste.bac == recystation_comm_Bac_BAC_PLASTIQUE);
    CHECK(nb_sorties == 1 && sorties[0].which_payload == recystation_comm_Envelope_ack_tag);
    CHECK(sorties[0].payload.ack.acked_message_id == 42 && sorties[0].payload.ack.status == recystation_comm_AckStatus_ACK_OK);
    CHECK(sorties[0].protocol_version == 3 && sorties[0].session_id == 0xABCD1234u && sorties[0].message_id == 1 && sorties[0].device_uptime_ms == 1000);
    CHECK(verrous == deverrous && verrous > 0);

    /* un refus du gestionnaire est transmis tel quel ; les message_id sortants s'incrementent */
    reponse = recystation_comm_AckStatus_ACK_REFUSED_NOT_HOMED;
    c = cmd_sort(43, 3, recystation_comm_Bac_BAC_PAPIER); injecter(&c);
    CHECK(nb_sorties == 2 && sorties[1].payload.ack.status == recystation_comm_AckStatus_ACK_REFUSED_NOT_HOMED && sorties[1].message_id == 2);

    /* 2. mauvaise version : ACK_VERSION_UNSUPPORTED, gestionnaire non appele */
    raz();
    c = cmd_sort(7, 2, recystation_comm_Bac_BAC_PLASTIQUE); injecter(&c);
    CHECK(nb_cmd == 0 && nb_sorties == 1 && sorties[0].payload.ack.status == recystation_comm_AckStatus_ACK_VERSION_UNSUPPORTED && sorties[0].payload.ack.acked_message_id == 7);

    /* 3. heartbeat : seul celui du CM5 est transmis */
    raz();
    recystation_comm_Envelope h = hb_cm5(recystation_comm_HeartbeatSource_HEARTBEAT_SOURCE_CM5); injecter(&h);
    CHECK(nb_hb == 1 && nb_sorties == 0);
    h = hb_cm5(recystation_comm_HeartbeatSource_HEARTBEAT_SOURCE_UNSPECIFIED); injecter(&h);
    h = hb_cm5(recystation_comm_HeartbeatSource_HEARTBEAT_SOURCE_STAMPLC); injecter(&h);
    CHECK(nb_hb == 1);

    /* 4. trame au CRC faux : ignoree ; la suivante passe ; bruit et 0x00 en trop sans effet ; octet par octet */
    raz();
    uint8_t t[TRAME_TAILLE_MAX]; c = cmd_sort(10, 3, recystation_comm_Bac_BAC_PLASTIQUE);
    size_t n = trame_de(&c, t); uint8_t abimee[TRAME_TAILLE_MAX]; memcpy(abimee, t, n); abimee[n / 2] ^= 0x01;
    injecter_octets(abimee, n);
    CHECK(nb_cmd == 0 && (P.trames_crc + P.trames_cobs + P.messages_illisibles) == 1);
    const uint8_t bruit[] = { 0x00, 0x00, 0x13, 0x37, 0x00, 0x00, 0x00 };
    injecter_octets(bruit, sizeof bruit);
    CHECK(nb_cmd == 0);
    injecter_octets(t, n);
    CHECK(nb_cmd == 1 && derniere_cmd_id == 10);
    injecter_octets(t + 1, n - 1);                         /* sans le 0x00 de tete : le 0x00 final de la trame precedente sert de delimiteur */
    CHECK(nb_cmd == 2);

    /* 5. deux trames collees (un seul 0x00 entre elles) */
    raz();
    uint8_t deux[2 * TRAME_TAILLE_MAX]; c = cmd_sort(20, 3, recystation_comm_Bac_BAC_PLASTIQUE); size_t n1 = trame_de(&c, deux);
    c = cmd_sort(21, 3, recystation_comm_Bac_BAC_PAPIER); size_t n2 = trame_de(&c, t); memcpy(deux + n1 - 1, t, n2);
    injecter_octets(deux, n1 + n2 - 1);
    CHECK(nb_cmd == 2 && derniere_cmd_id == 21);

    /* 6. trame trop longue : jetee, la suivante passe */
    raz();
    protocole_octet_recu(&P, 0x00);
    for (int i = 0; i < 1000; i++) protocole_octet_recu(&P, 0x55);
    protocole_octet_recu(&P, 0x00);
    CHECK(P.trames_trop_longues == 1 && nb_cmd == 0);
    c = cmd_sort(30, 3, recystation_comm_Bac_BAC_PLASTIQUE); injecter(&c);
    CHECK(nb_cmd == 1);

    /* 7. emission : heartbeat (source forcee), activite, rapport */
    raz();
    recystation_comm_Heartbeat hb = recystation_comm_Heartbeat_init_zero; hb.mode = recystation_comm_OperatingMode_MODE_VIDAGE; hb.cm5_reset_count = 2; hb.firmware_version = 0x00010002; hb.source = recystation_comm_HeartbeatSource_HEARTBEAT_SOURCE_CM5;
    CHECK(protocole_envoyer_heartbeat(&P, &hb));
    CHECK(sorties[0].which_payload == recystation_comm_Envelope_heartbeat_tag && sorties[0].payload.heartbeat.source == recystation_comm_HeartbeatSource_HEARTBEAT_SOURCE_STAMPLC
          && sorties[0].payload.heartbeat.cm5_reset_count == 2 && sorties[0].payload.heartbeat.mode == recystation_comm_OperatingMode_MODE_VIDAGE);
    recystation_comm_ActivityStatus as = recystation_comm_ActivityStatus_init_zero; as.homed = true; as.sort_state = recystation_comm_SortState_SORT_MOVING;
    CHECK(protocole_envoyer_activite(&P, &as) && sorties[1].payload.activity_status.homed && sorties[1].payload.activity_status.sort_state == recystation_comm_SortState_SORT_MOVING);
    recystation_comm_SensorReport sr = recystation_comm_SensorReport_init_zero; sr.levels_count = 3; sr.levels[2].bac = recystation_comm_Bac_BAC_NON_RECYCLABLE; sr.levels[2].fill_level_pct = 55.5f; sr.valid_mask = 0x7F;
    CHECK(protocole_envoyer_rapport(&P, &sr) && sorties[2].payload.sensor_report.levels_count == 3 && sorties[2].payload.sensor_report.levels[2].fill_level_pct == 55.5f && sorties[2].payload.sensor_report.valid_mask == 0x7F);

    /* 8. ecriture UART en echec : rien n'est compte comme envoye, l'identifiant n'est pas consomme */
    ecriture_ko = true;
    uint32_t avant = P.prochain_id;
    CHECK(!protocole_envoyer_heartbeat(&P, &hb) && P.prochain_id == avant && P.ecritures_echouees == 1);
    ecriture_ko = false;

    /* 9. alerte : Ack du CM5 -> plus de renvoi */
    raz();
    char long_texte[100]; memset(long_texte, 'x', sizeof long_texte - 1); long_texte[sizeof long_texte - 1] = 0;
    CHECK(protocole_envoyer_alerte(&P, recystation_comm_AlertSeverity_CRITICAL, recystation_comm_AlertCode_ALERT_EMERGENCY_TRIGGERED, long_texte));
    CHECK(nb_sorties == 1 && sorties[0].which_payload == recystation_comm_Envelope_alert_tag && strlen(sorties[0].payload.alert.detail) == 63);
    uint32_t id_alerte = sorties[0].message_id;
    horloge += 999; protocole_pas(&P); CHECK(nb_sorties == 1);                   /* pas encore 1 s */
    recystation_comm_Envelope ack = recystation_comm_Envelope_init_zero; ack.protocol_version = 3; ack.message_id = 9; ack.which_payload = recystation_comm_Envelope_ack_tag;
    ack.payload.ack.acked_message_id = id_alerte; ack.payload.ack.status = recystation_comm_AckStatus_ACK_OK; injecter(&ack);
    horloge += 5000; protocole_pas(&P); CHECK(nb_sorties == 1);                  /* acquittee : aucun renvoi */

    /* 10. alerte sans Ack : 2 renvois (meme contenu, nouveaux identifiants), puis abandon ; un Ack tardif sur le dernier identifiant la solde */
    raz();
    protocole_envoyer_alerte(&P, recystation_comm_AlertSeverity_WARNING, recystation_comm_AlertCode_ALERT_DEGRADED_MODE, "reprise");
    horloge += 1000; protocole_pas(&P);
    CHECK(nb_sorties == 2 && sorties[1].message_id != sorties[0].message_id && sorties[1].payload.alert.code == recystation_comm_AlertCode_ALERT_DEGRADED_MODE
          && strcmp(sorties[1].payload.alert.detail, "reprise") == 0);
    horloge += 1000; protocole_pas(&P);
    CHECK(nb_sorties == 3);
    horloge += 1000; protocole_pas(&P);
    CHECK(nb_sorties == 3 && P.alertes_abandonnees == 1);
    for (int i = 0; i < PROTOCOLE_ALERTES_MAX; i++) CHECK(!P.alertes[i].utilise);

    /* 11. file d'alertes pleine : l'alerte part quand meme, sans suivi */
    raz();
    for (int i = 0; i < PROTOCOLE_ALERTES_MAX; i++) CHECK(protocole_envoyer_alerte(&P, recystation_comm_AlertSeverity_INFO, recystation_comm_AlertCode_ALERT_NOT_HOMED, 0));
    CHECK(!protocole_envoyer_alerte(&P, recystation_comm_AlertSeverity_INFO, recystation_comm_AlertCode_ALERT_NOT_HOMED, 0) && nb_sorties == PROTOCOLE_ALERTES_MAX + 1);

    /* 12. sans gestionnaire de commande : BUSY */
    raz(); protocole_init(&P, &HAL, 0, 1);
    c = cmd_sort(50, 3, recystation_comm_Bac_BAC_PLASTIQUE); injecter(&c);
    CHECK(nb_sorties == 1 && sorties[0].payload.ack.status == recystation_comm_AckStatus_ACK_BUSY);

    printf("test_protocole %s (%d verifications)\n", fails ? "ECHEC" : "OK", checks);
    return fails ? 1 : 0;
}
