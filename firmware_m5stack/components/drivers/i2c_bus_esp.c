#include "i2c_bus_esp.h"
#include "config_i2c.h"
#include "config_aw9523b.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "i2c_bus";

#define NB_ESCLAVES_MAX 8                   /* adresses distinctes utilisees sur le bus */

static i2c_master_bus_handle_t s_bus;
static struct { uint8_t adresse; i2c_master_dev_handle_t dev; } s_esclaves[NB_ESCLAVES_MAX];
static int s_nb_esclaves;
static SemaphoreHandle_t s_verrou_bus;      /* verrou du bus : priorite heritee (mutex) */
static SemaphoreHandle_t s_verrou_aw;       /* verrou du pilote AW9523B, pris avant celui du bus */
static SemaphoreHandle_t s_verrou_pcf;      /* verrou du miroir PCF8574, pris avant celui du bus */
static i2c_bus_t s_i2c;

static bool creer_bus(void)
{
    i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_PIN_SDA,
        .scl_io_num = I2C_PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,   /* en plus des pull-up de la carte (non verifie) */
    };
    s_nb_esclaves = 0;
    return i2c_new_master_bus(&cfg, &s_bus) == ESP_OK;
}

static i2c_master_dev_handle_t esclave(uint8_t adresse)
{
    for (int i = 0; i < s_nb_esclaves; i++) if (s_esclaves[i].adresse == adresse) return s_esclaves[i].dev;
    if (s_nb_esclaves >= NB_ESCLAVES_MAX || s_bus == NULL) return NULL;
    i2c_device_config_t d = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = adresse, .scl_speed_hz = I2C_FREQUENCE_HZ };
    i2c_master_dev_handle_t h = NULL;
    if (i2c_master_bus_add_device(s_bus, &d, &h) != ESP_OK) return NULL;
    s_esclaves[s_nb_esclaves].adresse = adresse; s_esclaves[s_nb_esclaves].dev = h; s_nb_esclaves++;
    return h;
}

static bool hal_ecrire(uint8_t a, const uint8_t *d, size_t n)
{
    i2c_master_dev_handle_t h = esclave(a);
    return h != NULL && i2c_master_transmit(h, d, n, I2C_TIMEOUT_MS) == ESP_OK;
}

static bool hal_lire(uint8_t a, uint8_t *d, size_t n)
{
    i2c_master_dev_handle_t h = esclave(a);
    return h != NULL && i2c_master_receive(h, d, n, I2C_TIMEOUT_MS) == ESP_OK;
}

static bool hal_sda_basse(void) { return gpio_get_level(I2C_PIN_SDA) == 0; }

static void hal_liberer_bus(void)
{
    for (int i = 0; i < s_nb_esclaves; i++) i2c_master_bus_rm_device(s_esclaves[i].dev);
    s_nb_esclaves = 0;
    if (s_bus) { i2c_del_master_bus(s_bus); s_bus = NULL; }
    gpio_config_t c = {
        .pin_bit_mask = (1ULL << I2C_PIN_SDA) | (1ULL << I2C_PIN_SCL),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,      /* drain ouvert : 1 = ligne relachee */
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&c);
    gpio_set_level(I2C_PIN_SDA, 1);
    gpio_set_level(I2C_PIN_SCL, 1);
    esp_rom_delay_us(I2C_RECUP_DEMI_PERIODE_US);
}

static void hal_impulsion_scl(void)
{
    gpio_set_level(I2C_PIN_SCL, 0); esp_rom_delay_us(I2C_RECUP_DEMI_PERIODE_US);
    gpio_set_level(I2C_PIN_SCL, 1); esp_rom_delay_us(I2C_RECUP_DEMI_PERIODE_US);
}

static void hal_stop(void)
{
    gpio_set_level(I2C_PIN_SCL, 0); esp_rom_delay_us(I2C_RECUP_DEMI_PERIODE_US);
    gpio_set_level(I2C_PIN_SDA, 0); esp_rom_delay_us(I2C_RECUP_DEMI_PERIODE_US);
    gpio_set_level(I2C_PIN_SCL, 1); esp_rom_delay_us(I2C_RECUP_DEMI_PERIODE_US);
    gpio_set_level(I2C_PIN_SDA, 1); esp_rom_delay_us(I2C_RECUP_DEMI_PERIODE_US);
}

