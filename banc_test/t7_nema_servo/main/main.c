/* T7 : Nema 23 (MKS SERVO57A) + servo MG996R ENSEMBLE (simule la sequence de la trappe).
 * A faire APRES T5 et T6 reussis, avec les valeurs etalonnees (polarite de EN, micro-pas, microsecondes du servo).
 *
 * BROCHAGE : voir banc_moteur.h. STEP = Port A G1 ; DIR = Port C G4 ; EN = Port C G5 ; servo = Port A G2.
 *   MKS : 5V (J3) <- 5 V logique, VIN <- 23,4 V ; servo 5 V <- module 5 V logique (pas le 5V_OUT) ; GND commun a TOUT.
 * SECURITE : moteur a vide hors chariot, servo sans charge. Surveiller le 5 V logique (oscilloscope si possible) : le servo et le MKS
 *   partagent ce rail ; un creux de tension peut redemarrer le StamPLC (la cause du dernier demarrage est affichee au debut).
 *
 * PHASE 1 (sequentielle, comme une depose) : servo OUVERT -> Nema avance un quart de tour -> servo FERME -> Nema revient.
 * PHASE 2 (simultanee, pire cas) : rampe du Nema pendant que le servo fait des allers-retours : interferences, chute du 5 V ? */
#include <stdio.h>
#define BANC_FREQ_LENTE_HZ    400
#define BANC_FREQ_MIN_HZ      500
#define BANC_FREQ_MAX_HZ      2000
#define BANC_ACC_MS           1500
#define BANC_PALIER_MS        1500
#define BANC_SERVO_US_FERME   1000   /* a reprendre de T6 apres etalonnage */
#define BANC_SERVO_US_OUVERT  1500
#include "banc_moteur.h"

static uint32_t g_servo_us = 1500;
static int g_sens = 1;

/* appele toutes les 10 ms pendant la rampe : fait bouger le servo (20 us / 10 ms) entre FERME et OUVERT */
static void tick_servo(uint32_t ms)
{
    (void)ms;
    uint32_t lo = BANC_SERVO_US_FERME < BANC_SERVO_US_OUVERT ? BANC_SERVO_US_FERME : BANC_SERVO_US_OUVERT;
    uint32_t hi = BANC_SERVO_US_FERME < BANC_SERVO_US_OUVERT ? BANC_SERVO_US_OUVERT : BANC_SERVO_US_FERME;
    if (g_sens > 0) { g_servo_us += 20; if (g_servo_us >= hi) { g_servo_us = hi; g_sens = -1; } }
    else            { g_servo_us -= 20; if (g_servo_us <= lo) { g_servo_us = lo; g_sens = 1; } }
    servo_us(g_servo_us);
}

void app_main(void)
{
    printf("\n=== T7 Nema 23 + MKS + servo MG996R ensemble ===\n");
    printf("BROCHAGE : STEP = Port A G%d ; DIR = Port C G%d ; EN = Port C G%d ; SERVO = Port A G%d ; 5 V logique et 23,4 V : modules du commerce ; GND commun.\n",
           PIN_STEP, PIN_DIR, PIN_EN, PIN_SERVO);
    banc_raison_reset();
    nema_init();
    servo_init(BANC_SERVO_US_FERME);
    g_servo_us = BANC_SERVO_US_FERME;
    banc_attendre_ms(2000);
    nema_en(true);
    banc_attendre_ms(500);

    uint32_t quart = BANC_PAS_PAR_TOUR / 4;
    printf("\n[PHASE 1] sequentielle\n");
    printf("  servo OUVERT\n");            servo_aller(BANC_SERVO_US_FERME, BANC_SERVO_US_OUVERT); banc_attendre_ms(1000);
    printf("  Nema avance (%lu pas a %d Hz)\n", (unsigned long)quart, BANC_FREQ_LENTE_HZ);
    nema_dir(true);  nema_pas(quart, BANC_FREQ_LENTE_HZ); banc_attendre_ms(1000);
    printf("  servo FERME\n");             servo_aller(BANC_SERVO_US_OUVERT, BANC_SERVO_US_FERME); banc_attendre_ms(1000);
    printf("  Nema revient\n");
    nema_dir(false); nema_pas(quart, BANC_FREQ_LENTE_HZ); banc_attendre_ms(1500);
    g_servo_us = BANC_SERVO_US_FERME;

    printf("\n[PHASE 2] simultanee : rampe %d -> %d Hz pendant que le servo oscille entre %d et %d us\n", BANC_FREQ_MIN_HZ, BANC_FREQ_MAX_HZ, BANC_SERVO_US_FERME, BANC_SERVO_US_OUVERT);
    nema_dir(true);
    uint32_t pas = nema_rampe(BANC_FREQ_MIN_HZ, BANC_FREQ_MAX_HZ, BANC_ACC_MS, BANC_PALIER_MS, tick_servo);
    printf("  aller : pas estimes %lu (%.2f tour)\n", (unsigned long)pas, (double)pas / BANC_PAS_PAR_TOUR);
    banc_attendre_ms(1000);
    nema_dir(false);
    nema_rampe(BANC_FREQ_MIN_HZ, BANC_FREQ_MAX_HZ, BANC_ACC_MS, BANC_PALIER_MS, tick_servo);
    servo_aller(g_servo_us, BANC_SERVO_US_FERME);
    nema_en(false);
    printf("\nTERMINE (sans redemarrage = alimentations suffisantes pour ce test). Relever : saccades du servo, decrochage du moteur, creux du 5 V, redemarrage.\n");
    for (;;) banc_attendre_ms(1000);
}
