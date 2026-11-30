#pragma once
/* Periodes et delais de la liaison et des taches du StamPLC, au meme endroit pour verifier leur coherence
 * (test/test_periodes.c). Statuts : [SPEC] spec CM5 v0.6 section 10 ; [PROPOSITION] a valider ; [SUPPOSE] a mesurer. */
#define HEARTBEAT_PERIODE_MS        2000UL   /* [SPEC] heartbeat du StamPLC (le CM5 envoie le sien toutes les 2 s) */
#define SENSOR_REPORT_PERIODE_MS    500UL    /* [SPEC] SensorReport */
#define ACTIVITY_STATUS_PERIODE_MS  500UL    /* [SPEC] ActivityStatus : a chaque changement et toutes les 500 ms */
#define SECURITE_PAS_PERIODE_MS     100UL    /* [PROPOSITION] tache qui appelle securite_pas / liaison_cm5_pas / tri_pas */
#define ACK_DELAI_MS                1000UL   /* [SPEC] ack attendu sous 1 s */
#define ACK_RENVOIS_MAX             2UL      /* [SPEC] 2 renvois au plus */
#define CM5_GARDE_TRI_MS            35000UL  /* [SUPPOSE] delai de garde du CM5 pour un tri (spec CM5 v0.6 section 10) : copie pour le test */
#define OTA_VALIDATION_APRES_MS     10000UL  /* [PROPOSITION] une mise a jour est declaree bonne apres 10 s de boucle logique sans plantage ; le CM5 n'est PAS exige (il peut etre absent) */
#ifndef BATTERY_LOW_SEUIL_V
#define BATTERY_LOW_SEUIL_V         1.5f     /* [DECISION CTO 28/11 : 1,5 V] tension du bus (INA226) en dessous de laquelle BATTERY_LOW est levee ; 0 = fonction desactivee. ATTENTION : le bus du StamPLC est a 24 V (USB : 4,5 V) ; un seuil de 1,5 V ne se declenche que si le bus s'effondre presque a zero. */
#endif
#define BATTERY_LOW_HYSTERESE_V     0.5f     /* [PROPOSITION] retour a la normale a partir de seuil + 0,5 V */
#define BATTERY_LOW_DELAI_MS        30000UL  /* [PROPOSITION] tension sous le seuil 30 s sans interruption : evite l'alerte sur un creux de charge */
