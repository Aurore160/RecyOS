#include <stdio.h>
#include <string.h>
#include "rx8130.h"
#include "config_rx8130.h"

static int ko, total;
#define CHECK(c) do { total++; if (!(c)) { ko++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

/* Fausse puce : 64 registres ; apres une mise sous tension, VLF = 1 (valeur initiale 06h de la fiche). */
static uint8_t reg[64]; static bool bus_ko, ecr_ko, ignore_heure; static int n_ecr;
static void puce_neuve(void) { memset(reg, 0, sizeof reg); reg[RTC_REG_DRAPEAUX] = 0x06; reg[RTC_REG_CTL0] = 0x00; bus_ko = ecr_ko = ignore_heure = false; n_ecr = 0; }
static bool f_lire(uint8_t r, uint8_t *d, size_t n) { if (bus_ko || r + n > sizeof reg) return false; memcpy(d, reg + r, n); return true; }
static bool f_ecrire(uint8_t r, const uint8_t *d, size_t n)
{
    if (bus_ko || ecr_ko || r + n > sizeof reg) return false;
    n_ecr++;
    if (ignore_heure && r == RTC_REG_SEC) return true;
    memcpy(reg + r, d, n);
    return true;
}
static const rtc_ops_t OPS = { f_lire, f_ecrire };

static void date(rtc_date_t *d, int an, int mo, int j, int h, int mi, int s) { d->an = an; d->mois = mo; d->jour = j; d->heure = h; d->minute = mi; d->seconde = s; }

