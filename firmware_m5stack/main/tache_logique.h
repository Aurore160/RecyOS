#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "config_banc.h"
/* Tache unique de la logique : recoit les commandes du CM5 (file), appelle logique_commande / logique_pas toutes les 100 ms, envoie les Ack,
 * le heartbeat (2 s) et les alertes. self_test_ok : resultat du demarrage des pilotes (heartbeat.self_test_ok). */
esp_err_t tache_logique_demarrer(bool self_test_ok);

#if RECYSTATION_BANC_CONSOLE
/* Console de banc (SANS CM5) : injecte une commande dans la file de la tache logique, comme si le CM5 l'envoyait (memes regles, memes Ack ; aucun Ack n'est
 * emis sur la liaison, il est ecrit dans le journal). Rendent false si la file est pleine. A retirer avec la console (RECYSTATION_BANC_CONSOLE = 0). */
bool tache_logique_console_essai(int actionneur, int32_t valeur, uint32_t duree_ms);
bool tache_logique_console_mode(int mode);
/* ABORT_CYCLE / EMERGENCY_STOP / CLEAR_EMERGENCY comme le CM5 (pour tester les interruptions d'un essai sur la carte). */
/* SET_LED comme le CM5 (led_id = LED_ID_VALIDE), composants 0 a 255. */
/* Marche d'un verin sans la limite de 5 s (mesure de la course) : verin 1 ou 2, sens 1 / -1 ; sens 0 = arret. */
bool tache_logique_console_verin(int verin, int sens);
bool tache_logique_console_led(int rouge, int vert, int bleu);
bool tache_logique_console_abort(void);
bool tache_logique_console_urgence(void);
bool tache_logique_console_reprise(void);
/* vivant = true : la tache logique simule un heartbeat du CM5 a chaque pas (evite le « hors service » apres 120 s) ; false : arrete la simulation. */
void tache_logique_console_cm5(bool vivant);
#endif
