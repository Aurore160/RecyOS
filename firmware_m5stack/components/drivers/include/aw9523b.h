#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Pilote de l'AW9523B interne du StamPLC K141 (I2C 0x59) : lecture des 8 DI, commande des 4 relais DO1 a DO4.
 * DO1 ventilateur (le firmware seul, d'apres le BME680 : pas encore code), DO2 barre LED d'eclairage de la trappe, DO3 charge USB (un relais pour les 2
 * convertisseurs), DO4 coupure de puissance (contacteur absent du pilote : jamais commande pour l'instant).
 * Contrairement au PCF8574, la puce a des registres de sortie et de direction : les relais sont modifies bit par bit sous le verrou, a partir d'un miroir.
 * Module sans materiel (acces aux registres et verrou injectes) : testable sur PC (test/test_aw9523b.c). */

#define AW9523B_ID_ATTENDU      0x23u
#define AW9523B_REG_ENTREE_P0   0x00u
#define AW9523B_REG_ENTREE_P1   0x01u
#define AW9523B_REG_SORTIE_P0   0x02u
#define AW9523B_REG_SORTIE_P1   0x03u
#define AW9523B_REG_CONFIG_P0   0x04u   /* 1 = entree, 0 = sortie */
#define AW9523B_REG_CONFIG_P1   0x05u
#define AW9523B_REG_ID          0x10u
#define AW9523B_REG_CTL         0x11u   /* bit 4 : P0 push-pull ; bits 1:0 : courant maximal des broches en mode LED */
#define AW9523B_REG_MODE_P0     0x12u   /* 1 = GPIO, 0 = pilote de LED */
#define AW9523B_REG_MODE_P1     0x13u
#define AW9523B_REG_RESET       0x7Fu   /* ecrire 0 : remet tous les registres a leur valeur par defaut */

#define AW9523B_NB_RELAIS       4
#define AW9523B_MASQUE_RELAIS   0x0Fu   /* P0_0 a P0_3 */
#define AW9523B_CONFIG_P0       0xF0u   /* P0_0 a P0_3 en sortie (relais), P0_4 a P0_7 en entree (DI1 a DI4) */
#define AW9523B_CONFIG_P1       0xFFu   /* P1_0 a P1_7 en entree (DI5 a DI8 sur P1_4 a P1_7) */

typedef struct {
    bool (*ecrire_reg)(uint8_t reg, uint8_t valeur);    /* false : NACK, delai, bus en defaut */
    bool (*lire_reg)(uint8_t reg, uint8_t *valeur);
    void (*verrouiller)(void);                          /* NULL sur PC */
    void (*deverrouiller)(void);
} aw9523b_ops_t;

typedef struct {
    const aw9523b_ops_t *ops;
    uint8_t sortie_p0;          /* derniere valeur ENVOYEE avec succes au registre de sortie du port 0 (niveau des broches, polarite comprise) */
    bool pret;
    bool defaut_bus;            /* derniere operation en echec : l'etat reel des relais est inconnu */
} aw9523b_t;

/* Reset de la puce, controle de l'identifiant (0x23), relais ecrits a l'etat de repos AVANT de passer les broches en sortie, puis directions.
 * Rend false (pret = false) si la puce ne repond pas ou n'est pas une AW9523B. */
bool aw9523b_init(aw9523b_t *a, const aw9523b_ops_t *ops);
/* Relais num = 1 a 4 (DO1 a DO4). false : numero invalide, puce non prete ou ecriture echouee (miroir inchange, defaut_bus leve). */
bool aw9523b_relais(aw9523b_t *a, int num, bool actif);
/* Etat commande du relais num (d'apres le miroir) ; false aussi si num est invalide ou la puce non prete. */
bool aw9523b_relais_actif(const aw9523b_t *a, int num);
/* DI1 a DI8 : bit 0 = DI1, bit 7 = DI8, 1 = signal present (polarite : config_aw9523b.h). false si la lecture echoue ou la puce n'est pas prete. */
bool aw9523b_lire_di(aw9523b_t *a, uint8_t *masque);
/* Instance unique du StamPLC. Non initialisee : toute operation rend false. */
aw9523b_t *aw9523b_global(void);
