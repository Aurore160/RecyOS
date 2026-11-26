#pragma once
#include <stdbool.h>
#include "esp_err.h"

/* Sortie de reset du CM5 : G41 (GPIO.EXT 16) -> 1 kohm -> base d'un NPN (10 kohm base-0 V), collecteur ouvert vers PMIC_ENABLE du CM5
 * [VERIFIE : montage prevu cablage v0.33, analyse Option B v0.3 ; code de banc t4_reset]. G41 a 1 : le NPN conduit et tire PMIC_ENABLE a 0 (CM5 coupe).
 * Au repos G41 est une ENTREE sans resistance interne (haute impedance) : les 10 kohm maintiennent le NPN bloque.
 * [A VERIFIER AU BANC, point T4 de la TODO] : niveau de G41 pendant et juste apres le demarrage de l'ESP32-S3, duree d'impulsion utile (500 ms supposee,
 * config_securite.h : SEC_CM5_RESET_IMPULSION_MS). */
#ifndef RESET_CM5_PIN
#define RESET_CM5_PIN            41
#endif
#ifndef RESET_CM5_NIVEAU_ACTIF
#define RESET_CM5_NIVEAU_ACTIF   1      /* niveau de G41 qui fait conduire le NPN */
#endif

/* Premiere action de drivers_init() : G41 en entree sans pull-up ni pull-down. */
esp_err_t reset_cm5_init(void);
/* actif = true : G41 en sortie au niveau actif (reset). false : retour en entree (repos). N'agit que lorsque l'etat change.
 * Signature compatible avec logique_ops_t.reset_cm5 : appelee a chaque pas de 100 ms avec le niveau voulu. */
void reset_cm5_appliquer(bool actif);
