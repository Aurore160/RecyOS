#pragma once
#include "esp_err.h"
#include "protocole.h"

/* UART reel vers le CM5 (921 600 8N1, broches : config_transport.h) + tache de reception qui alimente protocole.c.
 * Le protocole (protocole_t) appartient a transport.c ; les fonctions ci-dessous prennent son verrou (recursif) : elles peuvent etre appelees
 * depuis n'importe quelle tache. Les gestionnaires g->commande et g->heartbeat_cm5 sont appeles DANS la tache de reception, verrou pris :
 * ils doivent seulement copier le message dans une file (jamais d'appel a logique_*). */
esp_err_t transport_init(const protocole_gestionnaires_t *g);
bool transport_repondre(uint32_t message_id, recystation_comm_AckStatus statut);
bool transport_envoyer_heartbeat(const recystation_comm_Heartbeat *h);
bool transport_envoyer_activite(const recystation_comm_ActivityStatus *a);
bool transport_envoyer_rapport(const recystation_comm_SensorReport *r);
bool transport_envoyer_alerte(recystation_comm_AlertSeverity s, recystation_comm_AlertCode c, const char *detail);
void transport_pas(void);   /* renvoi des alertes sans Ack : a appeler toutes les 100 ms */
