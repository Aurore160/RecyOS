#include <stdio.h>
#include "verins_relais.h"
#include "config_verins.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    uint8_t o = 0x55;
    const uint8_t repos = VERIN_RELAIS_ACTIFS_BAS ? 0xF0 : 0x00;
    const verin_sens_t arret[2] = { VERIN_ARRET, VERIN_ARRET };
    CHECK(verins_relais_octet(arret, &o) && o == repos);
    /* un seul relais excite par ordre : P4 a P7 = IN1 a IN4 (bit a 0 = excite) */
    struct { verin_sens_t s[2]; uint8_t excite; } cas[] = {
        { { VERIN_SENS_1, VERIN_ARRET }, 0x10 },   /* plastique sens 1 : IN1 (P4) */
        { { VERIN_SENS_2, VERIN_ARRET }, 0x20 },   /* plastique sens 2 : IN2 (P5) */
        { { VERIN_ARRET, VERIN_SENS_1 }, 0x40 },   /* non recyclable sens 1 : IN3 (P6) */
        { { VERIN_ARRET, VERIN_SENS_2 }, 0x80 },   /* non recyclable sens 2 : IN4 (P7) */
    };
    for (unsigned i = 0; i < sizeof cas / sizeof cas[0]; i++) {
        CHECK(verins_relais_octet(cas[i].s, &o));
        CHECK(o == (VERIN_RELAIS_ACTIFS_BAS ? (uint8_t)(0xF0 & ~cas[i].excite) : cas[i].excite));
        CHECK(((o ^ repos) & 0xF0) == cas[i].excite);                            /* exactement un relais change */
    }
    /* ordres incoherents : tout coupe */
    const verin_sens_t deux[2] = { VERIN_SENS_1, VERIN_SENS_2 };
    o = 0x55; CHECK(!verins_relais_octet(deux, &o) && o == repos);               /* deux verins a la fois */
    const verin_sens_t deux_b[2] = { VERIN_SENS_1, VERIN_SENS_1 };
    o = 0x55; CHECK(!verins_relais_octet(deux_b, &o) && o == repos);
    const verin_sens_t inconnu[2] = { (verin_sens_t)3, VERIN_ARRET };
    o = 0x55; CHECK(!verins_relais_octet(inconnu, &o) && o == repos);
    const verin_sens_t negatif[2] = { VERIN_ARRET, (verin_sens_t)-1 };
    o = 0x55; CHECK(!verins_relais_octet(negatif, &o) && o == repos);
    CHECK(!verins_relais_octet(NULL, &o) && o == repos);
    CHECK(!verins_relais_octet(arret, NULL));
    /* jamais les deux relais d'une meme paire, quel que soit l'ordre valide */
    for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) {
        const verin_sens_t s[2] = { (verin_sens_t)a, (verin_sens_t)b };
        uint8_t x; const bool ok = verins_relais_octet(s, &x);
        const uint8_t exc = (uint8_t)((x ^ repos) & 0xF0);
        CHECK(((exc >> 4) & 3) != 3 && ((exc >> 6) & 3) != 3);
        CHECK(ok == !(a != 0 && b != 0));
    }
    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
