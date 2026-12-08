#include "drivers.h"
#include "config_i2c.h"
#include "config_aw9523b.h"
#include "i2c_bus_esp.h"
#include "pcf8574_miroir.h"
#include "aw9523b.h"
#include "reset_cm5.h"
#include "esp_log.h"

static const char *TAG = "drivers";

esp_err_t drivers_init(void)
{
    /* Premiere action : le bus (G3 a 1, bus libere). Puis les deux puces, INDEPENDAMMENT : le module externe PCF8574T peut etre absent sur un banc,
     * l'AW9523B (interne au StamPLC) doit quand meme demarrer, relais coupes. Rend ESP_ERR_NOT_FOUND si l'une des deux est muette. */
    reset_cm5_init();                       /* G41 en entree (repos) : tout premier geste, avant meme le bus */
    esp_err_t e = i2c_bus_esp_init();
    if (e != ESP_OK) return e;
    esp_err_t res = ESP_OK;

    /* PCF8574T : 0xF1 = relais des verins au repos, RX JSN a 0. */
    if (pcf8574_init(pcf8574_global(), i2c_bus_esp_pcf8574_ops())) {
        ESP_LOGI(TAG, "PCF8574T au repos (0xF1)");
    } else {
        ESP_LOGE(TAG, "PCF8574T muet a 0x%02X : etat des relais des verins inconnu, verins interdits", I2C_ADRESSE_PCF8574);
        res = ESP_ERR_NOT_FOUND;
    }
    /* AW9523B interne (DI et relais DO1 a DO4) : relais coupes. Muette : barre LED et charge USB impossibles, DI illisibles. */
    if (aw9523b_init(aw9523b_global(), i2c_bus_esp_aw9523b_ops())) {
        ESP_LOGI(TAG, "AW9523B prete, relais DO1 a DO4 coupes");
    } else {
        ESP_LOGE(TAG, "AW9523B muette ou inconnue a 0x%02X : DI illisibles, relais DO1 a DO4 inutilisables", I2C_ADRESSE_AW9523B);
        res = ESP_ERR_NOT_FOUND;
    }
    return res;
}
