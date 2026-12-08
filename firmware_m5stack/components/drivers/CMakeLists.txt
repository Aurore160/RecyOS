idf_component_register(SRCS "drivers.c" "capteur_niveau.c" "capteur_jsn.c" "capteur_vl53l0x.c" "capteur_presence.c" "pcf8574_miroir.c" "i2c_bus.c" "i2c_bus_esp.c" "aw9523b.c" "reset_cm5.c" "chariot.c" "servo.c" "lcd_hs.c" "ina226.c" "lm75b.c" "bme680.c" "mpu6050.c" "rx8130.c"
                       INCLUDE_DIRS "include"
                       REQUIRES driver esp_timer esp_rom)
