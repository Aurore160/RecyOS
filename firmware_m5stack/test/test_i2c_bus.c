/* Test PC de i2c_bus.c : verrou, nouvelle tentative, recuperation du bus bloque, defaut. */
#include <stdio.h>
#include <string.h>
#include "i2c_bus.h"
#include "config_i2c.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)

/* bus simule */
static int echecs_a_venir;          /* nombre d'ecritures / lectures a faire echouer */
static int sda_bloquee_pulses;      /* SDA reste a 0 jusqu'a ce que ce nombre d'impulsions SCL ait ete donne ; <0 : jamais */
static int pulses, stops, reprises, liberations, prises, rendues, nb_ecr, nb_lec;
static bool verrou_refuse, reprise_ok = true, sda_basse_etat;
static uint8_t dernier_octet, adresse_vue;

static bool h_ecrire(uint8_t a, const uint8_t *d, size_t n) { nb_ecr++; adresse_vue = a; if (echecs_a_venir > 0 || sda_basse_etat) { if (echecs_a_venir > 0) echecs_a_venir--; return false; } dernier_octet = d[n - 1]; return true; }
static bool h_lire(uint8_t a, uint8_t *d, size_t n) { nb_lec++; adresse_vue = a; if (echecs_a_venir > 0 || sda_basse_etat) { if (echecs_a_venir > 0) echecs_a_venir--; return false; } d[0] = 0xA5; (void)n; return true; }
static bool h_sda(void) { return sda_basse_etat; }
static void h_liberer(void) { liberations++; }
static void h_pulse(void) { pulses++; if (sda_bloquee_pulses >= 0 && pulses >= sda_bloquee_pulses) sda_basse_etat = false; }
static void h_stop(void) { stops++; }
static bool h_reprendre(void) { reprises++; return reprise_ok; }
static bool h_prendre(uint32_t ms) { (void)ms; if (verrou_refuse) return false; prises++; return true; }
static void h_rendre(void) { rendues++; }
static const i2c_hal_t HAL = { h_ecrire, h_lire, h_sda, h_liberer, h_pulse, h_stop, h_reprendre, h_prendre, h_rendre };

static void raz(void) { echecs_a_venir = 0; sda_bloquee_pulses = 0; pulses = stops = reprises = liberations = prises = rendues = nb_ecr = nb_lec = 0;
    verrou_refuse = false; reprise_ok = true; sda_basse_etat = false; dernier_octet = 0; adresse_vue = 0; }

int main(void)
{
    i2c_bus_t b; uint8_t o = 0xF1, lu = 0;

    /* 1. demarrage normal : aucune recuperation, verrou rendu */
    raz();
    CHECK(i2c_bus_init(&b, &HAL) && b.pret && !b.defaut && pulses == 0 && prises == rendues);

    /* 2. operations ordinaires */
    CHECK(i2c_bus_ecrire(&b, I2C_ADRESSE_PCF8574, &o, 1) && dernier_octet == 0xF1 && adresse_vue == I2C_ADRESSE_PCF8574);
    CHECK(i2c_bus_lire(&b, I2C_ADRESSE_PCF8574, &lu, 1) && lu == 0xA5);
    CHECK(b.echecs_consecutifs == 0 && prises == rendues);

    /* 3. un echec isole : la nouvelle tentative reussit, pas de recuperation */
    echecs_a_venir = 1;
    CHECK(i2c_bus_ecrire(&b, 0x20, &o, 1) && nb_ecr == 3 && pulses == 0 && b.echecs_total == 0);

    /* 4. echec persistant, SDA libre : on abandonne apres 2 essais, sans toucher au bus ; defaut apres 3 operations */
    echecs_a_venir = 1000;
    int avant = nb_ecr;
    CHECK(!i2c_bus_ecrire(&b, 0x20, &o, 1) && nb_ecr - avant == 2 && pulses == 0 && liberations == 0);
    CHECK(!b.defaut && b.echecs_consecutifs == 1);
    CHECK(!i2c_bus_ecrire(&b, 0x20, &o, 1));
    CHECK(!b.defaut);
    CHECK(!i2c_bus_ecrire(&b, 0x20, &o, 1));
    CHECK(b.defaut && i2c_bus_en_defaut(&b) && b.echecs_total == 3);
    /* une operation reussie leve le defaut */
    echecs_a_venir = 0;
    CHECK(i2c_bus_ecrire(&b, 0x20, &o, 1) && !b.defaut && b.echecs_consecutifs == 0);

    /* 5. SDA bloquee a 0 par un esclave : 4 impulsions la liberent, puis STOP, puis reprise, puis l'ecriture passe */
    raz(); i2c_bus_init(&b, &HAL);
    sda_basse_etat = true; sda_bloquee_pulses = 4;
    CHECK(i2c_bus_ecrire(&b, 0x20, &o, 1) && dernier_octet == 0xF1);
    CHECK(pulses == 4 && stops == 1 && reprises == 1 && liberations == 1 && b.recuperations == 1 && !b.defaut);

    /* 6. jamais plus de 9 impulsions ; bus toujours bloque : echec, pas de STOP, controleur quand meme recree */
    raz(); i2c_bus_init(&b, &HAL);
    sda_basse_etat = true; sda_bloquee_pulses = -1;
    CHECK(!i2c_bus_ecrire(&b, 0x20, &o, 1));
    CHECK(pulses == I2C_RECUP_IMPULSIONS_MAX && stops == 0 && reprises == 1);

    /* 7. bus bloque des le demarrage : liberation au demarrage */
    raz();
    sda_basse_etat = true; sda_bloquee_pulses = 9;
    CHECK(i2c_bus_init(&b, &HAL) && pulses == 9 && stops == 1 && reprises == 1 && b.pret && !b.defaut);
    raz(); sda_basse_etat = true; sda_bloquee_pulses = -1;
    CHECK(!i2c_bus_init(&b, &HAL) && !b.pret && b.defaut);
    CHECK(!i2c_bus_ecrire(&b, 0x20, &o, 1) && nb_ecr == 0);             /* bus non pret : rien n'est ecrit */

    /* 8. verrou non obtenu : rien n'est ecrit, le verrou n'est pas rendu (il n'etait pas pris) */
    raz(); i2c_bus_init(&b, &HAL);
    verrou_refuse = true;
    CHECK(!i2c_bus_ecrire(&b, 0x20, &o, 1) && nb_ecr == 0 && rendues == prises);
    verrou_refuse = false;

    /* 9. echec de la recreation du controleur apres la recuperation */
    raz(); i2c_bus_init(&b, &HAL);
    sda_basse_etat = true; sda_bloquee_pulses = 2; reprise_ok = false;
    CHECK(!i2c_bus_recuperer(&b) && reprises == 1);
    reprise_ok = true; sda_basse_etat = true; sda_bloquee_pulses = 2; pulses = 0;
    CHECK(i2c_bus_recuperer(&b) && !b.defaut);

    /* 10. parametres invalides */
    raz(); i2c_bus_init(&b, &HAL);
    CHECK(!i2c_bus_ecrire(&b, 0x20, 0, 1) && !i2c_bus_ecrire(&b, 0x20, &o, 0) && !i2c_bus_lire(&b, 0x20, 0, 1) && nb_ecr == 0);
    i2c_hal_t incomplet = HAL; incomplet.sda_basse = 0;
    CHECK(!i2c_bus_init(&b, &incomplet) && !b.pret);

    CHECK(prises >= 0);
    printf("test_i2c_bus %s (%d verifications)\n", fails ? "ECHEC" : "OK", checks);
    return fails ? 1 : 0;
}
