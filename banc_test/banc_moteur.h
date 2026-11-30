#pragma once
/*
 * Banc de test StamPLC K141 : Nema 23 (MKS SERVO57A) et servo MG996R. Copie identique dans t5, t6, t7 (main/banc_moteur.h).
 *
 * BROCHAGE (cablage v0.33 chap. 4.6 et 4.8 ; port A = G1/G2, port C = G4/G5 du StamPLC) :
 *   STEP  : Port A G1  -> (1 kohm serie propose, MK4) -> entree STP du MKS SERVO57A
 *   DIR   : Port C G4  -> (1 kohm serie propose)      -> entree DIR du MKS
 *   EN    : Port C G5  -> (1 kohm serie propose)      -> entree EN du MKS
 *   Servo : Port A G2  -> fil signal du MG996R
 *   Sorties en PUSH-PULL 3,3 V, JAMAIS en open-drain (le MKS tire ses entrees au 5 V par 10 kohm via un FDN337N).
 *   GND commun obligatoire : StamPLC, MKS, servo, alimentations.
 *   MKS : broche "5V" de J3 <- 5 V logique (module XL4016 5 V, PAS le 5V_OUT du StamPLC) ; VIN/VMOT <- module 23,4 V
 *         (a mesurer a vide AVANT de brancher le MKS : essai E1) ; moteur Nema 23 sur les 4 bornes du MKS.
 *   Servo MG996R : 5 V <- module 5 V logique (pointe ~2,5 A), JAMAIS le 5V_OUT du StamPLC (700 mA pour tout le connecteur) ;
 *         condensateur 470 a 1000 uF au plus pres du servo ; fil signal en 3,3 V depuis G2.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PIN_STEP   1
#define PIN_SERVO  2
#define PIN_DIR    4
#define PIN_EN     5

/* ---- reglages du MKS (a relever dans le menu de l'ecran OLED du MKS) ---- */
#ifndef BANC_EN_ACTIF
#define BANC_EN_ACTIF       0       /* niveau sur EN qui ACTIVE le moteur : 0 ou 1 (polarite NON verifiee, point MK2) */
#endif
#ifndef BANC_MICROPAS
#define BANC_MICROPAS       16      /* micro-pas du MKS (menu "MStep") : 16 SUPPOSE comme dans config_tri.h */
#endif
#define BANC_PAS_PAR_TOUR   (200 * BANC_MICROPAS)   /* Nema 1,8 degre = 200 pas/tour (config_tri.h) */
#define BANC_STEP_LARGEUR_US 20     /* largeur d'impulsion STEP (config_nema.h : 5 us minimum) */
#define BANC_STEP_MAX_HZ    20000   /* limite de config_nema.h */

static inline void banc_attendre_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

static inline void banc_raison_reset(void)
{
    esp_reset_reason_t r = esp_reset_reason();
    const char *n = r == ESP_RST_POWERON ? "mise sous tension" : r == ESP_RST_SW ? "reset logiciel" : r == ESP_RST_BROWNOUT ? "BROWNOUT (chute d'alimentation !)" :
                    r == ESP_RST_PANIC ? "plantage (panic)" : r == ESP_RST_TASK_WDT ? "watchdog de tache" : r == ESP_RST_INT_WDT ? "watchdog interruption" :
                    r == ESP_RST_USB ? "USB" : "autre";
    printf("Cause du dernier demarrage : %s (%d)\n", n, (int)r);
}

/* ------------------------------ Nema 23 / MKS ------------------------------ */
static inline void nema_en(bool actif)   { gpio_set_level(PIN_EN, actif ? BANC_EN_ACTIF : !BANC_EN_ACTIF); }
static inline void nema_dir(bool sens)   { gpio_set_level(PIN_DIR, sens ? 1 : 0); banc_attendre_ms(2); }   /* >= 10 us avant STEP */

/* STEP piloté en logiciel (GPIO) : nombre de pas EXACT. */
static inline void nema_step_gpio(void)
{
    ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    gpio_reset_pin(PIN_STEP);
    gpio_config_t c = { .pin_bit_mask = 1ULL << PIN_STEP, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&c);
    gpio_set_level(PIN_STEP, 0);
}

static inline void nema_init(void)
{
    gpio_config_t c = { .pin_bit_mask = (1ULL << PIN_DIR) | (1ULL << PIN_EN), .mode = GPIO_MODE_OUTPUT };   /* push-pull */
    gpio_config(&c);
    nema_en(false);                  /* moteur libre au demarrage */
    gpio_set_level(PIN_DIR, 0);
    gpio_config_t s = { .pin_bit_mask = 1ULL << PIN_STEP, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&s);
    gpio_set_level(PIN_STEP, 0);
    ledc_timer_config_t t = { .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_8_BIT, .timer_num = LEDC_TIMER_0,
                              .freq_hz = 500, .clk_cfg = LEDC_AUTO_CLK };
    ledc_timer_config(&t);
}

