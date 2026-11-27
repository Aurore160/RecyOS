#include <stdio.h>
#include "ventilateur.h"
#include "config_ventilateur.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
#define ARRET ((uint32_t)VENTILO_ARRET_MIN_MS)
#define MARCHE ((uint32_t)VENTILO_MARCHE_MIN_MS)

int main(void)
{
    ventilateur_t v; ventilateur_init(&v);
    uint32_t t = 1000;
    CHECK(!ventilateur_voulu(&v, true, 20.0f, false, 0, false, t));                          /* frais : eteint */
    CHECK(!ventilateur_voulu(&v, true, 50.0f, false, 0, false, t));                          /* chaud mais l'arret minimal du demarrage court : attend */
    t += ARRET - 1; CHECK(!ventilateur_voulu(&v, true, 50.0f, false, 0, false, t));
    t += 1; CHECK(ventilateur_voulu(&v, true, 50.0f, false, 0, false, t));                   /* delai ecoule : allume */
    t += 10; CHECK(ventilateur_voulu(&v, true, 20.0f, false, 0, false, t));                  /* frais mais marche minimale : reste allume */
    t += MARCHE; CHECK(!ventilateur_voulu(&v, true, 20.0f, false, 0, false, t));             /* marche minimale ecoulee : eteint */
    /* hysteresis : entre les deux seuils, on garde l'etat */
    t += ARRET; CHECK(ventilateur_voulu(&v, true, VENTILO_TEMP_ON_C, false, 0, false, t));   /* exactement au seuil : allume */
    t += MARCHE; CHECK(ventilateur_voulu(&v, true, (VENTILO_TEMP_ON_C + VENTILO_TEMP_OFF_C) / 2, false, 0, false, t));   /* entre les seuils : reste allume */
    CHECK(!ventilateur_voulu(&v, true, VENTILO_TEMP_OFF_C, false, 0, false, t));             /* au seuil bas : eteint */
    t += ARRET; CHECK(!ventilateur_voulu(&v, true, (VENTILO_TEMP_ON_C + VENTILO_TEMP_OFF_C) / 2, false, 0, false, t));  /* entre les seuils : reste eteint */
    /* humidite */
    t += 10; CHECK(ventilateur_voulu(&v, true, 20.0f, true, VENTILO_HUM_ON_PCT, false, t));  /* temperature fraiche mais humidite haute : allume */
    t += MARCHE; CHECK(ventilateur_voulu(&v, true, 20.0f, true, (VENTILO_HUM_ON_PCT + VENTILO_HUM_OFF_PCT) / 2, false, t));   /* humidite entre les seuils : reste */
    CHECK(!ventilateur_voulu(&v, true, 20.0f, true, VENTILO_HUM_OFF_PCT, false, t));
    /* repli : valeur invalide ou interdit -> eteint tout de suite, meme pendant la marche minimale */
    t += ARRET; CHECK(ventilateur_voulu(&v, true, 50.0f, false, 0, false, t));
    t += 5; CHECK(!ventilateur_voulu(&v, false, 0, false, 0, false, t));                     /* BME680 perdu */
    t += 5; CHECK(!ventilateur_voulu(&v, true, 50.0f, false, 0, false, t));                  /* revenu chaud, mais arret minimal : pas de rallumage immediat */
    t += ARRET; CHECK(ventilateur_voulu(&v, true, 50.0f, false, 0, false, t));
    t += 5; CHECK(!ventilateur_voulu(&v, true, 50.0f, false, 0, true, t));                   /* urgence / CM5 muet */
    /* jamais allume sans mesure */
    ventilateur_init(&v); t = 0;
    for (int i = 0; i < 20; i++) { t += ARRET; CHECK(!ventilateur_voulu(&v, false, 99.0f, true, 99.0f, false, t)); }
    /* rattrapage de l'horloge 32 bits */
    ventilateur_init(&v); t = 0xFFFFFF00u; ventilateur_voulu(&v, true, 50.0f, false, 0, false, t);
    t += ARRET; CHECK(ventilateur_voulu(&v, true, 50.0f, false, 0, false, t));
    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
