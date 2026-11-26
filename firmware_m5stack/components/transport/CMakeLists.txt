idf_component_register(SRCS "transport.c" "protocole.c" "trame.c"
                       INCLUDE_DIRS "include"
                       REQUIRES contrat nanopb driver esp_timer esp_hw_support)
