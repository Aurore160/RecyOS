#include "chariot_esp.h"
#include <stddef.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_attr.h"
#include "esp_rom_sys.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "hal/gpio_ll.h"
#include "soc/gpio_struct.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "config_nema.h"
#include "config_chariot.h"
#include "config_tri.h"
#include "aw9523b.h"

#define PIN_STEP 1
#define PIN_DIR  4
#define PIN_EN   5

_Static_assert(TRI_VITESSE_MAX_MM_S * TRI_PAS_PAR_MM <= NEMA_STEP_MAX_HZ, "vitesse du chariot au-dela de la frequence STEP maximale");
_Static_assert(CHARIOT_HOMING_V_RAPIDE_MM_S * TRI_PAS_PAR_MM <= NEMA_STEP_MAX_HZ, "vitesse de homing au-dela de la frequence STEP maximale");

static const char *TAG = "chariot";

static chariot_t s_ch;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static gptimer_handle_t s_timer;
static bool s_pret;
static bool s_en_actif;

/* --- routine de la minuterie : une impulsion STEP, puis l'intervalle suivant --- */
static bool IRAM_ATTR on_alarm(gptimer_handle_t t, const gptimer_alarm_event_data_t *e, void *ctx)
{
    (void)e; (void)ctx;
    gpio_ll_set_level(&GPIO, PIN_STEP, 1);
    esp_rom_delay_us(NEMA_STEP_LARGEUR_US);
    gpio_ll_set_level(&GPIO, PIN_STEP, 0);
    /* Meme spinlock que les taches : l'etat du chariot et l'arret de la minuterie sont modifies sans interruption possible depuis l'autre coeur. */
    portENTER_CRITICAL_ISR(&s_mux);
    const uint32_t suivant = chariot_pas_fait(&s_ch);
    if (suivant == 0) {
        gptimer_stop(t);
    } else {
        gptimer_alarm_config_t ac = { .alarm_count = suivant, .reload_count = 0, .flags.auto_reload_on_alarm = true };
        gptimer_set_alarm_action(t, &ac);
    }
    portEXIT_CRITICAL_ISR(&s_mux);
    return false;
}

/* --- ops du pilote (appelees sous section critique par chariot.c) --- */
static void hw_sens(int sens)
{
    const int vers_origine = (sens < 0);
    gpio_set_level(PIN_DIR, vers_origine ? NEMA_DIR_VERS_ORIGINE_NIVEAU : !NEMA_DIR_VERS_ORIGINE_NIVEAU);
    esp_rom_delay_us(NEMA_DIR_DELAI_US);
}
static void hw_lancer(uint32_t premier_us)
{
    if (!s_en_actif) { gpio_set_level(PIN_EN, NEMA_EN_NIVEAU_ACTIF); s_en_actif = true; }   /* le premier intervalle (~5 ms) laisse le temps au driver */
    gptimer_set_raw_count(s_timer, 0);
    gptimer_alarm_config_t ac = { .alarm_count = premier_us, .reload_count = 0, .flags.auto_reload_on_alarm = true };
    gptimer_set_alarm_action(s_timer, &ac);
    gptimer_start(s_timer);
}
static void hw_couper(void) { gptimer_stop(s_timer); }
static bool hw_m18(bool *actif)
{
    uint8_t di = 0;
    if (!aw9523b_lire_di(aw9523b_global(), &di)) return false;
    *actif = (((di >> (NEMA_M18_DI - 1)) & 1u) == NEMA_M18_ACTIF_NIVEAU);
    return true;
}
static void hw_verrouiller(void)   { portENTER_CRITICAL(&s_mux); }
static void hw_deverrouiller(void) { portEXIT_CRITICAL(&s_mux); }

static const chariot_ops_t OPS = { hw_sens, hw_lancer, hw_couper, hw_m18, hw_verrouiller, hw_deverrouiller };
static const chariot_cfg_t CFG = { TRI_PAS_PAR_MM, TRI_COURSE_UTILE_MM, TRI_VITESSE_MAX_MM_S, TRI_ACCEL_MM_S2 };

/* Scrutation du M18 pendant le homing (5 ms) : priorite au-dessus de la tache logique, travail tres court. */
static void tache_homing(void *arg)
{
    (void)arg;
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        chariot_homing_pas(&s_ch, (uint32_t)(esp_timer_get_time() / 1000));
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(CHARIOT_HOMING_PERIODE_MS));
    }
}

