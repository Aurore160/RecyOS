#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Pilote MPU6050 sans materiel (acces aux registres injectes) : testable sur PC. Accelerometre seul. */
typedef struct {
    bool (*lire)(uint8_t reg, uint8_t *buf, uint8_t n);
    bool (*ecrire)(uint8_t reg, uint8_t valeur);
} mpu6050_ops_t;

typedef struct { bool pret; } mpu6050_t;
typedef struct {
    bool valide; float inclinaison_deg;
    uint32_t t_ms; bool fait;
} mpu6050_mesure_t;

/* Fonction pure : angle (degres) entre l'axe Z et la verticale a partir de l'acceleration en g. Rend false si la norme sort de la plage de gravite. */
bool mpu6050_inclinaison_deg(float ax_g, float ay_g, float az_g, float *deg);
bool mpu6050_init(mpu6050_t *p, const mpu6050_ops_t *ops);          /* verifie l'identifiant, sort du mode veille */
bool mpu6050_pas(mpu6050_t *p, const mpu6050_ops_t *ops, mpu6050_mesure_t *m, uint32_t now_ms);
bool mpu6050_recente(const mpu6050_mesure_t *m, uint32_t now_ms);
