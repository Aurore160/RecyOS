#include "capteur_niveau.h"
#include "config_jsn.h"
#include "pcf8574_miroir.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Non compile dans l'environnement de redaction (pas d'ESP-IDF) : a compiler et essayer au banc.
 * Cablage (planche logique v0.13) : RX de chaque capteur sur P1 a P3 du PCF8574T (ecrit par le miroir unique, jamais
 * directement), TX des 3 capteurs reunis par 3 diodes 1N4148 sur G40. Un seul capteur est declenche a la fois :
 * l'appelant mesure un bac par periode (niveau_bac_suivant). */
static const uint8_t rx_bits[CAPTEUR_NIVEAU_NB_BACS] = { JSN_BIT_RX_PLASTIQUE, JSN_BIT_RX_PAPIER, JSN_BIT_RX_NON_RECYCLABLE };
static bool tx_pret;

static bool prepare(void)
{
    if (tx_pret) return true;
    if (JSN_PIN_TX_COMMUN < 0) return false;
    gpio_config_t e = { .pin_bit_mask = 1ULL << JSN_PIN_TX_COMMUN, .mode = GPIO_MODE_INPUT };
    if (gpio_config(&e) != ESP_OK) return false;
    tx_pret = true;
    return true;
}

static bool jsn_mesurer(int i, uint32_t *echo_us)
{
    if (i < 0 || i >= CAPTEUR_NIVEAU_NB_BACS || echo_us == NULL || !prepare()) return false;
    pcf8574_t *pcf = pcf8574_global();
    /* Impulsion de declenchement par I2C : deux ecritures, donc plus longue que JSN_RX_LARGEUR_US (acceptable : minimum 10 us ;
     * le maximum accepte par le SR04M-2 n'est pas verifie). Si le bus echoue : pas de mesure, jamais une valeur inventee. */
    if (!pcf8574_ecrire_bits(pcf, rx_bits[i], rx_bits[i])) return false;
    esp_rom_delay_us(JSN_RX_LARGEUR_US);
    bool ok = pcf8574_ecrire_bits(pcf, rx_bits[i], 0);
    if (!ok) return false;                         /* RX JSN reste a 1 : l'appelant voit un defaut, le prochain cycle reessaie de le baisser */
    int64_t t0 = esp_timer_get_time();
    while (gpio_get_level(JSN_PIN_TX_COMMUN) == 0) {
        if (esp_timer_get_time() - t0 > JSN_TX_DEBUT_TIMEOUT_US) return false;
    }
    int64_t debut = esp_timer_get_time();
    while (gpio_get_level(JSN_PIN_TX_COMMUN) == 1) {
        if (esp_timer_get_time() - debut > JSN_TX_FIN_TIMEOUT_US) return false;
    }
    *echo_us = (uint32_t)(esp_timer_get_time() - debut);
    return true;
}

static void jsn_pause(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms) > 0 ? pdMS_TO_TICKS(ms) : 1); }

const capteur_niveau_ops_t capteur_jsn_ops = { .mesurer_echo_us = jsn_mesurer, .pause_ms = jsn_pause };
