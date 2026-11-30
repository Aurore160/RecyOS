#include "plan_compactage.h"
#include "config_securite.h"

plan_compactage_t plan_compactage(uint32_t course_ms)
{
    plan_compactage_t p = { false, false, 0, 0 };
    if (course_ms == 0 || course_ms > SEC_VERIN_COURSE_MAX_MS) return p;

    uint32_t marge = course_ms * SEC_COMPACTION_MARGE_PCT / 100;
    if (marge < SEC_COMPACTION_MARGE_MIN_MS) marge = SEC_COMPACTION_MARGE_MIN_MS;
    const uint32_t utile = SEC_VERIN_MARCHE_FENETRE_MS - SEC_COMPACTION_RESERVE_MS;
    const uint32_t complet = course_ms + marge;

    p.valide = true;
    if (complet <= SEC_VERIN_MARCHE_MAX_MS && 2u * complet <= utile) {
        p.complet = true;
        p.sortie_ms = complet;
        p.retour_ms = complet;
    } else {
        p.sortie_ms = utile * 10u / 21u;                 /* sortie + 1,1 x sortie = utile */
        p.retour_ms = p.sortie_ms + p.sortie_ms / 10u;
        if (p.retour_ms > SEC_VERIN_MARCHE_MAX_MS) p.retour_ms = SEC_VERIN_MARCHE_MAX_MS;
    }
    return p;
}
