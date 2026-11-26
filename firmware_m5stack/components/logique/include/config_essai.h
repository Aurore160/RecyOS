#pragma once
#include "config_tri.h"
/*
 * Essais de maintenance (CMD_TEST_ACTUATOR). Decisions du CTO du 25/11 (chariot, servo, verins) et du 26/11 (T-A4, T-A6, T-A11, vérins).
 * Voir docs/TEST_ACTUATOR_propositions_2026-11-26.md.
 */
#define ESSAI_DUREE_MAX_MS          5000    /* limite du contrat : duration_ms de 1 a 5000 */
#define ESSAI_CHARIOT_MAX_MM        100     /* deplacement relatif maximal (decision 25/11) */
#define ESSAI_CHARIOT_V_MM_S        25      /* vitesse imposee a l'essai (decision 25/11), pour ce mouvement seulement */
#define ESSAI_SERVO_MAX_DEG         TRI_SERVO_ANGLE_OUVERT_DEG   /* butee mecanique : un angle superieur est REFUSE, pas borne (decision 26/11) */
/* Duree minimale d'un essai de chariot = d / v (decision 25/11) + la rampe du profil trapezoidal (v / a) + une marge d'un pas de logique : sans elles,
 * l'essai serait coupe quelques millimetres avant la fin alors que sa duree etait « suffisante ». */
#define ESSAI_CHARIOT_RAMPE_MS      ((ESSAI_CHARIOT_V_MM_S * 1000u) / TRI_ACCEL_MM_S2)
#define ESSAI_CHARIOT_MARGE_MS      100u
_Static_assert(((ESSAI_CHARIOT_MAX_MM * 1000u) / ESSAI_CHARIOT_V_MM_S) + ESSAI_CHARIOT_RAMPE_MS + ESSAI_CHARIOT_MARGE_MS <= ESSAI_DUREE_MAX_MS,
               "le plus grand essai de chariot doit tenir dans la duree maximale du contrat");
_Static_assert(ESSAI_CHARIOT_V_MM_S <= TRI_VITESSE_MAX_MM_S, "vitesse d'essai au-dela de la vitesse maximale du chariot");
