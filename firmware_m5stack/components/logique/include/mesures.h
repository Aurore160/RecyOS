#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "presence.h"
#include "niveau.h"
#include "rapport.h"
#include "logique.h"
#include "ina226.h"
#include "lm75b.h"
#include "bme680.h"
#include "mpu6050.h"

/* Dernieres mesures de presence et de niveau, pour le SensorReport. Module sans materiel : testable sur PC (test/test_mesures.c).
 * Deux producteurs (deux taches, voir main/tache_mesures.c), un consommateur (la tache logique) : le verrou est pose par l'appelant.
 *  - presence : mesures_presence_pas() toutes les PRESENCE_PERIODE_MS (100 ms) ;
 *  - niveau   : mesures_niveau_pas() toutes les NIVEAU_PERIODE_CYCLE_MS (500 ms), UN bac par appel, a tour de role (mesure bloquante).
 * Regle : une valeur trop ancienne (plus de MESURES_PEREMPTION_MS, tache arretee ou bac saute) est INVALIDE dans le rapport, jamais rendue comme actuelle. */
#define MESURES_DEFAUT_DELAI_MS 10000u  /* [PROPOSITION] delai de grace apres le demarrage avant de lever un bit de defaut capteur (INA226, LM75B) */
#define MESURES_PEREMPTION_MS   5000u   /* [PROPOSITION] un bac est mesure toutes les 1,5 s : 3 cycles manques avant de le declarer invalide */

typedef struct {
    presence_t filtre;
    presence_resultat_t presence;       /* dernier resultat du filtre */
    niveau_bac_t bac[RAPPORT_NB_BACS];
    niveau_resultat_t niveau[RAPPORT_NB_BACS];
    uint32_t niveau_ms[RAPPORT_NB_BACS];
    bool niveau_fait[RAPPORT_NB_BACS];  /* au moins une mesure faite (valide ou non) */
    int curseur;
    lm75b_mesure_t carte;               /* LM75B : temperature de la carte (pas dans le SensorReport : temperature_c = zone technique, BME680) */
    bme680_mesure_t air;                /* BME680 : temperature et humidite de la zone technique (absent tant qu'il ne repond pas : mesure invalide, pas un defaut) */
    mpu6050_mesure_t incl;              /* MPU6050 : inclinaison du bac (idem) */
    ina226_mesure_t energie;            /* INA226 : tension du bus et courant (invalides tant que rien n'est lu ou si la lecture est trop ancienne) */
} mesures_t;

void mesures_init(mesures_t *m);
void mesures_presence_pas(mesures_t *m, const capteur_presence_ops_t *ops, uint32_t now_ms);
/* Bus I2C en defaut et pas de tentative ce pas-ci : presence invalide, historique du filtre remis a zero. */
void mesures_presence_invalider(mesures_t *m);
/* Mesure UN bac (le suivant) et rend son indice. bloque_masque : bit i = bac i occupe par un tri ou un compactage (pas de mesure, historique vide).
 * temp_valide faux : NIVEAU_TEMP_DEFAUT_C. */
int mesures_niveau_pas(mesures_t *m, const capteur_niveau_ops_t *ops, float temp_c, bool temp_valide,
                       uint8_t bloque_masque, uint32_t now_ms);
/* Une lecture de l'INA226 (tension, courant) ; echec : mesure invalide. */
void mesures_energie_pas(mesures_t *m, const ina226_ops_t *ops, uint32_t now_ms);
void mesures_energie_invalider(mesures_t *m);
void mesures_publier_energie(mesures_t *dst, const mesures_t *src);
/* LM75B : une lecture ; echec : mesure invalide. */
void mesures_carte_pas(mesures_t *m, const lm75b_ops_t *ops, uint32_t now_ms);
void mesures_carte_invalider(mesures_t *m);
void mesures_publier_carte(mesures_t *dst, const mesures_t *src);
/* BME680 et MPU6050 : le pas lit/lance la mesure (pilote deja initialise par la tache) ; invalider = capteur absent, muet ou bus en defaut. */
void mesures_air_invalider(mesures_t *m);
void mesures_publier_air(mesures_t *dst, const mesures_t *src);
void mesures_incl_invalider(mesures_t *m);
void mesures_publier_incl(mesures_t *dst, const mesures_t *src);
/* Temperature de la zone technique si le BME680 donne une valeur recente (pour la correction du JSN et le ventilateur). */
bool mesures_air_temperature(const mesures_t *m, uint32_t now_ms, float *temp_c);
bool mesures_air_humidite(const mesures_t *m, uint32_t now_ms, float *hum_pct);
/* Ecrit presence, niveaux, tension et courant dans le rapport (les autres champs ne sont pas touches). */
void mesures_remplir(const mesures_t *m, rapport_mesures_t *r, uint32_t now_ms);
/* Copie vers l'instantane partage (sous le verrou de l'appelant) : chaque tache travaille sur sa copie privee, pour ne pas tenir le verrou
 * pendant une mesure bloquante de 270 ms. */
void mesures_publier_presence(mesures_t *dst, const mesures_t *src);
void mesures_publier_niveau(mesures_t *dst, const mesures_t *src, int indice);
/* Bacs occupes par le cycle en cours (tri : bac cible ; compactage : verin plastique ou non recyclable). Bit 0 plastique, 1 papier, 2 non recyclable. */
uint8_t mesures_bloque_masque(const logique_activite_t *a);
