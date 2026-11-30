/* T5 : Nema 23 + MKS SERVO57A SEULS (pas de servo).
 *
 * BROCHAGE : STEP = Port A G1 ; DIR = Port C G4 ; EN = Port C G5 (sorties push-pull 3,3 V, 1 kohm serie proposes) vers STP, DIR, EN du MKS ;
 *   MKS : broche "5V" de J3 <- 5 V logique (module XL4016, pas le 5V_OUT du StamPLC) + GND ; VIN <- module 23,4 V (mesure a vide d'abord) ;
 *   GND commun StamPLC / MKS / alimentations ; moteur Nema 23 sur les bornes du MKS.
 *
 * SECURITE : moteur A VIDE, sur table, arbre libre, PAS accroche au chariot ; modules 5 V et 23,4 V mesures avant ; une main pres de la coupure.
 *
 * SEQUENCE (une fois, puis attente ; bouton RESET du StamPLC pour recommencer) :
 *   0. EN desactive : l'arbre doit tourner librement a la main.
 *   1. EN active  : l'arbre doit se bloquer (couple de maintien). Sinon : polarite de EN inversee -> BANC_EN_ACTIF a changer (point MK2).
 *   2. un quart de tour lent, puis retour : on compte les tours reels (MK1 : un pas par impulsion a 3,3 V ?).
 *   3. rampe de frequence (LEDC) aller puis retour : verifier l'absence de decrochage / bruit ; pas comptes seulement estimes.
 * Reglages ci-dessous (MStep du MKS a relever dans son menu OLED). */
#include <stdio.h>
#define BANC_FREQ_LENTE_HZ   400                          /* test 2 : pas exacts */
#define BANC_FREQ_MIN_HZ     500                          /* test 3 : depart de rampe (LEDC 8 bits : >= 305 Hz) */
#define BANC_FREQ_MAX_HZ     2000                         /* test 3 : monter ensuite vers 4000, 8000 (besoin reel a 100 mm/s : ~8 kHz) */
#define BANC_ACC_MS          1500
#define BANC_PALIER_MS       1500
#include "banc_moteur.h"

#if BANC_FREQ_MAX_HZ > BANC_STEP_MAX_HZ
#error "BANC_FREQ_MAX_HZ depasse la limite de config_nema.h (20 kHz)"
#endif

void app_main(void)
{
    printf("\n=== T5 Nema 23 + MKS SERVO57A seuls ===\n");
    printf("BROCHAGE : STEP = Port A G%d ; DIR = Port C G%d ; EN = Port C G%d (3,3 V push-pull) -> STP, DIR, EN du MKS ;\n"
           "           MKS 5V (J3) <- 5 V logique XL4016 ; VIN <- 23,4 V ; GND commun.\n", PIN_STEP, PIN_DIR, PIN_EN);
    printf("REGLAGES : EN actif a %d, micro-pas %d (=> %d pas/tour), quart de tour = %d pas.\n", BANC_EN_ACTIF, BANC_MICROPAS, BANC_PAS_PAR_TOUR, BANC_PAS_PAR_TOUR / 4);
    banc_raison_reset();
    nema_init();

    printf("\n[0] EN DESACTIVE pendant 5 s : tourner l'arbre a la main, il doit etre LIBRE.\n");
    nema_en(false); banc_attendre_ms(5000);

    printf("[1] EN ACTIVE pendant 5 s : l'arbre doit etre BLOQUE. S'il reste libre : mettre BANC_EN_ACTIF a %d et recompiler.\n", !BANC_EN_ACTIF);
    nema_en(true); banc_attendre_ms(5000);

    uint32_t quart = BANC_PAS_PAR_TOUR / 4;
    printf("[2] %lu pas a %d Hz, sens A (DIR=1) : attendu 90 degres. Marquer l'arbre avant.\n", (unsigned long)quart, BANC_FREQ_LENTE_HZ);
    int64_t t0 = esp_timer_get_time();
    nema_dir(true);  nema_pas(quart, BANC_FREQ_LENTE_HZ);
    printf("    fait en %lld ms. Angle reel mesure : ? (si autre que 90, le micro-pas reel n'est pas %d)\n", (long long)((esp_timer_get_time() - t0) / 1000), BANC_MICROPAS);
    banc_attendre_ms(1500);
    printf("    retour sens B (DIR=0), meme nombre de pas : la marque doit revenir a l'origine.\n");
    nema_dir(false); nema_pas(quart, BANC_FREQ_LENTE_HZ);
    banc_attendre_ms(1500);

    printf("[3] rampe %d -> %d Hz en %d ms, palier %d ms, puis descente : sens A.\n", BANC_FREQ_MIN_HZ, BANC_FREQ_MAX_HZ, BANC_ACC_MS, BANC_PALIER_MS);
    nema_dir(true);
    uint32_t pas = nema_rampe(BANC_FREQ_MIN_HZ, BANC_FREQ_MAX_HZ, BANC_ACC_MS, BANC_PALIER_MS, NULL);
    printf("    pas ESTIMES : %lu (= %.2f tour). Ecouter : bruit, vibration, decrochage ?\n", (unsigned long)pas, (double)pas / BANC_PAS_PAR_TOUR);
    banc_attendre_ms(1500);
    printf("    retour sens B, meme rampe.\n");
    nema_dir(false);
    nema_rampe(BANC_FREQ_MIN_HZ, BANC_FREQ_MAX_HZ, BANC_ACC_MS, BANC_PALIER_MS, NULL);

    nema_en(false);
    printf("\nTERMINE : EN desactive. Relever : sens de rotation de DIR=1, tours reels, polarite de EN, decrochage a quelle frequence.\n");
    for (;;) banc_attendre_ms(1000);
}
