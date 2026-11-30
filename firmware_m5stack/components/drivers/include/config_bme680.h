#pragma once
/* BME680 (Bosch), UN SEUL (decision du 17/11) dans la zone technique (compartiment de l'electronique) : temperature et humidite pour le ventilateur DO1. La pression et le gaz ne sont pas utilises. Le composant n'a JAMAIS ete vu sur le bus du K141 (balayage du 25/11) :
 * emplacement inconnu. Tant qu'il ne repond pas, la mesure est "capteur absent" (bit de valid_mask a 0, ventilateur eteint). */
#ifndef BME680_ADRESSE_1
#define BME680_ADRESSE_1          0x76     /* [PROPOSITION] SDO a la masse */
#endif
#ifndef BME680_ADRESSE_2
#define BME680_ADRESSE_2          0x77     /* SDO a Vdd */
#endif
#define BME680_ID_ATTENDU         0x61
#define BME680_PERIODE_MS         2000     /* [PROPOSITION] la zone technique varie lentement */
#define BME680_PEREMPTION_MS      10000u   /* [PROPOSITION] valeur plus ancienne : invalide */
#define BME680_TEMP_MIN_C         (-40.0f) /* plage du composant */
#define BME680_TEMP_MAX_C         85.0f
