#include <stddef.h>
#include "ina226.h"
#include "config_ina226.h"

float ina226_tension_v(uint16_t brut_bus) { return (float)brut_bus * 0.00125f; }

float ina226_courant_a(int16_t brut_shunt, uint32_t r_shunt_mohm, bool *ok)
{
    if (r_shunt_mohm == 0) { if (ok) *ok = false; return 0.0f; }
    if (ok) *ok = true;
    /* V_shunt = brut * 2,5 uV ; I = V / R, R en milliohms : I[A] = brut * 2,5e-6 / (R_mohm * 1e-3) */
    return (float)brut_shunt * 0.0025f / (float)r_shunt_mohm;
}

bool ina226_init(const ina226_ops_t *ops)
{
    if (!ops || !ops->lire_reg || !ops->ecrire_reg) return false;
    uint16_t id = 0;
    return ops->lire_reg(INA226_REG_ID_FABRICANT, &id) && id == INA226_ID_FABRICANT && ops->ecrire_reg(INA226_REG_CONFIG, INA226_CONFIG);
}

bool ina226_lire(const ina226_ops_t *ops, ina226_mesure_t *m, uint32_t now_ms)
{
    uint16_t bus = 0, shunt = 0;
    if (!ops || !ops->lire_reg || !m || !ops->lire_reg(INA226_REG_BUS, &bus) || !ops->lire_reg(INA226_REG_SHUNT, &shunt)) {
        if (m) { m->tension_valide = false; m->courant_valide = false; }
        return false;
    }
    bool ok = false;
    const float a = ina226_courant_a((int16_t)shunt, (uint32_t)INA226_R_SHUNT_MOHM, &ok);
    m->tension_v = ina226_tension_v(bus); m->tension_valide = true;
    m->courant_a = a; m->courant_valide = ok;
    m->t_ms = now_ms; m->fait = true;
    return true;
}

bool ina226_recente(const ina226_mesure_t *m, uint32_t now_ms)
{
    return m && m->fait && (uint32_t)(now_ms - m->t_ms) <= INA226_PEREMPTION_MS;
}
