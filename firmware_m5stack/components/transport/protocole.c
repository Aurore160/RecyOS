#include "protocole.h"
#include <string.h>
#include "pb_decode.h"
#include "pb_encode.h"

static void verrou(protocole_t *p)   { if (p->hal->verrouiller)   p->hal->verrouiller(); }
static void deverrou(protocole_t *p) { if (p->hal->deverrouiller) p->hal->deverrouiller(); }

void protocole_init(protocole_t *p, const protocole_hal_t *hal, const protocole_gestionnaires_t *g, uint32_t session_id)
{
    memset(p, 0, sizeof *p);
    p->hal = hal;
    if (g) p->gest = *g;
    p->session_id = session_id;
    p->prochain_id = 1;
}

/* Verrou tenu par l'appelant. Rend le message_id utilise, ou 0 en cas d'echec. */
static uint32_t envoyer_envelope(protocole_t *p, recystation_comm_Envelope *e)
{
    e->protocol_version = PROTOCOLE_VERSION;
    e->message_id = p->prochain_id;
    e->session_id = p->session_id;
    e->device_uptime_ms = p->hal->heure_ms();

    uint8_t proto[TRAME_TAILLE_MAX_PROTOBUF];
    pb_ostream_t flux = pb_ostream_from_buffer(proto, sizeof proto);
    if (!pb_encode(&flux, recystation_comm_Envelope_fields, e)) return 0;
    uint8_t trame[TRAME_TAILLE_MAX];
    int n = trame_encoder(proto, flux.bytes_written, trame, sizeof trame);
    if (n <= 0) return 0;
    if (!p->hal->ecrire(trame, (size_t)n)) { p->ecritures_echouees++; return 0; }
    p->prochain_id++;
    if (p->prochain_id == 0) p->prochain_id = 1;
    return e->message_id;
}

static uint32_t envoyer_charge(protocole_t *p, pb_size_t tag, const void *charge, size_t taille)
{
    recystation_comm_Envelope e = recystation_comm_Envelope_init_zero;
    e.which_payload = tag;
    memcpy(&e.payload, charge, taille);
    verrou(p);
    uint32_t id = envoyer_envelope(p, &e);
    deverrou(p);
    return id;
}

bool protocole_repondre(protocole_t *p, uint32_t message_id, recystation_comm_AckStatus statut)
{
    recystation_comm_Ack a = recystation_comm_Ack_init_zero;
    a.acked_message_id = message_id;
    a.status = statut;
    return envoyer_charge(p, recystation_comm_Envelope_ack_tag, &a, sizeof a) != 0;
}

bool protocole_envoyer_heartbeat(protocole_t *p, const recystation_comm_Heartbeat *h)
{
    recystation_comm_Heartbeat c = *h;
    c.source = recystation_comm_HeartbeatSource_HEARTBEAT_SOURCE_STAMPLC;
    return envoyer_charge(p, recystation_comm_Envelope_heartbeat_tag, &c, sizeof c) != 0;
}

bool protocole_envoyer_activite(protocole_t *p, const recystation_comm_ActivityStatus *a)
{
    return envoyer_charge(p, recystation_comm_Envelope_activity_status_tag, a, sizeof *a) != 0;
}

bool protocole_envoyer_rapport(protocole_t *p, const recystation_comm_SensorReport *r)
{
    return envoyer_charge(p, recystation_comm_Envelope_sensor_report_tag, r, sizeof *r) != 0;
}

bool protocole_envoyer_alerte(protocole_t *p, recystation_comm_AlertSeverity severite, recystation_comm_AlertCode code, const char *detail)
{
    recystation_comm_Alert a = recystation_comm_Alert_init_zero;
    a.severity = severite;
    a.code = code;
    if (detail) { strncpy(a.detail, detail, sizeof a.detail - 1); a.detail[sizeof a.detail - 1] = 0; }

    recystation_comm_Envelope e = recystation_comm_Envelope_init_zero;
    e.which_payload = recystation_comm_Envelope_alert_tag;
    e.payload.alert = a;
    verrou(p);
    const uint32_t id = envoyer_envelope(p, &e);
    bool suivi = false;
    if (id != 0) {
        for (int i = 0; i < PROTOCOLE_ALERTES_MAX && !suivi; i++) {
            if (!p->alertes[i].utilise) {
                p->alertes[i].utilise = true; p->alertes[i].id = id; p->alertes[i].envoye_ms = p->hal->heure_ms();
                p->alertes[i].renvois = 0; p->alertes[i].alerte = a; suivi = true;
            }
        }
    }
    deverrou(p);
    return id != 0 && suivi;
}

