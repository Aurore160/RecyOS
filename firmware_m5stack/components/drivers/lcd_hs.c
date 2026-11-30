#include <stddef.h>
#include "lcd_hs.h"
#include "config_lcd.h"

#define TEXTE "HORS SERVICE"
#define LARGEUR_CAR 5
#define HAUTEUR_CAR 7
#define PAS_CAR (LARGEUR_CAR + 1)     /* une colonne vide entre deux caracteres */

/* Police 5 x 7 : colonnes de haut en bas (bit 0 = ligne du haut). Seuls les caracteres du texte sont definis ; tout autre : espace. */
static const uint8_t *glyphe(char c)
{
    static const uint8_t H[5] = {0x7F, 0x08, 0x08, 0x08, 0x7F};
    static const uint8_t O[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E};
    static const uint8_t R[5] = {0x7F, 0x09, 0x19, 0x29, 0x46};
    static const uint8_t S[5] = {0x46, 0x49, 0x49, 0x49, 0x31};
    static const uint8_t E[5] = {0x7F, 0x49, 0x49, 0x49, 0x41};
    static const uint8_t V[5] = {0x1F, 0x20, 0x40, 0x20, 0x1F};
    static const uint8_t I[5] = {0x00, 0x41, 0x7F, 0x41, 0x00};
    static const uint8_t C[5] = {0x3E, 0x41, 0x41, 0x41, 0x22};
    static const uint8_t VIDE[5] = {0, 0, 0, 0, 0};
    switch (c) {
    case 'H': return H; case 'O': return O; case 'R': return R; case 'S': return S;
    case 'E': return E; case 'V': return V; case 'I': return I; case 'C': return C;
    default:  return VIDE;
    }
}

const char *lcd_hs_texte(void) { return TEXTE; }

void lcd_hs_ligne(uint16_t *px, int y)
{
    if (!px) return;
    for (int x = 0; x < LCD_LARGEUR; x++) px[x] = LCD_COULEUR_FOND;
    const int n = (int)(sizeof(TEXTE) - 1);
    const int larg = (n * PAS_CAR - 1) * LCD_ECHELLE_TEXTE;
    const int haut = HAUTEUR_CAR * LCD_ECHELLE_TEXTE;
    const int x0 = (LCD_LARGEUR - larg) / 2;
    const int y0 = (LCD_HAUTEUR - haut) / 2;
    if (y < y0 || y >= y0 + haut) return;
    const int ligne = (y - y0) / LCD_ECHELLE_TEXTE;
    for (int i = 0; i < n; i++) {
        const uint8_t *g = glyphe(TEXTE[i]);
        for (int col = 0; col < LARGEUR_CAR; col++) {
            if (!((g[col] >> ligne) & 1u)) continue;
            const int xs = x0 + (i * PAS_CAR + col) * LCD_ECHELLE_TEXTE;
            for (int k = 0; k < LCD_ECHELLE_TEXTE; k++) px[xs + k] = LCD_COULEUR_TEXTE;
        }
    }
}

void lcd_hs_init(lcd_hs_t *l, const lcd_hs_ops_t *ops)
{
    l->ops = ops; l->pret = false; l->affiche = false; l->echecs = 0; l->pause = 0;
}

bool lcd_hs_pas(lcd_hs_t *l, bool hors_service)
{
    if (!l->ops) return l->affiche;
    if (l->pret && l->affiche == hors_service) { l->pause = 0; return l->affiche; }
    if (l->pause) { l->pause--; return l->affiche; }
    bool (*op)(void) = hors_service ? l->ops->afficher : l->ops->eteindre;
    if (!op) return l->affiche;
    if (op()) { l->pret = true; l->affiche = hors_service; }
    else { l->echecs++; l->pause = LCD_HS_PAUSE_PAS; }
    return l->affiche;
}
