#pragma once
/* Ventilateur (DO1) : commande par le firmware seul, d'apres le BME680 de la ZONE TECHNIQUE (decision du 17/11 : le CM5 n'y touche jamais). Valeurs [PROPOSITION] a valider par le CTO :
 * la tenue en temperature des composants n'est pas verifiee et Kinshasa fait 30 a 40 degC ambiants : des seuils trop bas laisseraient le ventilateur tourner en permanence. */
#define VENTILO_TEMP_ON_C        45.0f    /* allume a partir de cette temperature de la zone technique */
#define VENTILO_TEMP_OFF_C       40.0f    /* eteint en dessous (hysteresis de 5 degC) */
#define VENTILO_HUM_ON_PCT       90.0f    /* ou a partir de cette humidite */
#define VENTILO_HUM_OFF_PCT      80.0f
#define VENTILO_MARCHE_MIN_MS    60000UL  /* une fois allume, reste allume au moins 60 s (sauf coupure forcee) */
#define VENTILO_ARRET_MIN_MS     60000UL  /* une fois eteint, reste eteint au moins 60 s (protege le relais et le moteur) */
