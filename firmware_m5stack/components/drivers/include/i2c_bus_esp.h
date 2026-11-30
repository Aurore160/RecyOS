#pragma once
#include "esp_err.h"
#include "i2c_bus.h"
#include "pcf8574_miroir.h"
#include "aw9523b.h"

/* Implementation ESP-IDF (API i2c_master, v5.5) du bus I2C partage G13 (SDA) / G15 (SCL). Non testable sur PC. */

/* Met G3 (reset des puces I2C et du LCD) a 1, cree le bus, libere un bus bloque. Appelee une fois par drivers_init(). */
esp_err_t i2c_bus_esp_init(void);
/* Le bus unique de l'application (verrou, recuperation, compteur de defaut). */
i2c_bus_t *i2c_bus_global(void);
/* Operations du PCF8574T pour pcf8574_init() : ecriture / lecture d'un octet a I2C_ADRESSE_PCF8574 ; le verrou du miroir est un mutex FreeRTOS
 * distinct, pris AVANT le verrou du bus. */
const pcf8574_ops_t *i2c_bus_esp_pcf8574_ops(void);
/* Operations de l'AW9523B interne (0x59) pour aw9523b_init() : lecture d'un registre = ecriture de son numero puis lecture d'un octet (deux transactions,
 * protegees par le verrou de l'AW9523B, distinct de celui du bus et pris avant lui). */
const aw9523b_ops_t *i2c_bus_esp_aw9523b_ops(void);
