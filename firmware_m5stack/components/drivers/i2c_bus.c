#include "i2c_bus.h"
#include "config_i2c.h"

static bool hal_complet(const i2c_hal_t *h)
{
    return h && h->ecrire && h->lire && h->sda_basse && h->liberer_bus && h->impulsion_scl && h->generer_stop
        && h->reprendre_bus && h->prendre && h->rendre;
}

/* Le verrou doit etre tenu par l'appelant. */
static bool recuperer_verrouille(i2c_bus_t *b)
{
    const i2c_hal_t *h = b->hal;
    b->recuperations++;
    h->liberer_bus();
    for (int i = 0; i < I2C_RECUP_IMPULSIONS_MAX && h->sda_basse(); i++) h->impulsion_scl();
    const bool libre = !h->sda_basse();
    if (libre) h->generer_stop();
    const bool repris = h->reprendre_bus();       /* toujours recree : le controleur a ete supprime */
    return libre && repris;
}

bool i2c_bus_init(i2c_bus_t *b, const i2c_hal_t *hal)
{
    b->hal = hal; b->pret = false; b->defaut = true;
    b->echecs_consecutifs = 0; b->echecs_total = 0; b->recuperations = 0;
    if (!hal_complet(hal)) return false;
    bool ok = true;
    if (hal->prendre(I2C_VERROU_ATTENTE_MS)) {
        if (hal->sda_basse()) ok = recuperer_verrouille(b);     /* esclave bloque avant le demarrage (reset du StamPLC seul) */
        hal->rendre();
    } else ok = false;
    b->pret = ok; b->defaut = !ok;
    return ok;
}

static void compter_echec(i2c_bus_t *b)
{
    b->echecs_total++;
    if (++b->echecs_consecutifs >= I2C_ECHECS_AVANT_DEFAUT) b->defaut = true;
}

static bool transaction(i2c_bus_t *b, bool ecriture, uint8_t adresse, uint8_t *donnees, size_t n)
{
    if (!b->pret || donnees == 0 || n == 0) return false;
    const i2c_hal_t *h = b->hal;
    if (!h->prendre(I2C_VERROU_ATTENTE_MS)) { compter_echec(b); return false; }

    bool ok = ecriture ? h->ecrire(adresse, donnees, n) : h->lire(adresse, donnees, n);
    if (!ok) ok = ecriture ? h->ecrire(adresse, donnees, n) : h->lire(adresse, donnees, n);       /* une nouvelle tentative */
    if (!ok && h->sda_basse()) {                                                                  /* bus bloque : recuperation puis derniere tentative */
        if (recuperer_verrouille(b))
            ok = ecriture ? h->ecrire(adresse, donnees, n) : h->lire(adresse, donnees, n);
    }
    if (ok) { b->echecs_consecutifs = 0; b->defaut = false; } else compter_echec(b);
    h->rendre();
    return ok;
}

bool i2c_bus_ecrire(i2c_bus_t *b, uint8_t adresse, const uint8_t *donnees, size_t n)
{
    return transaction(b, true, adresse, (uint8_t *)(uintptr_t)donnees, n);
}

bool i2c_bus_lire(i2c_bus_t *b, uint8_t adresse, uint8_t *donnees, size_t n)
{
    return transaction(b, false, adresse, donnees, n);
}

bool i2c_bus_recuperer(i2c_bus_t *b)
{
    if (!b->hal || !hal_complet(b->hal) || !b->hal->prendre(I2C_VERROU_ATTENTE_MS)) return false;
    const bool ok = recuperer_verrouille(b);
    b->hal->rendre();
    if (ok) { b->pret = true; b->defaut = false; b->echecs_consecutifs = 0; }
    return ok;
}

bool i2c_bus_en_defaut(const i2c_bus_t *b) { return b->defaut; }
