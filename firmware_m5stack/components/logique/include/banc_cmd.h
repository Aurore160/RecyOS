#pragma once
#include <stdint.h>

/* Analyse des lignes de la console de banc (main/banc_console.c). Module sans materiel : testable sur PC (test/test_banc_cmd.c).
 * Le texte tape est une donnee non fiable : chaque argument est verifie (nombre entier complet, dans sa plage) avant toute action. */
typedef enum {
    BANC_VIDE = 0, BANC_AIDE, BANC_ETAT, BANC_DI, BANC_M18, BANC_NIVEAU,
    BANC_RELAIS,        /* a = relais 1 a 3 (DO1 ventilateur, DO2 barre LED, DO3 charge USB ; DO4 refuse : contacteur absent), b = 0 ou 1 */
    BANC_ZERO,          /* la position actuelle devient l'origine */
    BANC_DEPLACER,      /* a = cible en mm, 0 a la course */
    BANC_VITESSE,       /* a = vitesse du chariot en mm/s, 1 a la vitesse maximale */
    BANC_SERVO,         /* a = angle du fond de la trappe en degres, de TRI_SERVO_ANGLE_FERME_DEG a TRI_SERVO_ANGLE_OUVERT_DEG (0 a 90) */
    BANC_HEURE,         /* a = 0 : lire l'heure de la RTC ; sinon a = AAAAMMJJ et b = HHMM (UTC) : regler l'heure */
    BANC_ESSAI,         /* TEST_ACTUATOR transmis a la tache logique (avec ses regles) : a = actionneur 0 a 4, b = value, c = duration_ms ; les valeurs hors regles sont refusees par la logique (INVALID), pas ici */
    BANC_MODE,          /* SET_MODE transmis a la tache logique : a = 1 normal, 2 vidage, 3 maintenance */
    BANC_CM5,           /* a = 1 : simule les heartbeats du CM5 (evite le « hors service » apres 120 s) ; a = 0 : les arrete */
    BANC_VERIN,         /* marche d'un verin sans la limite de 5 s, pour mesurer sa course : a = 1 plastique, 2 non recyclable ; b = 1 sens 1 (descendre), -1 sens 2 (monter), 0 arret */
    BANC_LED,           /* SET_LED transmis a la tache logique : a = rouge, b = vert, c = bleu (0 a 255 ; canaux tout-ou-rien : 128 et plus allume) */
    BANC_ABORT,         /* ABORT_CYCLE transmis a la tache logique : arrete l'essai ou le cycle en cours (sans verrou d'urgence) */
    BANC_URGENCE,       /* EMERGENCY_STOP transmis a la tache logique, comme le CM5 */
    BANC_REPRISE,       /* CLEAR_EMERGENCY transmis a la tache logique (refuse si le materiel n'est pas rearme) */
    BANC_ARRETER, BANC_HOMING, BANC_REDEMARRER,
    BANC_INCONNU,       /* commande inconnue */
    BANC_ARGUMENT       /* commande connue, argument absent, invalide ou hors plage */
} banc_type_t;

typedef struct { banc_type_t type; int32_t a, b, c; } banc_cmd_t;

banc_cmd_t banc_analyser(const char *ligne);
