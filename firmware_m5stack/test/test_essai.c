/* Test PC de essai.c : regles de validation de TEST_ACTUATOR (decisions du CTO des 25/11 et 26/11). */
#include <stdio.h>
#include "essai.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    /* duree minimale du chariot : d / v + rampe (v / a = 125 ms) + marge (100 ms), arrondie au-dessus */
    CHECK(ESSAI_CHARIOT_RAMPE_MS == 125);
    CHECK(essai_chariot_duree_min_ms(100) == 4000 + 125 + 100);
    CHECK(essai_chariot_duree_min_ms(-100) == essai_chariot_duree_min_ms(100));
    CHECK(essai_chariot_duree_min_ms(1) == 40 + 125 + 100);
    CHECK(essai_chariot_duree_min_ms(10) == 400 + 125 + 100);
    CHECK(essai_chariot_duree_min_ms(7) == 280 + 125 + 100);                 /* 7 mm / 25 mm/s = 280 ms */
    for (int d = 1; d <= ESSAI_CHARIOT_MAX_MM; d++) CHECK(essai_chariot_duree_min_ms(d) <= ESSAI_DUREE_MAX_MS);   /* le plus long essai tient dans les 5 s du contrat */

    /* chariot : valeur non nulle, |valeur| <= 100, duree suffisante (T-A2, T-A3) */
    CHECK(essai_parametres_valides(1, 100, 4225) && essai_parametres_valides(1, -100, 5000) && essai_parametres_valides(1, 1, 1000));
    CHECK(!essai_parametres_valides(1, 100, 4224));                          /* trop court : refuse, pas d'arret a mi-course */
    CHECK(!essai_parametres_valides(1, 100, 2000));                          /* l'exemple de la proposition */
    CHECK(!essai_parametres_valides(1, 0, 1000));                            /* deplacement nul */
    CHECK(!essai_parametres_valides(1, 101, 5000) && !essai_parametres_valides(1, -101, 5000));
    CHECK(!essai_parametres_valides(1, 10, 0) && !essai_parametres_valides(1, 10, 5001));
    CHECK(!essai_parametres_valides(1, 10, 100));                            /* 10 mm : 400 + 125 + 100 = 625 ms au moins */
    CHECK(essai_parametres_valides(1, 10, 625) && !essai_parametres_valides(1, 10, 624));

    /* servo : 0 a 90 degres, jamais borne en silence (T-A6) */
    CHECK(essai_parametres_valides(2, 0, 1) && essai_parametres_valides(2, 90, 5000) && essai_parametres_valides(2, 45, 1500));
    CHECK(!essai_parametres_valides(2, 91, 1000) && !essai_parametres_valides(2, 180, 1000) && !essai_parametres_valides(2, 120, 1000));
    CHECK(!essai_parametres_valides(2, -1, 1000));
    CHECK(!essai_parametres_valides(2, 45, 0) && !essai_parametres_valides(2, 45, 5001));

    /* verins : -1, 0, 1 ; la duree compte pour la marche, pas pour l'arret */
    for (int a = 3; a <= 4; a++) {
        CHECK(essai_parametres_valides(a, 1, 1) && essai_parametres_valides(a, -1, 5000));
        CHECK(!essai_parametres_valides(a, 1, 0) && !essai_parametres_valides(a, -1, 5001));
        CHECK(!essai_parametres_valides(a, 2, 1000) && !essai_parametres_valides(a, -2, 1000));
        CHECK(essai_parametres_valides(a, 0, 0) && essai_parametres_valides(a, 0, 1000) && essai_parametres_valides(a, 0, 99999));   /* arret */
    }

    /* actionneur inconnu */
    CHECK(!essai_parametres_valides(0, 1, 1000) && !essai_parametres_valides(5, 1, 1000) && !essai_parametres_valides(-1, 1, 1000));

    printf("test_essai : %d verifications, %d echec(s)\n", checks, fails);
    return fails ? 1 : 0;
}
