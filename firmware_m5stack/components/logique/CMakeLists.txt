idf_component_register(SRCS "logique.c" "essai.c" "logique_pb.c" "rapport.c" "tri.c" "niveau.c" "presence.c" "mesures.c" "banc_cmd.c" "led_etat.c" "verins_relais.c" "batterie.c" "ventilateur.c"
                       INCLUDE_DIRS "include"
                       REQUIRES contrat transport drivers securite)
