#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Chariot de la trappe (Nema 23, signaux STEP / DIR / EN) : profil de mouvement trapeze et homing. Module sans materiel : testable sur PC
 * (test/test_chariot.c). Le materiel (broches, minuterie, lecture du M18) est injecte (chariot_ops_t) ; voir main/chariot_esp.c.
 * Profil : vitesse v(pas) = min(racine(2 a (i+1)), racine(2 a (restant)), vmax) : acceleration et freinage a pente constante, sans flottant.
 * Concurrence : les fonctions chariot_* sont appelees par les taches (logique, homing) ; chariot_pas_fait() par la routine de la minuterie.
 * Les taches et la routine s'excluent par ops->verrouiller (section critique, spinlock : valable entre les deux coeurs) ; la routine l'utilise aussi.
 * REGLE : aucun appel bloquant (I2C, files, delais) dans la section critique. lire_m18() est donc toujours appele HORS verrou. */

typedef struct {
    void (*regler_sens)(int sens);              /* +1 = vers les bacs (loin de l'origine), -1 = vers l'origine ; avant lancer() */
    void (*lancer)(uint32_t premier_intervalle_us);     /* active le driver (EN), demarre la minuterie : premiere impulsion apres cet intervalle */
    void (*couper)(void);                       /* arrete la minuterie : plus aucune impulsion */
    bool (*lire_m18)(bool *actif);              /* false si la lecture a echoue */
    void (*verrouiller)(void);                  /* section critique ; NULL sur PC */
    void (*deverrouiller)(void);
} chariot_ops_t;

typedef struct {
    uint32_t pas_par_mm;
    uint32_t course_mm;                         /* course utile : cible bornee a [0, course] */
    uint32_t vmax_mm_s, acc_mm_s2;
} chariot_cfg_t;

typedef enum { CH_REPOS = 0, CH_MOUVEMENT } chariot_mode_t;
typedef enum { CH_H_AUCUN = 0, CH_H_APPROCHE_RAPIDE, CH_H_DEGAGE, CH_H_RECUL, CH_H_APPROCHE_LENTE, CH_H_OK, CH_H_ECHEC } chariot_homing_t;

typedef struct {
    chariot_cfg_t cfg;
    const chariot_ops_t *ops;
    uint32_t vmax_sps, acc_sps2;                /* de la config, en pas */
    volatile int32_t pos;                       /* position en pas, 0 = origine ; negative possible pendant le homing */
    volatile int32_t restant;                   /* pas restants du mouvement en cours */
    int32_t total;
    uint32_t vitesse_sps;                       /* vitesse de croisiere du mouvement en cours */
    volatile int sens;
    volatile chariot_mode_t mode;
    volatile bool fin_naturelle;                /* le dernier mouvement est alle a son terme (pas d'arret) */
    volatile chariot_homing_t h;
    uint32_t h_t0_ms;
    int h_erreurs;
} chariot_t;

void chariot_init(chariot_t *c, const chariot_cfg_t *cfg, const chariot_ops_t *ops);
/* Deplace le chariot a la position cible (mm depuis l'origine, bornee a la course). Rend false si refuse (homing en cours, config invalide).
 * Cible = position actuelle : rien a faire, chariot_arrive() rend vrai tout de suite. */
bool chariot_deplacer_mm(chariot_t *c, int32_t cible_mm);
/* Essai de maintenance (TEST_ACTUATOR, 26/11) : deplacement RELATIF de delta_mm (signe : + vers les bacs, - vers l'origine), a la vitesse donnee pour CE mouvement seulement
 * (bornee a cfg.vmax_mm_s ; la vitesse reduite du banc n'est pas touchee, rien a restaurer). borne = true : la cible doit rester dans [0, course] (position connue, chariot
 * reference), sinon refus sans bouger ; borne = false : aucune butee logicielle (position inconnue). Rend false, sans bouger, si : delta nul, |delta| > course, vitesse nulle,
 * mouvement ou homing en cours, config invalide, ou cible hors course (borne). */
bool chariot_deplacer_relatif_mm(chariot_t *c, int32_t delta_mm, uint32_t vitesse_mm_s, bool borne);
/* Arrete immediatement les impulsions. Annule un homing en cours (echec). La position reste celle des pas deja emis. */
void chariot_arreter(chariot_t *c);
/* Arrive a la derniere cible ; faux des qu'un mouvement demarre ou apres un arret. */
bool chariot_arrive(const chariot_t *c);
int32_t chariot_position_mm(const chariot_t *c);
/* Routine de la minuterie, apres chaque impulsion emise. Rend l'intervalle avant la suivante, ou 0 : mouvement termine (la routine coupe la minuterie). */
uint32_t chariot_pas_fait(chariot_t *c);

/* Banc : la position actuelle devient l'origine (refuse si un mouvement ou un homing est en cours) ; vitesse de croisiere reduite (bornee a la config). */
bool chariot_definir_origine(chariot_t *c);
void chariot_regler_vitesse(chariot_t *c, uint32_t vmax_mm_s);
uint32_t chariot_vitesse_mm_s(const chariot_t *c);
/* Homing : lancer, puis appeler chariot_homing_pas() toutes les CHARIOT_HOMING_PERIODE_MS depuis UNE tache. */
bool chariot_homing_lancer(chariot_t *c, uint32_t now_ms);
void chariot_homing_pas(chariot_t *c, uint32_t now_ms);
chariot_homing_t chariot_homing_etat(const chariot_t *c);   /* CH_H_OK / CH_H_ECHEC : a consommer par la logique, puis chariot_homing_acquitter() */
void chariot_homing_acquitter(chariot_t *c);
