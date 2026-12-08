# nanopb 0.4.9.1 (zlib), copie locale : le composant "espressif/nanopb" n'existe pas dans le registre ESP.
# Meme version que le generateur utilise pour contrat.pb.c / contrat.pb.h (tools/gen_contrat.sh).
idf_component_register(SRCS "pb_common.c" "pb_decode.c" "pb_encode.c"
                       INCLUDE_DIRS "include")
