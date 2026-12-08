#include <math.h>
#include <stdio.h>
#include <string.h>
#include "mpu6050.h"
#include "config_mpu6050.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
#define PRES(a, b, tol) (fabs((double)(a) - (double)(b)) < (tol))

static uint8_t reg[256]; static bool bus_ok;
static bool lire(uint8_t r, uint8_t *b, uint8_t n) { if (!bus_ok) return false; memcpy(b, &reg[r], n); return true; }
static bool ecrire(uint8_t r, uint8_t v) { if (!bus_ok) return false; reg[r] = v; return true; }
static const mpu6050_ops_t OPS = { lire, ecrire };
static void accel(float x, float y, float z)
{
    const int16_t v[3] = { (int16_t)(x * MPU6050_LSB_PAR_G), (int16_t)(y * MPU6050_LSB_PAR_G), (int16_t)(z * MPU6050_LSB_PAR_G) };
    for (int i = 0; i < 3; i++) { reg[0x3B + 2 * i] = (uint8_t)((uint16_t)v[i] >> 8); reg[0x3C + 2 * i] = (uint8_t)v[i]; }
}

int main(void)
{
    float d;
    CHECK(mpu6050_inclinaison_deg(0, 0, 1, &d) && PRES(d, 0.0, 1e-3));
    CHECK(mpu6050_inclinaison_deg(1, 0, 0, &d) && PRES(d, 90.0, 1e-3));
    CHECK(mpu6050_inclinaison_deg(0.5f, 0, 0.866025f, &d) && PRES(d, 30.0, 0.01));
    CHECK(mpu6050_inclinaison_deg(0, -0.7071f, 0.7071f, &d) && PRES(d, 45.0, 0.01));          /* le signe de x ou y n'importe pas */
    CHECK(mpu6050_inclinaison_deg(0, 0, -1, &d) && PRES(d, 180.0, 1e-3));                      /* a l'envers */
    CHECK(!mpu6050_inclinaison_deg(0, 0, 0, &d));                                              /* chute libre */
    CHECK(!mpu6050_inclinaison_deg(0, 0, 3.0f, &d));                                           /* choc */
    CHECK(!mpu6050_inclinaison_deg(NAN, 0, 1, &d));

    memset(reg, 0, sizeof reg); bus_ok = true; mpu6050_t p; mpu6050_mesure_t m; memset(&m, 0, sizeof m);
    reg[0x75] = 0x70; reg[0x6B] = 0x40; CHECK(!mpu6050_init(&p, &OPS)); CHECK(reg[0x6B] == 0x40);   /* mauvais identifiant : on n'ecrit rien */
    reg[0x75] = 0x68; bus_ok = false; CHECK(!mpu6050_init(&p, &OPS)); bus_ok = true;
    CHECK(!mpu6050_init(NULL, &OPS)); CHECK(!mpu6050_init(&p, NULL));
    CHECK(mpu6050_init(&p, &OPS) && p.pret && reg[0x6B] == 0x00);                              /* sorti de veille */

    accel(0, 0, 1); CHECK(mpu6050_pas(&p, &OPS, &m, 1000) && m.valide && PRES(m.inclinaison_deg, 0, 0.05) && m.t_ms == 1000);
    accel(0.5f, 0, 0.866f);                                                                    /* 30 deg : lisse (alpha 0,3) */
    CHECK(mpu6050_pas(&p, &OPS, &m, 1500) && PRES(m.inclinaison_deg, 30.0 * MPU6050_LISSAGE, 0.1));
    for (int i = 0; i < 40; i++) mpu6050_pas(&p, &OPS, &m, 2000 + 500 * i);
    CHECK(PRES(m.inclinaison_deg, 30.0, 0.2));
    accel(0, 0, 1.9f); CHECK(!mpu6050_pas(&p, &OPS, &m, 30000) && !m.valide);                  /* choc : invalide */
    accel(0.5f, 0, 0.866f); CHECK(mpu6050_pas(&p, &OPS, &m, 30500) && PRES(m.inclinaison_deg, 30.0, 0.2));   /* repart sans memoire d'un lissage invalide */
    CHECK(mpu6050_recente(&m, 30500 + MPU6050_PEREMPTION_MS)); CHECK(!mpu6050_recente(&m, 30500 + MPU6050_PEREMPTION_MS + 1));
    bus_ok = false; CHECK(!mpu6050_pas(&p, &OPS, &m, 31000) && !m.valide); bus_ok = true;
    mpu6050_t nu = { false }; CHECK(!mpu6050_pas(&nu, &OPS, &m, 32000));
    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
