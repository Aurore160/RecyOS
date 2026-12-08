/* T1 : balayage I2C du StamPLC K141 (adresse du PCF8574T, puces internes, modules du bus).
 *
 * BROCHAGE (connecteur GPIO.EXT du StamPLC, numeros de broche ; sources : spec StamPLC v3.3, cablage v0.33) :
 *   GPIO.EXT 7  = SCL (G15)  ->  SCL du module PCF8574T
 *   GPIO.EXT 8  = SDA (G13)  ->  SDA du module PCF8574T
 *   GPIO.EXT 6  = 5V_OUT (4,76 V) -> entree du module AMS1117-3.3 ; sa sortie 3,3 V alimente le PCF8574T (VCC)
 *   GND du connecteur -> GND du module (masse commune)
 *   Module PCF8574T : A0, A1, A2 a la masse (adresse 0x20)
 *   Les 5 puces internes (INA226, LM75B, RX8130CE, PI4IOE5V6408, AW9523B) sont deja sur ce bus : rien a brancher pour les voir.
 *   BME680 / MPU6050 : memes SCL / SDA, facultatifs pour ce test (verifier l'ohmmetre avant de les mettre sous 5 V, voir cablage v0.33).
 * Lecture seule : n'ecrit rien sur le PCF8574. Repete le balayage toutes les 3 s : on peut brancher / debrancher.
 * Resultat a recopier : la ligne "RESULTAT" (adresses trouvees). */
#include <stdio.h>
#include <string.h>
#include "banc_commun.h"

typedef struct { uint8_t adr; const char *nom; bool attendu; } puce_t;
static const puce_t k_puces[] = {
    { 0x20, "PCF8574T (module E/S, ATTENDU a 0x20)", true  },
    { 0x32, "RX8130CE (horloge, interne)",           true  },
    { 0x38, "PCF8574A (si le marquage n'est pas T)", false },
    { 0x40, "INA226 (interne) / PCA9685 (retire)",   true  },
    { 0x43, "PI4IOE5V6408 (interne : boutons, LED)", true  },
    { 0x48, "LM75B (interne, temperature)",          true  },
    { 0x59, "AW9523B (interne : DI et relais)",      true  },
    { 0x68, "MPU6050 (AD0 a 0)",                     false },
    { 0x69, "MPU6050 (AD0 a 1)",                     false },
    { 0x70, "PCA9548A (multiplexeur, V1)",           false },
    { 0x76, "BME680 (SDO a 0)",                      false },
    { 0x77, "BME680 (SDO a 1)",                      false },
};
#define N_PUCES (sizeof(k_puces) / sizeof(k_puces[0]))

static const char *nom_de(uint8_t a)
{
    for (unsigned i = 0; i < N_PUCES; i++) if (k_puces[i].adr == a) return k_puces[i].nom;
    return "inconnue";
}

static void lire_ina226(void)
{
    i2c_master_dev_handle_t d = banc_ajouter(0x40);
    uint8_t reg = 0x02, b[2];   /* registre tension du bus, 1,25 mV par pas */
    if (i2c_master_transmit_receive(d, &reg, 1, b, 2, 50) == ESP_OK) {
        unsigned raw = ((unsigned)b[0] << 8) | b[1];
        printf("  INA226 : tension du bus = %.3f V (alimentation du StamPLC : USB 5 V ou 24 V)\n", raw * 0.00125);
    }
    i2c_master_bus_rm_device(d);
}

static void lire_lm75b(void)
{
    i2c_master_dev_handle_t d = banc_ajouter(0x48);
    uint8_t reg = 0x00, b[2];
    if (i2c_master_transmit_receive(d, &reg, 1, b, 2, 50) == ESP_OK) {
        int16_t t = (int16_t)(((unsigned)b[0] << 8) | b[1]) >> 5;   /* 11 bits, 0,125 degre par pas */
        printf("  LM75B  : temperature de la carte = %.2f C\n", t * 0.125);
    }
    i2c_master_bus_rm_device(d);
}

void app_main(void)
{
    printf("\n=== T1 balayage I2C (SDA=G%d, SCL=G%d, %d Hz) ===\n", BANC_PIN_SDA, BANC_PIN_SCL, BANC_I2C_HZ);
    printf("BROCHAGE : GPIO.EXT 7 = SCL (G15) ; GPIO.EXT 8 = SDA (G13) ; GPIO.EXT 6 = 5V_OUT -> AMS1117-3.3 -> VCC du PCF8574T ;\n"
           "           GND commun ; PCF8574T : A0, A1, A2 a la masse ; les puces internes sont deja sur le bus.\n");
    banc_g3_haut();
    banc_bus_init();
    printf("Niveau des broches libres (carte seule, rien de branche sur G9/G11/G40/G41 = normal si flottantes) :\n");
    banc_etat_broche(9,  "G9  (UART CM5, MISO microSD)");
    banc_etat_broche(11, "G11 (UART CM5)");
    banc_etat_broche(40, "G40 (TX commun des JSN)");
    banc_etat_broche(41, "G41 (reset du CM5)");

    for (;;) {
        printf("\n--- balayage 0x03..0x77 ---\n");
        int trouves = 0;
        char resume[160] = "";
        bool present[128] = { 0 };
        for (uint8_t a = 0x03; a <= 0x77; a++) {
            if (banc_sonde(a)) {
                present[a] = true;
                trouves++;
                printf("  0x%02X  %s\n", a, nom_de(a));
                char t[8]; snprintf(t, sizeof t, " 0x%02X", a);
                strncat(resume, t, sizeof resume - strlen(resume) - 1);
            }
        }
        printf("RESULTAT :%s  (%d peripherique(s))\n", trouves ? resume : " aucun", trouves);

        if (!trouves) printf("  => aucun : SDA/SCL, masse commune, pull-up, G3 a 1 ? (le bus est celui du GPIO.EXT broches 7 et 8)\n");
        for (unsigned i = 0; i < N_PUCES; i++)
            if (k_puces[i].attendu && k_puces[i].adr != 0x20 && !present[k_puces[i].adr])
                printf("  ! puce interne attendue absente : 0x%02X %s\n", k_puces[i].adr, k_puces[i].nom);
        if (present[0x20])      printf("  => PCF8574T trouve a 0x20 : CONFORME au cablage v0.33 (A0, A1, A2 a la masse).\n");
        else if (present[0x38]) printf("  => adresse 0x38 : c'est un PCF8574A, pas un PCF8574T : corriger la config (adresse du miroir).\n");
        else                    printf("  => aucun PCF8574 en 0x20 ni 0x38 : module non branche, non alimente (AMS1117 3,3 V ?) ou A0-A2 non a la masse.\n");
        if (present[0x40]) lire_ina226();
        if (present[0x48]) lire_lm75b();
        banc_attendre_ms(3000);
    }
}
