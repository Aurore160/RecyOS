#pragma once
#include "esp_err.h"
/* Premiere action au demarrage : bus I2C partage (G13 SDA / G15 SCL, G3 = reset des puces a 1), puis PCF8574T a 0xF1 (relais des verins au repos).
 * Rend ESP_OK si le bus et le PCF8574T repondent. Tous les acces a la puce 0x20 passent ensuite par pcf8574_miroir.
 * Puis l'AW9523B (aw9523b.c : DI et relais DO1 a DO4, relais coupes). Rend ESP_ERR_NOT_FOUND si l'une des deux puces est muette.
 * Ne couvre que le bus et ces deux puces. Les autres pilotes ont leur propre initialisation : INA226 (tache d'energie, main/tache_mesures.c),
 * RTC RX8130CE (main/rtc_esp.c), chariot (main/chariot_esp.c), servo (main/servo_esp.c), LCD (main/lcd_esp.c, au premier ordre).
 * Pas encore de pilote : BME680, MPU6050, LM75B ; PCA9548A / PCA9685 si retenus. */
esp_err_t drivers_init(void);
