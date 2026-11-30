#pragma once
/*
 * Banc de test StamPLC K141 : fonctions communes (copie identique dans chaque projet t1..t4, main/banc_commun.h).
 * Ne fait PARTIE ni du firmware ni de ses tests PC : ce sont des programmes jetables pour le banc.
 *
 * Faits utilises (Vérifié dans la spec StamPLC v3.3 et le câblage v0.33) :
 *  - bus I2C du GPIO.EXT = bus interne : SCL = G15, SDA = G13 ; puces internes INA226 0x40, LM75B 0x48, RX8130CE 0x32,
 *    PI4IOE5V6408 0x43, AW9523B 0x59 ;
 *  - G3 = reset des puces I2C et du LCD : il doit etre a 1 avant de parler aux puces (consigne ESPHome M5Stack) ;
 *  - PCF8574T : P0 = RCWL-0516 (entree), P1..P3 = RX des 3 JSN, P4..P7 = relais ACTIFS A 0 (1 = repos).
 * REGLE DE SECURITE : ces programmes n'ecrivent JAMAIS 0 sur P4..P7 (relais) : le bit est force a 1 a chaque ecriture.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BANC_PIN_SDA        13
#define BANC_PIN_SCL        15
#define BANC_PIN_RESET_I2C  3
#ifndef BANC_I2C_HZ
#define BANC_I2C_HZ         100000
#endif
#define PCF_FORCE_HAUT      0xF1   /* P0 (entree RCWL) et P4..P7 (relais au repos) toujours a 1 */
#define PCF_BIT_RX1       0x02
#define PCF_BIT_RX2       0x04
#define PCF_BIT_RX3       0x08

static i2c_master_bus_handle_t g_bus;
static i2c_master_dev_handle_t g_pcf;
static uint8_t g_pcf_addr;

static inline void banc_attendre_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

static inline void banc_g3_haut(void)
{
    gpio_config_t c = { .pin_bit_mask = 1ULL << BANC_PIN_RESET_I2C, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&c);
    gpio_set_level(BANC_PIN_RESET_I2C, 1);
    banc_attendre_ms(50);
}

static inline void banc_bus_init(void)
{
    i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = BANC_PIN_SDA,
        .scl_io_num = BANC_PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,   /* en plus des pull-up de la carte et des modules (non vérifié) */
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &g_bus));
}

static inline bool banc_sonde(uint8_t adresse)
{
    return i2c_master_probe(g_bus, adresse, 50) == ESP_OK;
}

static inline i2c_master_dev_handle_t banc_ajouter(uint8_t adresse)
{
    i2c_device_config_t d = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = adresse, .scl_speed_hz = BANC_I2C_HZ };
    i2c_master_dev_handle_t h = NULL;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(g_bus, &d, &h));
    return h;
}

/* Cherche le PCF8574 (0x20..0x27) ou le PCF8574A (0x38..0x3F). Rend true et remplit g_pcf / g_pcf_addr. */
static inline bool banc_pcf_detecter(void)
{
    for (uint8_t a = 0x20; a <= 0x27; a++) if (banc_sonde(a)) { g_pcf_addr = a; g_pcf = banc_ajouter(a); return true; }
    for (uint8_t a = 0x38; a <= 0x3F; a++) if (banc_sonde(a)) { g_pcf_addr = a; g_pcf = banc_ajouter(a); return true; }
    return false;
}

/* Ecrit l'octet voulu en forcant P0 et P4..P7 a 1 (jamais de relais excite). */
static inline esp_err_t banc_pcf_ecrire(uint8_t v)
{
    v |= PCF_FORCE_HAUT;
    return i2c_master_transmit(g_pcf, &v, 1, 50);
}

static inline esp_err_t banc_pcf_lire(uint8_t *v)
{
    return i2c_master_receive(g_pcf, v, 1, 50);
}

static inline void banc_binaire(uint8_t v, char *out) /* out : 9 octets, P7..P0 */
{
    for (int i = 0; i < 8; i++) out[i] = (v & (0x80 >> i)) ? '1' : '0';
    out[8] = 0;
}

/* Etat d'une broche : lue avec pull-up puis pull-down. Identique = niveau tenu par le montage ; different = flottante. */
static inline void banc_etat_broche(int g, const char *nom)
{
    gpio_config_t c = { .pin_bit_mask = 1ULL << g, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE };
    gpio_config(&c);
    banc_attendre_ms(5);
    int haut = gpio_get_level(g);
    c.pull_up_en = GPIO_PULLUP_DISABLE; c.pull_down_en = GPIO_PULLDOWN_ENABLE;
    gpio_config(&c);
    banc_attendre_ms(5);
    int bas = gpio_get_level(g);
    c.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&c);
    if (haut == bas) printf("  G%-2d %-28s : tenue a %d (niveau impose par le montage)\n", g, nom, haut);
    else             printf("  G%-2d %-28s : FLOTTANTE (suit le pull : %d avec pull-up, %d avec pull-down)\n", g, nom, haut, bas);
}
