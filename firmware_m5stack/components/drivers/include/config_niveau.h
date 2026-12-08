#pragma once
/*
 * Capteurs de niveau (decision T6 du 09/11). TOUTES LES VALEURS SONT PROVISOIRES :
 * les distances a vide et a plein sont a mesurer sur les vrais bacs une fois la barre de capteurs posee.
 */
#define NIVEAU_CAPTEUR_JSN_SR04T    0       /* PoC */
#define NIVEAU_CAPTEUR_VL53L0X      1       /* V1 (pas encore code) */
#define NIVEAU_CAPTEUR_TYPE         NIVEAU_CAPTEUR_JSN_SR04T

/* Mesure */
#define NIVEAU_ECHANTILLONS         3       /* mesures par bac et par cycle (on garde la mediane) */
#define NIVEAU_ECHANTILLONS_MIN     2       /* mesures valides minimales pour accepter le cycle */
#define NIVEAU_HISTORIQUE           5       /* mediane glissante sur les derniers cycles valides */
#define NIVEAU_TEMP_DEFAUT_C        25.0f   /* si la temperature du BME680 est indisponible */

/* Cadence (point P-B du 23/11 : 3 bacs x 3 mesures ne tiennent pas dans 500 ms avec une pause entre mesures).
 * On mesure UN bac par periode, a tour de role : chaque bac est donc mis a jour toutes les 3 periodes (1,5 s)
 * et la mediane glissante sur 5 cycles lisse sur environ 7,5 s (spec CM5 v0.6 : 2,5 s, a corriger en v0.7). */
#define NIVEAU_PERIODE_CYCLE_MS     500     /* [PROPOSITION] un bac par periode ; OUVERT : cadence a confirmer au banc */
#define NIVEAU_PAUSE_MESURE_MS      60      /* [SUPPOSE, non verifie : 60 ms : mapping v1.11 (F, D9), fiche non relue] pause entre deux mesures du meme capteur */

/* Plage de distance acceptee. ATTENTION (23/11) : la fiche du JSN-SR04M-2 reçu donne 600 mm de portee maximale (zone aveugle 20 cm) : NIVEAU_DIST_MAX_MM et le bac "vide" a 900 mm ci-dessous sont des valeurs de la serie SR04T (portee ~ 5 m) et ne sont pas mesurables avec ce capteur. OUVERT : distance de montage ou capteur plus long. */
#define NIVEAU_DIST_MIN_MM          200
#define NIVEAU_DIST_MAX_MM          5000

/* Calibration par bac (indice 0 = plastique, 1 = papier, 2 = non recyclable), en mm depuis le capteur.
 * A plein, la surface doit rester au-dela de la zone aveugle (NIVEAU_DIST_MIN_MM). */
#define NIVEAU_DIST_VIDE_MM         { 900, 900, 900 }
#define NIVEAU_DIST_PLEIN_MM        { 250, 250, 250 }

/* Bac considere comme vide (decision du 08/11) */
#define NIVEAU_SEUIL_VIDE_PCT       5.0f
