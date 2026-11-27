#include <stddef.h>
#include "bme680.h"
#include "config_bme680.h"

#define REG_ID        0xD0
#define REG_CTRL_HUM  0x72
#define REG_CTRL_MEAS 0x74
#define REG_CONFIG    0x75
#define REG_STATUS    0x1D            /* meas_status_0 : bit 7 new_data, bit 5 gas_measuring, bit 6 measuring */
#define REG_COEF1     0x89            /* 25 octets : 0x89..0xA1 */
#define REG_COEF2     0xE1            /* 16 octets : 0xE1..0xF0 */
#define OSRS_H_X1     0x01
#define CTRL_MEAS_FORCE ((uint8_t)((2u << 5) | (0u << 2) | 1u))   /* temperature x2, pression ignoree, mode forced */

static int16_t s16(uint8_t lsb, uint8_t msb) { return (int16_t)(uint16_t)((msb << 8) | lsb); }
static uint16_t u16(uint8_t lsb, uint8_t msb) { return (uint16_t)((msb << 8) | lsb); }

void bme680_calib_depuis_octets(bme680_calib_t *c, const uint8_t b1[25], const uint8_t b2[16])
{
    /* bloc1 commence en 0x89 : 0x8A,0x8B -> indices 1,2 (par_t2) ; 0x8C -> indice 3 (par_t3) */
    c->t2 = (float)s16(b1[1], b1[2]);
    c->t3 = (float)(int8_t)b1[3];
    /* bloc2 commence en 0xE1 : 0xE1 (h2 msb), 0xE2 (h1 lsb et h2 lsb), 0xE3 (h1 msb), 0xE4 h3, 0xE5 h4, 0xE6 h5, 0xE7 h6, 0xE8 h7, 0xE9,0xEA t1 (indices 8,9) */
    c->h2 = (float)(((uint16_t)b2[0] << 4) | (b2[1] >> 4));
    c->h1 = (float)(((uint16_t)b2[2] << 4) | (b2[1] & 0x0Fu));
    c->h3 = (float)(int8_t)b2[3];
    c->h4 = (float)(int8_t)b2[4];
    c->h5 = (float)(int8_t)b2[5];
    c->h6 = (float)b2[6];
    c->h7 = (float)(int8_t)b2[7];
    c->t1 = (float)u16(b2[8], b2[9]);
}

float bme680_temperature_c(const bme680_calib_t *c, uint32_t adc_t)
{
    const double a = (double)adc_t;
    const double v1 = ((a / 16384.0) - ((double)c->t1 / 1024.0)) * (double)c->t2;
    const double d = (a / 131072.0) - ((double)c->t1 / 8192.0);
    const double v2 = d * d * ((double)c->t3 * 16.0);
    return (float)((v1 + v2) / 5120.0);
}

float bme680_humidite_pct(const bme680_calib_t *c, uint32_t adc_t, uint32_t adc_h)
{
    const double tc = (double)bme680_temperature_c(c, adc_t);
    const double v1 = (double)adc_h - (((double)c->h1 * 16.0) + (((double)c->h3 / 2.0) * tc));
    const double v2 = v1 * (((double)c->h2 / 262144.0) * (1.0 + (((double)c->h4 / 16384.0) * tc) + (((double)c->h5 / 1048576.0) * tc * tc)));
    const double v3 = (double)c->h6 / 16384.0;
    const double v4 = (double)c->h7 / 2097152.0;
    double h = v2 + ((v3 + (v4 * tc)) * v2 * v2);
    if (h > 100.0) h = 100.0;
    if (h < 0.0) h = 0.0;
    return (float)h;
}

bool bme680_init(bme680_t *b, const bme680_ops_t *ops)
{
    if (!b || !ops || !ops->lire || !ops->ecrire) return false;
    b->pret = false; b->lancee = false;
    uint8_t id = 0, b1[25], b2[16];
    if (!ops->lire(REG_ID, &id, 1) || id != BME680_ID_ATTENDU) return false;
    if (!ops->lire(REG_COEF1, b1, 25) || !ops->lire(REG_COEF2, b2, 16)) return false;
    bme680_calib_depuis_octets(&b->cal, b1, b2);
    if (!ops->ecrire(REG_CONFIG, 0x00) || !ops->ecrire(REG_CTRL_HUM, OSRS_H_X1)) return false;
    b->pret = true;
    return true;
}

bool bme680_pas(bme680_t *b, const bme680_ops_t *ops, bme680_mesure_t *m, uint32_t now_ms)
{
    if (!b || !m || !ops || !b->pret) { if (m) m->valide = false; return false; }
    bool ok = false;
    if (b->lancee) {
        uint8_t d[10];
        if (ops->lire(REG_STATUS, d, 10) && (d[0] & 0x80u)) {                  /* nouvelle donnee disponible */
            const uint32_t adc_t = ((uint32_t)d[5] << 12) | ((uint32_t)d[6] << 4) | (d[7] >> 4);
            const uint32_t adc_h = ((uint32_t)d[8] << 8) | d[9];
            if (adc_t != 0x80000u && adc_h != 0x8000u) {                        /* 0x80000 / 0x8000 : mesure sautee */
                const float t = bme680_temperature_c(&b->cal, adc_t);
                if (t >= BME680_TEMP_MIN_C && t <= BME680_TEMP_MAX_C) {
                    m->temperature_c = t; m->humidite_pct = bme680_humidite_pct(&b->cal, adc_t, adc_h);
                    m->valide = true; m->t_ms = now_ms; m->fait = true; ok = true;
                }
            }
        }
    }
    if (!ok) m->valide = false;
    b->lancee = ops->ecrire(REG_CTRL_HUM, OSRS_H_X1) && ops->ecrire(REG_CTRL_MEAS, CTRL_MEAS_FORCE);   /* lance la mesure suivante */
    return ok;
}

bool bme680_recente(const bme680_mesure_t *m, uint32_t now_ms)
{
    return m && m->fait && (uint32_t)(now_ms - m->t_ms) <= BME680_PEREMPTION_MS;
}
