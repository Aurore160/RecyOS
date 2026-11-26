#include "aw9523b.h"
#include "config_aw9523b.h"

#define REPOS_P0 ((uint8_t)(AW9523B_RELAIS_ACTIF_HAUT ? 0x00u : AW9523B_MASQUE_RELAIS))

static void verrou(aw9523b_t *a)   { if (a->ops && a->ops->verrouiller)   a->ops->verrouiller(); }
static void deverrou(aw9523b_t *a) { if (a->ops && a->ops->deverrouiller) a->ops->deverrouiller(); }

bool aw9523b_init(aw9523b_t *a, const aw9523b_ops_t *ops)
{
    a->ops = ops; a->pret = false; a->defaut_bus = false; a->sortie_p0 = REPOS_P0;
    verrou(a);
    uint8_t id = 0;
    bool ok = ops->ecrire_reg(AW9523B_REG_RESET, 0x00)                       /* tout revient aux valeurs par defaut : broches en entree, relais coupes */
           && ops->lire_reg(AW9523B_REG_ID, &id) && id == AW9523B_ID_ATTENDU
           && ops->ecrire_reg(AW9523B_REG_CTL, AW9523B_P0_PUSH_PULL ? 0x10 : 0x00)
           && ops->ecrire_reg(AW9523B_REG_MODE_P0, 0xFF) && ops->ecrire_reg(AW9523B_REG_MODE_P1, 0xFF)
           && ops->ecrire_reg(AW9523B_REG_SORTIE_P0, REPOS_P0)                /* niveau de repos AVANT de passer les broches en sortie */
           && ops->ecrire_reg(AW9523B_REG_CONFIG_P0, AW9523B_CONFIG_P0)
           && ops->ecrire_reg(AW9523B_REG_CONFIG_P1, AW9523B_CONFIG_P1);
    a->pret = ok; a->defaut_bus = !ok;
    deverrou(a);
    return ok;
}

bool aw9523b_relais(aw9523b_t *a, int num, bool actif)
{
    if (num < 1 || num > AW9523B_NB_RELAIS || !a->pret) return false;
    const uint8_t bit = (uint8_t)(1u << (num - 1));
    const bool niveau_haut = AW9523B_RELAIS_ACTIF_HAUT ? actif : !actif;
    verrou(a);
    uint8_t nouveau = niveau_haut ? (uint8_t)(a->sortie_p0 | bit) : (uint8_t)(a->sortie_p0 & ~bit);
    const bool ok = a->ops->ecrire_reg(AW9523B_REG_SORTIE_P0, nouveau);
    if (ok) { a->sortie_p0 = nouveau; a->defaut_bus = false; } else a->defaut_bus = true;
    deverrou(a);
    return ok;
}

bool aw9523b_relais_actif(const aw9523b_t *a, int num)
{
    if (num < 1 || num > AW9523B_NB_RELAIS || !a->pret) return false;
    const bool haut = (a->sortie_p0 >> (num - 1)) & 1u;
    return AW9523B_RELAIS_ACTIF_HAUT ? haut : !haut;
}

bool aw9523b_lire_di(aw9523b_t *a, uint8_t *masque)
{
    if (!a->pret) return false;
    uint8_t p0 = 0, p1 = 0;
    verrou(a);
    const bool ok = a->ops->lire_reg(AW9523B_REG_ENTREE_P0, &p0) && a->ops->lire_reg(AW9523B_REG_ENTREE_P1, &p1);
    a->defaut_bus = !ok;
    deverrou(a);
    if (!ok) return false;
    uint8_t m = (uint8_t)(((p0 >> 4) & 0x0Fu) | (((p1 >> 4) & 0x0Fu) << 4));
    if (AW9523B_DI_INVERSEES) m = (uint8_t)~m;
    *masque = m;
    return true;
}

static aw9523b_t s_global;
aw9523b_t *aw9523b_global(void) { return &s_global; }