int main(void)
{
    rtc_date_t d; uint64_t e;
    /* conversions (valeurs verifiees avec Python) */
    CHECK(rtc_epoch_vers_date(1700000000ull, &d) && d.an == 2023 && d.mois == 11 && d.jour == 14 && d.heure == 22 && d.minute == 13 && d.seconde == 20);
    CHECK(rtc_epoch_vers_date(946684800ull, &d) && d.an == 2000 && d.mois == 1 && d.jour == 1 && d.heure == 0);
    CHECK(rtc_epoch_vers_date(4102444799ull, &d) && d.an == 2099 && d.mois == 12 && d.jour == 31 && d.heure == 23 && d.minute == 59 && d.seconde == 59);
    CHECK(rtc_epoch_vers_date(951782400ull, &d) && d.an == 2000 && d.mois == 2 && d.jour == 29);           /* annee bissextile */
    CHECK(!rtc_epoch_vers_date(946684799ull, &d) && !rtc_epoch_vers_date(4102444800ull, &d) && !rtc_epoch_vers_date(0, &d));   /* hors 2000..2099 */
    CHECK(!rtc_epoch_vers_date(1, NULL));
    /* aller-retour sur toute la plage (un jour sur 7 et les bords) */
    int ok_aller_retour = 1;
    for (uint64_t t = 946684800ull; t <= 4102444799ull; t += 86400ull * 7 + 3661) {
        uint64_t b; if (!rtc_epoch_vers_date(t, &d) || !rtc_date_vers_epoch(&d, &b) || b != t) { ok_aller_retour = 0; break; }
    }
    CHECK(ok_aller_retour);
    date(&d, 2026, 11, 26, 10, 0, 0); CHECK(rtc_date_vers_epoch(&d, &e) && rtc_epoch_vers_date(e, &d) && d.jour == 26 && d.heure == 10);
    date(&d, 2026, 2, 29, 0, 0, 0); CHECK(!rtc_date_vers_epoch(&d, &e));                                    /* 2026 n'est pas bissextile */
    date(&d, 2028, 2, 29, 0, 0, 0); CHECK(rtc_date_vers_epoch(&d, &e));
    date(&d, 2026, 13, 1, 0, 0, 0); CHECK(!rtc_date_vers_epoch(&d, &e));
    date(&d, 2026, 4, 31, 0, 0, 0); CHECK(!rtc_date_vers_epoch(&d, &e));
    date(&d, 2026, 1, 1, 24, 0, 0); CHECK(!rtc_date_vers_epoch(&d, &e));
    date(&d, 2026, 1, 1, 0, 60, 0); CHECK(!rtc_date_vers_epoch(&d, &e));
    date(&d, 1999, 12, 31, 0, 0, 0); CHECK(!rtc_date_vers_epoch(&d, &e));
    CHECK(!rtc_date_vers_epoch(NULL, &e) && !rtc_date_vers_epoch(&d, NULL));

    /* puce neuve : VLF leve, heure PERDUE, jamais rendue comme valide */
    puce_neuve(); e = 123;
    CHECK(rtc_lire(&OPS, &e) == RTC_PERDUE && e == 123);
    bus_ko = true; CHECK(rtc_lire(&OPS, &e) == RTC_BUS && e == 123); bus_ko = false;
    CHECK(rtc_lire(NULL, &e) == RTC_BUS && rtc_lire(&OPS, NULL) == RTC_BUS);

    /* reglage : 2026-11-26 10:00:00 UTC, un jeudi */
    date(&d, 2026, 11, 26, 10, 0, 0); rtc_date_vers_epoch(&d, &e);
    CHECK(rtc_regler(&OPS, e));
    CHECK(reg[0x10] == 0x00 && reg[0x11] == 0x00 && reg[0x12] == 0x10 && reg[0x14] == 0x26 && reg[0x15] == 0x11 && reg[0x16] == 0x26);   /* BCD */
    CHECK(reg[0x13] == 0x10);                                                                              /* jeudi = 10h, un seul bit */
    CHECK((reg[RTC_REG_DRAPEAUX] & RTC_DRAPEAU_VLF) == 0 && (reg[RTC_REG_CTL0] & RTC_CTL0_STOP) == 0 && (reg[RTC_REG_CTL1] & RTC_CTL1_INIEN));
    uint64_t relu = 0; CHECK(rtc_lire(&OPS, &relu) == RTC_OK && relu == e);
    /* jour de la semaine sur d'autres dates : 1/1/2000 samedi (40h), 14/11/2023 mardi (04h), 31/12/2099 jeudi (10h) */
    CHECK(rtc_regler(&OPS, 946684800ull) && reg[0x13] == 0x40 && reg[0x16] == 0x00);
    CHECK(rtc_regler(&OPS, 1700000000ull) && reg[0x13] == 0x04 && reg[0x16] == 0x23);
    CHECK(rtc_regler(&OPS, 4102444799ull) && reg[0x13] == 0x10 && reg[0x16] == 0x99 && reg[0x10] == 0x59);
    /* heure invalide : rien n'est ecrit */
    puce_neuve(); CHECK(!rtc_regler(&OPS, 5ull) && n_ecr == 0 && !rtc_regler(&OPS, 4102444800ull) && n_ecr == 0);
    /* bus qui lache : echec, pas de faux succes */
    puce_neuve(); ecr_ko = true; CHECK(!rtc_regler(&OPS, 1700000000ull)); ecr_ko = false;
    CHECK(rtc_lire(&OPS, &e) == RTC_PERDUE);                                                               /* toujours non fiable */
    CHECK(!rtc_regler(NULL, 1700000000ull));
    /* registres incoherents (BCD invalide) : INVALIDE, pas une heure inventee */
    puce_neuve(); rtc_regler(&OPS, 1700000000ull); reg[0x11] = 0x6A; e = 77;
    CHECK(rtc_lire(&OPS, &e) == RTC_INVALIDE && e == 77);
    reg[0x11] = 0x30; reg[0x15] = 0x13; CHECK(rtc_lire(&OPS, &e) == RTC_INVALIDE);                         /* mois 13 */
    /* coupure d'alimentation : VLF revient, l'heure redevient perdue */
    puce_neuve(); rtc_regler(&OPS, 1700000000ull); CHECK(rtc_lire(&OPS, &e) == RTC_OK);
    reg[RTC_REG_DRAPEAUX] |= RTC_DRAPEAU_VLF; CHECK(rtc_lire(&OPS, &e) == RTC_PERDUE);
    /* puce qui ignore l'ecriture de l'heure : la relecture le detecte, pas de faux succes */
    puce_neuve(); ignore_heure = true; CHECK(!rtc_regler(&OPS, 1700000000ull)); ignore_heure = false;
    printf("%d verifications, %d echec(s)\n", total, ko);
    return ko ? 1 : 0;
}
