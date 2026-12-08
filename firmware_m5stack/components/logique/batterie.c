#include "batterie.h"
#include "config_periodes.h"

void batterie_init(batterie_t *b) { b->basse = false; b->sous_vu = false; b->t_sous_ms = 0; }

bool batterie_pas(batterie_t *b, bool tension_valide, float tension_v, uint32_t now_ms)
{
    const float seuil = (float)BATTERY_LOW_SEUIL_V;
    if (seuil <= 0.0f) { b->basse = false; b->sous_vu = false; return false; }      /* desactivee */
    if (!tension_valide) return false;                                              /* valeur inconnue : rien ne change */
    if (b->basse) {
        if (tension_v >= seuil + (float)BATTERY_LOW_HYSTERESE_V) { b->basse = false; b->sous_vu = false; }
        return false;
    }
    if (tension_v >= seuil) { b->sous_vu = false; return false; }
    if (!b->sous_vu) { b->sous_vu = true; b->t_sous_ms = now_ms; return false; }
    if ((uint32_t)(now_ms - b->t_sous_ms) >= (uint32_t)BATTERY_LOW_DELAI_MS) { b->basse = true; return true; }
    return false;
}
