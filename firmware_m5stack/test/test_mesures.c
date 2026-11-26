#include <stdio.h>
#include "mesures.h"
#include "config_ina226.h"
static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

static bool etat, lecture_ok;
static bool fake_pres(bool *p) { if (!lecture_ok) return false; *p = etat; return true; }
static const capteur_presence_ops_t pres_ops = { .lire_brut = fake_pres };

static int32_t dist[3]; static bool echo_ok[3]; static int appels[3]; static int dernier;
static bool fake_niv(int i, uint32_t *us)
{
    appels[i]++; dernier = i;
    if (!echo_ok[i]) return false;
    *us = (uint32_t)((float)dist[i] * 2000.0f / (331.3f + 0.606f * 25.0f) + 0.5f);
    return true;
}
static const capteur_niveau_ops_t niv_ops = { .mesurer_echo_us = fake_niv };

static uint16_t i_bus = 19200, i_shunt = 400; static bool i_ko;
static bool f_i_lire(uint8_t reg, uint16_t *v) { if (i_ko) return false; *v = (reg == INA226_REG_BUS) ? i_bus : i_shunt; return true; }
static bool f_i_ecrire(uint8_t reg, uint16_t v) { (void)reg; (void)v; return true; }
static const ina226_ops_t ina_ops = { f_i_ecrire, f_i_lire };

