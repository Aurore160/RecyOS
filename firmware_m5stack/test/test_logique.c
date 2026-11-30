/* Test PC de logique.c : securite + tri + compactage branches sur des faux pilotes. */
#include <stdio.h>
#include <string.h>
#include "logique.h"
#include "config_led.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

static bool f_reset, f_coupure, f_hs, f_arrive, f_di1 = true;
static int n_dep, n_arret, n_servo, n_home, n_verins, last_servo, last_cible;
static verin_sens_t f_sens[2];
static uint32_t f_evt;
static bool f_verins_ok = true;

static void reset_cm5(bool a) { f_reset = a; }
static void coupure(bool a) { f_coupure = a; }
static void hs(bool a) { f_hs = a; }
static bool verins(const verin_sens_t s[2]) { if (!f_verins_ok) return false; n_verins++; f_sens[0] = s[0]; f_sens[1] = s[1]; return true; }
static void dep(int32_t c) { n_dep++; last_cible = (int)c; f_arrive = false; }
static void arret(void) { n_arret++; }
static bool arrive(void) { return f_arrive; }
static void servo(int a) { n_servo++; last_servo = a; }
static void home(void) { n_home++; }
static bool di1(void) { return f_di1; }
static void evt(uint32_t e) { f_evt |= e; }
static sec_ack_t autre(const logique_cmd_t *c) { (void)c; return SEC_ACK_OK; }
static bool f_lum, f_usb; static int n_lum, n_usb; static bool f_lum_ok = true;
static bool lum(bool a) { if (!f_lum_ok) return false; f_lum = a; n_lum++; return true; }
static bool usb(bool a) { f_usb = a; n_usb++; return true; }

static int n_rel, last_delta, last_rel_v; static bool last_rel_borne, f_rel_ok = true;
static bool rel(int32_t d, uint32_t v, bool borne) { if (!f_rel_ok) return false; n_rel++; last_delta = (int)d; last_rel_v = (int)v; last_rel_borne = borne; f_arrive = false; return true; }

static int n_led, led_r, led_v, led_b; static bool f_led_ok = true;
static bool led_f(bool r, bool v, bool b) { n_led++; if (!f_led_ok) return false; led_r = r; led_v = v; led_b = b; return true; }

static bool f_vdisp = true;
static bool vdisp(void) { return f_vdisp; }

static const logique_ops_t OPS = { reset_cm5, coupure, hs, verins, dep, arret, arrive, servo, home, lum, usb, di1, evt, autre, rel, led_f, vdisp };
static const logique_ops_t OPS_SANS = { reset_cm5, coupure, hs, NULL, dep, arret, arrive, NULL, home, lum, usb, di1, evt, autre, NULL, NULL, NULL };   /* verins, servo, essai du chariot et LED non branches */

static securite_t S; static logique_t L; static uint32_t T;

static void tout_zero(void) { f_lum = f_usb = false; n_lum = n_usb = 0; f_lum_ok = true; f_reset = f_coupure = f_hs = f_arrive = false; f_di1 = true; n_dep = n_arret = n_servo = n_home = n_verins = 0;
    last_servo = last_cible = -1; memset(f_sens, 0, sizeof f_sens); f_evt = 0; f_verins_ok = true; n_rel = 0; last_delta = last_rel_v = 0; last_rel_borne = false; f_rel_ok = true;
    n_led = 0; led_r = led_v = led_b = -1; f_led_ok = true; f_vdisp = true; }

/* demarre avec un CM5 vivant et un chariot reference */
static void depart(void) {
    tout_zero(); T = 0;
    securite_instance_init(&S, T);
    logique_init(&L, &OPS, &S, T);
    securite_set_course(&S, SEC_VERIN_PLASTIQUE, 50000);            /* courses mesurees (la config livree : non mesurees) */
    securite_set_course(&S, SEC_VERIN_NON_RECYCLABLE, 50000);
    for (int i = 0; i < 5; i++) { logique_heartbeat_cm5_recu(&L); T += 100; logique_pas(&L, T); }
    logique_homing_termine(&L, true);
}
static void avance(uint32_t ms) { uint32_t fin = T + ms; while (T < fin) { T += 100; if ((T % 1000) == 0) logique_heartbeat_cm5_recu(&L); logique_pas(&L, T); } }
static sec_ack_t cmd(sec_cmd_t t, int p) { logique_cmd_t c = { { t, p }, 0, 0 }; return logique_commande(&L, &c, T); }
static sec_ack_t essai(int act, int v, uint32_t duree) { logique_cmd_t c = { { SEC_CMD_TEST_ACTUATOR, act }, v, duree }; return logique_commande(&L, &c, T); }
static void maintenance(void) { CHECK(cmd(SEC_CMD_SET_MODE, SEC_MODE_MAINTENANCE) == SEC_ACK_OK); avance(100); }
static sec_ack_t cmdv(sec_cmd_t t, int p, int v) { logique_cmd_t c = { { t, p }, v, 0 }; return logique_commande(&L, &c, T); }

