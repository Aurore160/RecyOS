#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "contrat.pb.h"
#include "trame.h"

/* Couche protocole du StamPLC <-> CM5 : flux d'octets <-> messages Envelope du contrat v3.
 * Module sans materiel (UART, horloge et verrou injectes) : testable sur PC. L'UART et les taches sont dans transport.c.
 *
 * Reception : octets -> trame (0x00 delimiteur, COBS, CRC-16) -> Envelope. Trame invalide : ignoree et comptee.
 * Envoi : Envelope -> Protobuf -> trame -> UART. Les envois sont proteges par le verrou injecte (plusieurs taches emettent).
 * Regles du contrat / spec CM5 v0.6 :
 *  - une Command (version 3) recoit un Ack ; version differente : ACK_VERSION_UNSUPPORTED ; l'Ack est emis par transport_repondre()
 *    (le gestionnaire peut repondre plus tard, depuis une autre tache) ;
 *  - une Alert emise par le StamPLC attend un Ack du CM5 : sans Ack sous 1 s elle est renvoyee au plus 2 fois, meme contenu, nouveau
 *    message_id [PROPOSITION : la spec ne fixe cette regle que pour les commandes du CM5] ;
 *  - Heartbeat du CM5 (source CM5 seulement) : transmis au gestionnaire ; SensorReport / ActivityStatus / Ack de commande : ignores. */

#define PROTOCOLE_VERSION          3u
#define PROTOCOLE_ALERTES_MAX      4          /* alertes en attente d'Ack */
#define PROTOCOLE_ALERTE_DELAI_MS  1000u      /* [PROPOSITION] comme les commandes du CM5 (spec v0.6 section 10) */
#define PROTOCOLE_ALERTE_RENVOIS   2u

typedef struct protocole protocole_t;

typedef struct {
    bool (*ecrire)(const uint8_t *octets, size_t n);   /* UART : tout ou rien ; false si echec */
    uint32_t (*heure_ms)(void);                        /* temps ecoule depuis le demarrage du StamPLC */
    void (*verrouiller)(void);                         /* peut etre NULL (PC) */
    void (*deverrouiller)(void);
} protocole_hal_t;

typedef struct {
    /* Une commande est arrivee (version deja verifiee). Le gestionnaire DOIT appeler protocole_repondre(p, message_id, statut). */
    void (*commande)(void *ctx, uint32_t message_id, const recystation_comm_Command *c);
    void (*heartbeat_cm5)(void *ctx, const recystation_comm_Heartbeat *h);
    void *ctx;
} protocole_gestionnaires_t;

typedef struct {
    bool utilise;
    uint32_t id;                    /* message_id du dernier envoi */
    uint32_t envoye_ms;
    uint8_t renvois;
    recystation_comm_Alert alerte;
} protocole_alerte_attente_t;

struct protocole {
    const protocole_hal_t *hal;
    protocole_gestionnaires_t gest;
    uint32_t session_id;
    uint32_t prochain_id;
    uint8_t corps[TRAME_TAILLE_MAX_CORPS];     /* trame en cours de reception (sans delimiteurs) */
    size_t corps_n;
    bool corps_deborde;                        /* trame trop longue : jetee jusqu'au prochain 0x00 */
    protocole_alerte_attente_t alertes[PROTOCOLE_ALERTES_MAX];
    /* compteurs */
    uint32_t trames_ok, trames_crc, trames_cobs, trames_trop_longues, messages_illisibles, ecritures_echouees, alertes_abandonnees;
};

void protocole_init(protocole_t *p, const protocole_hal_t *hal, const protocole_gestionnaires_t *g, uint32_t session_id);
/* Un octet recu de l'UART. */
void protocole_octet_recu(protocole_t *p, uint8_t octet);
/* A appeler regulierement (>= toutes les 100 ms) : renvoie les alertes sans Ack. */
void protocole_pas(protocole_t *p);

bool protocole_repondre(protocole_t *p, uint32_t message_id, recystation_comm_AckStatus statut);
bool protocole_envoyer_heartbeat(protocole_t *p, const recystation_comm_Heartbeat *h);
bool protocole_envoyer_activite(protocole_t *p, const recystation_comm_ActivityStatus *a);
bool protocole_envoyer_rapport(protocole_t *p, const recystation_comm_SensorReport *r);
/* detail : texte (tronque a 63 caracteres), peut etre NULL. Rend false si la file d'attente d'Ack est pleine (l'alerte est alors envoyee quand meme, sans suivi). */
bool protocole_envoyer_alerte(protocole_t *p, recystation_comm_AlertSeverity severite, recystation_comm_AlertCode code, const char *detail);
