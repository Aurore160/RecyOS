#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "securite.h"
#include "tri.h"
#include "essai.h"
#include "led_etat.h"

/* Coeur de la logique du StamPLC : relie le module de securite (securite/), la sequence de tri (tri.c)
 * et un sequenceur de compactage minimal aux actionneurs, par des fonctions injectees (logique_ops_t).
 * Module sans materiel : testable sur PC (test/test_logique.c).
 *
 * REGLE : toutes les fonctions logique_* doivent etre appelees depuis la MEME tache (pas de verrou). */

/* Commande recue du CM5 : type et parametre evalues par securite_evaluer(), plus les valeurs du contrat qu'il n'examine pas. */
typedef struct {
    sec_commande_t base;
    int32_t valeur;             /* SET_OUTPUT et SET_CHARGE_PORT : enabled (0 / 1) ; TEST_ACTUATOR : value */
    uint32_t duree_ms;          /* TEST_ACTUATOR : duration_ms */
} logique_cmd_t;

typedef struct {
    /* --- sorties de securite : appliquees a CHAQUE cycle (niveau) --- */
    void (*reset_cm5)(bool actif);                  /* G41 -> NPN ; repos = false (haute impedance) */
    void (*coupure_puissance)(bool actif);          /* DO4 ; toujours false tant que SEC_CONTACTEUR_PRESENT = 0 */
    void (*afficher_hors_service)(bool actif);      /* LCD du StamPLC (CM5 muet) */
    /* --- verins : appele quand l'ordre change ; rend false si l'ecriture echoue (re-essayee au cycle suivant) --- */
    bool (*appliquer_verins)(const verin_sens_t sens[GARDE_NB_VERINS]);
    /* --- chariot et servo : appeles seulement quand l'ordre change --- */
    void (*chariot_deplacer)(int32_t cible_mm);
    void (*chariot_arreter)(void);
    bool (*chariot_arrive)(void);                   /* arrive a la derniere cible ; DOIT rendre false juste apres chariot_deplacer() */
    void (*servo_aller)(int angle_deg);
    void (*homing_lancer)(void);                    /* recherche de l'origine (M18, DI6) ; le pilote appelle ensuite logique_homing_termine() */
    /* --- barre LED (DO2) et charge USB (DO3) : niveau voulu, appele quand il change ; rend false si l'ecriture echoue (re-essayee) --- */
    bool (*eclairage)(bool allume);
    bool (*charge_usb)(bool actif);                 /* un seul relais pour les 2 convertisseurs (decision CTO 25/11) */
    /* --- entrees --- */
    bool (*di1_circuit_ferme)(void);                /* NULL = vrai. Ignore tant que SEC_BOUTON_URGENCE_PRESENT = 0. */
    /* --- sortie vers le CM5 --- */
    void (*publier_evenements)(uint32_t evt);       /* masque SEC_EVT_* (alertes, ActivityStatus) */
    /* --- commandes sans effet dans ce module (SET_LED, READ_SENSORS) ---
     * Appelee apres l'accord de securite_evaluer(). NULL = non implementee : la commande rend SEC_ACK_INVALID. */
    sec_ack_t (*commande_autre)(const logique_cmd_t *c);
    /* --- essai de maintenance du chariot (TEST_ACTUATOR) : deplacement RELATIF a la vitesse donnee (pour ce mouvement seulement) ---
     * borne = true quand le chariot est reference (cible dans la course), false sinon. Rend false si refuse (rien ne bouge). NULL = essai du chariot refuse (INVALID).
     * Champ ajoute en dernier : les initialisations positionnelles existantes restent valides. */
    bool (*chariot_deplacer_relatif)(int32_t delta_mm, uint32_t vitesse_mm_s, bool borne);
    /* --- LED RGB interne du StamPLC (SET_LED) : trois canaux tout-ou-rien, rend false si l'ecriture echoue (re-essayee au pas suivant). NULL = SET_LED refusee (INVALID).
     * Champ ajoute en dernier. --- */
    bool (*appliquer_led)(bool rouge, bool vert, bool bleu);
    /* --- verins : le pilote de relais est-il pret (PCF8574T present) ? Faux : les essais de verin sont refuses (INVALID). NULL = toujours pret. Champ ajoute en dernier. --- */
    bool (*verins_disponibles)(void);
} logique_ops_t;                                    /* Un pointeur NULL = fonction non branchee (sans effet). */

typedef enum { COMPACTAGE_REPOS = 0, COMPACTAGE_SORTIE, COMPACTAGE_PAUSE, COMPACTAGE_RENTREE } compactage_etat_t;

/* Resultat du dernier cycle : memes valeurs que CycleResult du contrat (verifie par logique_pb.c). */
typedef enum { LOG_RES_AUCUN = 0, LOG_RES_OK = 1, LOG_RES_OBSTACLE = 2, LOG_RES_DELAI = 3, LOG_RES_ABANDON = 4 } logique_resultat_t;

