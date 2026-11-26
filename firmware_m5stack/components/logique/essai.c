#include "essai.h"

uint32_t essai_chariot_duree_min_ms(int32_t delta_mm)
{
    const uint32_t d = (uint32_t)(delta_mm < 0 ? -delta_mm : delta_mm);
    const uint32_t trajet_ms = (d * 1000u + ESSAI_CHARIOT_V_MM_S - 1u) / ESSAI_CHARIOT_V_MM_S;     /* arrondi au-dessus */
    return trajet_ms + ESSAI_CHARIOT_RAMPE_MS + ESSAI_CHARIOT_MARGE_MS;
}

static bool duree_valide(uint32_t duree_ms) { return duree_ms >= 1u && duree_ms <= ESSAI_DUREE_MAX_MS; }

bool essai_parametres_valides(int actionneur, int32_t valeur, uint32_t duree_ms)
{
    switch (actionneur) {
    case ESSAI_ACT_CHARIOT:
        if (valeur == 0 || valeur > ESSAI_CHARIOT_MAX_MM || valeur < -ESSAI_CHARIOT_MAX_MM) return false;
        return duree_valide(duree_ms) && duree_ms >= essai_chariot_duree_min_ms(valeur);
    case ESSAI_ACT_SERVO:
        return valeur >= 0 && valeur <= ESSAI_SERVO_MAX_DEG && duree_valide(duree_ms);
    case ESSAI_ACT_VERIN_PLASTIQUE: case ESSAI_ACT_VERIN_NON_RECYCLABLE:
        if (valeur == 0) return true;                          /* arret : la duree n'a pas de sens */
        return (valeur == 1 || valeur == -1) && duree_valide(duree_ms);
    default:
        return false;
    }
}
