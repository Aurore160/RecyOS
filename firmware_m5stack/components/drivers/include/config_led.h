#pragma once
/*
 * LED RGB interne du StamPLC K141 : trois sorties TOUT-OU-RIEN (pas de PWM, donc pas de demi-teinte), pilotees par le PI4IOE5V6408 (0x43),
 * la meme puce que le retro-eclairage du LCD (P7) : P6 rouge, P5 vert, P4 bleu [d'apres la documentation M5Stack, a confirmer par l'essai `led` au banc].
 */
#define LED_PI4_ADRESSE        0x43
#define LED_PI4_REG_DIRECTION  0x03      /* 1 = sortie */
#define LED_PI4_REG_SORTIE     0x05
#define LED_PI4_REG_HAUTE_Z    0x07      /* 0 = sortie active */
#define LED_PI4_BROCHE_ROUGE   6
#define LED_PI4_BROCHE_VERT    5
#define LED_PI4_BROCHE_BLEU    4
#ifndef LED_ACTIF_HAUT
#define LED_ACTIF_HAUT         0         /* [A VERIFIER AU BANC] 0 = broche a 0 allume la LED (comme le retro-eclairage, et comme la LED du module AC en ESPHome) */
#endif
/* Un identifiant de LED valide : le StamPLC n'a qu'une LED RGB. [A CONFIRMER avec le CEO : valeur envoyee par le CM5, spec v0.7] */
#ifndef LED_ID_VALIDE
#define LED_ID_VALIDE          0
#endif
/* Les canaux sont tout-ou-rien : un composant (0 a 255) allume son canal a partir de ce seuil. [PROPOSITION] */
#define LED_SEUIL_CANAL        128
/* Couleurs imposees par le firmware (priorite sur la demande du CM5) [PROPOSITION a valider]. */
#define LED_URGENCE_RGB        0xFF0000u /* rouge : arret d'urgence */
#define LED_HORS_SERVICE_RGB   0xFF00FFu /* magenta : CM5 muet (« Hors service ») */
