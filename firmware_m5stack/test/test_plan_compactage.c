/* Test PC de plan_compactage et du refus de compactage tant que la course n'est pas mesuree.
 * Compiler SANS -DSEC_VERIN_COURSE_* : la config livree laisse les courses a 0 (non mesurees). */
#include <stdio.h>
#include "securite.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

#if SEC_VERIN_COURSE_PLASTIQUE_MS != 0 || SEC_VERIN_COURSE_NON_RECYCLABLE_MS != 0
#error "ce test suppose les courses non mesurees (0)"
#endif

int main(void) {
    const uint32_t BUDGET_UTILE = SEC_VERIN_MARCHE_FENETRE_MS - SEC_COMPACTION_RESERVE_MS;      /* 110 s */

    /* course invalide */
    CHECK(!plan_compactage(0).valide);
    CHECK(!plan_compactage(SEC_VERIN_COURSE_MAX_MS + 1).valide);
    CHECK(plan_compactage(SEC_VERIN_COURSE_MAX_MS).valide);

    /* course courte : marge minimale de 2 s, aller-retour complet */
    plan_compactage_t p = plan_compactage(10000);
    CHECK(p.valide && p.complet && p.sortie_ms == 12000 && p.retour_ms == 12000);
    /* 30 s : marge 5 % = 1,5 s < 2 s -> 2 s */
    p = plan_compactage(30000);
    CHECK(p.complet && p.sortie_ms == 32000);
    /* 50 s : marge 5 % = 2,5 s */
    p = plan_compactage(50000);
    CHECK(p.complet && p.sortie_ms == 52500 && p.retour_ms == 52500);
    /* limite : 52 s tient encore (54,6 s par sens = 109,2 s), 53 s non */
    p = plan_compactage(52000);
    CHECK(p.complet && p.sortie_ms + p.retour_ms <= BUDGET_UTILE);
    p = plan_compactage(53000);
    CHECK(p.valide && !p.complet);

    /* hypothese D6 (60 s) et etiquette (100 s) : sortie partielle, rentree 10 % plus longue */
    p = plan_compactage(60000);
    CHECK(p.valide && !p.complet && p.sortie_ms == 52380 && p.retour_ms == 57618);
    p = plan_compactage(100000);
    CHECK(p.valide && !p.complet && p.sortie_ms == 52380 && p.retour_ms == 57618);

    /* invariants sur toute la plage */
    for (uint32_t c = 1000; c <= SEC_VERIN_COURSE_MAX_MS; c += 250) {
        p = plan_compactage(c);
        if (!p.valide) { CHECK(0); break; }
        CHECK(p.retour_ms <= SEC_VERIN_MARCHE_MAX_MS && p.sortie_ms <= SEC_VERIN_MARCHE_MAX_MS);       /* la garde ne coupe pas */
        CHECK(p.sortie_ms + p.retour_ms <= BUDGET_UTILE);                                              /* reserve de 10 s sur le budget */
        CHECK(p.retour_ms >= p.sortie_ms);                                                             /* la rentree atteint le fin de course */
        if (p.complet) CHECK(p.sortie_ms > c);                                                         /* marche au-dela de la course */
        else CHECK(p.sortie_ms < c);                                                                   /* partielle : strictement moins que la course */
    }

    /* securite : course non mesuree -> START_COMPACTION refuse (INVALID), mesuree -> accepte */
    securite_t s; uint32_t now = 0;
    securite_instance_init(&s, now);
    for (int i = 0; i < 5; i++) { now += 100; sec_entrees_t e = { true, false, true }; securite_pas(&s, now, &e); }
    securite_set_reference(&s, true);
    const sec_commande_t plast = { SEC_CMD_START_COMPACTION, 1 }, nonrec = { SEC_CMD_START_COMPACTION, 3 };
    CHECK(!securite_plan_compactage(&s, SEC_VERIN_PLASTIQUE).valide);
    CHECK(securite_evaluer(&s, &plast, now) == SEC_ACK_INVALID);
    CHECK(s.cycles_seq[SEC_VERIN_PLASTIQUE] == 0);                      /* le compteur n'a pas bouge */
    CHECK(!securite_set_course(&s, SEC_VERIN_PLASTIQUE, 0));            /* 0 refuse */
    CHECK(!securite_set_course(&s, 2, 50000));                          /* indice invalide */
    CHECK(!securite_set_course(&s, -1, 50000));
    CHECK(!securite_set_course(&s, SEC_VERIN_PLASTIQUE, SEC_VERIN_COURSE_MAX_MS + 1));
    CHECK(securite_set_course(&s, SEC_VERIN_PLASTIQUE, 50000));
    CHECK(securite_evaluer(&s, &plast, now) == SEC_ACK_OK);
    CHECK(securite_evaluer(&s, &nonrec, now) == SEC_ACK_INVALID);       /* l'autre verin n'est pas mesure */
    s.cycle_actif = true;
    CHECK(!securite_set_course(&s, SEC_VERIN_PLASTIQUE, 40000));        /* refuse pendant un cycle */
    CHECK(s.course_ms[SEC_VERIN_PLASTIQUE] == 50000);

    printf("test_plan_compactage %s (%d verifications)\n", fails ? "ECHEC" : "OK", checks);
    return fails ? 1 : 0;
}
