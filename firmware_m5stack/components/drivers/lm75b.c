#include <stddef.h>
#include "lm75b.h"
#include "config_lm75b.h"

float lm75b_temperature_c(uint16_t brut) { return (float)((int16_t)brut >> 5) * 0.125f; }

static bool plausible(float t) { return t >= LM75B_PLAUSIBLE_MIN_C && t <= LM75B_PLAUSIBLE_MAX_C; }

bool lm75b_init(const lm75b_ops_t *ops)
{
    if (!ops || !ops->lire_reg16 || !ops->lire_reg8) return false;
    uint16_t t = 0; uint8_t c = 0;
    return ops->lire_reg16(LM75B_REG_TEMPERATURE, &t) && ops->lire_reg8(LM75B_REG_CONFIG, &c) && plausible(lm75b_temperature_c(t));
}

bool lm75b_lire(const lm75b_ops_t *ops, lm75b_mesure_t *m, uint32_t now_ms)
{
    if (!m) return false;
    uint16_t brut = 0;
    if (!ops || !ops->lire_reg16 || !ops->lire_reg16(LM75B_REG_TEMPERATURE, &brut)) { m->valide = false; return false; }
    const float t = lm75b_temperature_c(brut);
    if (!plausible(t)) { m->valide = false; return false; }
    m->temperature_c = t; m->valide = true; m->t_ms = now_ms; m->fait = true;
    return true;
}

bool lm75b_recente(const lm75b_mesure_t *m, uint32_t now_ms)
{
    return m && m->fait && (uint32_t)(now_ms - m->t_ms) <= LM75B_PEREMPTION_MS;
}
