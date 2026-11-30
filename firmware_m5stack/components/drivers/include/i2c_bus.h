#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Bus I2C partage du StamPLC : verrou, nouvelle tentative, recuperation d'un bus bloque, compteur de defaut.
 * Module sans materiel (acces au bus injectes) : testable sur PC. L'implementation ESP-IDF est dans i2c_bus_esp.c.
 *
 * Un esclave qui perd une impulsion d'horloge peut tenir SDA a 0 : toutes les transactions suivantes echouent, y compris
 * celle qui doit remettre les relais au repos. La recuperation (9 impulsions SCL puis STOP, puis nouvelle initialisation
 * du controleur) est donc declenchee automatiquement quand une operation echoue ET que SDA est bloquee a 0.
 * Ordre des verrous (jamais l'inverse) : verrou du miroir PCF8574 (si pris) PUIS verrou du bus. */

typedef struct {
    bool (*ecrire)(uint8_t adresse, const uint8_t *donnees, size_t n);   /* false : NACK, delai depasse, erreur */
    bool (*lire)(uint8_t adresse, uint8_t *donnees, size_t n);
    bool (*sda_basse)(void);            /* niveau de SDA lu sur la broche */
    void (*liberer_bus)(void);          /* supprime le controleur : SDA et SCL deviennent des GPIO a drain ouvert, repos a 1 */
    void (*impulsion_scl)(void);        /* un cycle complet d'horloge (bas puis haut), avec les temporisations */
    void (*generer_stop)(void);         /* condition STOP : SDA monte pendant que SCL est haute */
    bool (*reprendre_bus)(void);        /* recree le controleur et ses peripheriques */
    bool (*prendre)(uint32_t attente_ms);   /* verrou du bus ; false : non obtenu dans le delai */
    void (*rendre)(void);
} i2c_hal_t;

typedef struct {
    const i2c_hal_t *hal;
    bool pret;
    bool defaut;                        /* I2C_ECHECS_AVANT_DEFAUT operations de suite en echec : l'etat reel des puces est inconnu */
    uint32_t echecs_consecutifs;
    uint32_t echecs_total;
    uint32_t recuperations;             /* nombre de recuperations de bus lancees */
} i2c_bus_t;

/* Verifie les acces ; libere un bus deja bloque au demarrage. Rend false si le bus reste bloque. */
bool i2c_bus_init(i2c_bus_t *b, const i2c_hal_t *hal);
bool i2c_bus_ecrire(i2c_bus_t *b, uint8_t adresse, const uint8_t *donnees, size_t n);
bool i2c_bus_lire(i2c_bus_t *b, uint8_t adresse, uint8_t *donnees, size_t n);
/* Recuperation manuelle (diagnostic). Rend true si SDA est liberee et le controleur recree. */
bool i2c_bus_recuperer(i2c_bus_t *b);
bool i2c_bus_en_defaut(const i2c_bus_t *b);
