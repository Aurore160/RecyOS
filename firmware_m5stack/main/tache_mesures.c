#include "tache_mesures.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mesures.h"
#include "capteur_presence.h"
#include "capteur_niveau.h"
#include "i2c_bus_esp.h"
#include "ina226.h"
#include "config_ina226.h"
#include "lm75b.h"
#include "config_lm75b.h"

#define I2C_DEFAUT_RETENTE_MS 5000u   /* bus en defaut : une seule tentative de lecture toutes les 5 s (chaque echec coute jusqu'a ~100 ms) */

static const char *TAG = "mesures";

static SemaphoreHandle_t s_verrou;
static mesures_t s_pub;                      /* instantane partage, sous s_verrou */
static volatile uint8_t s_bloque;            /* ecrit par la tache logique, lu par la tache niveau (un octet : acces atomique) */

static uint32_t maintenant_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void tache_presence(void *arg)
{
    (void)arg;
    mesures_t priv; mesures_init(&priv);
    const capteur_presence_ops_t *ops = capteur_presence_ops();
    uint32_t t_essai = 0; bool essai_vu = false;
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        const uint32_t now = maintenant_ms();
        if (i2c_bus_en_defaut(i2c_bus_global()) && essai_vu && (uint32_t)(now - t_essai) < I2C_DEFAUT_RETENTE_MS) {
            mesures_presence_invalider(&priv);       /* bus en defaut : pas de tentative ce pas-ci */
        } else {
            if (i2c_bus_en_defaut(i2c_bus_global())) { t_essai = now; essai_vu = true; }
            mesures_presence_pas(&priv, ops, now);
        }
        xSemaphoreTake(s_verrou, portMAX_DELAY);
        mesures_publier_presence(&s_pub, &priv);
        xSemaphoreGive(s_verrou);
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(PRESENCE_PERIODE_MS));
    }
}

/* INA226 (0x40) : registres de 16 bits, poids fort d'abord. Lecture = ecriture du numero de registre puis lecture de 2 octets. */
static bool ina_lire_reg(uint8_t reg, uint16_t *v)
{
    uint8_t b[2];
    if (!i2c_bus_ecrire(i2c_bus_global(), INA226_ADRESSE, &reg, 1) || !i2c_bus_lire(i2c_bus_global(), INA226_ADRESSE, b, 2)) return false;
    *v = (uint16_t)((b[0] << 8) | b[1]);
    return true;
}
static bool ina_ecrire_reg(uint8_t reg, uint16_t v)
{
    const uint8_t d[3] = { reg, (uint8_t)(v >> 8), (uint8_t)v };
    return i2c_bus_ecrire(i2c_bus_global(), INA226_ADRESSE, d, 3);
}
static const ina226_ops_t INA_OPS = { ina_ecrire_reg, ina_lire_reg };

static void tache_energie(void *arg)
{
    (void)arg;
    mesures_t priv; mesures_init(&priv);
    bool pret = false; uint32_t t_essai = 0; bool essai_vu = false;
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        const uint32_t now = maintenant_ms();
        const bool defaut = i2c_bus_en_defaut(i2c_bus_global());
        const bool attendre = (defaut || !pret) && essai_vu && (uint32_t)(now - t_essai) < I2C_DEFAUT_RETENTE_MS;   /* bus en defaut ou puce muette : un essai toutes les 5 s */
        if (attendre) {
            mesures_energie_invalider(&priv);
        } else {
            if (defaut || !pret) { t_essai = now; essai_vu = true; }
            if (!pret) {
                pret = ina226_init(&INA_OPS);
                if (pret) ESP_LOGI(TAG, "INA226 pret (0x%02X)%s", INA226_ADRESSE, INA226_R_SHUNT_MOHM ? "" : " : shunt inconnu, courant invalide");
            }
            if (pret) mesures_energie_pas(&priv, &INA_OPS, now); else mesures_energie_invalider(&priv);
        }
        xSemaphoreTake(s_verrou, portMAX_DELAY);
        mesures_publier_energie(&s_pub, &priv);
        xSemaphoreGive(s_verrou);
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(INA226_PERIODE_MS));
    }
}

