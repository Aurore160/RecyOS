#pragma once
/* Homing du chariot (25/11) : TOUTES LES VALEURS SONT [PROPOSITION], a regler au banc (T5, T7).
 * Sequence : approche rapide vers l'origine jusqu'au M18, degagement lent jusqu'a ce que le M18 se libere, petit recul, approche lente jusqu'au M18 :
 * ce point est l'origine (position 0). Chaque etape a une distance maximale : au-dela, echec (jamais de mouvement sans fin). */
#define CHARIOT_HOMING_V_RAPIDE_MM_S   25      /* 3 ms de latence de lecture = 0,1 mm de depassement au plus */
#define CHARIOT_HOMING_V_LENTE_MM_S    5
#define CHARIOT_HOMING_DEGAGE_MAX_MM   30      /* distance maximale pour liberer le M18 */
#define CHARIOT_HOMING_RECUL_MM        2       /* recul supplementaire une fois le M18 libre */
#define CHARIOT_HOMING_MARGE_MM        30      /* marge sur la course utile (approche rapide) et sur le retour lent */
#define CHARIOT_HOMING_DELAI_MS        60000   /* delai total */
#define CHARIOT_HOMING_PERIODE_MS      5       /* scrutation du M18 (I2C, ~0,3 ms) */
#define CHARIOT_HOMING_ERREURS_MAX     3       /* lectures du M18 ratees de suite avant echec */
