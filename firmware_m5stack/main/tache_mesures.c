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
#include "bme680.h"
#include "config_bme680.h"
#include "mpu6050.h"
#include "config_mpu6050.h"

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

/* BME680 (0x76 puis 0x77) et MPU6050 (0x68 puis 0x69) : jamais vus sur le bus du K141. Tant qu'ils ne repondent pas : un essai toutes les 5 s, mesure invalide ("capteur absent"). */
static uint8_t s_adr_bme = BME680_ADRESSE_1;
static bool reg_lire(uint8_t adr, uint8_t reg, uint8_t *buf, uint8_t n) { return i2c_bus_ecrire(i2c_bus_global(), adr, &reg, 1) && i2c_bus_lire(i2c_bus_global(), adr, buf, n); }
static bool reg_ecrire(uint8_t adr, uint8_t reg, uint8_t v) { const uint8_t d[2] = { reg, v }; return i2c_bus_ecrire(i2c_bus_global(), adr, d, 2); }
static bool bme_lire(uint8_t reg, uint8_t *buf, uint8_t n) { return reg_lire(s_adr_bme, reg, buf, n); }
static bool bme_ecrire(uint8_t reg, uint8_t v) { return reg_ecrire(s_adr_bme, reg, v); }
#if MPU6050_ACTIF
static uint8_t s_adr_mpu = MPU6050_ADRESSE_1;
static bool mpu_lire(uint8_t reg, uint8_t *buf, uint8_t n) { return reg_lire(s_adr_mpu, reg, buf, n); }
static bool mpu_ecrire(uint8_t reg, uint8_t v) { return reg_ecrire(s_adr_mpu, reg, v); }
#endif
static const bme680_ops_t BME_OPS = { bme_lire, bme_ecrire };
#if MPU6050_ACTIF
static const mpu6050_ops_t MPU_OPS = { mpu_lire, mpu_ecrire };
#endif

static void tache_air(void *arg)
{
    (void)arg;
    mesures_t priv; mesures_init(&priv);
    bme680_t bme = {0};
    uint32_t t_essai = 0; bool essai_vu = false;
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        const uint32_t now = maintenant_ms();
        const bool defaut = i2c_bus_en_defaut(i2c_bus_global());
        const bool attendre = (defaut || !bme.pret) && essai_vu && (uint32_t)(now - t_essai) < I2C_DEFAUT_RETENTE_MS;
        if (attendre) {
            mesures_air_invalider(&priv);
        } else {
            if (defaut || !bme.pret) { t_essai = now; essai_vu = true; }
            if (!bme.pret) {
                static const uint8_t adr[2] = { BME680_ADRESSE_1, BME680_ADRESSE_2 };
                for (int i = 0; i < 2 && !bme.pret; i++) { s_adr_bme = adr[i]; if (bme680_init(&bme, &BME_OPS)) ESP_LOGI(TAG, "BME680 pret (0x%02X)", s_adr_bme); }
            }
            if (bme.pret) {
                if (!bme680_pas(&bme, &BME_OPS, &priv.air, now) && i2c_bus_en_defaut(i2c_bus_global())) bme.pret = false;   /* bus perdu : on re-identifie au retour */
            } else mesures_air_invalider(&priv);
        }
        xSemaphoreTake(s_verrou, portMAX_DELAY);
        mesures_publier_air(&s_pub, &priv);
        xSemaphoreGive(s_verrou);
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(BME680_PERIODE_MS));
    }
}

#if MPU6050_ACTIF
static void tache_inclinaison(void *arg)
{
    (void)arg;
    mesures_t priv; mesures_init(&priv);
    mpu6050_t mpu = {0};
    uint32_t t_essai = 0; bool essai_vu = false;
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        const uint32_t now = maintenant_ms();
        const bool defaut = i2c_bus_en_defaut(i2c_bus_global());
        const bool attendre = (defaut || !mpu.pret) && essai_vu && (uint32_t)(now - t_essai) < I2C_DEFAUT_RETENTE_MS;
        if (attendre) {
            mesures_incl_invalider(&priv);
        } else {
            if (defaut || !mpu.pret) { t_essai = now; essai_vu = true; }
            if (!mpu.pret) {
                static const uint8_t adr[2] = { MPU6050_ADRESSE_1, MPU6050_ADRESSE_2 };
                for (int i = 0; i < 2 && !mpu.pret; i++) { s_adr_mpu = adr[i]; if (mpu6050_init(&mpu, &MPU_OPS)) ESP_LOGI(TAG, "MPU6050 pret (0x%02X)", s_adr_mpu); }
            }
            if (mpu.pret) {
                if (!mpu6050_pas(&mpu, &MPU_OPS, &priv.incl, now) && i2c_bus_en_defaut(i2c_bus_global())) mpu.pret = false;
            } else mesures_incl_invalider(&priv);
        }
        xSemaphoreTake(s_verrou, portMAX_DELAY);
        mesures_publier_incl(&s_pub, &priv);
        xSemaphoreGive(s_verrou);
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(MPU6050_PERIODE_MS));
    }
}
#endif

static void tache_niveau(void *arg)
{
    (void)arg;
    mesures_t priv; mesures_init(&priv);
    const capteur_niveau_ops_t *ops = capteur_niveau_ops();
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        /* Temperature pour la correction du JSN : valeur par defaut. Le BME680 mesure la zone technique et le LM75B la carte, pas l'air des bacs. */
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
    if (xTaskCreate(tache_air, "air", 3072, NULL, 3, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
#if MPU6050_ACTIF
    if (xTaskCreate(tache_inclinaison, "incl", 3072, NULL, 3, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
#endif
    ESP_LOGI(TAG, "taches presence (%d ms), niveau (%d ms, un bac par periode) et energie INA226 (%d ms) demarrees", PRESENCE_PERIODE_MS, NIVEAU_PERIODE_CYCLE_MS, INA226_PERIODE_MS);
    return ESP_OK;
}
