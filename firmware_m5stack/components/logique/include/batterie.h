#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Alerte « batterie faible » (BATTERY_LOW) : detection sur la tension du bus mesuree par l'INA226, avec delai et hysteresis. Module sans materiel, testable sur PC.
 * Regles : seuil BATTERY_LOW_SEUIL_V = 0 -> fonction desactivee (jamais d'alerte, jamais de defaut). Tension sous le seuil pendant BATTERY_LOW_DELAI_MS sans interruption -> basse
 * (alerte une seule fois par descente). Retour a la normale a partir de seuil + BATTERY_LOW_HYSTERESE_V. Une mesure invalide ne change rien (jamais d'alerte sur une valeur inconnue). */
typedef struct {
    bool basse;               /* etat courant (aussi leve dans fault_flags) */
    bool sous_vu;             /* tension sous le seuil depuis t_sous_ms */
    uint32_t t_sous_ms;
} batterie_t;

void batterie_init(batterie_t *b);
/* A appeler a chaque pas avec la derniere mesure. Rend true UNE SEULE FOIS, au passage a « basse » (l'appelant publie alors l'alerte). */
bool batterie_pas(batterie_t *b, bool tension_valide, float tension_v, uint32_t now_ms);
