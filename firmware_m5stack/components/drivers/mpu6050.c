#include <math.h>
#include <stddef.h>
#include "mpu6050.h"
#include "config_mpu6050.h"

#define REG_PWR_MGMT_1 0x6B
#define REG_WHO_AM_I   0x75
#define REG_ACCEL      0x3B

bool mpu6050_inclinaison_deg(float ax, float ay, float az, float *deg)
{
    const float n = sqrtf(ax * ax + ay * ay + az * az);
    if (!(n >= MPU6050_NORME_MIN_G && n <= MPU6050_NORME_MAX_G)) return false;      /* rejette aussi NaN */
    float c = az / n;
    if (c > 1.0f) c = 1.0f;
    if (c < -1.0f) c = -1.0f;
    *deg = acosf(c) * (180.0f / 3.14159265358979f);
    return true;
}

bool mpu6050_init(mpu6050_t *p, const mpu6050_ops_t *ops)
{
    if (!p || !ops || !ops->lire || !ops->ecrire) return false;
    p->pret = false;
    uint8_t id = 0;
    if (!ops->lire(REG_WHO_AM_I, &id, 1) || id != MPU6050_ID_ATTENDU) return false;
    if (!ops->ecrire(REG_PWR_MGMT_1, 0x00)) return false;                            /* sortie du mode veille */
    p->pret = true;
    return true;
}

bool mpu6050_pas(mpu6050_t *p, const mpu6050_ops_t *ops, mpu6050_mesure_t *m, uint32_t now_ms)
{
    if (!p || !m || !ops || !p->pret) { if (m) m->valide = false; return false; }
    uint8_t d[6];
    if (!ops->lire(REG_ACCEL, d, 6)) { m->valide = false; return false; }
    const float ax = (float)(int16_t)(uint16_t)((d[0] << 8) | d[1]) / MPU6050_LSB_PAR_G;
    const float ay = (float)(int16_t)(uint16_t)((d[2] << 8) | d[3]) / MPU6050_LSB_PAR_G;
    const float az = (float)(int16_t)(uint16_t)((d[4] << 8) | d[5]) / MPU6050_LSB_PAR_G;
    float deg;
    if (!mpu6050_inclinaison_deg(ax, ay, az, &deg)) { m->valide = false; return false; }
    m->inclinaison_deg = (m->fait && m->valide) ? m->inclinaison_deg + MPU6050_LISSAGE * (deg - m->inclinaison_deg) : deg;
    m->valide = true; m->t_ms = now_ms; m->fait = true;
    return true;
}

bool mpu6050_recente(const mpu6050_mesure_t *m, uint32_t now_ms)
{
    return m && m->fait && (uint32_t)(now_ms - m->t_ms) <= MPU6050_PEREMPTION_MS;
}
