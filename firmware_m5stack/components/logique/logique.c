#include "logique.h"
#include <stddef.h>
#include <string.h>

static bool ecoule(uint32_t now, uint32_t depuis, uint32_t duree) { return (uint32_t)(now - depuis) >= duree; }

bool logique_cycle_actif(const logique_t *l) {
    return (l->tri.etat != TRI_REPOS && l->tri.etat != TRI_DEFAUT) || l->compactage != COMPACTAGE_REPOS || l->homing_en_cours || l->essai.type != ESSAI_AUCUN;
}

void logique_init(logique_t *l, const logique_ops_t *ops, securite_t *sec, uint32_t now_ms) {
    (void)now_ms;
    l->ops = ops;
    l->sec = sec;
    tri_init(&l->tri);
    l->compactage = COMPACTAGE_REPOS;
    l->compactage_verin = 0;
    l->t_compactage_ms = 0;
    l->compactage_sortie_ms = 0;
    l->compactage_retour_ms = 0;
    l->dernier_tri = LOG_RES_AUCUN; l->dernier_compactage = LOG_RES_AUCUN; l->evt_logique = 0;
    l->essai = (essai_t){0};
    led_etat_init(&l->led);
    l->homing_en_cours = false;
    l->hb_cm5_recu = false;
    l->abort_demande = false;
    l->interdits = false;
    l->eclairage_demande = false; l->t_eclairage_ms = 0; l->eclairage_applique = false; l->eclairage_connu = false;
    l->charge_demande = false; l->t_charge_ms = 0; l->charge_applique = false; l->charge_connu = false;
    l->etat_tri_vu = l->tri.etat;
    l->ordre_chariot_emis = false;
    l->servo_envoye = -1;
    for (int i = 0; i < GARDE_NB_VERINS; i++) l->verins_appliques[i] = VERIN_ARRET;
    l->verins_connus = false;       /* la premiere ecriture force l'etat de repos des relais */
}

void logique_heartbeat_cm5_recu(logique_t *l) { l->hb_cm5_recu = true; }

void logique_homing_termine(logique_t *l, bool reussi) {
    l->homing_en_cours = false;
    tri_set_reference(&l->tri, reussi);
    securite_set_reference(l->sec, reussi);
    if (!reussi) l->evt_logique |= LOGIQUE_EVT_HOMING_ECHEC;       /* echec du pilote : reference perdue SANS autre explication -> ALERT_NOT_HOMED */
}

/* Homing arrete par la logique (urgence, CM5 muet, ABORT_CYCLE) : reference perdue, mais la cause est deja connue du CM5 : pas d'alerte en plus. */
static void homing_abandonner(logique_t *l) {
    l->homing_en_cours = false;
    tri_set_reference(&l->tri, false);
    securite_set_reference(l->sec, false);
}

static void compactage_arreter(logique_t *l) {
    if (l->compactage != COMPACTAGE_REPOS) {
        (void)garde_verin_demander(securite_garde(l->sec), l->compactage_verin, VERIN_ARRET, l->interdits, 0);
        l->dernier_compactage = LOG_RES_ABANDON;
    }
    l->compactage = COMPACTAGE_REPOS;
}

/* Sequenceur de compactage minimal [PROPOSITION] : sens 1 pendant la duree de sortie, arret, pause d'inversion, sens 2 pendant la duree de rentree
 * (durees de plan_compactage() a partir de la course mesuree). Les verins n'ont aucun retour de position (D6) : seule la duree compte. A revoir avec la regle de depot (C4). */
