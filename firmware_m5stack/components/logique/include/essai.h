#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "config_essai.h"

/* Essais de maintenance (CMD_TEST_ACTUATOR) : regles de validation des parametres et etat d'un essai en cours. Module sans materiel, testable sur PC
 * (test/test_essai.c). L'execution (ordres aux actionneurs, echeance, arret) est dans logique.c, comme le compactage. */

typedef enum { ESSAI_ACT_CHARIOT = 1, ESSAI_ACT_SERVO = 2, ESSAI_ACT_VERIN_PLASTIQUE = 3, ESSAI_ACT_VERIN_NON_RECYCLABLE = 4 } essai_actionneur_t;   /* = Actuator du contrat */

typedef enum { ESSAI_AUCUN = 0, ESSAI_CHARIOT, ESSAI_SERVO, ESSAI_VERIN } essai_type_t;

typedef struct {
    essai_type_t type;          /* ESSAI_AUCUN = pas d'essai en cours */
    int verin;                  /* ESSAI_VERIN : indice du verin (SEC_VERIN_*) */
    int angle_deg;              /* ESSAI_SERVO : angle commande */
    uint32_t t0_ms, duree_ms;   /* debut et duree de l'essai */
} essai_t;

/* Duree minimale (ms) d'un deplacement de delta_mm a ESSAI_CHARIOT_V_MM_S, rampe et marge comprises. */
uint32_t essai_chariot_duree_min_ms(int32_t delta_mm);

/* Parametres coherents avec la decision du CTO ?
 *  - chariot : valeur non nulle, |valeur| <= 100 mm, duree >= essai_chariot_duree_min_ms (et <= 5000) ;
 *  - servo   : angle de 0 a 90 degres, duree de 1 a 5000 ms ;
 *  - verins  : valeur -1, 0 ou 1 ; pour -1 et 1 duree de 1 a 5000 ms ; pour 0 (arret) la duree est ignoree ;
 *  - autre actionneur : faux. */
bool essai_parametres_valides(int actionneur, int32_t valeur, uint32_t duree_ms);
