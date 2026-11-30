idf_component_register(SRCS "main.c" "tache_logique.c" "tache_mesures.c" "chariot_esp.c" "banc_console.c" "servo_esp.c" "lcd_esp.c" "led_esp.c" "rtc_esp.c" "ota_esp.c"
                       INCLUDE_DIRS "."
                       REQUIRES transport drivers securite logique esp_timer esp_system driver esp_driver_gptimer esp_driver_gpio esp_driver_usb_serial_jtag esp_driver_ledc esp_driver_spi esp_lcd app_update)

# Livraison : console de banc absente du binaire (elle contourne la securite). idf.py -DRECYSTATION_LIVRAISON=1 build ; retour au banc : -DRECYSTATION_LIVRAISON=0.
if(RECYSTATION_LIVRAISON)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RECYSTATION_BANC_CONSOLE=0)
endif()
