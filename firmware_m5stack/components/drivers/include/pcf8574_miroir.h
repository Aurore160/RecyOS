#pragma once
#include <stdbool.h>
#include <stdint.h>

/* PCF8574T (I2C 0x20) : UNIQUE PROPRIETAIRE de la puce (point C2 du 23/11).
 * Sur la meme puce : P0 = sortie du radar de presence RCWL-0516 (lecture, 100 ms) et P4 a P7 = relais des
 * verins (IN1 a IN4 actives a 0 : bit a 0 = relais excite). Le PCF8574 n'a ni registre de direction ni registre
 * de sortie lisible : chaque ecriture envoie l'octet COMPLET. Si deux taches ecrivaient chacune leur propre copie,
 * une ecriture perimee pourrait re-exciter un relais apres un ordre d'arret.
 * Regle : une seule copie (le miroir), modifiee et envoyee sous le meme verrou ; toute ecriture part du miroir.
 * Module sans materiel (bus et verrou injectes) : testable sur PC. */

#define PCF8574_MASQUE_RELAIS   0xF0u   /* P4 a P7 */
#define PCF8574_BIT_PRESENCE    0x01u   /* P0 : toujours a 1 (entree quasi-bidirectionnelle) */
#define PCF8574_MASQUE_RX_JSN 0x0Eu   /* P1 a P3 : RX des 3 JSN-SR04M-2 (plastique, papier, non recyclable ; planche logique v0.13) */
#define PCF8574_REPOS           0xF1u   /* relais P4 a P7 a 1 = repos (freinage) ; RX JSN P1 a P3 a 0 = au repos ; P0 a 1 = entree. ATTENTION : 0xFF tiendrait les 3 RX des JSN a 1 */

typedef struct {
    bool (*ecrire)(uint8_t octet);          /* ecrit l'octet complet sur le bus ; false si NACK / erreur */
    bool (*lire)(uint8_t *octet);           /* lit l'octet sur le bus ; false si erreur */
    void (*verrouiller)(void);              /* exclusion mutuelle (mutex FreeRTOS) ; peut etre NULL sur PC */
    void (*deverrouiller)(void);
} pcf8574_ops_t;

typedef struct {
    const pcf8574_ops_t *ops;
    uint8_t miroir;                         /* derniere valeur ENVOYEE avec succes */
    bool pret;                              /* init reussie */
    bool defaut_bus;                        /* derniere operation en echec : l'etat reel des relais est inconnu */
} pcf8574_t;

/* Premiere action au demarrage : ecrire PCF8574_REPOS (0xF1) (le PCF8574 garde ses sorties apres un reset du StamPLC seul, point P17). */
bool pcf8574_init(pcf8574_t *p, const pcf8574_ops_t *ops);
/* Positionne P4 a P7 (bits 4 a 7 de `bits`, les autres sont ignores) sans toucher aux autres broches.
 * Rend false si l'ecriture echoue : le miroir n'est pas modifie et defaut_bus est leve. */
bool pcf8574_ecrire_relais(pcf8574_t *p, uint8_t bits);
/* Positionne des broches P1 a P7 sous le meme verrou (masque : P1 a P3 triggers et/ou P4 a P7 relais ; P0 est refuse).
 * Utilisee par le pilote JSN pour l'impulsion de declenchement : meme miroir que les relais. */
bool pcf8574_ecrire_bits(pcf8574_t *p, uint8_t masque, uint8_t valeur);
/* Etat des relais tel que commande (bits 4 a 7 du miroir). */
uint8_t pcf8574_relais(const pcf8574_t *p);
/* Lecture de P0 (radar) : ecrit le miroir (P0 force a 1) puis lit. Ne change jamais P4 a P7. */
bool pcf8574_lire_presence(pcf8574_t *p, bool *brut);
/* Instance unique du StamPLC (utilisee par les pilotes). Non initialisee : toute lecture echoue (presence invalide). */
pcf8574_t *pcf8574_global(void);
