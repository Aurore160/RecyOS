#include <stddef.h>
#include "rx8130.h"
#include "config_rx8130.h"

static uint8_t vers_bcd(int v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }
static bool depuis_bcd(uint8_t b, int *v)
{
    if ((b & 0x0F) > 9 || (b >> 4) > 9) return false;
    *v = (b >> 4) * 10 + (b & 0x0F);
    return true;
}
static bool bissextile(int an) { return an % 4 == 0; }          /* le composant traite ainsi 2000 a 2099 (2100 est hors plage) */
static int jours_du_mois(int an, int mois)
{
    static const int j[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return (mois == 2 && bissextile(an)) ? 29 : j[mois - 1];
}
/* Jours depuis le 1/1/1970 (algorithme de Howard Hinnant, calendrier gregorien). */
static int64_t jours_depuis_1970(int an, int mois, int jour)
{
    const int64_t y = an - (mois <= 2);
    const int64_t era = y / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (mois + (mois > 2 ? -3 : 9)) + 2) / 5 + jour - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

bool rtc_date_vers_epoch(const rtc_date_t *d, uint64_t *epoch_s)
{
    if (!d || !epoch_s || d->an < RTC_AN_MIN || d->an > RTC_AN_MAX || d->mois < 1 || d->mois > 12 || d->jour < 1 || d->jour > jours_du_mois(d->an, d->mois)
        || d->heure < 0 || d->heure > 23 || d->minute < 0 || d->minute > 59 || d->seconde < 0 || d->seconde > 59) return false;
    *epoch_s = (uint64_t)(jours_depuis_1970(d->an, d->mois, d->jour) * 86400 + d->heure * 3600 + d->minute * 60 + d->seconde);
    return true;
}

bool rtc_epoch_vers_date(uint64_t epoch_s, rtc_date_t *d)
{
    if (!d) return false;
    const int64_t jours = (int64_t)(epoch_s / 86400u);
    const int64_t reste = (int64_t)(epoch_s % 86400u);
    const int64_t z = jours + 719468;
    const int64_t era = z / 146097;
    const int64_t doe = z - era * 146097;
    const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int64_t mp = (5 * doy + 2) / 153;
    const int jour = (int)(doy - (153 * mp + 2) / 5 + 1);
    const int mois = (int)(mp < 10 ? mp + 3 : mp - 9);
    const int an = (int)(yoe + era * 400 + (mois <= 2));
    if (an < RTC_AN_MIN || an > RTC_AN_MAX) return false;
    d->an = an; d->mois = mois; d->jour = jour;
    d->heure = (int)(reste / 3600); d->minute = (int)((reste % 3600) / 60); d->seconde = (int)(reste % 60);
    return true;
}

rtc_etat_t rtc_lire(const rtc_ops_t *ops, uint64_t *epoch_s)
{
    if (!ops || !ops->lire || !epoch_s) return RTC_BUS;
    uint8_t drap = 0, r[RTC_NB_REG_HEURE];
    if (!ops->lire(RTC_REG_DRAPEAUX, &drap, 1)) return RTC_BUS;
    if (drap & RTC_DRAPEAU_VLF) return RTC_PERDUE;
    if (!ops->lire(RTC_REG_SEC, r, RTC_NB_REG_HEURE)) return RTC_BUS;
    rtc_date_t d; int v;
    if (!depuis_bcd(r[0] & 0x7F, &d.seconde) || !depuis_bcd(r[1] & 0x7F, &d.minute) || !depuis_bcd(r[2] & 0x3F, &d.heure)
        || !depuis_bcd(r[4] & 0x3F, &d.jour) || !depuis_bcd(r[5] & 0x1F, &d.mois) || !depuis_bcd(r[6], &v)) return RTC_INVALIDE;
    d.an = 2000 + v;
    return rtc_date_vers_epoch(&d, epoch_s) ? RTC_OK : RTC_INVALIDE;
}

bool rtc_regler(const rtc_ops_t *ops, uint64_t epoch_s)
{
    rtc_date_t d;
    if (!ops || !ops->lire || !ops->ecrire || !rtc_epoch_vers_date(epoch_s, &d)) return false;
    const int64_t jours = (int64_t)(epoch_s / 86400u);
    const int jsem = (int)((jours + 4) % 7);                    /* 1/1/1970 = jeudi ; 0 = dimanche */
    const uint8_t arret = RTC_CTL0_STOP, zero = 0x00, ctl1 = RTC_CTL1_INIEN;
    const uint8_t t[RTC_NB_REG_HEURE] = { vers_bcd(d.seconde), vers_bcd(d.minute), vers_bcd(d.heure), (uint8_t)(1u << jsem),
                                          vers_bcd(d.jour), vers_bcd(d.mois), vers_bcd(d.an - 2000) };
    if (!ops->ecrire(RTC_REG_CTL0, &arret, 1)) return false;              /* 1. arret du comptage */
    if (!ops->ecrire(RTC_REG_DRAPEAUX, &zero, 1)) return false;           /* 2. VLF a 0 */
    if (!ops->ecrire(RTC_REG_CTL1, &ctl1, 1)) return false;               /* 3. INIEN a 1 (consigne du constructeur) */
    if (!ops->ecrire(RTC_REG_SEC, t, RTC_NB_REG_HEURE)) return false;     /* 4. heure et date en une seule rafale */
    if (!ops->ecrire(RTC_REG_CTL0, &zero, 1)) return false;               /* 8. depart du comptage, TEST et interruptions a 0 */
    uint64_t relu = 0;
    if (rtc_lire(ops, &relu) != RTC_OK) return false;                     /* verification : VLF efface et heure relue proche de l'heure ecrite */
    return relu >= epoch_s && relu - epoch_s <= RTC_TOLERANCE_REGLAGE_S;
}