esp_err_t chariot_esp_init(void)
{
    /* Repos : STEP et DIR a 0, driver desactive (EN inactif) tant qu'aucun mouvement n'est demande. */
    gpio_config_t sorties = { .pin_bit_mask = (1ULL << PIN_STEP) | (1ULL << PIN_DIR) | (1ULL << PIN_EN), .mode = GPIO_MODE_OUTPUT };
    esp_err_t e = gpio_config(&sorties);
    if (e != ESP_OK) return e;
    gpio_set_level(PIN_STEP, 0); gpio_set_level(PIN_DIR, 0); gpio_set_level(PIN_EN, !NEMA_EN_NIVEAU_ACTIF);
    s_en_actif = false;

    gptimer_config_t tc = { .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP, .resolution_hz = 1000000 };
    e = gptimer_new_timer(&tc, &s_timer);
    if (e != ESP_OK) return e;
    gptimer_event_callbacks_t cbs = { .on_alarm = on_alarm };
    e = gptimer_register_event_callbacks(s_timer, &cbs, NULL);
    if (e != ESP_OK) return e;
    e = gptimer_enable(s_timer);
    if (e != ESP_OK) return e;

    chariot_init(&s_ch, &CFG, &OPS);
    if (xTaskCreate(tache_homing, "homing", 3072, NULL, 6, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    s_pret = true;
    ESP_LOGI(TAG, "chariot pret : STEP G%d DIR G%d EN G%d, %d pas/mm, %d mm/s max", PIN_STEP, PIN_DIR, PIN_EN, TRI_PAS_PAR_MM, TRI_VITESSE_MAX_MM_S);
    return ESP_OK;
}

void chariot_op_deplacer(int32_t cible_mm)
{
    if (!s_pret || !chariot_deplacer_mm(&s_ch, cible_mm)) ESP_LOGW(TAG, "deplacement a %d mm refuse (pilote absent ou homing en cours)", (int)cible_mm);
}
bool chariot_op_deplacer_relatif(int32_t delta_mm, uint32_t vitesse_mm_s, bool borne)
{
    if (!s_pret || !chariot_deplacer_relatif_mm(&s_ch, delta_mm, vitesse_mm_s, borne)) {
        ESP_LOGW(TAG, "essai de deplacement %d mm refuse (pilote absent, mouvement ou homing en cours, ou hors course)", (int)delta_mm);
        return false;
    }
    return true;
}
void chariot_op_arreter(void) { if (s_pret) chariot_arreter(&s_ch); }
bool chariot_op_arrive(void) { return s_pret && chariot_arrive(&s_ch); }
void chariot_op_homing_lancer(void)
{
    if (!s_pret || !chariot_homing_lancer(&s_ch, (uint32_t)(esp_timer_get_time() / 1000))) ESP_LOGW(TAG, "homing impossible (pilote absent ou M18 illisible)");
}
chariot_homing_t chariot_esp_homing_etat(void) { return s_pret ? chariot_homing_etat(&s_ch) : CH_H_ECHEC; }
void chariot_esp_homing_acquitter(void) { if (s_pret) chariot_homing_acquitter(&s_ch); }

bool chariot_esp_zero(void) { return s_pret && chariot_definir_origine(&s_ch); }
void chariot_esp_vitesse(uint32_t mm_s) { if (s_pret) chariot_regler_vitesse(&s_ch, mm_s); }
void chariot_esp_etat(int32_t *pos_mm, uint32_t *vitesse_mm_s, bool *en_mouvement, chariot_homing_t *homing)
{
    *pos_mm = chariot_position_mm(&s_ch); *vitesse_mm_s = chariot_vitesse_mm_s(&s_ch);
    *en_mouvement = (s_ch.mode == CH_MOUVEMENT); *homing = chariot_homing_etat(&s_ch);
}
bool chariot_esp_m18(bool *actif) { return hw_m18(actif); }
bool chariot_esp_deplacer(int32_t cible_mm) { return s_pret && chariot_deplacer_mm(&s_ch, cible_mm); }
bool chariot_esp_homing(void) { return s_pret && chariot_homing_lancer(&s_ch, (uint32_t)(esp_timer_get_time() / 1000)); }
