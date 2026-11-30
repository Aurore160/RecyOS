#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "contrat.pb.h"

/* Assemblage du SensorReport (toutes les 500 ms). Module sans materiel : testable sur PC (test/test_rapport.c).
 * Regle du contrat : un capteur absent n'est PAS "0 %" : son bit de valid_mask est a 0 et la valeur est ignoree par le CM5. Ici, chaque mesure a son
 * indicateur `valide` ; une valeur invalide est ecrite a 0 dans le rapport et son bit n'est pas leve. */

#define RAPPORT_NB_BACS 3                       /* indice 0 plastique, 1 papier, 2 non recyclable (= Bac - 1) */

/* fault_flags [PROPOSITION : la decision P10 n'a pas encore fixe les bits] */
#define RAPPORT_DEFAUT_ENERGIE (1u << 1)        /* INA226 (tension, courant) muet ou valeur perimee, 10 s apres le demarrage */
#define RAPPORT_DEFAUT_CARTE (1u << 2)          /* LM75B (temperature de la carte) muet ou valeur perimee, 10 s apres le demarrage */
#define RAPPORT_DEFAUT_BATTERIE (1u << 3)       /* tension du bus sous BATTERY_LOW_SEUIL_V depuis BATTERY_LOW_DELAI_MS (fonction desactivee si le seuil vaut 0) */
#define RAPPORT_DEFAUT_I2C   (1u << 0)          /* bus I2C en defaut (3 operations de suite en echec) : l'etat des relais et des DI est inconnu */

typedef struct {
    struct { bool valide; float pct; } niveau[RAPPORT_NB_BACS];
    bool courant_valide;  float courant_a;      /* INA226 : pas encore pilote */
    bool tension_valide;  float tension_v;
    bool trappe_valide;   bool trappe_fermee;   /* pas de capteur : la position du fond n'est que commandee, jamais mesuree */
    bool presence_valide; bool presence;        /* RCWL-0516 sur le PCF8574 */
    bool temperature_valide; float temperature_c;   /* BME680 (pilote ecrit le 27/11, emplacement sur le bus inconnu : invalide tant qu'il ne repond pas) */
    bool humidite_valide;    float humidite_pct;
    bool inclinaison_valide; float inclinaison_deg; /* MPU6050 (idem) */
    bool urgence;                               /* verrou d'arret d'urgence (toujours connu) */
    uint8_t di_masque;  bool di_valide;         /* DI1 a DI8 lues sur l'AW9523B ; bit 0 = DI1. Pas de bit de validite dans le contrat : 0 si illisible */
    uint8_t charge_masque;                      /* bit 0 : relais DO3 (charge USB) excite */
    uint32_t fault_flags;
} rapport_mesures_t;

void rapport_init(rapport_mesures_t *m);        /* tout invalide, tout a zero */
void rapport_construire(const rapport_mesures_t *m, recystation_comm_SensorReport *out);
