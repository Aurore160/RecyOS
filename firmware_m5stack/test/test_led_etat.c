#include <stddef.h>
#include <stdio.h>
#include "led_etat.h"
#include "config_led.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    led_etat_t e; led_etat_init(&e);
    const uint32_t id = (uint32_t)LED_ID_VALIDE;
    CHECK(e.demande_rgb == 0 && !e.appliquee_connue);

    /* validation */
    CHECK(led_etat_demander(&e, id, 0, 255, 0) && e.demande_rgb == 0x00FF00u);
    CHECK(led_etat_demander(&e, id, 255, 128, 1) && e.demande_rgb == 0xFF8001u);
    CHECK(!led_etat_demander(&e, id + 1, 1, 2, 3) && e.demande_rgb == 0xFF8001u);        /* mauvais identifiant : refuse, etat intact */
    CHECK(!led_etat_demander(&e, id, 256, 0, 0) && !led_etat_demander(&e, id, 0, 256, 0) && !led_etat_demander(&e, id, 0, 0, 256));
    CHECK(!led_etat_demander(&e, id, 0xFFFFFFFFu, 0, 0) && e.demande_rgb == 0xFF8001u);
    CHECK(!led_etat_demander(NULL, id, 0, 0, 0));
    CHECK(led_etat_demander(&e, id, 0, 0, 0) && e.demande_rgb == 0);

    /* canaux tout-ou-rien */
    CHECK(led_etat_canaux(0x000000) == 0 && led_etat_canaux(0xFF0000) == 4 && led_etat_canaux(0x00FF00) == 2 && led_etat_canaux(0x0000FF) == 1);
    CHECK(led_etat_canaux(0xFF8000) == 6 && led_etat_canaux(0x7F7F7F) == 0 && led_etat_canaux(0x808080) == 7 && led_etat_canaux(0xFFFFFF) == 7);

    /* priorites : urgence > CM5 muet > demande */
    led_etat_demander(&e, id, 0, 255, 0);
    CHECK(led_etat_couleur(&e, false, false) == 0x00FF00u);
    CHECK(led_etat_couleur(&e, false, true) == LED_HORS_SERVICE_RGB);
    CHECK(led_etat_couleur(&e, true, false) == LED_URGENCE_RGB);
    CHECK(led_etat_couleur(&e, true, true) == LED_URGENCE_RGB);

    /* ecriture : premiere fois, puis seulement sur changement, et re-essai apres un echec */
    uint8_t c = 99;
    CHECK(led_etat_a_ecrire(&e, false, false, &c) && c == 2);          /* jamais ecrit : a ecrire */
    led_etat_ecrit(&e, c, false);
    CHECK(led_etat_a_ecrire(&e, false, false, &c) && c == 2);          /* echec : on re-essaie */
    led_etat_ecrit(&e, c, true);
    CHECK(!led_etat_a_ecrire(&e, false, false, &c) && c == 2);         /* rien a faire */
    CHECK(led_etat_a_ecrire(&e, true, false, &c) && c == 4);           /* urgence : rouge */
    led_etat_ecrit(&e, c, true);
    CHECK(!led_etat_a_ecrire(&e, true, false, &c));
    led_etat_demander(&e, id, 0, 255, 0);                               /* nouvelle demande pendant l'urgence : sans effet visible */
    CHECK(!led_etat_a_ecrire(&e, true, false, &c));
    CHECK(led_etat_a_ecrire(&e, false, false, &c) && c == 2);          /* fin d'urgence : la demande du CM5 revient */
    led_etat_ecrit(&e, c, true);
    led_etat_demander(&e, id, 0, 0, 0);                                 /* meme canaux qu'avant ? non : eteint */
    CHECK(led_etat_a_ecrire(&e, false, false, &c) && c == 0);
    led_etat_ecrit(&e, c, true);
    led_etat_demander(&e, id, 10, 20, 30);                              /* couleur differente mais memes canaux (tous eteints) : pas d'ecriture */
    CHECK(!led_etat_a_ecrire(&e, false, false, &c));

    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
