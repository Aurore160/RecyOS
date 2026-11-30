#pragma once
/* MPU6050, UN SEUL : accelerometre anti-vandalisme de la borne (chocs, secousses, basculement) ; seule l'inclinaison par rapport a la verticale remonte dans le SensorReport (tilt_deg). Jamais vu sur le bus du K141 (balayage du 25/11). */
/* MPU6050 ECARTE pour le moment (decision du CTO, 28/11) : le pilote et ses tests restent, mais la tache n'est pas lancee, le bus n'est pas sonde et
 * l'inclinaison reste invalide (bit de valid_mask a 0). A mettre a 1 quand les autres composants auront ete valides au banc. */
#ifndef MPU6050_ACTIF
#define MPU6050_ACTIF             0
#endif
#ifndef MPU6050_ADRESSE_1
#define MPU6050_ADRESSE_1         0x68     /* AD0 a la masse */
#endif
#ifndef MPU6050_ADRESSE_2
#define MPU6050_ADRESSE_2         0x69
#endif
#define MPU6050_ID_ATTENDU        0x68
#define MPU6050_LSB_PAR_G         16384.0f /* plage +-2 g (reglage par defaut) */
#define MPU6050_NORME_MIN_G       0.7f     /* [PROPOSITION] hors de ces bornes : choc ou vibration, la gravite ne domine pas, mesure invalide */
#define MPU6050_NORME_MAX_G       1.3f
#define MPU6050_LISSAGE           0.3f     /* [PROPOSITION] filtre exponentiel de l'angle */
#define MPU6050_PERIODE_MS        500
#define MPU6050_PEREMPTION_MS     3000u
/* Montage : l'axe Z du composant est suppose VERTICAL quand le bac est droit [PROPOSITION, a verifier au montage]. */