static void compactage_pas(logique_t *l, uint32_t now) {
    garde_verin_t *g = securite_garde(l->sec);
    const int v = l->compactage_verin;
    if (l->compactage == COMPACTAGE_REPOS) return;
    if (l->interdits) {                                  /* urgence ou CM5 hors service : la garde a deja coupe */
        l->compactage = COMPACTAGE_REPOS;
        l->dernier_compactage = LOG_RES_ABANDON;
        return;
    }
    switch (l->compactage) {
    case COMPACTAGE_SORTIE:
        if (ecoule(now, l->t_compactage_ms, l->compactage_sortie_ms)) {
            (void)garde_verin_demander(g, v, VERIN_ARRET, false, now);
            l->compactage = COMPACTAGE_PAUSE;
            l->t_compactage_ms = now;
        }
        break;
    case COMPACTAGE_PAUSE:
        if (ecoule(now, l->t_compactage_ms, SEC_VERIN_PAUSE_INVERSION_MS)) {
            garde_resultat_t r = garde_verin_demander(g, v, VERIN_SENS_2, false, now);
            if (r == GARDE_OK) { l->compactage = COMPACTAGE_RENTREE; l->t_compactage_ms = now; }
            else if (r != GARDE_REFUSE_INVERSION) { l->compactage = COMPACTAGE_REPOS; l->dernier_compactage = LOG_RES_ABANDON; }   /* autre refus : abandon, verin a l'arret */
        }
        break;
    case COMPACTAGE_RENTREE:
        if (ecoule(now, l->t_compactage_ms, l->compactage_retour_ms)) {
            (void)garde_verin_demander(g, v, VERIN_ARRET, false, now);
            l->compactage = COMPACTAGE_REPOS;
            l->dernier_compactage = LOG_RES_OK;
        }
        break;
    default: break;
    }
}

/* ---- Essais de maintenance (TEST_ACTUATOR), decisions du CTO des 25/11 et 26/11 : un seul essai a la fois, MAINTENANCE seulement (securite_evaluer),
 * jamais plus de 5 s. Tout arret (urgence, CM5 muet, ABORT_CYCLE, sortie de MAINTENANCE) coupe l'essai. Aucun message de fin : le CM5 connait duration_ms. ---- */

/* Arrete l'essai en cours, quel qu'en soit le motif. Le servo revient a 0 degre (fond ferme), sauf si les actionneurs sont interdits (urgence, CM5 muet) :
 * il reste alors dans sa position, comme pendant un tri, et le tri le referme des que possible (fond_a_fermer). */
static void essai_arreter(logique_t *l, uint32_t now)
{
    const logique_ops_t *o = l->ops;
    switch (l->essai.type) {
    case ESSAI_CHARIOT:
        if (o && o->chariot_arreter) o->chariot_arreter();
        break;
    case ESSAI_SERVO:
        if (!l->interdits) {
            if (o && o->servo_aller) o->servo_aller(TRI_SERVO_ANGLE_FERME_DEG);
            l->servo_envoye = TRI_SERVO_ANGLE_FERME_DEG;
        } else if (l->essai.angle_deg != TRI_SERVO_ANGLE_FERME_DEG) {
            l->tri.fond_a_fermer = true;
        }
        break;
    case ESSAI_VERIN:
        (void)garde_verin_demander(securite_garde(l->sec), l->essai.verin, VERIN_ARRET, l->interdits, now);
        break;
    default: break;
    }
    l->essai = (essai_t){0};
}

/* Fin normale d'un essai (echeance, arrivee du chariot) ou arret par sortie de MAINTENANCE. */
static void essai_pas(logique_t *l, uint32_t now)
{
    if (l->essai.type == ESSAI_AUCUN) return;
    if (securite_mode(l->sec) != SEC_MODE_MAINTENANCE) { essai_arreter(l, now); return; }
    const logique_ops_t *o = l->ops;
    const bool echu = ecoule(now, l->essai.t0_ms, l->essai.duree_ms);
    switch (l->essai.type) {
    case ESSAI_CHARIOT:
        if (o && o->chariot_arrive && o->chariot_arrive()) l->essai = (essai_t){0};     /* arrive : rien a arreter */
        else if (echu) essai_arreter(l, now);
        break;
    case ESSAI_SERVO:
        if (echu) essai_arreter(l, now);                                                 /* retour a 0 degre */
        break;
    case ESSAI_VERIN:
        if (echu || securite_garde(l->sec)->v[l->essai.verin].sens == VERIN_ARRET) essai_arreter(l, now);   /* echeance, ou la garde a deja coupe le verin */
        break;
    default: break;
    }
}