static bool hal_reprendre_bus(void)
{
    /* rend les broches au controleur : la configuration GPIO a drain ouvert est remplacee par celle de i2c_new_master_bus() */
    return creer_bus();
}

static bool hal_prendre(uint32_t attente_ms) { return s_verrou_bus != NULL && xSemaphoreTake(s_verrou_bus, pdMS_TO_TICKS(attente_ms)) == pdTRUE; }
static void hal_rendre(void) { xSemaphoreGive(s_verrou_bus); }

static const i2c_hal_t HAL = {
    hal_ecrire, hal_lire, hal_sda_basse, hal_liberer_bus, hal_impulsion_scl, hal_stop, hal_reprendre_bus, hal_prendre, hal_rendre
};

esp_err_t i2c_bus_esp_init(void)
{
    if (s_verrou_bus == NULL) {
        s_verrou_bus = xSemaphoreCreateMutex();
        s_verrou_pcf = xSemaphoreCreateMutex();
        s_verrou_aw = xSemaphoreCreateMutex();
        if (s_verrou_bus == NULL || s_verrou_pcf == NULL || s_verrou_aw == NULL) return ESP_ERR_NO_MEM;
    }
    /* G3 a 1 AVANT toute transaction (consigne M5Stack) : sinon les puces internes et le LCD restent en reset */
    gpio_config_t c = { .pin_bit_mask = 1ULL << I2C_PIN_RESET_PUCES, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&c);
    gpio_set_level(I2C_PIN_RESET_PUCES, 1);
    vTaskDelay(pdMS_TO_TICKS(50));

    if (!creer_bus()) { ESP_LOGE(TAG, "creation du bus I2C impossible"); return ESP_FAIL; }
    if (!i2c_bus_init(&s_i2c, &HAL)) { ESP_LOGE(TAG, "bus I2C bloque au demarrage (SDA tenue a 0)"); return ESP_FAIL; }
    return ESP_OK;
}

i2c_bus_t *i2c_bus_global(void) { return &s_i2c; }

static bool pcf_ecrire(uint8_t octet) { return i2c_bus_ecrire(&s_i2c, I2C_ADRESSE_PCF8574, &octet, 1); }
static bool pcf_lire(uint8_t *octet)  { return i2c_bus_lire(&s_i2c, I2C_ADRESSE_PCF8574, octet, 1); }
static void pcf_verrouiller(void)     { xSemaphoreTake(s_verrou_pcf, portMAX_DELAY); }   /* le detenteur n'attend le bus que 200 ms au plus par operation */
static void pcf_deverrouiller(void)   { xSemaphoreGive(s_verrou_pcf); }

static const pcf8574_ops_t PCF_OPS = { pcf_ecrire, pcf_lire, pcf_verrouiller, pcf_deverrouiller };
const pcf8574_ops_t *i2c_bus_esp_pcf8574_ops(void) { return &PCF_OPS; }

static bool aw_ecrire_reg(uint8_t reg, uint8_t valeur) { const uint8_t d[2] = { reg, valeur }; return i2c_bus_ecrire(&s_i2c, I2C_ADRESSE_AW9523B, d, 2); }
static bool aw_lire_reg(uint8_t reg, uint8_t *valeur) { return i2c_bus_ecrire(&s_i2c, I2C_ADRESSE_AW9523B, &reg, 1) && i2c_bus_lire(&s_i2c, I2C_ADRESSE_AW9523B, valeur, 1); }
static void aw_verrouiller(void)   { xSemaphoreTake(s_verrou_aw, portMAX_DELAY); }
static void aw_deverrouiller(void) { xSemaphoreGive(s_verrou_aw); }

static uint32_t aw_maintenant_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
static const aw9523b_ops_t AW_OPS = { aw_ecrire_reg, aw_lire_reg, aw_verrouiller, aw_deverrouiller, aw_maintenant_ms };
const aw9523b_ops_t *i2c_bus_esp_aw9523b_ops(void) { return &AW_OPS; }