/* Evenements propres a la logique, ajoutes (OU) aux SEC_EVT_* passes a publier_evenements. */
enum { LOGIQUE_EVT_CHARIOT_DELAI = 1u << 16, LOGIQUE_EVT_BATTERIE_BASSE = 1u << 17, LOGIQUE_EVT_HOMING_ECHEC = 1u << 18 };      /* deplacement du chariot : delai depasse (TRI_DEFAUT) -> alerte MOTOR_FAULT */

typedef struct {
    const logique_ops_t *ops;
    securite_t *sec;
    tri_t tri;

    compactage_etat_t compactage;   /* sequenceur minimal [PROPOSITION] : sortie, pause 300 ms, rentree ; durees = plan_compactage() de la course mesuree */
    int compactage_verin;
    uint32_t t_compactage_ms;
    uint32_t compactage_sortie_ms;  /* plan de marche du cycle en cours (plan_compactage.h) */
    uint32_t compactage_retour_ms;

    logique_resultat_t dernier_tri, dernier_compactage;     /* LOG_RES_AUCUN tant qu'aucun cycle n'est termine depuis le demarrage */
    uint32_t evt_logique;                                   /* LOGIQUE_EVT_* en attente de publication */

    essai_t essai;                  /* essai de maintenance en cours (TEST_ACTUATOR) : ESSAI_AUCUN au repos */
    led_etat_t led;                 /* couleur demandee par le CM5 (SET_LED) et dernier niveau ecrit */

    bool homing_en_cours;
    bool hb_cm5_recu;               /* au moins un heartbeat CM5 depuis le dernier pas */
    bool abort_demande;             /* ABORT_CYCLE accepte : traite au prochain pas */
    bool interdits;                 /* derniere valeur de actionneurs_interdits */

    bool eclairage_demande;         /* ordre du CM5 (SET_OUTPUT, OUTPUT_LIGHT) */
    uint32_t t_eclairage_ms;
    bool eclairage_applique, eclairage_connu;
    bool charge_demande;            /* ordre du CM5 (SET_CHARGE_PORT) */
    uint32_t t_charge_ms;
    bool charge_applique, charge_connu;

    tri_etat_t etat_tri_vu;
    bool ordre_chariot_emis;        /* l'ordre de deplacement de l'etape courante a ete donne */
    int servo_envoye;               /* dernier angle commande (-1 = aucun) */
    verin_sens_t verins_appliques[GARDE_NB_VERINS];
    bool verins_connus;             /* verins_appliques = etat reellement ecrit */
} logique_t;

void logique_init(logique_t *l, const logique_ops_t *ops, securite_t *sec, uint32_t now_ms);
void logique_heartbeat_cm5_recu(logique_t *l);
/* Une commande du CM5 : verifie (securite_evaluer), execute, rend le code de l'Ack. */
sec_ack_t logique_commande(logique_t *l, const logique_cmd_t *c, uint32_t now_ms);
/* BANC SEULEMENT (console, mesure de la course d'un verin) : marche d'un verin sans la limite de 5 s du contrat, jusqu'a l'arret demande (essai 3 0 0 / essai 4 0 0, abort,
 * urgence) ou la limite de la garde (SEC_VERIN_MARCHE_MAX_MS). Memes regles que TEST_ACTUATOR (MAINTENANCE, pas d'urgence, un essai a la fois) et meme garde. verin = SEC_VERIN_PLASTIQUE
 * ou SEC_VERIN_NON_RECYCLABLE. Jamais appelee par la liaison du CM5. */
sec_ack_t logique_banc_verin(logique_t *l, int verin, verin_sens_t sens, uint32_t now_ms);
/* A appeler toutes les SECURITE_PAS_PERIODE_MS (100 ms). */
void logique_pas(logique_t *l, uint32_t now_ms);
/* Le pilote a fini le homing (M18 vu) ou a echoue. */
void logique_homing_termine(logique_t *l, bool reussi);
/* Un tri, un compactage, un homing ou un essai de maintenance est en cours (TRI_DEFAUT ne compte pas : HOME doit rester possible). */
bool logique_cycle_actif(const logique_t *l);
/* Etat voulu des sorties (bit 0 de charge_port_mask du rapport capteurs). */
bool logique_eclairage_voulu(const logique_t *l);
bool logique_charge_voulue(const logique_t *l);

/* Etat d'activite pour le message ActivityStatus (instantane, comparable par memcmp). */
typedef struct {
    sec_mode_t mode;
    bool homed;
    tri_etat_t tri_etat;
    tri_bac_t tri_bac;              /* TRI_BAC_AUCUN au repos */
    compactage_etat_t compactage;
    int compactage_bac;             /* 1 plastique, 3 non recyclable, 0 au repos */
    int compactage_cycle;           /* 1 a 3, 0 au repos */
    logique_resultat_t dernier_tri, dernier_compactage;
} logique_activite_t;
void logique_activite(const logique_t *l, logique_activite_t *out);
