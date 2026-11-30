#pragma once
/*
 * Relais des deux verins (module PCF8574T, I2C 0x20) : P4 a P7 = IN1 a IN4, ACTIFS A 0 (bit a 0 = relais excite, repos = 1 = les deux ponts au 0 V = arret / freinage).
 * Decision du CTO du 27/11 : IN1 + IN2 = verin du bac Plastique (le premier), IN3 + IN4 = verin du bac Non recyclable.
 * Dans chaque paire, le premier relais fait le SENS 1 (descendre) et le second le SENS 2 (monter). [BASE A VERIFIER AU BANC, a vide, avec le premier essai de chaque verin]
 * Les deux relais d'une meme paire ne sont JAMAIS excites ensemble, et un seul verin tourne a la fois (garde_verin.h).
 */
#define VERIN_PLASTIQUE_BIT_SENS1        4     /* IN1 */
#define VERIN_PLASTIQUE_BIT_SENS2        5     /* IN2 */
#define VERIN_NON_RECYCLABLE_BIT_SENS1   6     /* IN3 */
#define VERIN_NON_RECYCLABLE_BIT_SENS2   7     /* IN4 */
#define VERIN_RELAIS_ACTIFS_BAS          1     /* 1 : bit a 0 = relais excite (carte a optocoupleurs a niveau bas) */
/* [VERIFIE AU BANC le 28/11, a vide] essai 3 +1 -> IN1, essai 3 -1 -> IN2, essai 4 +1 -> IN3, essai 4 -1 -> IN4 : sens 1 = premier relais de chaque paire, sens 2 = second. [VERIFIE AVEC LE VERIN PLASTIQUE le 30/11] sens 1 = descente, sens 2 = montee. Verin non recyclable (IN3/IN4) : sens pas encore verifie. */
