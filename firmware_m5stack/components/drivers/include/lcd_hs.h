#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Ecran « HORS SERVICE » du StamPLC (affiche quand le CM5 est muet). Module sans materiel : la logique d'affichage et le dessin d'une ligne
 * de pixels, testables sur PC. L'acces a la dalle est dans main/lcd_esp.c. */

typedef struct {
    bool (*afficher)(void);     /* peint l'ecran « HORS SERVICE » et allume le retro-eclairage ; false : echec (reessaye au pas suivant) */
    bool (*eteindre)(void);     /* efface et coupe le retro-eclairage ; false : echec (reessaye au pas suivant) */
} lcd_hs_ops_t;

typedef struct {
    const lcd_hs_ops_t *ops;
    bool pret;                  /* l'etat reellement affiche est connu */
    bool affiche;               /* etat reellement affiche */
    uint32_t echecs;
    uint32_t pause;             /* pas a sauter avant de reessayer apres un echec (evite de marteler un bus I2C en defaut) */
} lcd_hs_t;

#define LCD_HS_PAUSE_PAS 50     /* [PROPOSITION] 50 pas de 100 ms = 5 s entre deux essais apres un echec */

void lcd_hs_init(lcd_hs_t *l, const lcd_hs_ops_t *ops);
/* Appelee a chaque pas de la logique (100 ms) avec l'etat voulu : n'agit qu'au changement, reessaie apres un echec. Rend l'etat affiche. */
bool lcd_hs_pas(lcd_hs_t *l, bool hors_service);

/* Dessin : remplit la ligne y (0 .. LCD_HAUTEUR-1) de LCD_LARGEUR pixels RGB565 (poids fort d'abord dans la valeur, pas d'echange d'octets). */
void lcd_hs_ligne(uint16_t *px, int y);
/* Texte centre affiche. */
const char *lcd_hs_texte(void);
