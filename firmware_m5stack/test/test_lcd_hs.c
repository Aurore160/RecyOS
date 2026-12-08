#include <stdio.h>
#include <string.h>
#include "lcd_hs.h"
#include "config_lcd.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

static int n_aff, n_etei; static bool echec_aff, echec_etei;
static bool f_aff(void)  { n_aff++;  return !echec_aff; }
static bool f_etei(void) { n_etei++; return !echec_etei; }
static const lcd_hs_ops_t OPS = { f_aff, f_etei };

int main(void)
{
    lcd_hs_t l; lcd_hs_init(&l, &OPS);
    /* au demarrage l'ecran est inconnu : « pas hors service » doit l'eteindre une fois */
    CHECK(!lcd_hs_pas(&l, false) && n_etei == 1 && n_aff == 0);
    for (int i = 0; i < 50; i++) lcd_hs_pas(&l, false);
    CHECK(n_etei == 1);                                         /* aucune action tant que rien ne change */
    CHECK(lcd_hs_pas(&l, true) && n_aff == 1);
    for (int i = 0; i < 50; i++) lcd_hs_pas(&l, true);
    CHECK(n_aff == 1);
    CHECK(!lcd_hs_pas(&l, false) && n_etei == 2);
    /* echec : reessaye toutes les LCD_HS_PAUSE_PAS pas, l'etat affiche reste l'ancien */
    echec_aff = true;
    CHECK(!lcd_hs_pas(&l, true) && n_aff == 2 && l.echecs == 1);
    for (int i = 0; i < LCD_HS_PAUSE_PAS; i++) lcd_hs_pas(&l, true);
    CHECK(n_aff == 2);                                          /* pause respectee */
    CHECK(!lcd_hs_pas(&l, true) && n_aff == 3 && l.echecs == 2);
    echec_aff = false;
    for (int i = 0; i < LCD_HS_PAUSE_PAS; i++) lcd_hs_pas(&l, true);
    CHECK(lcd_hs_pas(&l, true) && n_aff == 4 && l.echecs == 2);
    /* retour a la normale refuse puis accepte */
    echec_etei = true;
    CHECK(lcd_hs_pas(&l, false) && l.affiche);
    echec_etei = false;
    for (int i = 0; i < LCD_HS_PAUSE_PAS; i++) lcd_hs_pas(&l, false);
    CHECK(!lcd_hs_pas(&l, false));
    /* ops absentes : aucun plantage */
    lcd_hs_t v; lcd_hs_init(&v, NULL); CHECK(!lcd_hs_pas(&v, true));
    lcd_hs_ops_t sans = {0, 0}; lcd_hs_init(&v, &sans); CHECK(!lcd_hs_pas(&v, true) && !lcd_hs_pas(&v, false));

    /* dessin : bornes, couleurs, centrage */
    static uint16_t px[LCD_LARGEUR + 4]; int rouges_total = 0, lignes_texte = 0, xmin = LCD_LARGEUR, xmax = -1, ymin = LCD_HAUTEUR, ymax = -1;
    for (int y = 0; y < LCD_HAUTEUR; y++) {
        memset(px, 0xAA, sizeof px);
        lcd_hs_ligne(px, y);
        CHECK(px[LCD_LARGEUR] == 0xAAAA && px[LCD_LARGEUR + 3] == 0xAAAA);   /* rien ecrit hors de la ligne */
        int r = 0;
        for (int x = 0; x < LCD_LARGEUR; x++) {
            CHECK(px[x] == LCD_COULEUR_FOND || px[x] == LCD_COULEUR_TEXTE);
            if (px[x] == LCD_COULEUR_TEXTE) { r++; if (x < xmin) xmin = x; if (x > xmax) xmax = x; }
        }
        if (r) { lignes_texte++; if (y < ymin) ymin = y; if (y > ymax) ymax = y; }
        rouges_total += r;
    }
    CHECK(rouges_total > 0);
    CHECK(lignes_texte == 7 * LCD_ECHELLE_TEXTE);                 /* 21 lignes */
    CHECK(xmin >= 0 && xmax < LCD_LARGEUR);
    CHECK(xmin - 0 >= 10 && (LCD_LARGEUR - 1 - xmax) >= 10);      /* texte entier dans l'ecran, marges */
    CHECK(((xmin) - (LCD_LARGEUR - 1 - xmax)) >= -LCD_ECHELLE_TEXTE * 2 && ((xmin) - (LCD_LARGEUR - 1 - xmax)) <= LCD_ECHELLE_TEXTE * 2);   /* centre a l'echelle pres */
    CHECK(((ymin) - (LCD_HAUTEUR - 1 - ymax)) >= -LCD_ECHELLE_TEXTE && ((ymin) - (LCD_HAUTEUR - 1 - ymax)) <= LCD_ECHELLE_TEXTE);
    CHECK(strcmp(lcd_hs_texte(), "HORS SERVICE") == 0);
    lcd_hs_ligne(NULL, 0);                                        /* pas de plantage */
    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
