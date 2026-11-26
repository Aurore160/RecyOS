#pragma once
#include <stdbool.h>

/* Ecran « HORS SERVICE » sur le LCD ST7789 du StamPLC (SPI2 + esp_lcd) et son retro-eclairage (PI4IOE5V6408 P7).
 * La dalle n'est initialisee qu'au premier ordre (aucune action sur l'ecran au demarrage tant que rien n'est demande).
 * Appeler UNIQUEMENT depuis la tache de la logique (acces I2C bloquant, hors section critique). Jamais d'impulsion sur G3. */
void lcd_esp_afficher_hors_service(bool actif);   /* a brancher sur logique_ops_t.afficher_hors_service */
bool lcd_esp_affiche(void);                       /* etat reellement affiche (console de banc) */
