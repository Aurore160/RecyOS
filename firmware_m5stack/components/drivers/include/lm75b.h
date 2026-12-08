#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Pilote LM75B sans materiel (acces aux registres injectes) : testable sur PC. L'acces I2C reel est dans main/tache_mesures.c.
 * Le LM75B du StamPLC mesure la temperature de la CARTE, pas celle de l'air du bac : elle n'entre pas dans le SensorReport (temperature_c = BME680). */

typedef struct {
    bool (*lire_reg16)(uint8_t reg, uint16_t *valeur);    /* registre 16 bits, poids fort d'abord ; false : echec du bus */
    bool (*lire_reg8)(uint8_t reg, uint8_t *valeur);      /* registre 8 bits (configuration) */
} lm75b_ops_t;

typedef struct {
    bool valide;  float temperature_c;
    uint32_t t_ms;                       /* date de la derniere lecture reussie */
    bool fait;                           /* au moins une lecture reussie */
} lm75b_mesure_t;

/* Conversion pure : 11 bits utiles, cadres a gauche dans les 16 bits, 0,125 degC par bit, signee. */
float lm75b_temperature_c(uint16_t brut);
/* Le LM75B n'a pas d'identifiant : on verifie qu'il repond (temperature et configuration lisibles) et que la valeur est plausible. */
bool lm75b_init(const lm75b_ops_t *ops);
/* Une lecture. Echec ou valeur hors de LM75B_PLAUSIBLE_MIN_C..MAX_C : mesure invalide. Rend true si lue et plausible. */
bool lm75b_lire(const lm75b_ops_t *ops, lm75b_mesure_t *m, uint32_t now_ms);
bool lm75b_recente(const lm75b_mesure_t *m, uint32_t now_ms);
