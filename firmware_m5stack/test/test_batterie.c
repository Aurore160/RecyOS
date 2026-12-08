#include <stdio.h>
#include "batterie.h"
#include "config_periodes.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    batterie_t b; batterie_init(&b);
    uint32_t t = 0;
    if ((float)BATTERY_LOW_SEUIL_V <= 0.0f) {
        CHECK(!batterie_pas(&b, true, 0.1f, t) && !b.basse);                           /* desactivee : jamais d'alerte */
        t += BATTERY_LOW_DELAI_MS + 1; CHECK(!batterie_pas(&b, true, 0.1f, t) && !b.basse);
        printf("%d verifications (fonction desactivee : relancer avec -DBATTERY_LOW_SEUIL_V=11.0f), %d echec(s)\n", total, ko);
        return ko ? 1 : 0;
    }
    const float s = (float)BATTERY_LOW_SEUIL_V, h = (float)BATTERY_LOW_HYSTERESE_V;
    CHECK(!batterie_pas(&b, true, s + 1.0f, t) && !b.basse);                            /* normale */
    CHECK(!batterie_pas(&b, false, 0.0f, t) && !b.basse);                               /* invalide : rien */
    CHECK(!batterie_pas(&b, true, s - 0.1f, t) && !b.basse && b.sous_vu);               /* descend : le delai commence */
    t += BATTERY_LOW_DELAI_MS - 1; CHECK(!batterie_pas(&b, true, s - 0.1f, t) && !b.basse);
    t += 1; CHECK(batterie_pas(&b, true, s - 0.1f, t) && b.basse);                      /* delai ecoule : alerte, une seule fois */
    t += 1000; CHECK(!batterie_pas(&b, true, s - 0.5f, t) && b.basse);                  /* pas de nouvelle alerte */
    CHECK(!batterie_pas(&b, false, 0.0f, t) && b.basse);                                /* mesure invalide : reste basse */
    CHECK(!batterie_pas(&b, true, s + h - 0.01f, t) && b.basse);                        /* sous seuil + hysteresis : reste basse */
    CHECK(!batterie_pas(&b, true, s + h, t) && !b.basse && !b.sous_vu);                 /* retour a la normale */
    /* une remontee brève annule le delai */
    batterie_init(&b); t = 5000;
    CHECK(!batterie_pas(&b, true, s - 1.0f, t)); t += BATTERY_LOW_DELAI_MS / 2;
    CHECK(!batterie_pas(&b, true, s + 0.1f, t) && !b.sous_vu);
    t += BATTERY_LOW_DELAI_MS / 2 + 10; CHECK(!batterie_pas(&b, true, s - 1.0f, t) && !b.basse);   /* le delai repart de zero */
    t += BATTERY_LOW_DELAI_MS; CHECK(batterie_pas(&b, true, s - 1.0f, t) && b.basse);
    /* nouvelle descente apres retour : nouvelle alerte */
    batterie_pas(&b, true, s + h + 1.0f, t); CHECK(!b.basse);
    t += 10; batterie_pas(&b, true, s - 1.0f, t); t += BATTERY_LOW_DELAI_MS; CHECK(batterie_pas(&b, true, s - 1.0f, t));
    /* rattrapage de l'horloge 32 bits */
    batterie_init(&b); t = 0xFFFFFF00u; batterie_pas(&b, true, s - 1.0f, t); t += BATTERY_LOW_DELAI_MS; CHECK(batterie_pas(&b, true, s - 1.0f, t));
    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
