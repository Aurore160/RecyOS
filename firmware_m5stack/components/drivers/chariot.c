#include "chariot.h"
#include "config_chariot.h"

static void verrou(const chariot_t *c)   { if (c->ops && c->ops->verrouiller)   c->ops->verrouiller(); }
static void deverrou(const chariot_t *c) { if (c->ops && c->ops->deverrouiller) c->ops->deverrouiller(); }

static uint32_t racine(uint64_t n)              /* racine carree entiere */
{
    uint64_t r = 0, b = 1ULL << 62;
    while (b > n) b >>= 2;
    while (b) { if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return (uint32_t)r;
}

static int32_t mm_vers_pas(const chariot_t *c, uint32_t mm) { return (int32_t)(mm * c->cfg.pas_par_mm); }

void chariot_init(chariot_t *c, const chariot_cfg_t *cfg, const chariot_ops_t *ops)
{
    c->cfg = *cfg; c->ops = ops;
    c->vmax_sps = cfg->vmax_mm_s * cfg->pas_par_mm;
    c->acc_sps2 = cfg->acc_mm_s2 * cfg->pas_par_mm;
    c->pos = 0; c->restant = 0; c->total = 0; c->vitesse_sps = 0; c->sens = 1;
    c->mode = CH_REPOS; c->fin_naturelle = false;
    c->h = CH_H_AUCUN; c->h_t0_ms = 0; c->h_erreurs = 0;
}

/* Intervalle avant l'impulsion suivante. restant >= 1. */
static uint32_t intervalle_us(const chariot_t *c)
{
    const uint64_t a2 = 2ULL * c->acc_sps2;
    const uint32_t fait = (uint32_t)(c->total - c->restant);
    uint32_t v = racine(a2 * (fait + 1ULL));
    const uint32_t w = racine(a2 * (uint64_t)c->restant);
    if (w < v) v = w;
    if (c->vitesse_sps < v) v = c->vitesse_sps;
    if (v < 1) v = 1;
    return 1000000u / v;
}

/* Appelee sous verrou. */
static void demarrer(chariot_t *c, int32_t pas, int sens, uint32_t vitesse_sps)
{
    c->sens = sens; c->total = pas; c->restant = pas; c->vitesse_sps = vitesse_sps;
    c->fin_naturelle = false; c->mode = CH_MOUVEMENT;
    if (c->ops->regler_sens) c->ops->regler_sens(sens);
    c->ops->lancer(intervalle_us(c));
}

static void arret_interne(chariot_t *c)
{
    if (c->mode == CH_MOUVEMENT) { c->mode = CH_REPOS; if (c->ops->couper) c->ops->couper(); }
    c->fin_naturelle = false;
}

bool chariot_deplacer_mm(chariot_t *c, int32_t cible_mm)
{
    if (c->cfg.pas_par_mm == 0 || c->vmax_sps == 0 || c->acc_sps2 == 0 || c->ops == 0 || c->ops->lancer == 0) return false;
    if (cible_mm < 0) cible_mm = 0;
    if (cible_mm > (int32_t)c->cfg.course_mm) cible_mm = (int32_t)c->cfg.course_mm;
    const int32_t cible = cible_mm * (int32_t)c->cfg.pas_par_mm;
    verrou(c);
    bool ok = true;
    if (c->h == CH_H_APPROCHE_RAPIDE || c->h == CH_H_DEGAGE || c->h == CH_H_RECUL || c->h == CH_H_APPROCHE_LENTE) {
        ok = false;                                 /* homing en cours */
    } else {
        arret_interne(c);
        const int32_t d = cible - c->pos;
        if (d == 0) { c->fin_naturelle = true; }
        else demarrer(c, d > 0 ? d : -d, d > 0 ? 1 : -1, c->vmax_sps);
    }
    deverrou(c);
    return ok;
}

bool chariot_deplacer_relatif_mm(chariot_t *c, int32_t delta_mm, uint32_t vitesse_mm_s, bool borne)
{
    if (c->cfg.pas_par_mm == 0 || c->cfg.vmax_mm_s == 0 || c->acc_sps2 == 0 || c->ops == 0 || c->ops->lancer == 0) return false;
    if (delta_mm == 0 || vitesse_mm_s == 0) return false;
    const int32_t abs_mm = delta_mm > 0 ? delta_mm : -delta_mm;
    if (abs_mm > (int32_t)c->cfg.course_mm) return false;                    /* aussi : evite tout debordement du calcul en pas */
    if (vitesse_mm_s > c->cfg.vmax_mm_s) vitesse_mm_s = c->cfg.vmax_mm_s;
    const int32_t pas = abs_mm * (int32_t)c->cfg.pas_par_mm;
    const int sens = delta_mm > 0 ? 1 : -1;
    verrou(c);
    bool ok = true;
    if (c->h == CH_H_APPROCHE_RAPIDE || c->h == CH_H_DEGAGE || c->h == CH_H_RECUL || c->h == CH_H_APPROCHE_LENTE) ok = false;     /* homing en cours */
    else if (c->mode == CH_MOUVEMENT) ok = false;                            /* un mouvement relatif depuis une position qui change n'a pas de sens */
    else {
        const int32_t cible = c->pos + sens * pas;
        if (borne && (cible < 0 || cible > (int32_t)c->cfg.course_mm * (int32_t)c->cfg.pas_par_mm)) ok = false;
        else { arret_interne(c); demarrer(c, pas, sens, vitesse_mm_s * c->cfg.pas_par_mm); }
    }
    deverrou(c);
    return ok;
}

void chariot_arreter(chariot_t *c)
{
    verrou(c);
    arret_interne(c);
    if (c->h != CH_H_AUCUN && c->h != CH_H_OK && c->h != CH_H_ECHEC) c->h = CH_H_ECHEC;     /* homing annule */
    deverrou(c);
}

bool chariot_arrive(const chariot_t *c)
{
    return c->mode == CH_REPOS && c->fin_naturelle;
}

int32_t chariot_position_mm(const chariot_t *c)
{
    return c->cfg.pas_par_mm ? (int32_t)(c->pos / (int32_t)c->cfg.pas_par_mm) : 0;
}

uint32_t chariot_pas_fait(chariot_t *c)
{
    if (c->mode != CH_MOUVEMENT) return 0;
    c->pos += c->sens;
    c->restant--;
    if (c->restant <= 0) { c->restant = 0; c->mode = CH_REPOS; c->fin_naturelle = true; return 0; }
    return intervalle_us(c);
}

bool chariot_definir_origine(chariot_t *c)
{
    verrou(c);
    const bool ok = (c->mode == CH_REPOS) && (c->h == CH_H_AUCUN || c->h == CH_H_OK || c->h == CH_H_ECHEC);
    if (ok) { c->pos = 0; c->fin_naturelle = false; }
    deverrou(c);
    return ok;
}

void chariot_regler_vitesse(chariot_t *c, uint32_t vmax_mm_s)
{
    if (vmax_mm_s < 1) vmax_mm_s = 1;
    if (vmax_mm_s > c->cfg.vmax_mm_s) vmax_mm_s = c->cfg.vmax_mm_s;
    verrou(c);
    c->vmax_sps = vmax_mm_s * c->cfg.pas_par_mm;
    deverrou(c);
}

uint32_t chariot_vitesse_mm_s(const chariot_t *c) { return c->cfg.pas_par_mm ? c->vmax_sps / c->cfg.pas_par_mm : 0; }

/* --- homing --- */
static void echec(chariot_t *c) { arret_interne(c); c->h = CH_H_ECHEC; }

static uint32_t v_homing(const chariot_t *c, uint32_t mm_s) { return mm_s * c->cfg.pas_par_mm; }

bool chariot_homing_lancer(chariot_t *c, uint32_t now_ms)
{
    if (c->cfg.pas_par_mm == 0 || c->ops == 0 || c->ops->lancer == 0 || c->ops->lire_m18 == 0) return false;
    if (c->h == CH_H_APPROCHE_RAPIDE || c->h == CH_H_DEGAGE || c->h == CH_H_RECUL || c->h == CH_H_APPROCHE_LENTE) return true;   /* deja en cours */
    /* Lecture du M18 HORS section critique : c'est un acces I2C (files et interruptions FreeRTOS), il bloquerait la carte jusqu'au watchdog. */
    bool actif = false;
    const bool lu = c->ops->lire_m18(&actif);
    verrou(c);
    arret_interne(c);
    c->h_t0_ms = now_ms; c->h_erreurs = 0;
    if (!lu) { c->h = CH_H_ECHEC; deverrou(c); return false; }
    if (actif) {            /* deja sur le capteur : on s'en eloigne d'abord */
        c->h = CH_H_DEGAGE;
        demarrer(c, mm_vers_pas(c, CHARIOT_HOMING_DEGAGE_MAX_MM), 1, v_homing(c, CHARIOT_HOMING_V_LENTE_MM_S));
    } else {
        c->h = CH_H_APPROCHE_RAPIDE;
        demarrer(c, mm_vers_pas(c, c->cfg.course_mm + CHARIOT_HOMING_MARGE_MM), -1, v_homing(c, CHARIOT_HOMING_V_RAPIDE_MM_S));
    }
    deverrou(c);
    return true;
}

void chariot_homing_pas(chariot_t *c, uint32_t now_ms)
{
    const chariot_homing_t phase = c->h;
    if (phase == CH_H_AUCUN || phase == CH_H_OK || phase == CH_H_ECHEC) return;
    /* Lecture du M18 (I2C) HORS section critique, avant de prendre le verrou ; la phase est reverifiee dessous (un arret a pu la changer). */
    bool actif = false, lu = true;
    if (phase != CH_H_RECUL) lu = c->ops->lire_m18(&actif);
    verrou(c);
    if (c->h != phase) { deverrou(c); return; }
    if ((uint32_t)(now_ms - c->h_t0_ms) > CHARIOT_HOMING_DELAI_MS) { echec(c); deverrou(c); return; }
    if (!lu) {
        if (++c->h_erreurs >= CHARIOT_HOMING_ERREURS_MAX) echec(c);
        deverrou(c); return;
    }
    c->h_erreurs = 0;
    const bool fini = (c->mode == CH_REPOS);      /* le mouvement de la phase est alle au bout sans que la condition arrive */
    switch (c->h) {
    case CH_H_APPROCHE_RAPIDE:
        if (actif) {                                /* M18 vu : arret, puis degagement lent */
            arret_interne(c);
            c->h = CH_H_DEGAGE;
            demarrer(c, mm_vers_pas(c, CHARIOT_HOMING_DEGAGE_MAX_MM), 1, v_homing(c, CHARIOT_HOMING_V_LENTE_MM_S));
        } else if (fini) echec(c);                  /* course + marge parcourues sans M18 */
        break;
    case CH_H_DEGAGE:
        if (!actif) {                               /* M18 libre : petit recul supplementaire */
            arret_interne(c);
            c->h = CH_H_RECUL;
            demarrer(c, mm_vers_pas(c, CHARIOT_HOMING_RECUL_MM), 1, v_homing(c, CHARIOT_HOMING_V_LENTE_MM_S));
        } else if (fini) echec(c);                  /* toujours sur le capteur apres la distance maximale */
        break;
    case CH_H_RECUL:
        if (fini) {
            c->h = CH_H_APPROCHE_LENTE;
            demarrer(c, mm_vers_pas(c, CHARIOT_HOMING_DEGAGE_MAX_MM + CHARIOT_HOMING_RECUL_MM + CHARIOT_HOMING_MARGE_MM), -1,
                     v_homing(c, CHARIOT_HOMING_V_LENTE_MM_S));
        }
        break;
    case CH_H_APPROCHE_LENTE:
        if (actif) { arret_interne(c); c->pos = 0; c->h = CH_H_OK; }    /* origine = point de detection */
        else if (fini) echec(c);
        break;
    default: break;
    }
    deverrou(c);
}

chariot_homing_t chariot_homing_etat(const chariot_t *c) { return c->h; }
void chariot_homing_acquitter(chariot_t *c) { if (c->h == CH_H_OK || c->h == CH_H_ECHEC) c->h = CH_H_AUCUN; }
