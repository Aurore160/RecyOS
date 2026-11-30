#include "ota_esp.h"
#include "esp_log.h"
#include "esp_ota_ops.h"

static const char *TAG = "ota";

void ota_esp_valider(void)
{
    esp_ota_img_states_t etat = ESP_OTA_IMG_UNDEFINED;
    const esp_partition_t *p = esp_ota_get_running_partition();
    if (p == NULL || esp_ota_get_state_partition(p, &etat) != ESP_OK) { ESP_LOGW(TAG, "etat de la partition illisible : aucune validation"); return; }
    if (etat != ESP_OTA_IMG_PENDING_VERIFY) return;                 /* flashe par USB, ou deja valide : rien a faire */
    const esp_err_t e = esp_ota_mark_app_valid_cancel_rollback();
    if (e == ESP_OK) ESP_LOGI(TAG, "mise a jour validee : ce firmware est conserve");
    else ESP_LOGE(TAG, "validation impossible (%s) : retour a l'ancien firmware au prochain redemarrage", esp_err_to_name(e));
}