int main(void)
{
    mesures_t m; rapport_mesures_t r; uint32_t t = 0;
    mesures_init(&m); rapport_init(&r);
    /* 1. au depart : tout invalide, rien d'invente */
    mesures_remplir(&m, &r, t);
    CHECK(!r.presence_valide && !r.presence && !r.niveau[0].valide && !r.niveau[1].valide && !r.niveau[2].valide);

    /* 2. presence : filtre de 3 lectures, puis valide */
    lecture_ok = true; etat = true;
    for (int i = 0; i < PRESENCE_CONFIRMATIONS; i++) { t += 100; mesures_presence_pas(&m, &pres_ops, t); }
    mesures_remplir(&m, &r, t);
    CHECK(r.presence_valide && r.presence);
    /* capteur muet puis invalidation (bus en defaut) : jamais "personne" valide */
    lecture_ok = false; t += 100; mesures_presence_pas(&m, &pres_ops, t); mesures_remplir(&m, &r, t);
    CHECK(!r.presence_valide && !r.presence);
    lecture_ok = true; mesures_presence_pas(&m, &pres_ops, t + 100); mesures_presence_invalider(&m); mesures_remplir(&m, &r, t);
    CHECK(!r.presence_valide && !r.presence);

    /* 3. niveau : un bac par appel, a tour de role 0 1 2 0 */
    for (int i = 0; i < 3; i++) { dist[i] = 575; echo_ok[i] = true; }
    int ordre[4];
    for (int k = 0; k < 4; k++) { t += 500; ordre[k] = mesures_niveau_pas(&m, &niv_ops, 25.0f, true, 0, t); }
    CHECK(ordre[0] == 0 && ordre[1] == 1 && ordre[2] == 2 && ordre[3] == 0);
    CHECK(appels[0] == 6 && appels[1] == 3 && appels[2] == 3);                 /* 3 mesures par cycle de bac */
    mesures_remplir(&m, &r, t);
    CHECK(r.niveau[0].valide && r.niveau[1].valide && r.niveau[2].valide);
    CHECK(r.niveau[1].pct > 49.0f && r.niveau[1].pct < 51.0f);

    /* 4. bac bloque (tri en cours dans le bac 1) : pas de mesure, invalide */
    int avant = appels[1];
    t += 500; mesures_niveau_pas(&m, &niv_ops, 25.0f, true, 1u << 1, t);        /* bac 1 */
    t += 500; mesures_niveau_pas(&m, &niv_ops, 25.0f, true, 1u << 1, t);        /* bac 2 */
    t += 500; mesures_niveau_pas(&m, &niv_ops, 25.0f, true, 1u << 1, t);        /* bac 0 */
    (void)avant;
    /* ordre : apres 4 appels le curseur est a 1 */
    CHECK(appels[1] == 3);                                                      /* le bac 1 n'a pas ete mesure */
    mesures_remplir(&m, &r, t);
    CHECK(!r.niveau[1].valide && r.niveau[1].pct == 0.0f && r.niveau[0].valide);

    /* 5. mesure sans echo : invalide, jamais 0 % */
    echo_ok[2] = false;
    for (int k = 0; k < 3; k++) { t += 500; mesures_niveau_pas(&m, &niv_ops, 25.0f, true, 0, t); }
    mesures_remplir(&m, &r, t);
    CHECK(!r.niveau[2].valide && r.niveau[2].pct == 0.0f && r.niveau[0].valide && r.niveau[1].valide);

    /* 6. peremption : plus aucune mesure pendant plus de MESURES_PEREMPTION_MS */
    mesures_remplir(&m, &r, t + MESURES_PEREMPTION_MS);
    CHECK(r.niveau[0].valide || r.niveau[1].valide);                           /* les dernieres mesures ont moins de 5 s */
    mesures_remplir(&m, &r, t + MESURES_PEREMPTION_MS + 1500);
    CHECK(!r.niveau[0].valide && !r.niveau[1].valide && !r.niveau[2].valide);

    /* 7. bacs occupes deduits de l'activite */
    logique_activite_t a = {0};
    CHECK(mesures_bloque_masque(&a) == 0);
    a.tri_bac = TRI_BAC_PAPIER; CHECK(mesures_bloque_masque(&a) == 0x02);
    a.tri_bac = TRI_BAC_AUCUN; a.compactage_bac = 3; CHECK(mesures_bloque_masque(&a) == 0x04);
    a.tri_bac = TRI_BAC_PLASTIQUE; a.compactage_bac = 1; CHECK(mesures_bloque_masque(&a) == 0x01);

    /* 8. publication : l'instantane partage ne recoit que ce qui est publie */
    mesures_t pub, priv; mesures_init(&pub); mesures_init(&priv);
    for (int i = 0; i < 3; i++) { dist[i] = 400; echo_ok[i] = true; }
    lecture_ok = true; etat = true;
    for (int i = 0; i < PRESENCE_CONFIRMATIONS; i++) { t += 100; mesures_presence_pas(&priv, &pres_ops, t); }
    int ib = mesures_niveau_pas(&priv, &niv_ops, 25.0f, true, 0, t);
    mesures_remplir(&pub, &r, t);
    CHECK(!r.presence_valide && !r.niveau[0].valide);                          /* rien publie : tout invalide */
    mesures_publier_presence(&pub, &priv); mesures_publier_niveau(&pub, &priv, ib); mesures_publier_niveau(&pub, &priv, 7);
    mesures_remplir(&pub, &r, t);
    CHECK(r.presence_valide && r.presence && r.niveau[ib].valide && !r.niveau[(ib + 1) % 3].valide);

    /* 9. energie (INA226) : invalide au depart, valide apres une lecture, invalide si perimee, si illisible ou si le bus est en defaut */
    mesures_t e; mesures_init(&e); rapport_init(&r);
    mesures_remplir(&e, &r, 0);
    CHECK(!r.tension_valide && !r.courant_valide && r.tension_v == 0.0f);
    mesures_energie_pas(&e, &ina_ops, 1000); mesures_remplir(&e, &r, 1000);
    CHECK(r.tension_valide && r.tension_v > 23.99f && r.tension_v < 24.01f);
    CHECK(r.courant_valide == (INA226_R_SHUNT_MOHM != 0) && (r.courant_valide || r.courant_a == 0.0f));
    mesures_remplir(&e, &r, 1000 + INA226_PEREMPTION_MS + 1);
    CHECK(!r.tension_valide && !r.courant_valide && r.tension_v == 0.0f);          /* trop ancienne */
    i_ko = true; mesures_energie_pas(&e, &ina_ops, 1100); mesures_remplir(&e, &r, 1100);
    CHECK(!r.tension_valide && !r.courant_valide);                                 /* lecture en echec */
    i_ko = false; mesures_energie_pas(&e, &ina_ops, 1200); mesures_energie_invalider(&e); mesures_remplir(&e, &r, 1200);
    CHECK(!r.tension_valide && !r.courant_valide);                                 /* bus en defaut */
    mesures_t pe; mesures_init(&pe); mesures_energie_pas(&e, &ina_ops, 1300); mesures_remplir(&pe, &r, 1300);
    CHECK(!r.tension_valide);                                                      /* rien publie */
    mesures_publier_energie(&pe, &e); mesures_remplir(&pe, &r, 1300);
    CHECK(r.tension_valide);

    printf("test_mesures : %d verifications, %d echec(s)\n", checks, fails);
    return fails ? 1 : 0;
}