/* LM75B (0x48) : temperature de la carte, registre 16 bits poids fort d'abord. */
static bool lm_lire_reg16(uint8_t reg, uint16_t *v)
{
    uint8_t b[2];
    if (!i2c_bus_ecrire(i2c_bus_global(), LM75B_ADRESSE, &reg, 1) || !i2c_bus_lire(i2c_bus_global(), LM75B_ADRESSE, b, 2)) return false;
    *v = (uint16_t)((b[0] << 8) | b[1]);
    return true;
}
static bool lm_lire_reg8(uint8_t reg, uint8_t *v)
{
    return i2c_bus_ecrire(i2c_bus_global(), LM75B_ADRESSE, &reg, 1) && i2c_bus_lire(i2c_bus_global(), LM75B_ADRESSE, v, 1);
}
static const lm75b_ops_t LM_OPS = { lm_lire_reg16, lm_lire_reg8 };

static void tache_carte(void *arg)
{
    (void)arg;
    mesures_t priv; mesures_init(&priv);
    bool pret = false; uint32_t t_essai = 0; bool essai_vu = false;
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        const uint32_t now = maintenant_ms();
        const bool defaut = i2c_bus_en_defaut(i2c_bus_global());
        const bool attendre = (defaut || !pret) && essai_vu && (uint32_t)(now - t_essai) < I2C_DEFAUT_RETENTE_MS;
        if (attendre) {
            mesures_carte_invalider(&priv);
        } else {
            if (defaut || !pret) { t_essai = now; essai_vu = true; }
            if (!pret) {
                pret = lm75b_init(&LM_OPS);
                if (pret) ESP_LOGI(TAG, "LM75B pret (0x%02X)", LM75B_ADRESSE);
            }
            if (pret) mesures_carte_pas(&priv, &LM_OPS, now); else mesures_carte_invalider(&priv);
        }
        xSemaphoreTake(s_verrou, portMAX_DELAY);
        mesures_publier_carte(&s_pub, &priv);
        xSemaphoreGive(s_verrou);
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(LM75B_PERIODE_MS));
    }
}

static void tache_niveau(void *arg)
{
    (void)arg;
    mesures_t priv; mesures_init(&priv);
    const capteur_niveau_ops_t *ops = capteur_niveau_ops();
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        /* Temperature : seul le BME680 (pas encore pilote) la donnerait ; le LM75B mesure la carte, pas l'air du bac. Valeur par defaut. */
        const int i = mesures_niveau_pas(&priv, ops, NIVEAU_TEMP_DEFAUT_C, false, s_bloque, maintenant_ms());
        xSemaphoreTake(s_verrou, portMAX_DELAY);
        mesures_publier_niveau(&s_pub, &priv, i);
        xSemaphoreGive(s_verrou);
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(NIVEAU_PERIODE_CYCLE_MS));
    }
}

void tache_mesures_bloque(uint8_t masque) { s_bloque = masque; }

void tache_mesures_remplir(rapport_mesures_t *r, uint32_t now_ms)
{
    if (s_verrou == NULL) return;                    /* taches non demarrees : tout reste invalide */
    xSemaphoreTake(s_verrou, portMAX_DELAY);
    mesures_remplir(&s_pub, r, now_ms);
    xSemaphoreGive(s_verrou);
}

void tache_mesures_instantane(mesures_t *out)
{
    if (s_verrou == NULL) { mesures_init(out); return; }
    xSemaphoreTake(s_verrou, portMAX_DELAY);
    *out = s_pub;
    xSemaphoreGive(s_verrou);
}

esp_err_t tache_mesures_demarrer(void)
{
    mesures_init(&s_pub);
    s_verrou = xSemaphoreCreateMutex();
    if (s_verrou == NULL) return ESP_ERR_NO_MEM;
    if (xTaskCreate(tache_presence, "presence", 3072, NULL, 4, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    if (xTaskCreate(tache_niveau, "niveau", 4096, NULL, 3, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    if (xTaskCreate(tache_energie, "energie", 3072, NULL, 3, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    if (xTaskCreate(tache_carte, "carte", 3072, NULL, 3, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    ESP_LOGI(TAG, "taches presence (%d ms), niveau (%d ms, un bac par periode) et energie INA226 (%d ms) demarrees", PRESENCE_PERIODE_MS, NIVEAU_PERIODE_CYCLE_MS, INA226_PERIODE_MS);
    return ESP_OK;
}
