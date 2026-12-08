#include "esp_log.h"
#include "drivers.h"
#include "securite.h"
#include "tache_logique.h"
#include "tache_mesures.h"
#include "chariot_esp.h"
#include "banc_console.h"
#include "servo_esp.h"
#include "rtc_esp.h"

static const char *TAG = "recystation";

/* Ordre de demarrage (ne pas le changer sans raison) :
 *  1. securite : etat sur par defaut avant tout ;
 *  2. pilotes : G41 en entree, bus I2C (G3 a 1), PCF8574T et AW9523B, relais coupes ;
 *  3. RTC : lecture de l'etat de l'horloge (journal seulement) ;
 *  4. mesures (presence, niveau, energie) : la tache logique lit leur instantane des son premier pas ;
 *  5. chariot et servo : la tache logique en a besoin des son premier pas, et aucune impulsion n'est envoyee avant un ordre ;
 *  6. tache logique : UART vers le CM5, file de commandes, pas de 100 ms, heartbeat 2 s, rapports 500 ms ;
 *  7. console de banc (config_banc.h) : a retirer pour un firmware livre. */
void app_main(void)
{
    ESP_LOGI(TAG, "RecyStation StamPLC : demarrage");

    securite_init();
    const esp_err_t pilotes = drivers_init();       /* ESP_ERR_NOT_FOUND : une puce muette (PCF8574T absent sur un banc, par exemple) */
    if (pilotes != ESP_OK) ESP_LOGW(TAG, "pilotes : %s (self_test_ok = faux dans le heartbeat)", esp_err_to_name(pilotes));

    rtc_esp_init();

    if (tache_mesures_demarrer() != ESP_OK) ESP_LOGE(TAG, "taches de mesure non demarrees");
    if (chariot_esp_init() != ESP_OK) ESP_LOGE(TAG, "chariot non initialise : deplacements et homing impossibles");
    if (servo_esp_init() != ESP_OK) ESP_LOGE(TAG, "servo non initialise : le fond de la trappe ne sera pas commande");
    if (tache_logique_demarrer(pilotes == ESP_OK) != ESP_OK) ESP_LOGE(TAG, "tache logique non demarree");
    if (banc_console_demarrer() != ESP_OK) ESP_LOGE(TAG, "console de banc non demarree");
}