int main(void) {
    /* 1. repos : relais ecrits une fois a l'etat de repos */
    depart();
    CHECK(n_verins == 1 && f_sens[0] == VERIN_ARRET && f_sens[1] == VERIN_ARRET);
    CHECK(!f_reset && !f_coupure && !f_hs);

    /* 2. tri complet : bac 1 */
    CHECK(cmd(SEC_CMD_SORT_WASTE, 1) == SEC_ACK_OK);
    CHECK(cmd(SEC_CMD_SORT_WASTE, 3) == SEC_ACK_BUSY);          /* 2e commande dans la meme fenetre */
    CHECK(logique_cycle_actif(&L));
    avance(100);
    CHECK(n_dep == 1 && last_cible == tri_position_bac_mm(TRI_BAC_PLASTIQUE));
    avance(500);
    CHECK(n_dep == 1);                                          /* ordre emis une seule fois */
    f_arrive = true; avance(100);
    avance(3000);
    CHECK(n_servo >= 1);
    for (int i = 0; i < 400 && logique_cycle_actif(&L); i++) { avance(100); if (n_dep == 2 || L.tri.etat == TRI_RETOUR) f_arrive = true; }
    CHECK(!logique_cycle_actif(&L) && L.tri.etat == TRI_REPOS);
    CHECK(securite_est_reference(&S));

    /* 3. ABORT_CYCLE pendant un tri : arret, plus de reference, HOME obligatoire */
    depart();
    CHECK(cmd(SEC_CMD_SORT_WASTE, 2) == SEC_ACK_OK);
    avance(300);
    CHECK(cmd(SEC_CMD_ABORT_CYCLE, 0) == SEC_ACK_OK);
    avance(200);
    CHECK(n_arret >= 1 && L.tri.etat == TRI_REPOS && !securite_est_reference(&S) && !L.tri.reference);
    CHECK(cmd(SEC_CMD_SORT_WASTE, 2) == SEC_ACK_REFUSED_NOT_HOMED);
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_OK);
    avance(200);
    CHECK(n_home == 1 && L.homing_en_cours && logique_cycle_actif(&L));
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_BUSY);
    logique_homing_termine(&L, true);
    avance(100);
    CHECK(cmd(SEC_CMD_SORT_WASTE, 2) == SEC_ACK_OK);

    /* 4. silence du CM5 : actionneurs coupes, Hors service, reset G41, tri en defaut */
    depart();
    CHECK(cmd(SEC_CMD_SORT_WASTE, 1) == SEC_ACK_OK);
    avance(300);
    for (uint32_t i = 0; i < 70; i++) { T += 100; logique_pas(&L, T); }   /* 7 s sans heartbeat */
    CHECK(f_hs);
    CHECK(L.tri.etat == TRI_DEFAUT && n_arret >= 1);
    CHECK(f_evt & SEC_EVT_CM5_SILENCE);
    CHECK(!logique_cycle_actif(&L));                                      /* DEFAUT ne bloque pas HOME */
    CHECK(!securite_est_reference(&S));

    /* 5. compactage : sortie, pause, rentree d'apres le plan (course 50 s -> 52,5 s par sens) ; un seul verin */
    depart();
    const plan_compactage_t P = securite_plan_compactage(&S, SEC_VERIN_PLASTIQUE);
    CHECK(P.valide && P.complet && P.sortie_ms == 52500 && P.retour_ms == 52500);
    CHECK(cmd(SEC_CMD_START_COMPACTION, 1) == SEC_ACK_OK);
    avance(100);
    CHECK(f_sens[SEC_VERIN_PLASTIQUE] == VERIN_SENS_1 && f_sens[SEC_VERIN_NON_RECYCLABLE] == VERIN_ARRET);
    CHECK(cmd(SEC_CMD_START_COMPACTION, 3) == SEC_ACK_BUSY);
    CHECK(cmd(SEC_CMD_SORT_WASTE, 1) == SEC_ACK_BUSY);
    avance(P.sortie_ms - 1000);
    CHECK(f_sens[SEC_VERIN_PLASTIQUE] == VERIN_SENS_1);              /* toujours en sortie avant la duree du plan */
    avance(1500);
    CHECK(f_sens[SEC_VERIN_PLASTIQUE] != VERIN_SENS_1);              /* arret ou deja inverse */
    avance(1000);
    CHECK(f_sens[SEC_VERIN_PLASTIQUE] == VERIN_SENS_2);
    avance(P.retour_ms - 1500);
    CHECK(f_sens[SEC_VERIN_PLASTIQUE] == VERIN_SENS_2);
    avance(2500);
    CHECK(f_sens[SEC_VERIN_PLASTIQUE] == VERIN_ARRET && L.compactage == COMPACTAGE_REPOS);
    CHECK(S.garde.v[SEC_VERIN_PLASTIQUE].nb_seg >= 2);               /* aucune coupure par la garde : la marche a ete menee jusqu'au bout */

    /* 5b. course partielle (60 s mesures) : sortie 52,38 s, rentree 57,62 s, total <= 110 s */
    depart();
    securite_set_course(&S, SEC_VERIN_NON_RECYCLABLE, 60000);
    CHECK(cmd(SEC_CMD_START_COMPACTION, 3) == SEC_ACK_OK);
    CHECK(L.compactage_sortie_ms == 52380 && L.compactage_retour_ms == 57618);
    avance(52380 + 300 + 57618 + 500);
    CHECK(L.compactage == COMPACTAGE_REPOS && f_sens[SEC_VERIN_NON_RECYCLABLE] == VERIN_ARRET);

    /* 5c. course non mesuree : compactage refuse, rien ne bouge */
    depart();
    S.course_ms[SEC_VERIN_PLASTIQUE] = 0;
    CHECK(cmd(SEC_CMD_START_COMPACTION, 1) == SEC_ACK_INVALID);
    avance(300);
    CHECK(L.compactage == COMPACTAGE_REPOS && f_sens[0] == VERIN_ARRET);

    /* 6. ABORT pendant le compactage : verin a l'arret */
    depart();
    CHECK(cmd(SEC_CMD_START_COMPACTION, 3) == SEC_ACK_OK);
    avance(5000);
    CHECK(f_sens[SEC_VERIN_NON_RECYCLABLE] == VERIN_SENS_1);
    CHECK(cmd(SEC_CMD_ABORT_CYCLE, 0) == SEC_ACK_OK);
    avance(300);
    CHECK(f_sens[SEC_VERIN_NON_RECYCLABLE] == VERIN_ARRET && L.compactage == COMPACTAGE_REPOS);

    /* 7. ecriture des relais echouee : re-essayee au cycle suivant */
    depart();
    f_verins_ok = false;
    CHECK(cmd(SEC_CMD_START_COMPACTION, 1) == SEC_ACK_OK);
    avance(300);
    CHECK(f_sens[0] == VERIN_ARRET);
    f_verins_ok = true;
    avance(100);
    CHECK(f_sens[SEC_VERIN_PLASTIQUE] == VERIN_SENS_1);

    /* 8. commandes sans effet ici : deleguees, ou INVALID si non branchees */
    depart();
    { logique_ops_t o2 = OPS; o2.commande_autre = NULL; logique_init(&L, &o2, &S, T); CHECK(cmd(SEC_CMD_READ_SENSORS, 0) == SEC_ACK_INVALID); }   /* READ_SENSORS : INVALID si non branchee */

    /* 9. barre LED (DO2) : decisions CTO du 25/11 */
    depart();
    CHECK(n_lum == 1 && !f_lum);                                  /* eteinte au demarrage */
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 1, 1) == SEC_ACK_INVALID);     /* ventilateur */
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 1) == SEC_ACK_OK);          /* mode normal : autorisee */
    avance(100);
    CHECK(f_lum);
    n_lum = 0; avance(1000); CHECK(n_lum == 0);                   /* ecrite seulement au changement */
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 0) == SEC_ACK_OK);
    avance(100);
    CHECK(!f_lum);
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 1) == SEC_ACK_OK);
    avance(ECLAIRAGE_DUREE_MAX_MS + 200);                         /* duree maximale : extinction seule */
    CHECK(!f_lum);
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 1) == SEC_ACK_OK);
    avance(100); CHECK(f_lum);
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK);          /* arret d'urgence : eteinte */
    avance(200); CHECK(!f_lum);
    depart();
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 1) == SEC_ACK_OK);
    avance(100); CHECK(f_lum);
    for (uint32_t i = 0; i < 70; i++) { T += 100; logique_pas(&L, T); }   /* CM5 muet */
    CHECK(!f_lum);
    depart();
    CHECK(cmd(SEC_CMD_SET_MODE, SEC_MODE_VIDAGE) == SEC_ACK_OK);
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 1) == SEC_ACK_REFUSED_MODE);  /* pas en VIDAGE */
    depart();
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 1) == SEC_ACK_OK);
    avance(100); CHECK(f_lum);
    CHECK(cmd(SEC_CMD_SET_MODE, SEC_MODE_VIDAGE) == SEC_ACK_OK);   /* passage en VIDAGE : eteinte, et ne revient pas seule */
    avance(200); CHECK(!f_lum);
    CHECK(cmd(SEC_CMD_SET_MODE, SEC_MODE_NORMAL) == SEC_ACK_OK);
    avance(200); CHECK(!f_lum);
    depart();
    f_lum_ok = false;
    CHECK(cmdv(SEC_CMD_SET_OUTPUT, 2, 1) == SEC_ACK_OK);
    avance(300); CHECK(!f_lum);                                    /* ecriture echouee : re-essayee */
    f_lum_ok = true; avance(100); CHECK(f_lum);

    /* 10. charge USB (DO3) : un seul port logique, un seul relais */
    depart();
    CHECK(cmdv(SEC_CMD_SET_CHARGE_PORT, 2, 1) == SEC_ACK_INVALID);
    CHECK(cmdv(SEC_CMD_SET_CHARGE_PORT, 1, 1) == SEC_ACK_OK);
    avance(100); CHECK(f_usb);
    CHECK(cmdv(SEC_CMD_SET_CHARGE_PORT, 1, 0) == SEC_ACK_OK);
    avance(100); CHECK(!f_usb);
    CHECK(cmdv(SEC_CMD_SET_CHARGE_PORT, 1, 1) == SEC_ACK_OK);
    avance(100); CHECK(f_usb);
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK);
    avance(200); CHECK(!f_usb);
    depart();
    CHECK(cmdv(SEC_CMD_SET_CHARGE_PORT, 1, 1) == SEC_ACK_OK);
    avance(100); CHECK(f_usb);
    avance(CHARGE_DUREE_MAX_MS + 200); CHECK(!f_usb);              /* plafond de securite */

    /* 11. resultats de cycle (ActivityStatus) : OK, ABANDON (abort, urgence), DELAI (chariot) ; compactage OK / ABANDON */
    depart();
    CHECK(L.dernier_tri == LOG_RES_AUCUN && L.dernier_compactage == LOG_RES_AUCUN);
    CHECK(cmd(SEC_CMD_SORT_WASTE, 1) == SEC_ACK_OK);
    { logique_activite_t a; avance(100); logique_activite(&L, &a); CHECK(a.tri_etat == TRI_ALLER_BAC && a.tri_bac == TRI_BAC_PLASTIQUE && a.homed && L.dernier_tri == LOG_RES_AUCUN); }
    f_arrive = true; avance(100);
    for (int i = 0; i < 400 && logique_cycle_actif(&L); i++) { avance(100); if (n_dep == 2 || L.tri.etat == TRI_RETOUR) f_arrive = true; }
    CHECK(L.dernier_tri == LOG_RES_OK && L.dernier_compactage == LOG_RES_AUCUN);
    avance(300);
    CHECK(cmd(SEC_CMD_SORT_WASTE, 2) == SEC_ACK_OK);
    avance(300);
    CHECK(cmd(SEC_CMD_ABORT_CYCLE, 0) == SEC_ACK_OK);
    avance(200); CHECK(L.dernier_tri == LOG_RES_ABANDON);
    depart();
    CHECK(cmd(SEC_CMD_SORT_WASTE, 3) == SEC_ACK_OK);
    avance(300);
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK);
    avance(200); CHECK(L.dernier_tri == LOG_RES_ABANDON && !(f_evt & LOGIQUE_EVT_CHARIOT_DELAI));
    depart();                                                       /* le chariot n'arrive jamais : delai depasse */
    CHECK(cmd(SEC_CMD_SORT_WASTE, 1) == SEC_ACK_OK);
    for (int i = 0; i < 1000 && L.tri.etat != TRI_DEFAUT; i++) avance(100);
    CHECK(L.tri.etat == TRI_DEFAUT && L.dernier_tri == LOG_RES_DELAI && (f_evt & LOGIQUE_EVT_CHARIOT_DELAI));
    f_evt = 0; avance(300); CHECK(!(f_evt & LOGIQUE_EVT_CHARIOT_DELAI));    /* publie une seule fois */
    depart();
    CHECK(cmd(SEC_CMD_START_COMPACTION, 1) == SEC_ACK_OK);
    { logique_activite_t a; avance(100); logique_activite(&L, &a); CHECK(a.compactage != COMPACTAGE_REPOS && a.compactage_bac == 1 && a.compactage_cycle == 1); }
    for (int i = 0; i < 4000 && L.compactage != COMPACTAGE_REPOS; i++) avance(100);
    CHECK(L.compactage == COMPACTAGE_REPOS && L.dernier_compactage == LOG_RES_OK && L.dernier_tri == LOG_RES_AUCUN);
    { logique_activite_t a; logique_activite(&L, &a); CHECK(a.compactage_bac == 0 && a.compactage_cycle == 0); }
    CHECK(cmd(SEC_CMD_START_COMPACTION, 3) == SEC_ACK_OK);
    avance(500);
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK);
    avance(300); CHECK(L.compactage == COMPACTAGE_REPOS && L.dernier_compactage == LOG_RES_ABANDON);

    /* 12. urgence pendant le homing : le chariot est arrete, la reference est perdue, le homing n'est plus en cours */
    depart();
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_OK);
    avance(200);
    CHECK(L.homing_en_cours && n_home == 1);
    { int a0 = n_arret; CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK);
      avance(200);
      CHECK(n_arret > a0 && !L.homing_en_cours && !securite_est_reference(&S) && !L.tri.reference); }
    /* silence du CM5 pendant le homing : meme chose, et aucun nouveau homing tant que les actionneurs sont interdits */
    depart();
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_OK);
    avance(200);
    CHECK(L.homing_en_cours);
    for (uint32_t i = 0; i < 70; i++) { T += 100; logique_pas(&L, T); }
    CHECK(!L.homing_en_cours && !securite_est_reference(&S) && n_arret >= 1 && n_home == 1);


    /* ====== 13. TEST_ACTUATOR (26/11) ====== */
    /* 13a. hors MAINTENANCE : refuse, rien ne bouge */
    depart();
    CHECK(essai(1, 50, 3000) == SEC_ACK_REFUSED_MODE && essai(2, 45, 1000) == SEC_ACK_REFUSED_MODE && essai(3, 1, 1000) == SEC_ACK_REFUSED_MODE);
    CHECK(n_rel == 0 && n_servo == 0 && L.essai.type == ESSAI_AUCUN && securite_est_reference(&S));

    /* 13b. chariot : essai accepte (chariot reference), vitesse et butee, reference perdue, un seul essai, arrivee */
    depart(); maintenance();
    CHECK(essai(1, 50, 3000) == SEC_ACK_OK);
    CHECK(n_rel == 1 && last_delta == 50 && last_rel_v == 25 && last_rel_borne);               /* 25 mm/s ; reference connue : cible bornee a la course */
    CHECK(!securite_est_reference(&S) && !L.tri.reference);                                    /* T-A12 : perdue parce que l'essai est accepte */
    CHECK(logique_cycle_actif(&L) && L.essai.type == ESSAI_CHARIOT);
    CHECK(essai(1, 10, 3000) == SEC_ACK_BUSY && essai(2, 45, 1000) == SEC_ACK_BUSY && n_rel == 1 && n_servo == 0);   /* T-A10 */
    CHECK(cmd(SEC_CMD_SET_MODE, SEC_MODE_NORMAL) == SEC_ACK_BUSY);                              /* pas de sortie de MAINTENANCE pendant l'essai */
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_BUSY);
    avance(1000); CHECK(L.essai.type == ESSAI_CHARIOT && n_arret == 0);
    f_arrive = true; avance(100);
    CHECK(L.essai.type == ESSAI_AUCUN && n_arret == 0 && !logique_cycle_actif(&L));             /* arrive : fin sans arret force */
    CHECK(!securite_est_reference(&S));
    CHECK(essai(1, -20, 2000) == SEC_ACK_OK && n_rel == 2 && last_delta == -20 && !last_rel_borne);   /* position inconnue : sans butee logicielle (T-A4) */

    /* 13c. chariot : echeance sans arrivee -> arret (decision 25/11) */
    depart(); maintenance();
    CHECK(essai(1, 40, 2000) == SEC_ACK_OK);                                                   /* 40 mm : 1 600 + 225 = 1 825 ms au moins */
    avance(1900); CHECK(L.essai.type == ESSAI_CHARIOT && n_arret == 0);
    avance(200); CHECK(L.essai.type == ESSAI_AUCUN && n_arret == 1);

    /* 13d. parametres invalides : INVALID, rien ne bouge et la reference est CONSERVEE (T-A12) */
    depart(); maintenance();
    CHECK(essai(1, 100, 2000) == SEC_ACK_INVALID);              /* duree trop courte : 4 225 ms au moins */
    CHECK(essai(1, 0, 3000) == SEC_ACK_INVALID && essai(1, 101, 5000) == SEC_ACK_INVALID && essai(1, -101, 5000) == SEC_ACK_INVALID);
    CHECK(essai(1, 10, 0) == SEC_ACK_INVALID && essai(1, 10, 5001) == SEC_ACK_INVALID);
    CHECK(n_rel == 0 && securite_est_reference(&S) && L.tri.reference && L.essai.type == ESSAI_AUCUN);
    CHECK(essai(2, 91, 1000) == SEC_ACK_INVALID && essai(2, 180, 1000) == SEC_ACK_INVALID && essai(2, -1, 1000) == SEC_ACK_INVALID && essai(2, 45, 0) == SEC_ACK_INVALID);   /* T-A6 */
    CHECK(n_servo == 0);
    CHECK(essai(3, 2, 1000) == SEC_ACK_INVALID && essai(4, -2, 1000) == SEC_ACK_INVALID && essai(3, 1, 0) == SEC_ACK_INVALID && essai(4, 1, 5001) == SEC_ACK_INVALID);
    avance(200); CHECK(f_sens[0] == VERIN_ARRET && f_sens[1] == VERIN_ARRET);
    /* pilote qui refuse (hors course, homing, pilote absent) : INVALID, reference conservee */
    f_rel_ok = false; CHECK(essai(1, 10, 3000) == SEC_ACK_INVALID && securite_est_reference(&S) && L.essai.type == ESSAI_AUCUN);
    /* actionneurs non branches */
    L.ops = &OPS_SANS;
    CHECK(essai(1, 10, 3000) == SEC_ACK_INVALID && essai(2, 45, 1000) == SEC_ACK_INVALID && essai(3, 1, 1000) == SEC_ACK_INVALID && essai(4, -1, 1000) == SEC_ACK_INVALID);
    CHECK(essai(3, 0, 0) == SEC_ACK_INVALID && L.essai.type == ESSAI_AUCUN && securite_est_reference(&S));

    /* 13e. servo : angle maintenu duration_ms puis retour a 0 (T-A7) */
    depart(); maintenance();
    CHECK(essai(2, 60, 1500) == SEC_ACK_OK && n_servo == 1 && last_servo == 60 && L.essai.type == ESSAI_SERVO);
    CHECK(securite_est_reference(&S));                                                         /* le servo ne fait pas perdre la reference */
    CHECK(essai(2, 30, 1000) == SEC_ACK_BUSY && n_servo == 1);
    avance(1400); CHECK(L.essai.type == ESSAI_SERVO && last_servo == 60);
    avance(200); CHECK(L.essai.type == ESSAI_AUCUN && last_servo == 0 && n_servo == 2 && L.servo_envoye == 0);
    CHECK(essai(2, 90, 500) == SEC_ACK_OK && last_servo == 90);                                 /* 90 : butee comprise */
    CHECK(essai(2, 0, 500) == SEC_ACK_BUSY);
    avance(700); CHECK(L.essai.type == ESSAI_AUCUN && last_servo == 0);

    /* 13f. servo : ABORT_CYCLE referme tout de suite ; urgence : le fond reste en place puis se referme apres l'urgence */
    depart(); maintenance();
    CHECK(essai(2, 70, 4000) == SEC_ACK_OK); avance(300);
    CHECK(cmd(SEC_CMD_ABORT_CYCLE, 0) == SEC_ACK_OK); avance(200);
    CHECK(L.essai.type == ESSAI_AUCUN && last_servo == 0);
    depart(); maintenance();
    CHECK(essai(2, 70, 4000) == SEC_ACK_OK); avance(300);
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK); avance(300);
    CHECK(L.essai.type == ESSAI_AUCUN && last_servo == 70 && L.tri.fond_a_fermer);             /* aucun mouvement pendant l'urgence */
    CHECK(essai(2, 45, 1000) == SEC_ACK_REFUSED_EMERGENCY);
    CHECK(cmd(SEC_CMD_CLEAR_EMERGENCY, 0) == SEC_ACK_OK); avance(1000);
    CHECK(last_servo == 0 && !L.tri.fond_a_fermer);                                            /* refermé par le tri des que les actionneurs sont autorises */
    /* sortie de MAINTENANCE (fin automatique) : l'essai s'arrete, le fond se referme */
    depart(); maintenance();
    CHECK(essai(2, 70, 4000) == SEC_ACK_OK); avance(300);
    S.mode = SEC_MODE_NORMAL; avance(100);
    CHECK(L.essai.type == ESSAI_AUCUN && last_servo == 0);
    /* fond a refermer apres un defaut de tri : l'essai du servo attend (BUSY) */
    depart(); maintenance(); L.tri.fond_a_fermer = true;
    CHECK(essai(2, 45, 1000) == SEC_ACK_BUSY && n_servo == 0);

    /* 13g. chariot pendant un defaut de tri (diagnostic) : autorise ; pendant un homing : BUSY */
    depart(); maintenance(); L.tri.etat = TRI_DEFAUT;
    CHECK(essai(1, 10, 1000) == SEC_ACK_OK);
    depart(); maintenance();
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_OK); avance(200);
    CHECK(L.homing_en_cours && essai(1, 10, 1000) == SEC_ACK_BUSY && essai(2, 45, 1000) == SEC_ACK_BUSY && n_rel == 0);

    /* 13h. chariot : urgence ou ABORT_CYCLE coupent l'essai */
    depart(); maintenance();
    CHECK(essai(1, 60, 4000) == SEC_ACK_OK); avance(300);
    { int a0 = n_arret; CHECK(cmd(SEC_CMD_ABORT_CYCLE, 0) == SEC_ACK_OK); avance(200); CHECK(L.essai.type == ESSAI_AUCUN && n_arret > a0); }
    depart(); maintenance();
    CHECK(essai(1, 60, 4000) == SEC_ACK_OK); avance(300);
    { int a0 = n_arret; CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK); avance(200); CHECK(L.essai.type == ESSAI_AUCUN && n_arret > a0 && !securite_est_reference(&S)); }

    /* 13i. silence du CM5 : l'essai du servo est coupe sans mouvement (la liaison est perdue), pas de retour a 0 avant la reprise */
    depart(); maintenance(); avance(1000);                       /* dernier heartbeat a T = 1000 : silence declare a 6 000 ms, avant l'echeance de l'essai (6 500 ms) */
    CHECK(essai(2, 45, 5000) == SEC_ACK_OK);
    for (int i = 0; i < 48; i++) { T += 100; logique_pas(&L, T); }
    CHECK(L.interdits && L.essai.type == ESSAI_AUCUN && last_servo == 45 && L.tri.fond_a_fermer);

    /* 13j. verins : marche duration_ms a travers la garde, puis arret (verins branches) */
    depart(); maintenance();
    CHECK(essai(3, 1, 2000) == SEC_ACK_OK && L.essai.type == ESSAI_VERIN);
    avance(200); CHECK(f_sens[0] == VERIN_SENS_1 && f_sens[1] == VERIN_ARRET);
    CHECK(essai(4, 1, 1000) == SEC_ACK_BUSY && essai(3, -1, 1000) == SEC_ACK_BUSY);            /* un seul essai a la fois */
    avance(1700); CHECK(f_sens[0] == VERIN_SENS_1 && L.essai.type == ESSAI_VERIN);
    avance(200); CHECK(f_sens[0] == VERIN_ARRET && L.essai.type == ESSAI_AUCUN);
    CHECK(essai(3, -1, 1000) == SEC_ACK_BUSY);                                                  /* inversion avant la pause de 300 ms de la garde : temporaire */
    avance(400);
    CHECK(essai(3, -1, 1000) == SEC_ACK_OK); avance(200); CHECK(f_sens[0] == VERIN_SENS_2);
    avance(1000); CHECK(f_sens[0] == VERIN_ARRET && L.essai.type == ESSAI_AUCUN);
    CHECK(securite_est_reference(&S));                                                          /* les verins ne font pas perdre la reference */

    /* 13k. verins : « arreter » (value 0) coupe tout de suite, passe meme pendant un essai ; sans essai c'est un succes sans effet */
    depart(); maintenance();
    CHECK(essai(4, -1, 5000) == SEC_ACK_OK); avance(500); CHECK(f_sens[1] == VERIN_SENS_2);
    CHECK(essai(3, 0, 0) == SEC_ACK_OK); avance(100); CHECK(f_sens[1] == VERIN_SENS_2 && L.essai.type == ESSAI_VERIN);   /* l'autre verin : l'essai continue */
    CHECK(essai(4, 0, 0) == SEC_ACK_OK); avance(100); CHECK(f_sens[1] == VERIN_ARRET && L.essai.type == ESSAI_AUCUN);
    CHECK(essai(4, 0, 0) == SEC_ACK_OK && f_sens[1] == VERIN_ARRET);

    /* 13l. verins : urgence pendant l'essai -> coupes par la garde ; ABORT_CYCLE aussi */
    depart(); maintenance();
    CHECK(essai(3, 1, 5000) == SEC_ACK_OK); avance(500); CHECK(f_sens[0] == VERIN_SENS_1);
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK); avance(200);
    CHECK(f_sens[0] == VERIN_ARRET && L.essai.type == ESSAI_AUCUN);
    depart(); maintenance();
    CHECK(essai(4, 1, 5000) == SEC_ACK_OK); avance(500); CHECK(f_sens[1] == VERIN_SENS_1);
    CHECK(cmd(SEC_CMD_ABORT_CYCLE, 0) == SEC_ACK_OK); avance(200);
    CHECK(f_sens[1] == VERIN_ARRET && L.essai.type == ESSAI_AUCUN);

    /* 13m. budget de marche de la garde : l'essai reste soumis aux memes limites que le compactage (refus temporaire = BUSY) */
    depart(); maintenance();
    { int ok = 0, busy = 0;
      for (int i = 0; i < 40 && busy == 0; i++) {
          sec_ack_t a = essai(3, (i % 2) ? -1 : 1, 5000);
          if (a == SEC_ACK_OK) { ok++; avance(5500); avance(400); } else if (a == SEC_ACK_BUSY) busy++; else CHECK(false);
      }
      CHECK(ok >= 20 && busy == 1);                              /* 120 s de marche par fenetre de 20 min : au plus 24 essais de 5 s */
      CHECK(f_sens[0] == VERIN_ARRET); }

    /* 13n. les commandes qui precedent n'ont pas casse le tri : cycle complet apres un essai de chariot et HOME */
    depart(); maintenance();
    CHECK(essai(1, 30, 2000) == SEC_ACK_OK); f_arrive = true; avance(200);
    CHECK(cmd(SEC_CMD_SET_MODE, SEC_MODE_NORMAL) == SEC_ACK_REFUSED_NOT_HOMED);                 /* reference perdue : HOME d'abord (spec v0.6 §8) */
    logique_homing_termine(&L, true);
    CHECK(cmd(SEC_CMD_SET_MODE, SEC_MODE_NORMAL) == SEC_ACK_OK);

    /* 14. SET_LED : LED RGB interne, trois canaux tout-ou-rien. led_id valide = LED_ID_VALIDE ; valeur = 0xRRGGBB. Priorite : urgence (rouge) > CM5 muet (magenta) > demande */
    depart(); avance(100);
    CHECK(n_led >= 1 && led_r == 0 && led_v == 0 && led_b == 0);                          /* par defaut : eteinte */
    CHECK(cmdv(SEC_CMD_SET_LED, LED_ID_VALIDE, 0x00FF00) == SEC_ACK_OK); avance(100);
    CHECK(led_r == 0 && led_v == 1 && led_b == 0);                                        /* vert */
    { int n = n_led; avance(500); CHECK(n_led == n); }                                    /* niveau inchange : pas de reecriture */
    CHECK(cmdv(SEC_CMD_SET_LED, LED_ID_VALIDE + 1, 0xFF0000) == SEC_ACK_INVALID); avance(100);
    CHECK(led_r == 0 && led_v == 1);                                                      /* identifiant inconnu : refuse, rien ne change */
    CHECK(cmdv(SEC_CMD_SET_LED, LED_ID_VALIDE, 0xFF8000) == SEC_ACK_OK); avance(100);
    CHECK(led_r == 1 && led_v == 1 && led_b == 0);                                        /* orange : rouge + vert (composant 0x80 allume le canal) */
    f_led_ok = false; n_led = 0;
    CHECK(cmdv(SEC_CMD_SET_LED, LED_ID_VALIDE, 0x0000FF) == SEC_ACK_OK); avance(300);
    CHECK(n_led >= 3 && led_b == 0 && led_r == 1);                                        /* ecriture en echec : re-essayee a chaque pas, ancien niveau materiel */
    f_led_ok = true; avance(100);
    CHECK(led_r == 0 && led_v == 0 && led_b == 1);                                        /* bleu des que le bus revient */
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK); avance(100);
    CHECK(led_r == 1 && led_v == 0 && led_b == 0);                                        /* urgence : rouge, quoi que demande le CM5 */
    CHECK(cmdv(SEC_CMD_SET_LED, LED_ID_VALIDE, 0x00FF00) == SEC_ACK_OK); avance(100);     /* la demande est gardee ... */
    CHECK(led_r == 1 && led_v == 0);                                                      /* ... mais n'agit pas pendant l'urgence */
    depart(); avance(100);
    CHECK(cmdv(SEC_CMD_SET_LED, LED_ID_VALIDE, 0x00FF00) == SEC_ACK_OK); avance(100);
    for (uint32_t i = 0; i < 70; i++) { T += 100; logique_pas(&L, T); }                   /* 7 s sans heartbeat : Hors service */
    CHECK(f_hs && led_r == 1 && led_v == 0 && led_b == 1);                                /* magenta */
    depart(); L.ops = &OPS_SANS;
    CHECK(cmdv(SEC_CMD_SET_LED, LED_ID_VALIDE, 0x00FF00) == SEC_ACK_INVALID);             /* LED non branchee : INVALID */

    /* 15. verins : pilote de relais absent (PCF8574T muet) : marche refusee, arret toujours accepte */
    depart(); maintenance(); f_vdisp = false;
    CHECK(essai(3, 1, 1000) == SEC_ACK_INVALID && essai(4, -1, 1000) == SEC_ACK_INVALID);
    avance(200); CHECK(f_sens[0] == VERIN_ARRET && f_sens[1] == VERIN_ARRET);              /* rien n'a ete ordonne */
    CHECK(essai(3, 0, 0) == SEC_ACK_OK);                                                    /* arret : toujours accepte */
    f_vdisp = true; avance(100);
    CHECK(essai(3, 1, 1000) == SEC_ACK_OK);                                                 /* pilote revenu (ou present) : marche acceptee */

    /* 16. logique_banc_verin (console, mesure de la course) : sans la limite de 5 s, memes regles que TEST_ACTUATOR, arret par essai X 0 0, limite de la garde */
    depart();
    CHECK(logique_banc_verin(&L, SEC_VERIN_PLASTIQUE, VERIN_SENS_1, T) == SEC_ACK_REFUSED_MODE);        /* hors maintenance : refuse */
    maintenance();
    CHECK(logique_banc_verin(&L, 5, VERIN_SENS_1, T) == SEC_ACK_INVALID && logique_banc_verin(&L, SEC_VERIN_PLASTIQUE, VERIN_ARRET, T) == SEC_ACK_INVALID);
    f_vdisp = false; CHECK(logique_banc_verin(&L, SEC_VERIN_PLASTIQUE, VERIN_SENS_1, T) == SEC_ACK_INVALID); f_vdisp = true;     /* pilote de relais absent */
    CHECK(logique_banc_verin(&L, SEC_VERIN_PLASTIQUE, VERIN_SENS_1, T) == SEC_ACK_OK);
    avance(20000); CHECK(f_sens[0] == VERIN_SENS_1 && f_sens[1] == VERIN_ARRET);                         /* bien au-dela de 5 s : toujours en marche */
    CHECK(logique_banc_verin(&L, SEC_VERIN_NON_RECYCLABLE, VERIN_SENS_1, T) == SEC_ACK_BUSY);            /* un seul essai a la fois */
    CHECK(essai(3, 0, 0) == SEC_ACK_OK); avance(100); CHECK(f_sens[0] == VERIN_ARRET);                    /* arret demande */
    avance(500);
    CHECK(logique_banc_verin(&L, SEC_VERIN_NON_RECYCLABLE, VERIN_SENS_2, T) == SEC_ACK_OK);              /* l'autre verin, sens 2 */
    avance(SEC_VERIN_MARCHE_MAX_MS + 2000); CHECK(f_sens[1] == VERIN_ARRET && f_sens[0] == VERIN_ARRET);   /* limite de la garde : arret seul */
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK);
    CHECK(logique_banc_verin(&L, SEC_VERIN_PLASTIQUE, VERIN_SENS_1, T) == SEC_ACK_REFUSED_EMERGENCY);    /* urgence : refuse */

    /* 17. ALERT_NOT_HOMED : seulement pour un homing echoue du pilote ; pas pour un homing arrete par urgence / ABORT, ni pour un essai de maintenance */
    depart(); f_evt = 0;
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_OK); avance(200); CHECK(L.homing_en_cours);
    logique_homing_termine(&L, false); avance(200);
    CHECK((f_evt & LOGIQUE_EVT_HOMING_ECHEC) && !securite_est_reference(&S));
    depart(); f_evt = 0;
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_OK); avance(200); CHECK(L.homing_en_cours);
    CHECK(cmd(SEC_CMD_ABORT_CYCLE, 0) == SEC_ACK_OK); avance(300);
    CHECK(!L.homing_en_cours && !securite_est_reference(&S) && !(f_evt & LOGIQUE_EVT_HOMING_ECHEC));        /* abandon : pas d'evenement */
    depart(); f_evt = 0;
    CHECK(cmd(SEC_CMD_HOME, 0) == SEC_ACK_OK); avance(200);
    CHECK(cmd(SEC_CMD_EMERGENCY_STOP, 0) == SEC_ACK_OK); avance(300);
    CHECK(!L.homing_en_cours && !(f_evt & LOGIQUE_EVT_HOMING_ECHEC));
    depart(); maintenance(); f_evt = 0;
    CHECK(essai(1, 50, 3000) == SEC_ACK_OK); avance(300);                                                    /* essai de chariot : reference perdue sur ordre du technicien */
    CHECK(!securite_est_reference(&S) && !(f_evt & LOGIQUE_EVT_HOMING_ECHEC));

    printf("%d verifications, %d echecs\n", checks, fails);
    return fails ? 1 : 0;
}
