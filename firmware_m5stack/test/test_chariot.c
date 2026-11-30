#include <stdio.h>
#include <stdlib.h>
#include "chariot.h"
#include "config_chariot.h"
static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

/* Simulateur : une minuterie et un capteur M18 place a `x_m18` pas (le capteur est actif tant que position <= x_m18). */
static chariot_t ch;
static bool timer_on; static uint32_t prochain_us; static int sens_hw; static int nb_lancer, nb_couper;
static int32_t x_m18; static bool m18_present, m18_lecture_ok;
static int impulsions; static uint32_t imin, imax;
static void f_sens(int s) { sens_hw = s; }
static void f_lancer(uint32_t us) { timer_on = true; prochain_us = us; nb_lancer++; }
static void f_couper(void) { timer_on = false; nb_couper++; }
static int en_verrou, lecture_sous_verrou;
static void f_verr(void) { en_verrou++; }
static void f_deverr(void) { en_verrou--; }
static bool f_m18(bool *a) { if (en_verrou) lecture_sous_verrou++; if (!m18_lecture_ok) return false; *a = m18_present && ch.pos <= x_m18; return true; }
static const chariot_ops_t ops = { f_sens, f_lancer, f_couper, f_m18, f_verr, f_deverr };
static const chariot_cfg_t cfg = { 80, 920, 100, 200 };

static uint64_t t_us, t_pulse;
/* Avance le temps de `us` microsecondes en jouant les impulsions. */
static void avance_us(uint64_t us)
{
    uint64_t fin = t_us + us;
    while (timer_on && t_pulse + prochain_us <= fin) {
        t_pulse += prochain_us; t_us = t_pulse;
        uint32_t i = prochain_us; impulsions++;
        if (i < imin) imin = i;
        if (i > imax) imax = i;
        uint32_t n = chariot_pas_fait(&ch);
        if (n == 0) timer_on = false; else prochain_us = n;
    }
    if (!timer_on) t_pulse = fin;
    t_us = fin;
}
static void raz(void) { chariot_init(&ch, &cfg, &ops); timer_on = false; impulsions = 0; imin = 0xFFFFFFFF; imax = 0; nb_lancer = nb_couper = 0; t_us = 0; t_pulse = 0; m18_lecture_ok = true; m18_present = true; x_m18 = 0; }
static void homing_jusqu_au_bout(uint32_t max_ms)
{
    for (uint32_t ms = 0; ms < max_ms && chariot_homing_etat(&ch) != CH_H_OK && chariot_homing_etat(&ch) != CH_H_ECHEC; ms += CHARIOT_HOMING_PERIODE_MS) {
        avance_us(CHARIOT_HOMING_PERIODE_MS * 1000ull);
        chariot_homing_pas(&ch, (uint32_t)(t_us / 1000));
    }
}

