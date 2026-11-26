/* T4 : etat des broches au demarrage et impulsion de reset du CM5 sur G41.
 * Le montage prevu (v0.33) : G41 -> 1 kohm -> base d'un NPN (10 kohm base-0 V), collecteur ouvert vers PMIC_ENABLE du CM5.
 * Donc l'impulsion de reset = G41 A 1 pendant BANC_RESET_MS (le NPN conduit et tire PMIC_ENABLE a 0) ; au repos G41 est en entree.
 * PAR DEFAUT L'IMPULSION EST DESARMEE : mettre BANC_RESET_ARME a 1 pour reinitialiser vraiment le CM5.
 *
 * BROCHAGE (cablage v0.33, ligne L4 ; les valeurs 1 kohm et 10 kohm sont des PROPOSITIONS non encore validees) :
 *   G41 (GPIO.EXT 16) -> 1 kohm -> base du NPN ; base -> 10 kohm -> GND ; emetteur -> GND ;
 *   collecteur -> PMIC_ENABLE du CM5 (J2 broche 12 de la CM5IO) ; GND commun StamPLC / CM5IO.
 *   Pour le seul releve de l'etat des broches (sans impulsion) : RIEN a brancher. */
#include <stdio.h>
#include "banc_commun.h"

#define BANC_RESET_ARME      0       /* 0 = on n'envoie rien ; 1 = une impulsion apres le compte a rebours */
#define BANC_RESET_MS        500     /* durée supposée (spec CM5 v0.6) : a faire varier au banc (100, 500, 1000) */
#define BANC_RESET_NIVEAU    1       /* niveau actif sur G41 (1 avec le NPN prevu) */
#define PIN_RESET            41

void app_main(void)
{
    printf("\n=== T4 reset du CM5 (G%d) ===\n", PIN_RESET);
    printf("BROCHAGE : G41 (GPIO.EXT 16) -> 1 kohm -> base NPN (10 kohm base-GND), emetteur GND, collecteur -> PMIC_ENABLE du CM5 (J2 broche 12 CM5IO) ;\n"
           "           GND commun. Sans impulsion armee, rien a brancher.\n");
    printf("Etat des broches au demarrage (carte seule) :\n");
    banc_etat_broche(9,  "G9  (UART CM5)");
    banc_etat_broche(11, "G11 (UART CM5)");
    banc_etat_broche(40, "G40 (TX des JSN)");
    banc_etat_broche(41, "G41 (reset CM5)");

    if (!BANC_RESET_ARME) {
        printf("\nImpulsion DESARMEE (BANC_RESET_ARME = 0). Pour tester : mettre 1, recompiler, brancher G41 sur le NPN du CM5.\n");
        for (;;) banc_attendre_ms(1000);
    }
    printf("\nImpulsion ARMEE : G%d passera a %d pendant %d ms. Le CM5 sera REINITIALISE. Debranchez le CM5 pour annuler.\n", PIN_RESET, BANC_RESET_NIVEAU, BANC_RESET_MS);
    for (int s = 15; s > 0; s--) { printf("  reset dans %d s...\n", s); banc_attendre_ms(1000); }

    gpio_config_t c = { .pin_bit_mask = 1ULL << PIN_RESET, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&c);
    gpio_set_level(PIN_RESET, BANC_RESET_NIVEAU);
    int64_t t0 = esp_timer_get_time();
    banc_attendre_ms(BANC_RESET_MS);
    gpio_set_level(PIN_RESET, !BANC_RESET_NIVEAU);
    int64_t t1 = esp_timer_get_time();
    gpio_config_t in = { .pin_bit_mask = 1ULL << PIN_RESET, .mode = GPIO_MODE_INPUT };   /* retour en haute impedance */
    gpio_config(&in);
    printf("Impulsion envoyee (%lld ms). Chronometrer : delai avant que le CM5 s'eteigne puis delai de demarrage complet (heartbeat de RecyOS compris).\n",
           (long long)((t1 - t0) / 1000));
    for (;;) banc_attendre_ms(1000);
}
