#include "transport.h"
#include "config_transport.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "transport";
static protocole_t s_proto;
static SemaphoreHandle_t s_mtx_proto;   /* recursif : etat du protocole (une tache de reception, une tache logique) */
static SemaphoreHandle_t s_mtx_tx;      /* ecritures UART : une trame a la fois */

static bool hal_ecrire(const uint8_t *o, size_t n)
{
    int ecrit = uart_write_bytes(TRANSPORT_UART_NUM, o, n);
    return ecrit == (int)n;
}
static uint32_t hal_heure(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
static void hal_verr(void)   { xSemaphoreTake(s_mtx_tx, portMAX_DELAY); }
static void hal_deverr(void) { xSemaphoreGive(s_mtx_tx); }
static const protocole_hal_t HAL = { hal_ecrire, hal_heure, hal_verr, hal_deverr };

static void tache_rx(void *arg)
{
    (void)arg;
    uint8_t tampon[128];
    for (;;) {
        int n = uart_read_bytes(TRANSPORT_UART_NUM, tampon, sizeof tampon, pdMS_TO_TICKS(20));
        if (n <= 0) continue;
        xSemaphoreTakeRecursive(s_mtx_proto, portMAX_DELAY);
        for (int i = 0; i < n; i++) protocole_octet_recu(&s_proto, tampon[i]);
        xSemaphoreGiveRecursive(s_mtx_proto);
    }
}

esp_err_t transport_init(const protocole_gestionnaires_t *g)
{
    s_mtx_proto = xSemaphoreCreateRecursiveMutex();
    s_mtx_tx = xSemaphoreCreateMutex();
    if (!s_mtx_proto || !s_mtx_tx) return ESP_ERR_NO_MEM;

    const uart_config_t cfg = {
        .baud_rate = TRANSPORT_BAUDS, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t e = uart_driver_install(TRANSPORT_UART_NUM, TRANSPORT_RX_TAMPON, TRANSPORT_TX_TAMPON, 0, NULL, 0);
    if (e != ESP_OK) return e;
    e = uart_param_config(TRANSPORT_UART_NUM, &cfg);
    if (e != ESP_OK) return e;
    e = uart_set_pin(TRANSPORT_UART_NUM, TRANSPORT_PIN_TX, TRANSPORT_PIN_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (e != ESP_OK) return e;

    protocole_init(&s_proto, &HAL, g, esp_random());   /* session_id : nouveau a chaque demarrage du StamPLC */
    if (xTaskCreate(tache_rx, "uart_rx", TRANSPORT_RX_TACHE_PILE, NULL, TRANSPORT_RX_TACHE_PRIO, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    ESP_LOGI(TAG, "UART%d %d bauds TX=G%d RX=G%d", TRANSPORT_UART_NUM, TRANSPORT_BAUDS, TRANSPORT_PIN_TX, TRANSPORT_PIN_RX);
    return ESP_OK;
}

#define VERROUILLE(expr) do { xSemaphoreTakeRecursive(s_mtx_proto, portMAX_DELAY); r = (expr); xSemaphoreGiveRecursive(s_mtx_proto); } while (0)

bool transport_repondre(uint32_t id, recystation_comm_AckStatus st) { bool r; VERROUILLE(protocole_repondre(&s_proto, id, st)); return r; }
bool transport_envoyer_heartbeat(const recystation_comm_Heartbeat *h) { bool r; VERROUILLE(protocole_envoyer_heartbeat(&s_proto, h)); return r; }
bool transport_envoyer_activite(const recystation_comm_ActivityStatus *a) { bool r; VERROUILLE(protocole_envoyer_activite(&s_proto, a)); return r; }
bool transport_envoyer_rapport(const recystation_comm_SensorReport *x) { bool r; VERROUILLE(protocole_envoyer_rapport(&s_proto, x)); return r; }
bool transport_envoyer_alerte(recystation_comm_AlertSeverity s, recystation_comm_AlertCode c, const char *d) { bool r; VERROUILLE(protocole_envoyer_alerte(&s_proto, s, c, d)); return r; }
void transport_pas(void) { xSemaphoreTakeRecursive(s_mtx_proto, portMAX_DELAY); protocole_pas(&s_proto); xSemaphoreGiveRecursive(s_mtx_proto); }
