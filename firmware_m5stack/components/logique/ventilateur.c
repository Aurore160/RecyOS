#include "ventilateur.h"
#include "config_ventilateur.h"

void ventilateur_init(ventilateur_t *v) { v->actif = false; v->connu = false; v->t_changement_ms = 0; }

bool ventilateur_voulu(ventilateur_t *v, bool temp_valide, float temp_c, bool hum_valide, float hum_pct, bool interdit, uint32_t now_ms)
{
    if (!v->connu) { v->connu = true; v->t_changement_ms = now_ms; }          /* demarrage : eteint, la duree minimale d'arret court depuis maintenant */
    if (interdit || !temp_valide) {                                           /* repli : eteint immediatement */
        if (v->actif) { v->actif = false; v->t_changement_ms = now_ms; }
        return false;
    }
    const bool chaud = temp_c >= VENTILO_TEMP_ON_C || (hum_valide && hum_pct >= VENTILO_HUM_ON_PCT);
    const bool frais = temp_c <= VENTILO_TEMP_OFF_C && (!hum_valide || hum_pct <= VENTILO_HUM_OFF_PCT);
    const uint32_t depuis = (uint32_t)(now_ms - v->t_changement_ms);
    if (!v->actif) {
        if (chaud && depuis >= (uint32_t)VENTILO_ARRET_MIN_MS) { v->actif = true; v->t_changement_ms = now_ms; }
    } else {
        if (frais && depuis >= (uint32_t)VENTILO_MARCHE_MIN_MS) { v->actif = false; v->t_changement_ms = now_ms; }
    }
    return v->actif;
}