/* n pas a la frequence hz (0 < hz <= 1000 conseille : mode lent, pas exacts). */
static inline void nema_pas(uint32_t n, uint32_t hz)
{
    nema_step_gpio();
    uint32_t periode = 1000000UL / hz;
    for (uint32_t i = 0; i < n; i++) {
        gpio_set_level(PIN_STEP, 1);
        esp_rom_delay_us(BANC_STEP_LARGEUR_US);
        gpio_set_level(PIN_STEP, 0);
        uint32_t reste = periode - BANC_STEP_LARGEUR_US;
        if (reste >= 2000) { banc_attendre_ms(reste / 1000); esp_rom_delay_us(reste % 1000); }
        else esp_rom_delay_us(reste);
        if ((i & 63) == 63) vTaskDelay(1);        /* laisse respirer le watchdog */
    }
}

/* Rampe de frequence sur STEP (LEDC, rapport cyclique 50 %) : montee fmin->fmax, palier, descente fmax->fmin.
 * tick(ms) est appele toutes les 10 ms (peut etre NULL). Rend le nombre de pas ESTIME (non compte). */
static inline uint32_t nema_rampe(uint32_t fmin, uint32_t fmax, uint32_t t_acc_ms, uint32_t t_palier_ms, void (*tick)(uint32_t ms_ecoulees))
{
    gpio_reset_pin(PIN_STEP);
    ledc_timer_config_t t = { .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_8_BIT, .timer_num = LEDC_TIMER_0,
                              .freq_hz = fmin, .clk_cfg = LEDC_AUTO_CLK };
    ledc_timer_config(&t);
    ledc_channel_config_t ch = { .gpio_num = PIN_STEP, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0,
                                 .intr_type = LEDC_INTR_DISABLE, .timer_sel = LEDC_TIMER_0, .duty = 128, .hpoint = 0 };
    ledc_channel_config(&ch);
    double est = 0; uint32_t ms = 0;
    for (uint32_t t_ms = 0; t_ms < t_acc_ms; t_ms += 10, ms += 10) {                       /* montee */
        uint32_t f = fmin + (uint32_t)((uint64_t)(fmax - fmin) * t_ms / t_acc_ms);
        ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, f); est += f * 0.010;
        if (tick) tick(ms);
        banc_attendre_ms(10);
    }
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, fmax);
    for (uint32_t t_ms = 0; t_ms < t_palier_ms; t_ms += 10, ms += 10) { est += fmax * 0.010; if (tick) tick(ms); banc_attendre_ms(10); }
    for (uint32_t t_ms = 0; t_ms < t_acc_ms; t_ms += 10, ms += 10) {                       /* descente */
        uint32_t f = fmax - (uint32_t)((uint64_t)(fmax - fmin) * t_ms / t_acc_ms);
        ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, f); est += f * 0.010;
        if (tick) tick(ms);
        banc_attendre_ms(10);
    }
    nema_step_gpio();
    return (uint32_t)est;
}

/* ------------------------------ Servo MG996R ------------------------------- */
#ifndef BANC_SERVO_US_MIN
#define BANC_SERVO_US_MIN   1000    /* limites de securite du test (largeur d'impulsion, us) : ne jamais sortir de cette plage */
#endif
#ifndef BANC_SERVO_US_MAX
#define BANC_SERVO_US_MAX   2000
#endif
#define BANC_SERVO_RES_BITS 14

static inline void servo_us(uint32_t us)
{
    if (us < BANC_SERVO_US_MIN) us = BANC_SERVO_US_MIN;
    if (us > BANC_SERVO_US_MAX) us = BANC_SERVO_US_MAX;
    uint32_t duty = (uint32_t)(((uint64_t)us << BANC_SERVO_RES_BITS) / 20000ULL);   /* periode 20 ms */
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1);
}

static inline void servo_init(uint32_t us_depart)
{
    ledc_timer_config_t t = { .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_14_BIT, .timer_num = LEDC_TIMER_1,
                              .freq_hz = 50, .clk_cfg = LEDC_AUTO_CLK };
    ledc_timer_config(&t);
    ledc_channel_config_t ch = { .gpio_num = PIN_SERVO, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_1,
                                 .intr_type = LEDC_INTR_DISABLE, .timer_sel = LEDC_TIMER_1, .duty = 0, .hpoint = 0 };
    ledc_channel_config(&ch);
    servo_us(us_depart);
}

/* Deplacement lent de us_a vers us_b : pas de 10 us toutes les 20 ms (50 us/s x ... = 500 us/s). */
static inline void servo_aller(uint32_t us_a, uint32_t us_b)
{
    if (us_a <= us_b) for (uint32_t u = us_a; u <= us_b; u += 10) { servo_us(u); banc_attendre_ms(20); }
    else              for (uint32_t u = us_a; u >= us_b; u -= 10) { servo_us(u); banc_attendre_ms(20); if (u < 10) break; }
}

static inline void servo_relacher(void) { ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_1, 0); }   /* plus de signal */
