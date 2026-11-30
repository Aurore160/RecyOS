#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Pilote BME680 sans materiel (acces aux registres injectes) : testable sur PC. Temperature et humidite seulement, en mode "forced" NON BLOQUANT :
 * chaque appel lit le resultat de la mesure lancee a l'appel precedent, puis en lance une nouvelle. Formules de compensation en virgule flottante de Bosch. */
typedef struct {
    bool (*lire)(uint8_t reg, uint8_t *buf, uint8_t n);   /* lecture de n octets a partir de reg ; false : echec du bus */
    bool (*ecrire)(uint8_t reg, uint8_t valeur);
} bme680_ops_t;

typedef struct {
    float t1, t2, t3;                                      /* temperature */
    float h1, h2, h3, h4, h5, h6, h7;                      /* humidite */
} bme680_calib_t;

typedef struct {
    bme680_calib_t cal;
    bool pret;                                             /* identifiant et calibration lus */
    bool lancee;                                           /* une mesure est en cours */
} bme680_t;

typedef struct {
    bool valide; float temperature_c; float humidite_pct;
    uint32_t t_ms; bool fait;
} bme680_mesure_t;

/* Fonctions pures (testees sur PC). */
void bme680_calib_depuis_octets(bme680_calib_t *c, const uint8_t bloc1[25], const uint8_t bloc2[16]);   /* bloc1 = 0x89..0xA1, bloc2 = 0xE1..0xF0 */
float bme680_temperature_c(const bme680_calib_t *c, uint32_t adc_t);
float bme680_humidite_pct(const bme680_calib_t *c, uint32_t adc_t, uint32_t adc_h);

/* Verifie l'identifiant (0x61), lit la calibration, configure l'echantillonnage. false : absent ou muet. */
bool bme680_init(bme680_t *b, const bme680_ops_t *ops);
/* Un pas : lit le resultat de la mesure precedente (s'il y en a une) et en lance une. Rend true si une valeur plausible a ete obtenue. */
bool bme680_pas(bme680_t *b, const bme680_ops_t *ops, bme680_mesure_t *m, uint32_t now_ms);
bool bme680_recente(const bme680_mesure_t *m, uint32_t now_ms);
