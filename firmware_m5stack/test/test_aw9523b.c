/* Test PC de aw9523b.c : puce simulee (registres), initialisation, relais bit par bit, DI, pannes. */
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include "aw9523b.h"
#include "config_aw9523b.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

static uint8_t id_puce = 0x23;
static uint8_t reg[0x80]; static bool bus_ok, puce_presente; static int verr, deverr, n_ecr; static uint8_t ordre[32]; static int n_ordre;
static bool ecrire(uint8_t r, uint8_t v) {
    if (!bus_ok || !puce_presente) return false;
    n_ecr++; if (n_ordre < 32) ordre[n_ordre++] = r;
    if (r == AW9523B_REG_RESET) { memset(reg, 0, sizeof reg); reg[AW9523B_REG_CONFIG_P0] = 0xFF; reg[AW9523B_REG_CONFIG_P1] = 0xFF; reg[AW9523B_REG_ID] = id_puce; reg[AW9523B_REG_MODE_P0] = 0xFF; reg[AW9523B_REG_MODE_P1] = 0xFF; return true; }
    reg[r] = v; return true;
}
static bool lire(uint8_t r, uint8_t *v) { if (!bus_ok || !puce_presente) return false; *v = reg[r]; return true; }
static void verr_f(void) { verr++; } static void deverr_f(void) { deverr++; }
static const aw9523b_ops_t OPS = { ecrire, lire, verr_f, deverr_f, NULL };
static aw9523b_t A;
static void neuf(void) { id_puce = 0x23; memset(reg, 0xAA, sizeof reg); reg[AW9523B_REG_ID] = 0x23; bus_ok = puce_presente = true; verr = deverr = n_ecr = n_ordre = 0; }

static uint32_t horloge;
static uint32_t f_horloge(void) { return horloge; }
static const aw9523b_ops_t OPS_H = { ecrire, lire, verr_f, deverr_f, f_horloge };

