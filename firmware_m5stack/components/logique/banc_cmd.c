#include "banc_cmd.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "config_tri.h"

#define MOT_MAX 16

/* Extrait le mot suivant (minuscules, MOT_MAX - 1 caracteres au plus) ; rend NULL s'il n'y en a plus ou s'il est trop long. */
static const char *mot_suivant(const char *p, char *mot, int *trop_long)
{
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p == '\0') return NULL;
    int n = 0;
    *trop_long = 0;
    while (*p && !isspace((unsigned char)*p)) {
        if (n < MOT_MAX - 1) mot[n++] = (char)tolower((unsigned char)*p); else *trop_long = 1;
        p++;
    }
    mot[n] = '\0';
    return p;
}

/* Entier decimal complet, dans [min, max]. */
static int entier(const char *mot, int32_t min, int32_t max, int32_t *out)
{
    char *fin = NULL;
    long v = strtol(mot, &fin, 10);
    if (fin == mot || *fin != '\0' || v < min || v > max) return 0;
    *out = (int32_t)v;
    return 1;
}

banc_cmd_t banc_analyser(const char *ligne)
{
    banc_cmd_t c = { BANC_VIDE, 0, 0, 0 };
    char m0[MOT_MAX], m1[MOT_MAX], m2[MOT_MAX], m3[MOT_MAX], m4[MOT_MAX];
    int t0 = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0;
    if (ligne == NULL) return c;
    const char *p = mot_suivant(ligne, m0, &t0);
    if (p == NULL) return c;
    const char *q1 = mot_suivant(p, m1, &t1);
    const char *q2 = q1 ? mot_suivant(q1, m2, &t2) : NULL;
    const char *q3 = q2 ? mot_suivant(q2, m3, &t3) : NULL;
    const char *q4 = q3 ? mot_suivant(q3, m4, &t4) : NULL;       /* un mot de trop doit etre vu, pas ignore */
    const int nargs = q1 ? (q2 ? (q3 ? (q4 ? 4 : 3) : 2) : 1) : 0;
    if (t0) { c.type = BANC_INCONNU; return c; }
    const int mauvais = t1 || t2 || t3 || t4;

    if (!strcmp(m0, "aide") || !strcmp(m0, "?")) c.type = BANC_AIDE;
    else if (!strcmp(m0, "etat"))        c.type = BANC_ETAT;
    else if (!strcmp(m0, "di"))          c.type = BANC_DI;
    else if (!strcmp(m0, "m18"))         c.type = BANC_M18;
    else if (!strcmp(m0, "niveau"))      c.type = BANC_NIVEAU;
    else if (!strcmp(m0, "zero"))        c.type = BANC_ZERO;
    else if (!strcmp(m0, "arreter"))     c.type = BANC_ARRETER;
    else if (!strcmp(m0, "homing"))      c.type = BANC_HOMING;
    else if (!strcmp(m0, "redemarrer"))  c.type = BANC_REDEMARRER;
    else if (!strcmp(m0, "relais")) {
        c.type = BANC_RELAIS;
        if (nargs != 2 || mauvais || !entier(m1, 1, 3, &c.a) || !entier(m2, 0, 1, &c.b)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "deplacer")) {
        c.type = BANC_DEPLACER;
        if (nargs != 1 || mauvais || !entier(m1, 0, TRI_COURSE_UTILE_MM, &c.a)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "servo")) {
        c.type = BANC_SERVO;
        if (nargs != 1 || mauvais || !entier(m1, TRI_SERVO_ANGLE_FERME_DEG, TRI_SERVO_ANGLE_OUVERT_DEG, &c.a)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "heure")) {
        c.type = BANC_HEURE;                                  /* "heure" : lecture ; "heure AAAAMMJJ HHMM" : reglage (UTC) */
        if (nargs == 0) { c.a = 0; c.b = 0; }
        else if (nargs != 2 || mauvais || !entier(m1, 20000101, 20991231, &c.a) || !entier(m2, 0, 2359, &c.b) || c.b % 100 > 59) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "essai")) {
        c.type = BANC_ESSAI;                                  /* "essai ACTIONNEUR VALEUR DUREE_MS" : les 3 arguments sont obligatoires (arret d'un verin : essai 3 0 0) */
        if (nargs != 3 || mauvais || !entier(m1, 0, 4, &c.a) || !entier(m2, -100000, 100000, &c.b) || !entier(m3, 0, 100000, &c.c)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "mode")) {
        c.type = BANC_MODE;
        if (nargs != 1 || mauvais || !entier(m1, 1, 3, &c.a)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "verin")) {
        c.type = BANC_VERIN;                                  /* "verin N SENS" : N = 1 ou 2, SENS = 1, -1 ou 0 */
        if (nargs != 2 || mauvais || !entier(m1, 1, 2, &c.a) || !entier(m2, -1, 1, &c.b)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "led")) {
        c.type = BANC_LED;                                    /* "led ROUGE VERT BLEU" : les 3 composants sont obligatoires */
        if (nargs != 3 || mauvais || !entier(m1, 0, 255, &c.a) || !entier(m2, 0, 255, &c.b) || !entier(m3, 0, 255, &c.c)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "abort")) {
        c.type = BANC_ABORT;
    } else if (!strcmp(m0, "urgence")) {
        c.type = BANC_URGENCE;
    } else if (!strcmp(m0, "reprise")) {
        c.type = BANC_REPRISE;
    } else if (!strcmp(m0, "cm5")) {
        c.type = BANC_CM5;
        if (nargs != 1 || mauvais || !entier(m1, 0, 1, &c.a)) c.type = BANC_ARGUMENT;
    } else if (!strcmp(m0, "vitesse")) {
        c.type = BANC_VITESSE;
        if (nargs != 1 || mauvais || !entier(m1, 1, TRI_VITESSE_MAX_MM_S, &c.a)) c.type = BANC_ARGUMENT;
    } else { c.type = BANC_INCONNU; return c; }

    /* Les commandes sans argument n'en acceptent aucun. */
    if ((c.type == BANC_AIDE || c.type == BANC_ETAT || c.type == BANC_DI || c.type == BANC_M18 || c.type == BANC_NIVEAU ||
         c.type == BANC_ZERO || c.type == BANC_ABORT || c.type == BANC_URGENCE || c.type == BANC_REPRISE || c.type == BANC_ARRETER || c.type == BANC_HOMING || c.type == BANC_REDEMARRER) && nargs != 0)
        c.type = BANC_ARGUMENT;
    return c;
}
