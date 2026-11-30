#pragma once
/*
 * RTC RX8130CE du StamPLC K141 (0x32). Registres [VERIFIE sur la fiche Epson ETM50E, 26/11] : 10h SEC, 11h MIN, 12h HOUR (24 h), 13h WEEK (un seul bit),
 * 14h DAY, 15h MONTH, 16h YEAR (00 a 99), tout en BCD ; 1Dh drapeaux (VLF = bit 1), 1Eh controle 0 (STOP = bit 6), 1Fh controle 1 (INIEN = bit 4).
 * L'heure est conservee en UTC (celle de SET_TIME : epoch_seconds_utc) [PROPOSITION].
 */
#ifndef RTC_ADRESSE
#define RTC_ADRESSE        0x32     /* [VERIFIE le 25/11 : balayage T1] */
#endif
#define RTC_REG_SEC        0x10     /* 7 registres consecutifs jusqu'a 0x16 */
#define RTC_NB_REG_HEURE   7
#define RTC_REG_DRAPEAUX   0x1D
#define RTC_DRAPEAU_VLF    0x02     /* bit 1 : perte d'alimentation ou arret de l'oscillateur : l'heure n'est PAS fiable */
#define RTC_REG_CTL0       0x1E
#define RTC_CTL0_STOP      0x40
#define RTC_REG_CTL1       0x1F
#define RTC_CTL1_INIEN     0x10
#define RTC_AN_MIN         2000     /* l'annee ne porte que 2 chiffres */
#define RTC_AN_MAX         2099
#define RTC_TOLERANCE_REGLAGE_S 3   /* controle apres reglage : l'heure relue doit etre a moins de 3 s de celle ecrite [PROPOSITION] */
