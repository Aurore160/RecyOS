/* T6 : servo MG996R SEUL (trappe), sans le moteur.
 *
 * BROCHAGE : signal = Port A G2 (3,3 V) ; rouge (5 V) <- module 5 V logique (XL4016), PAS le 5V_OUT du StamPLC (pointe ~2,5 A) ;
 *   marron/noir (GND) <- GND commun avec le StamPLC ; condensateur 470 a 1000 uF au plus pres du servo.
 * SECURITE : sans palonnier ni charge pour le premier essai. Limites de securite : BANC_SERVO_US_MIN..MAX (1000..2000 us par defaut) ;
 *   ne les elargir que si la fiche du MG996R et la butee mecanique le permettent.
 *
 * SEQUENCE : 1. position 1500 us (milieu) ; 2. etalonnage : 1000, 1250, 1500, 1750, 2000 us, 4 s chacune : MESURER L'ANGLE reel
 *   (rapporteur) pour relier microsecondes et degres ; 3. balayage lent aller-retour ; 4. positions "ferme" / "ouvert" de config_tri.h
 *   (0 et 90 degres) selon la correspondance supposee ci-dessous (a corriger apres l'etalonnage) ; 5. relachement (plus de signal).
 * Mettre BANC_SERVO_US_FERME / OUVERT apres etalonnage. */
#include <stdio.h>
#define BANC_SERVO_US_FERME   1000   /* [SUPPOSE] 0 degre  : a corriger apres l'etalonnage */
#define BANC_SERVO_US_OUVERT  1500   /* [SUPPOSE] 90 degres si le servo fait 500-2500 us pour 180 degres ; 2000 si 1000-2000 us pour 90 */
#include "banc_moteur.h"

void app_main(void)
{
    printf("\n=== T6 servo MG996R seul ===\n");
    printf("BROCHAGE : signal = Port A G%d (3,3 V) ; 5 V <- module 5 V logique (pas le 5V_OUT) ; GND commun ; condensateur 470-1000 uF.\n", PIN_SERVO);
    printf("LIMITES : %d a %d us. FERME = %d us, OUVERT = %d us (supposes).\n", BANC_SERVO_US_MIN, BANC_SERVO_US_MAX, BANC_SERVO_US_FERME, BANC_SERVO_US_OUVERT);
    banc_raison_reset();
    servo_init(1500);
    printf("[1] milieu 1500 us pendant 4 s.\n"); banc_attendre_ms(4000);

    printf("[2] ETALONNAGE : relever l'angle reel a chaque palier.\n");
    static const uint32_t paliers[] = { 1000, 1250, 1500, 1750, 2000 };
    uint32_t courant = 1500;
    for (unsigned i = 0; i < sizeof paliers / sizeof paliers[0]; i++) {
        servo_aller(courant, paliers[i]); courant = paliers[i];
        printf("    %lu us -> angle reel : ?   (4 s)\n", (unsigned long)paliers[i]);
        banc_attendre_ms(4000);
    }

    printf("[3] balayage lent %d <-> %d us (une fois).\n", BANC_SERVO_US_MIN, BANC_SERVO_US_MAX);
    servo_aller(courant, BANC_SERVO_US_MIN); servo_aller(BANC_SERVO_US_MIN, BANC_SERVO_US_MAX); servo_aller(BANC_SERVO_US_MAX, 1500); courant = 1500;
    banc_attendre_ms(1000);

    printf("[4] FERME (%d us) puis OUVERT (%d us), 3 allers-retours.\n", BANC_SERVO_US_FERME, BANC_SERVO_US_OUVERT);
    for (int i = 0; i < 3; i++) {
        servo_aller(courant, BANC_SERVO_US_FERME);  courant = BANC_SERVO_US_FERME;  printf("    ferme\n");  banc_attendre_ms(1500);
        servo_aller(courant, BANC_SERVO_US_OUVERT); courant = BANC_SERVO_US_OUVERT; printf("    ouvert\n"); banc_attendre_ms(1500);
    }
    servo_aller(courant, 1500);
    printf("[5] relachement dans 3 s (plus de signal : le servo ne tient plus sa position).\n");
    banc_attendre_ms(3000); servo_relacher();
    printf("\nTERMINE. Relever : angle par palier, butees, bruit, echauffement, redemarrage du StamPLC pendant les mouvements (chute d'alimentation ?).\n");
    for (;;) banc_attendre_ms(1000);
}
