#include <math.h>
#include <stdio.h>
#include <string.h>
#include "bme680.h"
#include "config_bme680.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
#define PRES(a, b, tol) (fabs((double)(a) - (double)(b)) < (tol))

/* faux composant : 256 registres ; ecrire CTRL_MEAS avec le mode forced termine tout de suite une mesure (new_data) */
static uint8_t reg[256]; static bool bus_ok, mesure_ok; static uint32_t adc_t = 500000, adc_h = 20000; static int nb_lectures;
static bool lire(uint8_t r, uint8_t *b, uint8_t n) { if (!bus_ok) return false; nb_lectures++; memcpy(b, &reg[r], n); return true; }
static bool ecrire(uint8_t r, uint8_t v)
{
    if (!bus_ok) return false;
    reg[r] = v;
    if (r == 0x74 && (v & 3u) == 1u && mesure_ok) {
        reg[0x1D] = 0x80;
        reg[0x22] = (uint8_t)(adc_t >> 12); reg[0x23] = (uint8_t)(adc_t >> 4); reg[0x24] = (uint8_t)((adc_t & 15u) << 4);
        reg[0x25] = (uint8_t)(adc_h >> 8); reg[0x26] = (uint8_t)adc_h;
    }
    return true;
}
static const bme680_ops_t OPS = { lire, ecrire };

static void remplir_calibration(void)
{
    static const uint8_t b1[25] = { 0, 45, 103, 3 };
    static const uint8_t b2[16] = { 65, 172, 48, 45, 236, 30, 130, 156, 149, 101 };
    memcpy(&reg[0x89], b1, 25); memcpy(&reg[0xE1], b2, 16);
    reg[0xD0] = 0x61;
}

int main(void)
{
    /* fonctions pures : valeurs de reference calculees a part (Python, memes formules Bosch) */
    uint8_t b1[25] = { 0, 45, 103, 3 }, b2[16] = { 65, 172, 48, 45, 236, 30, 130, 156, 149, 101 };
    bme680_calib_t c; bme680_calib_depuis_octets(&c, b1, b2);
    CHECK(c.t1 == 26005.0f && c.t2 == 26413.0f && c.t3 == 3.0f);
    CHECK(c.h1 == 780.0f && c.h2 == 1050.0f && c.h3 == 45.0f && c.h4 == -20.0f && c.h5 == 30.0f && c.h6 == 130.0f && c.h7 == -100.0f);
    CHECK(PRES(bme680_temperature_c(&c, 500000), 26.4275234, 0.001));
    CHECK(PRES(bme680_humidite_pct(&c, 500000, 20000), 32.4089, 0.01));
    CHECK(PRES(bme680_temperature_c(&c, 520000), 32.7269234, 0.001));
    CHECK(PRES(bme680_humidite_pct(&c, 520000, 30000), 94.8726, 0.01));
    CHECK(bme680_humidite_pct(&c, 515000, 33000) == 100.0f);                 /* bornee a 100 % */
    CHECK(bme680_humidite_pct(&c, 500000, 0) == 0.0f);                       /* bornee a 0 % */

    /* init */
    bme680_t b; bme680_mesure_t m; memset(&m, 0, sizeof m);
    memset(reg, 0, sizeof reg); bus_ok = true; mesure_ok = true; remplir_calibration();
    reg[0xD0] = 0x60; CHECK(!bme680_init(&b, &OPS)); CHECK(!b.pret);        /* mauvais identifiant */
    reg[0xD0] = 0x61; bus_ok = false; CHECK(!bme680_init(&b, &OPS)); bus_ok = true;
    CHECK(!bme680_init(NULL, &OPS)); CHECK(!bme680_init(&b, NULL));
    CHECK(bme680_init(&b, &OPS) && b.pret);
    CHECK(reg[0x72] == 1);                                                   /* humidite x1 */

    /* pas : le premier lance seulement, le second lit */
    CHECK(!bme680_pas(&b, &OPS, &m, 1000)); CHECK(!m.valide); CHECK(b.lancee);
    CHECK((reg[0x74] & 3u) == 1u && (reg[0x74] >> 5) == 2);                  /* forced, temperature x2 */
    CHECK(bme680_pas(&b, &OPS, &m, 3000));
    CHECK(m.valide && PRES(m.temperature_c, 26.4275, 0.01) && PRES(m.humidite_pct, 32.41, 0.05) && m.t_ms == 3000);
    CHECK(bme680_recente(&m, 3000 + BME680_PEREMPTION_MS)); CHECK(!bme680_recente(&m, 3000 + BME680_PEREMPTION_MS + 1));
    CHECK(!bme680_recente(NULL, 0));

    /* mesure pas finie (new_data absent) : invalide, mais on relance */
    reg[0x1D] = 0x00; mesure_ok = false;
    CHECK(!bme680_pas(&b, &OPS, &m, 5000)); CHECK(!m.valide);
    mesure_ok = true; CHECK(!bme680_pas(&b, &OPS, &m, 7000));                /* le pas precedent n'a pas pu relancer de mesure terminee */
    CHECK(bme680_pas(&b, &OPS, &m, 9000)); CHECK(m.valide);

    /* mesure sautee (0x80000) */
    adc_t = 0x80000u; CHECK(bme680_pas(&b, &OPS, &m, 11000) == true);       /* resultat de la mesure lancee avant le changement : bonne */
    CHECK(!bme680_pas(&b, &OPS, &m, 13000)); CHECK(!m.valide);
    adc_t = 500000; adc_h = 0x8000u; bme680_pas(&b, &OPS, &m, 15000); CHECK(!bme680_pas(&b, &OPS, &m, 17000));
    adc_h = 20000; bme680_pas(&b, &OPS, &m, 19000); CHECK(bme680_pas(&b, &OPS, &m, 21000));
    /* temperature hors plage du composant (adc tres bas) */
    adc_t = 100000; bme680_pas(&b, &OPS, &m, 23000); CHECK(!bme680_pas(&b, &OPS, &m, 25000)); CHECK(!m.valide);
    adc_t = 500000; bme680_pas(&b, &OPS, &m, 27000); CHECK(bme680_pas(&b, &OPS, &m, 29000));

    /* bus coupe : invalide, puis retour */
    bus_ok = false; CHECK(!bme680_pas(&b, &OPS, &m, 31000)); CHECK(!m.valide); CHECK(!b.lancee);
    bus_ok = true; CHECK(!bme680_pas(&b, &OPS, &m, 33000));                  /* relance seulement */
    CHECK(bme680_pas(&b, &OPS, &m, 35000));
    /* sans init : rien */
    bme680_t nu; memset(&nu, 0, sizeof nu); m.valide = true; CHECK(!bme680_pas(&nu, &OPS, &m, 40000)); CHECK(!m.valide);
    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