static sec_ack_t essai_demarrer_ex(logique_t *l, int actionneur, int32_t valeur, uint32_t duree_ms, uint32_t now, bool verifier_parametres)
{
    const logique_ops_t *o = l->ops;
    if (verifier_parametres && !essai_parametres_valides(actionneur, valeur, duree_ms)) return SEC_ACK_INVALID;          /* T-A1 a T-A3, T-A6 */

    const bool verin = (actionneur == ESSAI_ACT_VERIN_PLASTIQUE || actionneur == ESSAI_ACT_VERIN_NON_RECYCLABLE);
    const int v = (actionneur == ESSAI_ACT_VERIN_PLASTIQUE) ? SEC_VERIN_PLASTIQUE : SEC_VERIN_NON_RECYCLABLE;
    /* Actionneur non pilote par cette carte : refus honnete (INVALID), rien ne bouge. Verins : tant que la table de verite des relais manque, appliquer_verins = NULL. */
    if (actionneur == ESSAI_ACT_CHARIOT && !(o && o->chariot_deplacer_relatif)) return SEC_ACK_INVALID;
    if (actionneur == ESSAI_ACT_SERVO && !(o && o->servo_aller)) return SEC_ACK_INVALID;
    if (verin && !(o && o->appliquer_verins)) return SEC_ACK_INVALID;
    if (verin && valeur != 0 && o->verins_disponibles && !o->verins_disponibles()) return SEC_ACK_INVALID;   /* PCF8574T muet : rien ne bougerait, refus honnete (l'arret reste accepte) */

    if (verin && valeur == 0) {                         /* arret : passe toujours, meme pendant un essai (T-A8, T-A10) */
        if (l->essai.type == ESSAI_VERIN && l->essai.verin == v) essai_arreter(l, now);
        return SEC_ACK_OK;
    }
    if (logique_cycle_actif(l)) return SEC_ACK_BUSY;    /* un seul essai a la fois, et jamais pendant un tri, un compactage ou un homing (T-A10) */

    switch (actionneur) {
    case ESSAI_ACT_CHARIOT:
        /* Chariot reference : la cible doit rester dans la course. Non reference (position inconnue) : essai autorise, sans butee logicielle (T-A4). */
        if (!o->chariot_deplacer_relatif(valeur, ESSAI_CHARIOT_V_MM_S, securite_est_reference(l->sec))) return SEC_ACK_INVALID;
        securite_set_reference(l->sec, false);          /* T-A12 : la reference n'est perdue que si l'essai est accepte */
        tri_set_reference(&l->tri, false);
        l->essai = (essai_t){ .type = ESSAI_CHARIOT, .t0_ms = now, .duree_ms = duree_ms };
        break;
    case ESSAI_ACT_SERVO:
        if (l->tri.fond_a_fermer) return SEC_ACK_BUSY;  /* le tri doit d'abord refermer le fond apres un defaut */
        o->servo_aller((int)valeur);
        l->servo_envoye = (int)valeur;
        l->essai = (essai_t){ .type = ESSAI_SERVO, .angle_deg = (int)valeur, .t0_ms = now, .duree_ms = duree_ms };
        break;
    default: {                                          /* verins : 1 = descendre = sens 1 (comme la sortie du compactage), -1 = monter = sens 2 [PROPOSITION : a confirmer avec la table de verite] */
        const garde_resultat_t r = garde_verin_demander(securite_garde(l->sec), v, valeur > 0 ? VERIN_SENS_1 : VERIN_SENS_2, l->interdits, now);
        if (r == GARDE_REFUSE_INVERSION || r == GARDE_REFUSE_AUTRE_VERIN || r == GARDE_REFUSE_BUDGET) return SEC_ACK_BUSY;     /* temporaire */
        if (r != GARDE_OK) return SEC_ACK_INVALID;
        l->essai = (essai_t){ .type = ESSAI_VERIN, .verin = v, .t0_ms = now, .duree_ms = duree_ms };
        break;
    }
    }
    l->sec->cycle_actif = true;                         /* evite qu'une 2e commande passe avant le prochain pas */
    return SEC_ACK_OK;
}

static sec_ack_t essai_demarrer(logique_t *l, int actionneur, int32_t valeur, uint32_t duree_ms, uint32_t now)
{
    return essai_demarrer_ex(l, actionneur, valeur, duree_ms, now, true);
}