int main(void) {
    /* 1. initialisation : reset, relais au repos AVANT la direction, ports configures */
    neuf();
    CHECK(aw9523b_init(&A, &OPS) && A.pret && !A.defaut_bus);
    CHECK(reg[AW9523B_REG_CONFIG_P0] == 0xF0 && reg[AW9523B_REG_CONFIG_P1] == 0xFF);
    CHECK(reg[AW9523B_REG_MODE_P0] == 0xFF && reg[AW9523B_REG_MODE_P1] == 0xFF);
    CHECK(reg[AW9523B_REG_CTL] == (AW9523B_P0_PUSH_PULL ? 0x10 : 0x00));
    CHECK((reg[AW9523B_REG_SORTIE_P0] & AW9523B_MASQUE_RELAIS) == (AW9523B_RELAIS_ACTIF_HAUT ? 0x00 : 0x0F));
    int i_sortie = -1, i_config = -1;
    for (int i = 0; i < n_ordre; i++) { if (ordre[i] == AW9523B_REG_SORTIE_P0 && i_sortie < 0) i_sortie = i; if (ordre[i] == AW9523B_REG_CONFIG_P0 && i_config < 0) i_config = i; }
    CHECK(i_sortie >= 0 && i_config > i_sortie);                       /* niveau de repos ecrit avant de passer en sortie */
    CHECK(ordre[0] == AW9523B_REG_RESET);
    CHECK(verr == deverr && verr > 0);
    for (int n = 1; n <= 4; n++) CHECK(!aw9523b_relais_actif(&A, n));

    /* 2. relais un par un, les autres bits intacts */
    uint8_t avant = reg[AW9523B_REG_SORTIE_P0] & 0xF0;
    CHECK(aw9523b_relais(&A, 2, true) && aw9523b_relais_actif(&A, 2) && !aw9523b_relais_actif(&A, 1) && !aw9523b_relais_actif(&A, 3));
    CHECK(aw9523b_relais(&A, 3, true) && aw9523b_relais_actif(&A, 2) && aw9523b_relais_actif(&A, 3));
    CHECK((reg[AW9523B_REG_SORTIE_P0] & 0xF0) == avant);
    CHECK(aw9523b_relais(&A, 2, false) && !aw9523b_relais_actif(&A, 2) && aw9523b_relais_actif(&A, 3));
    { const uint8_t bit3 = 0x04; const bool haut = (reg[AW9523B_REG_SORTIE_P0] & bit3) != 0; CHECK(haut == (AW9523B_RELAIS_ACTIF_HAUT ? true : false)); }
    CHECK(!aw9523b_relais(&A, 0, true) && !aw9523b_relais(&A, 5, true));

    /* 3. ecriture en echec : miroir inchange, defaut leve ; retour du bus : defaut leve de nouveau a la prochaine ecriture reussie */
    bus_ok = false;
    CHECK(!aw9523b_relais(&A, 1, true) && !aw9523b_relais_actif(&A, 1) && A.defaut_bus);
    bus_ok = true;
    CHECK(aw9523b_relais(&A, 1, true) && aw9523b_relais_actif(&A, 1) && !A.defaut_bus);
    CHECK(verr == deverr);

    /* 4. DI : DI1 a DI4 = P0_4 a P0_7, DI5 a DI8 = P1_4 a P1_7 ; les 4 bits bas ne comptent pas */
    reg[AW9523B_REG_ENTREE_P0] = 0x0F; reg[AW9523B_REG_ENTREE_P1] = 0x0F;       /* aucun bit DI a 1, bits relais a 1 : ignores */
    uint8_t m = 0;
    CHECK(aw9523b_lire_di(&A, &m) && m == (AW9523B_DI_INVERSEES ? 0xFF : 0x00));
    reg[AW9523B_REG_ENTREE_P0] = 0x10; reg[AW9523B_REG_ENTREE_P1] = 0x80;       /* P0_4 (DI1) et P1_7 (DI8) a 1 */
    CHECK(aw9523b_lire_di(&A, &m) && m == (AW9523B_DI_INVERSEES ? (uint8_t)~0x81 : 0x81));
    reg[AW9523B_REG_ENTREE_P0] = 0xE0; reg[AW9523B_REG_ENTREE_P1] = 0x20;       /* DI2 DI3 DI4 et DI6 */
    CHECK(aw9523b_lire_di(&A, &m) && m == (AW9523B_DI_INVERSEES ? (uint8_t)~0x2E : 0x2E));
    bus_ok = false; m = 0x55;
    CHECK(!aw9523b_lire_di(&A, &m) && m == 0x55);                               /* echec : valeur de sortie non modifiee */
    bus_ok = true;

    /* 5. puce absente ou autre puce : init refusee, plus aucune operation */
    neuf(); puce_presente = false;
    CHECK(!aw9523b_init(&A, &OPS) && !A.pret && A.defaut_bus && !aw9523b_relais(&A, 2, true) && !aw9523b_lire_di(&A, &m));
    neuf(); id_puce = 0x55;                                                     /* une autre puce repond a 0x59 */
    CHECK(!aw9523b_init(&A, &OPS) && !A.pret && !aw9523b_relais(&A, 2, true));
    CHECK(aw9523b_global() != NULL && !aw9523b_relais(aw9523b_global(), 1, true));   /* instance globale non initialisee */

    /* 10. intervalle minimum entre deux commutations (avec horloge) : seule l'excitation est retardee, la coupure ne l'est jamais */
    neuf(); horloge = 10000; CHECK(aw9523b_init(&A, &OPS_H));
    const uint32_t imin = AW9523B_RELAIS_INTERVALLE_MIN_MS;
    if (imin > 0) {
        CHECK(aw9523b_relais(&A, 2, true) && aw9523b_relais_actif(&A, 2) && !A.refus_intervalle);   /* premiere excitation : jamais refusee */
        horloge += 10; CHECK(aw9523b_relais(&A, 2, false) && !aw9523b_relais_actif(&A, 2));        /* coupure immediate, meme 10 ms apres */
        horloge += 10; n_ecr = 0;
        CHECK(!aw9523b_relais(&A, 2, true) && A.refus_intervalle && !aw9523b_relais_actif(&A, 2) && n_ecr == 0);  /* re-excitation trop proche : refusee, bus non touche */
        CHECK(!A.defaut_bus);
        CHECK(aw9523b_relais(&A, 3, true) && !A.refus_intervalle);                                  /* un autre relais n'est pas concerne */
        horloge += imin - 11; CHECK(!aw9523b_relais(&A, 2, true) && A.refus_intervalle);           /* une ms trop tot : l intervalle compte depuis la COUPURE (dernier changement) */
        horloge += 1; CHECK(aw9523b_relais(&A, 2, true) && !A.refus_intervalle && aw9523b_relais_actif(&A, 2));  /* delai ecoule */
        n_ecr = 0; horloge += 1; CHECK(aw9523b_relais(&A, 2, true) && n_ecr == 0);                  /* meme etat : succes sans ecriture ni nouvelle date */
        horloge += 1; CHECK(aw9523b_relais(&A, 2, false));                                          /* la coupure passe toujours */
        bus_ok = false; horloge += imin; CHECK(!aw9523b_relais(&A, 2, true) && A.defaut_bus && !A.refus_intervalle);   /* echec du bus : pas confondu avec l'intervalle */
        bus_ok = true; horloge += 1; CHECK(aw9523b_relais(&A, 2, true));                           /* l'echec n'a pas daté un changement */
        horloge = 0xFFFFFF00u; CHECK(aw9523b_relais(&A, 4, true)); CHECK(aw9523b_relais(&A, 4, false));
        horloge = 0x000000FFu + 0x100u - 0x100u; CHECK(!aw9523b_relais(&A, 4, true) && A.refus_intervalle);     /* rattrapage de l'horloge 32 bits */
        horloge = 0x00000FFFu; CHECK(aw9523b_relais(&A, 4, true));
    }
    neuf(); CHECK(aw9523b_init(&A, &OPS)); CHECK(aw9523b_relais(&A, 1, true) && aw9523b_relais(&A, 1, false) && aw9523b_relais(&A, 1, true));   /* sans horloge : pas de limite */

    printf("test_aw9523b %s (%d verifications)\n", fails ? "ECHEC" : "OK", checks);
    return fails ? 1 : 0;
}
