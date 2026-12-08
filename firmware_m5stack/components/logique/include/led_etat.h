#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Couleur de la LED RGB du StamPLC : demande du CM5 (SET_LED), priorites du firmware, conversion en trois canaux tout-ou-rien.
 * Module sans materiel : testable sur PC (test/test_led_etat.c). Appele depuis la tache logique seulement (pas de verrou). */
typedef struct {
    uint32_t demande_rgb;      /* 0xRRGGBB demande par le CM5 ; 0 (eteinte) tant qu'aucun SET_LED */
    bool appliquee_connue;     /* un niveau a deja ete ecrit avec succes */
    uint8_t appliquee;         /* bit 2 rouge, bit 1 vert, bit 0 bleu, tels qu'ecrits */
} led_etat_t;

void led_etat_init(led_etat_t *e);
/* Valide un SET_LED : led_id = LED_ID_VALIDE et chaque composant 0 a 255. false : a refuser (INVALID), l'etat n'est pas touche. */
bool led_etat_demander(led_etat_t *e, uint32_t led_id, uint32_t rouge, uint32_t vert, uint32_t bleu);
/* Couleur reellement voulue : urgence (rouge) > CM5 muet (magenta) > demande du CM5. */
uint32_t led_etat_couleur(const led_etat_t *e, bool urgence, bool hors_service);
/* Canaux tout-ou-rien d'une couleur : bit 2 rouge, bit 1 vert, bit 0 bleu. */
uint8_t led_etat_canaux(uint32_t rgb);
/* A appeler a chaque pas : rend true si le niveau doit etre (re)ecrit (changement ou ecriture precedente echouee) ; l'appelant confirme avec led_etat_ecrit(). */
bool led_etat_a_ecrire(const led_etat_t *e, bool urgence, bool hors_service, uint8_t *canaux);
void led_etat_ecrit(led_etat_t *e, uint8_t canaux, bool succes);