sec_ack_t logique_banc_verin(logique_t *l, int verin, verin_sens_t sens, uint32_t now_ms)
{
    if ((verin != SEC_VERIN_PLASTIQUE && verin != SEC_VERIN_NON_RECYCLABLE) || (sens != VERIN_SENS_1 && sens != VERIN_SENS_2)) return SEC_ACK_INVALID;
    const int actionneur = (verin == SEC_VERIN_PLASTIQUE) ? ESSAI_ACT_VERIN_PLASTIQUE : ESSAI_ACT_VERIN_NON_RECYCLABLE;
    const sec_ack_t ack = securite_evaluer(l->sec, &(sec_commande_t){ SEC_CMD_TEST_ACTUATOR, actionneur }, now_ms);   /* memes regles que l'essai : MAINTENANCE, pas d'urgence */
    if (ack != SEC_ACK_OK) return ack;
    return essai_demarrer_ex(l, actionneur, sens == VERIN_SENS_1 ? 1 : -1, SEC_VERIN_MARCHE_MAX_MS, now_ms, false);     /* duree de la garde : la marche s'arrete a l'arret demande ou a la limite */
}

static sec_ack_t ack_tri(tri_resultat_t r) {
    switch (r) {
    case TRI_OK: return SEC_ACK_OK;
    case TRI_REFUSE_BAC: return SEC_ACK_INVALID;
    case TRI_REFUSE_OCCUPE: return SEC_ACK_BUSY;
    case TRI_REFUSE_NON_REFERENCE: return SEC_ACK_REFUSED_NOT_HOMED;
    case TRI_REFUSE_URGENCE: return SEC_ACK_REFUSED_EMERGENCY;
    }
    return SEC_ACK_INVALID;
}

sec_ack_t logique_commande(logique_t *l, const logique_cmd_t *cmd, uint32_t now_ms) {
    const sec_commande_t *c = &cmd->base;
    sec_ack_t ack = securite_evaluer(l->sec, c, now_ms);
    if (ack != SEC_ACK_OK) return ack;

    switch (c->type) {
    case SEC_CMD_SORT_WASTE:
        ack = ack_tri(tri_demarrer(&l->tri, (tri_bac_t)c->param, l->interdits, now_ms));
        if (ack == SEC_ACK_OK) l->sec->cycle_actif = true;      /* evite qu'une 2e commande passe avant le prochain pas */
        return ack;
    case SEC_CMD_START_COMPACTION: {
        const int v = (c->param == 1) ? SEC_VERIN_PLASTIQUE : SEC_VERIN_NON_RECYCLABLE;
        if (garde_verin_demander(securite_garde(l->sec), v, VERIN_SENS_1, l->interdits, now_ms) != GARDE_OK) {
            if (l->sec->cycles_seq[v] > 0) l->sec->cycles_seq[v]--;   /* securite_evaluer l'avait compte */
            return SEC_ACK_BUSY;
        }
        const plan_compactage_t plan = securite_plan_compactage(l->sec, v);     /* valide : securite_evaluer l'a verifie */
        l->compactage_sortie_ms = plan.sortie_ms;
        l->compactage_retour_ms = plan.retour_ms;
        l->compactage = COMPACTAGE_SORTIE;
        l->compactage_verin = v;
        l->t_compactage_ms = now_ms;
        l->sec->cycle_actif = true;
        return SEC_ACK_OK;
    }
    case SEC_CMD_HOME:                      /* securite_pas rendra HOMING_DEMANDE ; le chariot n'est plus reference */
        tri_reinitialiser(&l->tri, now_ms);
        securite_set_reference(l->sec, false);
        l->servo_envoye = -1;               /* l'ordre "fond ferme" eventuel doit etre renvoye */
        return SEC_ACK_OK;
    case SEC_CMD_ABORT_CYCLE:
        l->abort_demande = true;
        return SEC_ACK_OK;
    case SEC_CMD_EMERGENCY_STOP: case SEC_CMD_CLEAR_EMERGENCY: case SEC_CMD_SET_MODE:
        return SEC_ACK_OK;                  /* effets deja appliques a l'etat de securite */
    case SEC_CMD_TEST_ACTUATOR:             /* securite_evaluer a verifie : MAINTENANCE, actionneur 1 a 4, pas d'urgence */
        return essai_demarrer(l, c->param, cmd->valeur, cmd->duree_ms, now_ms);
    case SEC_CMD_SET_OUTPUT:                /* securite_evaluer n'a laisse passer que OUTPUT_LIGHT (barre LED, DO2) */
        l->eclairage_demande = (cmd->valeur != 0);
        l->t_eclairage_ms = now_ms;
        return SEC_ACK_OK;
    case SEC_CMD_SET_LED:                   /* led_id = param ; valeur = 0xRRGGBB (logique_pb a deja refuse un composant > 255) */
        if (!l->ops || !l->ops->appliquer_led) return SEC_ACK_INVALID;          /* LED non pilotee */
        return led_etat_demander(&l->led, (uint32_t)c->param, ((uint32_t)cmd->valeur >> 16) & 0xFFu, ((uint32_t)cmd->valeur >> 8) & 0xFFu, (uint32_t)cmd->valeur & 0xFFu)
               ? SEC_ACK_OK : SEC_ACK_INVALID;
    case SEC_CMD_SET_CHARGE_PORT:           /* port 1 seul : un relais (DO3) pour les 2 convertisseurs */
        l->charge_demande = (cmd->valeur != 0);
        l->t_charge_ms = now_ms;
        return SEC_ACK_OK;
    default:
        return (l->ops && l->ops->commande_autre) ? l->ops->commande_autre(cmd) : SEC_ACK_INVALID;
    }
}

