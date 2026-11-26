#include "pcf8574_miroir.h"

static void verrou(const pcf8574_t *p)   { if (p->ops && p->ops->verrouiller)   p->ops->verrouiller(); }
static void deverrou(const pcf8574_t *p) { if (p->ops && p->ops->deverrouiller) p->ops->deverrouiller(); }

bool pcf8574_init(pcf8574_t *p, const pcf8574_ops_t *ops)
{
    p->ops = ops; p->miroir = PCF8574_REPOS; p->pret = false; p->defaut_bus = false;
    if (ops == 0 || ops->ecrire == 0 || ops->lire == 0) { p->defaut_bus = true; return false; }
    verrou(p);
    bool ok = ops->ecrire(PCF8574_REPOS);
    deverrou(p);
    p->pret = ok; p->defaut_bus = !ok;
    return ok;
}

bool pcf8574_ecrire_bits(pcf8574_t *p, uint8_t masque, uint8_t valeur)
{
    const uint8_t permis = PCF8574_MASQUE_RELAIS | PCF8574_MASQUE_RX_JSN;
    if (!p->pret || (masque & ~permis) != 0 || masque == 0) return false;
    verrou(p);
    uint8_t nouveau = (uint8_t)((p->miroir & ~masque) | (valeur & masque) | PCF8574_BIT_PRESENCE);
    bool ok = p->ops->ecrire(nouveau);
    if (ok) { p->miroir = nouveau; p->defaut_bus = false; } else p->defaut_bus = true;
    deverrou(p);
    return ok;
}

bool pcf8574_ecrire_relais(pcf8574_t *p, uint8_t bits)
{
    return pcf8574_ecrire_bits(p, PCF8574_MASQUE_RELAIS, bits);
}

uint8_t pcf8574_relais(const pcf8574_t *p) { return (uint8_t)(p->miroir & PCF8574_MASQUE_RELAIS); }

bool pcf8574_lire_presence(pcf8574_t *p, bool *brut)
{
    if (!p->pret || brut == 0) return false;
    verrou(p);
    uint8_t lu = 0;
    uint8_t env = (uint8_t)(p->miroir | PCF8574_BIT_PRESENCE);          /* P0 a 1 avant lecture ; relais = miroir */
    bool ok = p->ops->ecrire(env) && p->ops->lire(&lu);
    p->defaut_bus = !ok;
    deverrou(p);
    if (!ok) return false;
    *brut = (lu & PCF8574_BIT_PRESENCE) != 0;
    return true;
}

static pcf8574_t instance_unique;
pcf8574_t *pcf8574_global(void) { return &instance_unique; }
