#include <math.h>
#include <stdio.h>
#include "lm75b.h"
#include "config_lm75b.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
static int proche(float a, float b, float tol) { return fabsf(a - b) <= tol; }

static uint16_t r_temp; static uint8_t r_cfg; static bool bus_ko, cfg_ko;
static bool f16(uint8_t reg, uint16_t *v) { if (bus_ko || reg != LM75B_REG_TEMPERATURE) return false; *v = r_temp; return true; }
static bool f8(uint8_t reg, uint8_t *v) { if (bus_ko || cfg_ko || reg != LM75B_REG_CONFIG) return false; *v = r_cfg; return true; }
static const lm75b_ops_t OPS = { f16, f8 };

int main(void)
{
    /* conversions (fiche : 0x1900 = 25,0 ; 0x0020 = 0,125 ; 0xE700 = -25,0 ; 0xC900 = -55,0 ; 0x7D00 = 125,0) */
    CHECK(proche(lm75b_temperature_c(0x1900), 25.0f, 1e-6f));
    CHECK(proche(lm75b_temperature_c(0x0020), 0.125f, 1e-6f));
    CHECK(proche(lm75b_temperature_c(0x0000), 0.0f, 1e-6f));
    CHECK(proche(lm75b_temperature_c(0xFFE0), -0.125f, 1e-6f));
    CHECK(proche(lm75b_temperature_c(0xE700), -25.0f, 1e-6f));
    CHECK(proche(lm75b_temperature_c(0xC900), -55.0f, 1e-6f));
    CHECK(proche(lm75b_temperature_c(0x7D00), 125.0f, 1e-6f));
    CHECK(proche(lm75b_temperature_c(0x191F), 25.0f, 1e-6f));              /* les 5 bits de poids faible sont ignores */

    /* init */
    r_temp = 0x1900;
    CHECK(lm75b_init(&OPS));
    bus_ko = true; CHECK(!lm75b_init(&OPS)); bus_ko = false;
    cfg_ko = true; CHECK(!lm75b_init(&OPS)); cfg_ko = false;
    r_temp = 0x7F00; CHECK(!lm75b_init(&OPS));                              /* 127 degC : pas plausible (bus flottant, autre puce) */
    r_temp = 0x8000; CHECK(!lm75b_init(&OPS));                              /* -128 degC */
    r_temp = 0x1900;
    CHECK(!lm75b_init(NULL));
    const lm75b_ops_t sans = { 0, 0 }; CHECK(!lm75b_init(&sans));
    const lm75b_ops_t sans8 = { f16, 0 }; CHECK(!lm75b_init(&sans8));

    /* lecture */
    lm75b_mesure_t m = {0};
    CHECK(!lm75b_recente(&m, 0));
    CHECK(lm75b_lire(&OPS, &m, 1000) && m.valide && proche(m.temperature_c, 25.0f, 1e-6f));
    CHECK(lm75b_recente(&m, 1000) && lm75b_recente(&m, 1000 + LM75B_PEREMPTION_MS) && !lm75b_recente(&m, 1001 + LM75B_PEREMPTION_MS));
    bus_ko = true;
    CHECK(!lm75b_lire(&OPS, &m, 1500) && !m.valide);                        /* echec : plus de valeur actuelle */
    bus_ko = false;
    r_temp = 0x7F00; CHECK(!lm75b_lire(&OPS, &m, 1600) && !m.valide);      /* valeur absurde : refusee */
    r_temp = 0xE700; CHECK(lm75b_lire(&OPS, &m, 2000) && m.valide && proche(m.temperature_c, -25.0f, 1e-6f));
    CHECK(!lm75b_lire(&OPS, NULL, 0));
    CHECK(!lm75b_lire(NULL, &m, 0) && !m.valide);
    m.t_ms = 0xFFFFFF00u; m.fait = true; CHECK(lm75b_recente(&m, 0x000000FFu));   /* rattrapage de l'horloge 32 bits */

    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