void logique_pas(logique_t *l, uint32_t now) {
    const logique_ops_t *o = l->ops;

    /* 1. sequenceur de compactage et essai de maintenance (avant la securite : la demande de marche est appliquee dans le meme cycle) */
    compactage_pas(l, now);
    essai_pas(l, now);

    /* 2. securite */
    sec_entrees_t in;
    in.di1_circuit_ferme = (o && o->di1_circuit_ferme) ? o->di1_circuit_ferme() : true;
    in.cycle_actif = logique_cycle_actif(l);
    in.heartbeat_cm5_recu = l->hb_cm5_recu;
    l->hb_cm5_recu = false;
    sec_sorties_t s = securite_pas(l->sec, now, &in);
    l->interdits = s.actionneurs_interdits;

    if (o) {
        if (o->reset_cm5) o->reset_cm5(s.reset_cm5_actif);
        if (o->coupure_puissance) o->coupure_puissance(s.coupure_puissance);
        if (o->afficher_hors_service) o->afficher_hors_service(s.hors_service);
        if (o->appliquer_led) {                     /* urgence rouge > CM5 muet magenta > demande du CM5 ; reecrite tant que l'ecriture echoue */
            uint8_t canaux = 0;
            if (led_etat_a_ecrire(&l->led, s.urgence_active, s.hors_service, &canaux))
                led_etat_ecrit(&l->led, canaux, o->appliquer_led((canaux & 4u) != 0, (canaux & 2u) != 0, (canaux & 1u) != 0));
        }
    }

    /* 3. arret des cycles */
    const bool arret = s.actionneurs_interdits || (s.evenements & SEC_EVT_ARRET_CYCLE) || l->abort_demande;
    if (arret) { compactage_arreter(l); essai_arreter(l, now); }

    /* 4. homing : arrete (reference perdue) si urgence, CM5 muet ou ABORT_CYCLE ; sinon lance s'il est demande */
    if (arret && l->homing_en_cours) {
        if (o && o->chariot_arreter) o->chariot_arreter();
        homing_abandonner(l);
    }
    if (!arret && (s.evenements & SEC_EVT_HOMING_DEMANDE) && !l->homing_en_cours && o && o->homing_lancer) {
        l->homing_en_cours = true;
        o->homing_lancer();
    }

    /* 5. tri : la reference de securite l'emporte (urgence, HOME) */
    if (!securite_est_reference(l->sec) && l->tri.reference) tri_set_reference(&l->tri, false);
    const bool fini = l->ordre_chariot_emis && o && o->chariot_arrive && o->chariot_arrive();
    const tri_etat_t etat_avant = l->tri.etat;
    tri_sortie_t t = tri_pas(&l->tri, now, fini, arret);
    if (etat_avant != TRI_REPOS && etat_avant != TRI_DEFAUT) {      /* un tri etait en cours : resultat du cycle */
        if (l->tri.etat == TRI_REPOS) l->dernier_tri = LOG_RES_OK;
        else if (l->tri.etat == TRI_DEFAUT) {
            if (arret) l->dernier_tri = LOG_RES_ABANDON;                                        /* urgence, CM5 muet, ABORT_CYCLE */
            else { l->dernier_tri = LOG_RES_DELAI; l->evt_logique |= LOGIQUE_EVT_CHARIOT_DELAI; }   /* delai de deplacement depasse */
        }
    }
    if (l->abort_demande) {
        tri_reinitialiser(&l->tri, now);
        securite_set_reference(l->sec, false);
        l->servo_envoye = -1;
        l->abort_demande = false;
    }
    if (l->tri.etat != l->etat_tri_vu) { l->etat_tri_vu = l->tri.etat; l->ordre_chariot_emis = false; }
    if (o) {
        if (t.arreter) { if (o->chariot_arreter) o->chariot_arreter(); l->ordre_chariot_emis = false; }
        else if (t.deplacer && !l->ordre_chariot_emis) {
            if (o->chariot_deplacer) o->chariot_deplacer(t.cible_mm);
            l->ordre_chariot_emis = true;
        }
        if (t.servo && t.servo_deg != l->servo_envoye) {
            if (o->servo_aller) o->servo_aller(t.servo_deg);
            l->servo_envoye = t.servo_deg;
        }
    }

    /* 6. verins : ecriture seulement si l'ordre change (ou si la derniere ecriture a echoue) */
    if (o && o->appliquer_verins) {
        bool change = !l->verins_connus;
        for (int i = 0; i < GARDE_NB_VERINS; i++) if (s.verins.sens[i] != l->verins_appliques[i]) change = true;
        if (change && o->appliquer_verins(s.verins.sens)) {
            for (int i = 0; i < GARDE_NB_VERINS; i++) l->verins_appliques[i] = s.verins.sens[i];
            l->verins_connus = true;
        }
    }

    /* 7. barre LED (DO2) et charge USB (DO3) : coupees si urgence ou CM5 muet, au bout de la duree maximale, et la barre en VIDAGE */
    if (l->eclairage_demande && (securite_mode(l->sec) == SEC_MODE_VIDAGE || ecoule(now, l->t_eclairage_ms, ECLAIRAGE_DUREE_MAX_MS))) l->eclairage_demande = false;
    if (l->charge_demande && ecoule(now, l->t_charge_ms, CHARGE_DUREE_MAX_MS)) l->charge_demande = false;
    if (o && o->eclairage) {
        const bool v = logique_eclairage_voulu(l);
        if ((!l->eclairage_connu || v != l->eclairage_applique) && o->eclairage(v)) { l->eclairage_applique = v; l->eclairage_connu = true; }
    }
    if (o && o->charge_usb) {
        const bool v = logique_charge_voulue(l);
        if ((!l->charge_connu || v != l->charge_applique) && o->charge_usb(v)) { l->charge_applique = v; l->charge_connu = true; }
    }

    /* 8. evenements vers le CM5 */
    const uint32_t evt = s.evenements | l->evt_logique;
    l->evt_logique = 0;
    if (evt && o && o->publier_evenements) o->publier_evenements(evt);
}

bool logique_eclairage_voulu(const logique_t *l) { return l->eclairage_demande && !l->interdits; }
bool logique_charge_voulue(const logique_t *l) { return l->charge_demande && !l->interdits; }

void logique_activite(const logique_t *l, logique_activite_t *a) {
    memset(a, 0, sizeof *a);
    a->mode = securite_mode(l->sec);
    a->homed = securite_est_reference(l->sec);
    a->tri_etat = l->tri.etat;
    a->tri_bac = (l->tri.etat == TRI_REPOS) ? TRI_BAC_AUCUN : l->tri.bac;
    a->compactage = l->compactage;
    if (l->compactage != COMPACTAGE_REPOS) {
        a->compactage_bac = (l->compactage_verin == SEC_VERIN_PLASTIQUE) ? 1 : 3;
        a->compactage_cycle = l->sec->cycles_seq[l->compactage_verin];
    }
    a->dernier_tri = l->dernier_tri;
    a->dernier_compactage = l->dernier_compactage;
}
