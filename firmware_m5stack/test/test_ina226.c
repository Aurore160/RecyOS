#include <math.h>
#include <stdio.h>
#include "ina226.h"
#include "config_ina226.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
static int proche(float a, float b, float tol) { return fabsf(a - b) <= tol; }

static uint16_t r_id = INA226_ID_FABRICANT, r_bus, r_shunt, r_cfg; static bool bus_ko, ecr_ko;
static bool f_lire(uint8_t reg, uint16_t *v)
{
    if (bus_ko) return false;
    switch (reg) { case INA226_REG_ID_FABRICANT: *v = r_id; return true; case INA226_REG_BUS: *v = r_bus; return true; case INA226_REG_SHUNT: *v = r_shunt; return true; default: return false; }
}
static bool f_ecrire(uint8_t reg, uint16_t v) { if (ecr_ko) return false; if (reg == INA226_REG_CONFIG) r_cfg = v; return true; }
static const ina226_ops_t OPS = { f_ecrire, f_lire };

int main(void)
{
    /* conversions : 4,47 V relevee au banc (USB) = 3576 bits */
    CHECK(proche(ina226_tension_v(3576), 4.47f, 0.001f));
    CHECK(proche(ina226_tension_v(0), 0.0f, 1e-9f) && proche(ina226_tension_v(0xFFFF), 81.92f, 0.01f));
    bool ok = true;
    CHECK(ina226_courant_a(1000, 0, &ok) == 0.0f && !ok);                      /* shunt inconnu : pas de courant */
    CHECK(proche(ina226_courant_a(4000, 10, &ok), 1.0f, 1e-4f) && ok);         /* 10 mV / 10 mohm = 1 A */
    CHECK(proche(ina226_courant_a(-4000, 10, &ok), -1.0f, 1e-4f) && ok);       /* signe conserve */
    CHECK(proche(ina226_courant_a(32767, 100, &ok), 0.819175f, 1e-4f));
    CHECK(ina226_courant_a(5, 0, NULL) == 0.0f);                               /* pas de plantage sans drapeau */

    /* init */
    CHECK(ina226_init(&OPS) && r_cfg == INA226_CONFIG);
    r_id = 0x1234; r_cfg = 0; CHECK(!ina226_init(&OPS) && r_cfg == 0);        /* autre puce : on n'ecrit pas */
    r_id = INA226_ID_FABRICANT; bus_ko = true; CHECK(!ina226_init(&OPS)); bus_ko = false;
    ecr_ko = true; CHECK(!ina226_init(&OPS)); ecr_ko = false;
    CHECK(!ina226_init(NULL));
    const ina226_ops_t sans = { 0, 0 }; CHECK(!ina226_init(&sans));

    /* lecture */
    ina226_mesure_t m = {0};
    CHECK(!ina226_recente(&m, 0));
    r_bus = 19200; r_shunt = 400;                                              /* 24,0 V */
    CHECK(ina226_lire(&OPS, &m, 1000) && m.tension_valide && proche(m.tension_v, 24.0f, 0.001f));
    CHECK(m.courant_valide == (INA226_R_SHUNT_MOHM != 0));
    CHECK(ina226_recente(&m, 1000) && ina226_recente(&m, 1000 + INA226_PEREMPTION_MS) && !ina226_recente(&m, 1001 + INA226_PEREMPTION_MS));
    bus_ko = true;
    CHECK(!ina226_lire(&OPS, &m, 1500) && !m.tension_valide && !m.courant_valide);   /* echec : plus de valeur actuelle */
    bus_ko = false;
    CHECK(ina226_lire(&OPS, &m, 2000) && m.tension_valide);                    /* retour */
    CHECK(!ina226_lire(&OPS, NULL, 0) && !ina226_lire(NULL, &m, 0));
    /* rattrapage de l'horloge 32 bits */
    m.t_ms = 0xFFFFFF00u; m.fait = true; CHECK(ina226_recente(&m, 0x000000FFu));

    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