void protocole_pas(protocole_t *p)
{
    verrou(p);
    const uint32_t now = p->hal->heure_ms();
    for (int i = 0; i < PROTOCOLE_ALERTES_MAX; i++) {
        protocole_alerte_attente_t *w = &p->alertes[i];
        if (!w->utilise || (uint32_t)(now - w->envoye_ms) < PROTOCOLE_ALERTE_DELAI_MS) continue;
        if (w->renvois >= PROTOCOLE_ALERTE_RENVOIS) { w->utilise = false; p->alertes_abandonnees++; continue; }
        recystation_comm_Envelope e = recystation_comm_Envelope_init_zero;
        e.which_payload = recystation_comm_Envelope_alert_tag;
        e.payload.alert = w->alerte;
        const uint32_t id = envoyer_envelope(p, &e);        /* meme contenu, nouveau message_id */
        w->envoye_ms = now;                                 /* meme si l'ecriture echoue : on re-essaie au delai suivant */
        w->renvois++;
        if (id != 0) w->id = id;
    }
    deverrou(p);
}

static void ack_recu(protocole_t *p, const recystation_comm_Ack *a)
{
    verrou(p);
    for (int i = 0; i < PROTOCOLE_ALERTES_MAX; i++)
        if (p->alertes[i].utilise && p->alertes[i].id == a->acked_message_id) p->alertes[i].utilise = false;
    deverrou(p);
}

static void traiter_trame(protocole_t *p)
{
    uint8_t proto[TRAME_TAILLE_MAX_PROTOBUF];
    int n = trame_decoder_corps(p->corps, p->corps_n, proto, sizeof proto);
    if (n == TRAME_ERR_CRC) { p->trames_crc++; return; }
    if (n < 0) { p->trames_cobs++; return; }

    recystation_comm_Envelope e = recystation_comm_Envelope_init_zero;
    pb_istream_t flux = pb_istream_from_buffer(proto, (size_t)n);
    if (!pb_decode(&flux, recystation_comm_Envelope_fields, &e)) { p->messages_illisibles++; return; }
    p->trames_ok++;

    switch (e.which_payload) {
    case recystation_comm_Envelope_command_tag:
        if (e.protocol_version != PROTOCOLE_VERSION) { protocole_repondre(p, e.message_id, recystation_comm_AckStatus_ACK_VERSION_UNSUPPORTED); break; }
        if (p->gest.commande) p->gest.commande(p->gest.ctx, e.message_id, &e.payload.command);
        else protocole_repondre(p, e.message_id, recystation_comm_AckStatus_ACK_BUSY);
        break;
    case recystation_comm_Envelope_heartbeat_tag:
        if (e.payload.heartbeat.source == recystation_comm_HeartbeatSource_HEARTBEAT_SOURCE_CM5 && p->gest.heartbeat_cm5)
            p->gest.heartbeat_cm5(p->gest.ctx, &e.payload.heartbeat);       /* SOURCE_UNSPECIFIED ou STAMPLC (echo) : ignore */
        break;
    case recystation_comm_Envelope_ack_tag:
        ack_recu(p, &e.payload.ack);
        break;
    default:
        break;                                                              /* SensorReport, ActivityStatus, Alert : le CM5 n'en envoie pas */
    }
}

void protocole_octet_recu(protocole_t *p, uint8_t octet)
{
    if (octet == 0x00) {                    /* delimiteur : fin d'une trame ou debut de la suivante */
        if (p->corps_deborde) { p->trames_trop_longues++; }
        else if (p->corps_n > 0) traiter_trame(p);
        p->corps_n = 0; p->corps_deborde = false;
        return;
    }
    if (p->corps_deborde) return;
    if (p->corps_n >= sizeof p->corps) { p->corps_deborde = true; return; }
    p->corps[p->corps_n++] = octet;
}
