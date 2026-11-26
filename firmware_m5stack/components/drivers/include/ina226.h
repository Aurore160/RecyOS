#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Pilote INA226 sans materiel (acces aux registres injectes) : testable sur PC. L'acces I2C reel est dans main/energie_esp.c. */

typedef struct {
    bool (*ecrire_reg)(uint8_t reg, uint16_t valeur);     /* false : echec du bus */
    bool (*lire_reg)(uint8_t reg, uint16_t *valeur);
} ina226_ops_t;

typedef struct {
    bool tension_valide;  float tension_v;
    bool courant_valide;  float courant_a;      /* invalide tant que INA226_R_SHUNT_MOHM = 0 */
    uint32_t t_ms;                              /* date de la derniere lecture reussie */
    bool fait;                                  /* au moins une lecture reussie */
} ina226_mesure_t;

/* Verifie l'identifiant du fabricant (0x5449) puis ecrit la configuration. false : puce muette ou autre puce. */
bool ina226_init(const ina226_ops_t *ops);
/* Une lecture. En cas d'echec la mesure devient invalide (on ne garde pas l'ancienne valeur comme actuelle). Rend true si lue. */
bool ina226_lire(const ina226_ops_t *ops, ina226_mesure_t *m, uint32_t now_ms);
/* Conversions pures (exposees pour les tests). r_shunt_mohm = 0 : rend 0 et *ok = false. */
float ina226_tension_v(uint16_t brut_bus);
float ina226_courant_a(int16_t brut_shunt, uint32_t r_shunt_mohm, bool *ok);
/* La mesure est-elle recente ? (valeur trop ancienne : invalide dans le rapport). */
bool ina226_recente(const ina226_mesure_t *m, uint32_t now_ms);
