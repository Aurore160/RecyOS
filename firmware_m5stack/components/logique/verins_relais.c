#include "verins_relais.h"
#include "config_verins.h"

static const uint8_t BIT_SENS[GARDE_NB_VERINS][2] = {
    { VERIN_PLASTIQUE_BIT_SENS1, VERIN_PLASTIQUE_BIT_SENS2 },
    { VERIN_NON_RECYCLABLE_BIT_SENS1, VERIN_NON_RECYCLABLE_BIT_SENS2 },
};

bool verins_relais_octet(const verin_sens_t sens[GARDE_NB_VERINS], uint8_t *octet)
{
    const uint8_t masque = (uint8_t)((1u << VERIN_PLASTIQUE_BIT_SENS1) | (1u << VERIN_PLASTIQUE_BIT_SENS2) | (1u << VERIN_NON_RECYCLABLE_BIT_SENS1) | (1u << VERIN_NON_RECYCLABLE_BIT_SENS2));
    const uint8_t repos = VERIN_RELAIS_ACTIFS_BAS ? masque : 0u;
    uint8_t excites = 0; int en_marche = 0;
    if (!octet) return false;
    *octet = repos;
    if (!sens) return false;
    for (int i = 0; i < GARDE_NB_VERINS; i++) {
        if (sens[i] == VERIN_ARRET) continue;
        if (sens[i] != VERIN_SENS_1 && sens[i] != VERIN_SENS_2) return false;
        excites = (uint8_t)(excites | (1u << BIT_SENS[i][sens[i] == VERIN_SENS_1 ? 0 : 1]));
        en_marche++;
    }
    if (en_marche > 1) return false;
    *octet = VERIN_RELAIS_ACTIFS_BAS ? (uint8_t)(masque & ~excites) : excites;
    return true;
}
