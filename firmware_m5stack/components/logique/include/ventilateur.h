#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Regulation du ventilateur (DO1) : hysteresis sur la temperature et l'humidite, durees minimales de marche et d'arret. Module sans materiel, testable sur PC.
 * Repli : mesure invalide (BME680 absent, illisible ou perimee) ou actionneurs interdits (urgence, CM5 muet) -> ETEINT, tout de suite (jamais de ventilateur
 * allume sur une valeur inconnue). La duree minimale de marche ne retient pas une coupure forcee. */
typedef struct {
    bool actif;               /* niveau voulu actuel */
    bool connu;               /* au moins un appel */
    uint32_t t_changement_ms;
} ventilateur_t;

void ventilateur_init(ventilateur_t *v);
/* A appeler a chaque pas. Rend le niveau voulu (true = allume). humidite : optionnelle (hum_valide = false : seule la temperature compte). */
bool ventilateur_voulu(ventilateur_t *v, bool temp_valide, float temp_c, bool hum_valide, float hum_pct, bool interdit, uint32_t now_ms);
