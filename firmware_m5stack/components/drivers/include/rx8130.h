#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Pilote RX8130CE sans materiel (acces aux registres injectes) : testable sur PC. L'acces I2C reel est dans main/rtc_esp.c.
 * Heure en UTC, secondes depuis le 1er janvier 1970, annees 2000 a 2099. Une heure dont le drapeau VLF est leve n'est JAMAIS rendue comme valide. */

typedef struct {
    bool (*lire)(uint8_t reg, uint8_t *donnees, size_t n);              /* registres consecutifs ; false : echec du bus */
    bool (*ecrire)(uint8_t reg, const uint8_t *donnees, size_t n);
} rtc_ops_t;

typedef enum { RTC_OK = 0, RTC_PERDUE, RTC_BUS, RTC_INVALIDE } rtc_etat_t;   /* PERDUE : VLF leve (jamais reglee ou coupure) ; INVALIDE : registres incoherents */

typedef struct { int an, mois, jour, heure, minute, seconde; } rtc_date_t;

/* Conversions pures. false : hors des annees 2000 a 2099 ou date impossible. */
bool rtc_epoch_vers_date(uint64_t epoch_s, rtc_date_t *d);
bool rtc_date_vers_epoch(const rtc_date_t *d, uint64_t *epoch_s);

/* Lit l'heure. *epoch_s n'est ecrit que si RTC_OK. */
rtc_etat_t rtc_lire(const rtc_ops_t *ops, uint64_t *epoch_s);
/* Regle l'heure selon la procedure du constructeur (arret, effacement de VLF, ecriture en une seule rafale, depart) puis RELIT pour verifier. */
bool rtc_regler(const rtc_ops_t *ops, uint64_t epoch_s);
