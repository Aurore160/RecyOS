#include "reset_cm5.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "reset_cm5";
static bool s_actif;

static esp_err_t en_entree(void)
{
    gpio_config_t c = { .pin_bit_mask = 1ULL << RESET_CM5_PIN, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_DISABLE, .pull_down_en = GPIO_PULLDOWN_DISABLE, .intr_type = GPIO_INTR_DISABLE };
    return gpio_config(&c);
}

esp_err_t reset_cm5_init(void)
{
    s_actif = false;
    return en_entree();
}

void reset_cm5_appliquer(bool actif)
{
    if (actif == s_actif) return;
    if (actif) {
        gpio_set_level(RESET_CM5_PIN, RESET_CM5_NIVEAU_ACTIF);                      /* niveau d'abord, puis sortie : pas de glitch dans l'autre sens */
        gpio_config_t c = { .pin_bit_mask = 1ULL << RESET_CM5_PIN, .mode = GPIO_MODE_OUTPUT, .intr_type = GPIO_INTR_DISABLE };
        if (gpio_config(&c) != ESP_OK) return;                                       /* etat inchange : re-essaye au pas suivant */
        gpio_set_level(RESET_CM5_PIN, RESET_CM5_NIVEAU_ACTIF);
        ESP_LOGW(TAG, "reset du CM5 : G%d a %d", RESET_CM5_PIN, RESET_CM5_NIVEAU_ACTIF);
    } else {
        gpio_set_level(RESET_CM5_PIN, !RESET_CM5_NIVEAU_ACTIF);
        if (en_entree() != ESP_OK) return;
        ESP_LOGW(TAG, "reset du CM5 termine : G%d en entree", RESET_CM5_PIN);
    }
    s_actif = actif;
}
