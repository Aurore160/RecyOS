#include "rtc_esp.h"
#include "esp_log.h"
#include "i2c_bus.h"
#include "i2c_bus_esp.h"
#include "config_rx8130.h"

static const char *TAG = "rtc";

static bool op_lire(uint8_t reg, uint8_t *d, size_t n)
{
    return i2c_bus_ecrire(i2c_bus_global(), RTC_ADRESSE, &reg, 1) && i2c_bus_lire(i2c_bus_global(), RTC_ADRESSE, d, n);
}
static bool op_ecrire(uint8_t reg, const uint8_t *d, size_t n)
{
    uint8_t buf[1 + RTC_NB_REG_HEURE];
    if (n > RTC_NB_REG_HEURE) return false;
    buf[0] = reg;
    for (size_t i = 0; i < n; i++) buf[1 + i] = d[i];
    return i2c_bus_ecrire(i2c_bus_global(), RTC_ADRESSE, buf, 1 + n);        /* une seule transaction : le comptage est fige pendant l'acces */
}
static const rtc_ops_t OPS = { op_lire, op_ecrire };

rtc_etat_t rtc_esp_lire(uint64_t *epoch_s) { return rtc_lire(&OPS, epoch_s); }
bool rtc_esp_regler(uint64_t epoch_s) { return rtc_regler(&OPS, epoch_s); }

void rtc_esp_init(void)
{
    uint64_t e = 0; rtc_date_t d;
    switch (rtc_lire(&OPS, &e)) {
    case RTC_OK:
        if (rtc_epoch_vers_date(e, &d)) ESP_LOGI(TAG, "RTC RX8130CE : %04d-%02d-%02d %02d:%02d:%02d UTC", d.an, d.mois, d.jour, d.heure, d.minute, d.seconde);
        break;
    case RTC_PERDUE:   ESP_LOGW(TAG, "RTC RX8130CE : heure perdue (VLF) : pas fiable avant le premier SET_TIME du CM5"); break;
    case RTC_INVALIDE: ESP_LOGW(TAG, "RTC RX8130CE : registres incoherents : heure non fiable"); break;
    default:           ESP_LOGW(TAG, "RTC RX8130CE : muette sur le bus I2C"); break;
    }
}
