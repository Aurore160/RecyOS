#pragma once
/* Capteurs JSN-SR04M-2 (carte photographiee le 23/11 : repères 5V, RX, TX, GND ; RX = entrée de déclenchement, TX = sortie de mesure, en mode impulsion).
 * Valeur -1 = non cable : le pilote rend alors "pas de mesure" au lieu de planter.
 * Rappel : TX sort en 5 V, il doit passer par le diviseur prevu avant le StamPLC (3,3 V). */
/* CORRECTION du 23/11 : d'apres la planche logique v0.13 et le cablage v0.32, les 3 RX des JSN sont sur P1 a P3 du PCF8574T
 * (I2C, via pcf8574_miroir) et les 3 TX des JSN passent chacun par une 1N4148 vers UN noeud commun, puis un pont 1 k / 2 k,
 * puis la broche 15 du GPIO.EXT = G40. Un seul capteur est declenche a la fois. Le brochage est celui du mapping v1.11 (a verifier). */
#define JSN_BIT_RX_PLASTIQUE        0x02    /* P1 */
#define JSN_BIT_RX_PAPIER           0x04    /* P2 */
#define JSN_BIT_RX_NON_RECYCLABLE   0x08    /* P3 */
#define JSN_PIN_TX_COMMUN           40      /* G40 (-1 = non cable : le pilote rend "pas de mesure") */
#define JSN_RX_LARGEUR_US           12      /* impulsion de declenchement (au moins 10 us) */
#define JSN_TX_DEBUT_TIMEOUT_US     20000   /* attente du debut de l'echo */
#define JSN_TX_FIN_TIMEOUT_US       30000   /* duree maximale de l'echo (environ 5 m) */
#define JSN_MESURE_PIRE_US            (JSN_RX_LARGEUR_US + JSN_TX_DEBUT_TIMEOUT_US + JSN_TX_FIN_TIMEOUT_US)   /* pire mesure : 50 ms (et non 30 ms) */
