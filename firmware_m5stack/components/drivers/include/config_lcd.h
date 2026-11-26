#pragma once
/*
 * LCD du StamPLC K141 : ST7789V2, 135 x 240 pixels, SPI. Broches [VERIFIE spec StamPLC / cablage v0.33] : MOSI G8, SCK G7, DC G6, CS G12.
 * RST = G3 : c'est le MEME fil que le reset des puces I2C. Le pilote LCD ne le commande JAMAIS (reset_gpio_num = -1) : une impulsion
 * sur G3 remettrait aussi a zero l'AW9523B (relais) et le PI4IOE5V6408. Le retro-eclairage est la broche P7 du PI4IOE5V6408 (0x43).
 * Tout ce qui est marque [PROPOSITION] se regle au banc avec l'ecran sous les yeux.
 */
#ifndef LCD_PIN_MOSI
#define LCD_PIN_MOSI          8
#endif
#ifndef LCD_PIN_SCK
#define LCD_PIN_SCK           7
#endif
#ifndef LCD_PIN_DC
#define LCD_PIN_DC            6
#endif
#ifndef LCD_PIN_CS
#define LCD_PIN_CS            12
#endif
#define LCD_PIN_RST_NON_PILOTE (-1)     /* G3 partage avec les puces I2C : jamais commande par ce pilote */

#define LCD_LARGEUR           240       /* paysage : la dalle fait 135 x 240 en portrait */
#define LCD_HAUTEUR           135
#define LCD_DECALAGE_X        40        /* [PROPOSITION] ST7789 135x240 : fenetre decalee dans la memoire 240x320 (52 / 40 en portrait, permute en paysage) */
#define LCD_DECALAGE_Y        53
#define LCD_INVERSER_COULEURS 1         /* [PROPOSITION] cette dalle est inversee par defaut ; a 0 si les couleurs sont en negatif */
#define LCD_ECHANGER_XY       1         /* [PROPOSITION] paysage */
#define LCD_MIROIR_X          1         /* [26/11] essai : le 1er essai (X=0, Y=1) donnait le texte tourne de 180 degres ; a confirmer au banc */
#define LCD_MIROIR_Y          0
#define LCD_HORLOGE_HZ        20000000  /* [PROPOSITION] 20 MHz : fils courts sur la carte, a monter si utile */

/* PI4IOE5V6408 (0x43) : registres et broche du retro-eclairage. */
#define LCD_PI4_ADRESSE       0x43
#define LCD_PI4_REG_DIRECTION 0x03      /* 1 = sortie */
#define LCD_PI4_REG_SORTIE    0x05
#define LCD_PI4_REG_HAUTE_Z   0x07      /* 0 = sortie active (1 = haute impedance) */
#define LCD_PI4_BROCHE_RETRO  7
#ifndef LCD_RETRO_ACTIF_HAUT
#define LCD_RETRO_ACTIF_HAUT  0         /* [VERIFIE le 26/11 par video] P7 a 0 = retro-eclairage allume (a 1 : ecran sombre) */
#endif

/* Couleurs RGB565. */
#define LCD_COULEUR_FOND      0x0000u   /* noir */
#define LCD_COULEUR_TEXTE     0xF800u   /* rouge */
#define LCD_ECHELLE_TEXTE     3         /* chaque pixel de la police 5x7 devient 3 x 3 pixels */