int main(void)
{
    /* 1. deplacement : arrive a la cible, bon nombre de pas, sens, profil trapeze */
    raz();
    CHECK(chariot_deplacer_mm(&ch, 150));
    CHECK(sens_hw == 1 && timer_on && !chariot_arrive(&ch));          /* faux juste apres l'ordre */
    avance_us(20ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 150 * 80 && impulsions == 150 * 80 && chariot_position_mm(&ch) == 150);
    CHECK(imin >= 1000000u / (100 * 80) - 1);                         /* jamais plus vite que 100 mm/s */
    CHECK(imax > 4000);                                               /* depart lent (rampe) */
    /* duree : 150 mm a 100 mm/s + rampes (0,5 s chacune) : de l'ordre de 2 s, bien moins que le delai de 15 s du tri */
    /* 2. retour vers l'origine */
    CHECK(chariot_deplacer_mm(&ch, 0) && sens_hw == -1);
    avance_us(20ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 0);
    /* 3. meme position : rien a faire, arrive tout de suite, pas de minuterie */
    int l0 = nb_lancer;
    CHECK(chariot_deplacer_mm(&ch, 0) && chariot_arrive(&ch) && nb_lancer == l0);
    /* 4. cible bornee a la course, cible negative a 0 */
    CHECK(chariot_deplacer_mm(&ch, 5000)); avance_us(60ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 920 * 80);
    CHECK(chariot_deplacer_mm(&ch, -50)); avance_us(60ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 0);
    /* 5. trajet court (triangle) : jamais d'intervalle plus court que la vitesse atteignable, arrive */
    raz(); CHECK(chariot_deplacer_mm(&ch, 2)); avance_us(5ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 160 && imin > 1000000u / (100 * 80));
    /* 6. arret en cours de route : plus d'impulsion, jamais arrive, position = pas deja emis */
    raz(); CHECK(chariot_deplacer_mm(&ch, 400)); avance_us(500000);
    int32_t p = ch.pos; CHECK(p > 0 && p < 400 * 80);
    chariot_arreter(&ch);
    CHECK(!timer_on && !chariot_arrive(&ch) && nb_couper >= 1);
    avance_us(2ull * 1000000); CHECK(ch.pos == p);
    /* 7. nouveau mouvement apres un arret : repart de la position reelle */
    CHECK(chariot_deplacer_mm(&ch, 10)); avance_us(10ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 800);
    /* 8. config invalide : refuse */
    chariot_cfg_t mauvaise = cfg; mauvaise.acc_mm_s2 = 0; chariot_t c2; chariot_init(&c2, &mauvaise, &ops);
    CHECK(!chariot_deplacer_mm(&c2, 10));

    /* 9. homing normal : capteur a 500 mm de la position de depart (position inconnue : on part de 500 mm) */
    raz(); ch.pos = 500 * 80; x_m18 = 20 * 80 - 400;                  /* le capteur s'active a 20 mm - 5 mm = 15 mm */
    CHECK(chariot_homing_lancer(&ch, 0));
    CHECK(chariot_homing_etat(&ch) == CH_H_APPROCHE_RAPIDE && sens_hw == -1);
    CHECK(!chariot_deplacer_mm(&ch, 100));                            /* refuse pendant le homing */
    homing_jusqu_au_bout(60000);
    CHECK(chariot_homing_etat(&ch) == CH_H_OK && ch.pos == 0 && !timer_on);
    chariot_homing_acquitter(&ch); CHECK(chariot_homing_etat(&ch) == CH_H_AUCUN);
    CHECK(chariot_deplacer_mm(&ch, 150));                             /* le chariot est reference : mouvement permis */

    /* 10. homing depuis le capteur (deja actif au depart) */
    raz(); ch.pos = 0; x_m18 = 100;
    CHECK(chariot_homing_lancer(&ch, 0) && chariot_homing_etat(&ch) == CH_H_DEGAGE && sens_hw == 1);
    homing_jusqu_au_bout(60000);
    CHECK(chariot_homing_etat(&ch) == CH_H_OK && ch.pos == 0);

    /* 11. aucun capteur : echec apres course + marge, moteur arrete */
    raz(); m18_present = false; ch.pos = 300 * 80;
    CHECK(chariot_homing_lancer(&ch, 0)); homing_jusqu_au_bout(120000);
    CHECK(chariot_homing_etat(&ch) == CH_H_ECHEC && !timer_on);
    CHECK(impulsions <= (920 + CHARIOT_HOMING_MARGE_MM) * 80 + 2);    /* jamais plus que course + marge */

    /* 12. lecture du M18 impossible : echec apres CHARIOT_HOMING_ERREURS_MAX lectures ratees */
    raz(); m18_lecture_ok = false;
    CHECK(!chariot_homing_lancer(&ch, 0) && chariot_homing_etat(&ch) == CH_H_ECHEC && !timer_on);
    raz(); m18_present = false; CHECK(chariot_homing_lancer(&ch, 0));
    avance_us(100000); m18_lecture_ok = false;
    for (int i = 0; i < CHARIOT_HOMING_ERREURS_MAX; i++) { avance_us(5000); chariot_homing_pas(&ch, (uint32_t)(t_us / 1000)); }
    CHECK(chariot_homing_etat(&ch) == CH_H_ECHEC && !timer_on);

    /* 13. arret (urgence) pendant le homing : echec, plus d'impulsion */
    raz(); m18_present = false; CHECK(chariot_homing_lancer(&ch, 0)); avance_us(300000);
    chariot_arreter(&ch);
    CHECK(chariot_homing_etat(&ch) == CH_H_ECHEC && !timer_on);

    /* 14. delai total depasse */
    raz(); m18_present = false; CHECK(chariot_homing_lancer(&ch, 0));
    avance_us(1000000); chariot_homing_pas(&ch, CHARIOT_HOMING_DELAI_MS + 1);
    CHECK(chariot_homing_etat(&ch) == CH_H_ECHEC && !timer_on);

    /* 15. banc : origine manuelle et vitesse reduite */
    raz(); CHECK(chariot_deplacer_mm(&ch, 100)); avance_us(10ull * 1000000); CHECK(ch.pos == 8000);
    CHECK(chariot_definir_origine(&ch) && ch.pos == 0 && !chariot_arrive(&ch));
    chariot_regler_vitesse(&ch, 20); CHECK(chariot_vitesse_mm_s(&ch) == 20);
    chariot_regler_vitesse(&ch, 5000); CHECK(chariot_vitesse_mm_s(&ch) == 100);          /* bornee a la config */
    chariot_regler_vitesse(&ch, 0); CHECK(chariot_vitesse_mm_s(&ch) == 1);
    chariot_regler_vitesse(&ch, 20); imin = 0xFFFFFFFF; impulsions = 0;
    CHECK(chariot_deplacer_mm(&ch, 40)); avance_us(10ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 3200 && imin >= 1000000u / (20 * 80) - 1);     /* jamais plus vite que 20 mm/s */
    CHECK(chariot_deplacer_mm(&ch, 200)); CHECK(!chariot_definir_origine(&ch));           /* refuse pendant un mouvement */
    chariot_arreter(&ch);
    raz(); ch.pos = 300 * 80; CHECK(chariot_homing_lancer(&ch, 0)); CHECK(!chariot_definir_origine(&ch));   /* refuse pendant le homing */

    /* 16. jamais de lecture I2C (M18) dans la section critique, et verrou toujours rendu (plantage du 26/11 : watchdog) */
    CHECK(lecture_sous_verrou == 0 && en_verrou == 0);

    /* 17. essai de maintenance (TEST_ACTUATOR, 26/11) : deplacement relatif, vitesse propre au mouvement */
    raz(); chariot_regler_vitesse(&ch, 20);                                                  /* vitesse reduite du banc : l'essai n'y touche pas */
    CHECK(chariot_deplacer_relatif_mm(&ch, 100, 25, false));
    imin = 0xFFFFFFFF; avance_us(10ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == 8000 && sens_hw == 1);
    CHECK(imin >= 1000000u / (25 * 80) - 1 && imin <= 1000000u / (25 * 80) + 1);              /* 25 mm/s, ni plus ni moins */
    CHECK(chariot_vitesse_mm_s(&ch) == 20);                                                  /* rien a restaurer */
    /* duree reelle de 100 mm a 25 mm/s : 4 s + rampe (125 ms) ; essai_chariot_duree_min_ms(100) = 4225 ms (test_essai.c) la couvre */
    raz(); CHECK(chariot_deplacer_relatif_mm(&ch, 100, 25, false));
    { uint64_t t = 0; while (!chariot_arrive(&ch) && t < 10000000ull) { avance_us(1000); t += 1000; } CHECK(t >= 4050000ull && t <= 4200000ull); }
    /* position inconnue (non borne) : aucune butee logicielle, la position peut devenir negative ; borne : refuse sans bouger */
    raz(); CHECK(!chariot_deplacer_relatif_mm(&ch, -25, 25, true) && !timer_on && nb_lancer == 0 && ch.pos == 0);
    CHECK(chariot_deplacer_relatif_mm(&ch, -25, 25, false)); avance_us(5ull * 1000000);
    CHECK(chariot_arrive(&ch) && ch.pos == -2000 && sens_hw == -1);
    /* borne : la cible doit rester dans [0, course] (inclus) */
    raz(); ch.pos = 900 * 80;
    CHECK(!chariot_deplacer_relatif_mm(&ch, 100, 25, true) && !timer_on);                    /* 1000 mm > 920 */
    CHECK(!chariot_deplacer_relatif_mm(&ch, -901, 25, true) && !timer_on);                   /* -1 mm */
    CHECK(chariot_deplacer_relatif_mm(&ch, 20, 25, true)); avance_us(5ull * 1000000); CHECK(chariot_arrive(&ch) && ch.pos == 920 * 80);
    CHECK(chariot_deplacer_relatif_mm(&ch, -920, 100, true)); avance_us(20ull * 1000000); CHECK(chariot_arrive(&ch) && ch.pos == 0);
    /* vitesse bornee a la config (100 mm/s) */
    raz(); imin = 0xFFFFFFFF; CHECK(chariot_deplacer_relatif_mm(&ch, 200, 5000, false)); avance_us(10ull * 1000000);
    CHECK(chariot_arrive(&ch) && imin >= 1000000u / (100 * 80) - 1);
    /* refus sans effet : delta nul, vitesse nulle, |delta| > course, mouvement en cours, homing en cours */
    raz(); CHECK(!chariot_deplacer_relatif_mm(&ch, 0, 25, false) && !chariot_deplacer_relatif_mm(&ch, 10, 0, false) && !chariot_deplacer_relatif_mm(&ch, 921, 25, false) && !chariot_deplacer_relatif_mm(&ch, -921, 25, false));
    CHECK(!timer_on && nb_lancer == 0);
    raz(); CHECK(chariot_deplacer_mm(&ch, 300)); avance_us(100000); { int32_t p = ch.pos; CHECK(!chariot_deplacer_relatif_mm(&ch, 10, 25, false) && timer_on && ch.total == 300 * 80 && ch.pos == p); }
    chariot_arreter(&ch);
    raz(); m18_present = false; CHECK(chariot_homing_lancer(&ch, 0)); { int n = nb_lancer; CHECK(!chariot_deplacer_relatif_mm(&ch, 10, 25, false) && nb_lancer == n); }
    CHECK(lecture_sous_verrou == 0 && en_verrou == 0);

    printf("test_chariot : %d verifications, %d echec(s)\n", checks, fails);
    return fails ? 1 : 0;
}
