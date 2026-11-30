#!/usr/bin/env bash
# Rejoue TOUS les tests PC (gcc, -Wall -Wextra -Werror). A lancer depuis firmware_m5stack/ . Code de sortie 0 = tout est vert.
# Le test batterie est rejoue avec un seuil (la fonction est desactivee par defaut : BATTERY_LOW_SEUIL_V = 0), les tests AW9523B avec les autres polarites / sans intervalle.
set -u
CC="gcc -Wall -Wextra -Werror -std=c11"
INC="-Icomponents/logique/include -Icomponents/drivers/include -Icomponents/securite/include -Icomponents/nanopb/include -Icomponents/contrat/include -Icomponents/transport/include"
COURSE="-DSEC_VERIN_COURSE_PLASTIQUE_MS=50000UL -DSEC_VERIN_COURSE_NON_RECYCLABLE_MS=50000UL"
PB="components/contrat/contrat.pb.c components/nanopb/pb_*.c"
SEC="components/securite/*.c"
LOG="components/logique/logique.c components/logique/essai.c components/logique/logique_pb.c components/logique/rapport.c components/logique/led_etat.c components/logique/mesures.c components/logique/niveau.c components/logique/presence.c components/logique/tri.c components/logique/verins_relais.c components/logique/batterie.c components/logique/ventilateur.c"
DRV="components/drivers/ina226.c components/drivers/lm75b.c components/drivers/bme680.c components/drivers/mpu6050.c components/drivers/pcf8574_miroir.c"
mkdir -p /tmp/rs_tests; ko=0
t() {  # t <nom> <options gcc...> -- <sources...>
    local nom=$1; shift
    if ! $CC "$@" -lm -o /tmp/rs_tests/$nom 2>/tmp/rs_tests/$nom.err; then echo "COMPILATION ECHEC : $nom"; head -5 /tmp/rs_tests/$nom.err; ko=1; return; fi
    local sortie; sortie=$(/tmp/rs_tests/$nom 2>&1); local rc=$?
    echo "$nom : $(echo "$sortie" | tail -1)"
    [ $rc -ne 0 ] && { echo "$sortie" | grep ECHEC | head -5; ko=1; }
}
t securite $INC $COURSE test/test_securite.c $SEC
t plan_compactage $INC -DSEC_VERIN_COURSE_PLASTIQUE_MS=0UL -DSEC_VERIN_COURSE_NON_RECYCLABLE_MS=0UL test/test_plan_compactage.c $SEC
t logique $INC $COURSE test/test_logique.c $LOG $SEC $DRV $PB
t logique_pb $INC $COURSE test/test_logique_pb.c $LOG $SEC $DRV $PB
t essai $INC test/test_essai.c components/logique/essai.c
t chariot $INC test/test_chariot.c components/drivers/chariot.c
t servo $INC test/test_servo.c components/drivers/servo.c
t lcd_hs $INC test/test_lcd_hs.c components/drivers/lcd_hs.c
t ina226 $INC test/test_ina226.c components/drivers/ina226.c
t lm75b $INC test/test_lm75b.c components/drivers/lm75b.c
t bme680 $INC test/test_bme680.c components/drivers/bme680.c
t mpu6050 $INC test/test_mpu6050.c components/drivers/mpu6050.c
t rx8130 $INC test/test_rx8130.c components/drivers/rx8130.c
t i2c_bus $INC test/test_i2c_bus.c components/drivers/i2c_bus.c
t aw9523b $INC test/test_aw9523b.c components/drivers/aw9523b.c
t aw9523b_bas $INC -DAW9523B_RELAIS_ACTIF_HAUT=0 -DAW9523B_DI_INVERSEES=0 test/test_aw9523b.c components/drivers/aw9523b.c
t aw9523b_sans_intervalle $INC -DAW9523B_RELAIS_INTERVALLE_MIN_MS=0u test/test_aw9523b.c components/drivers/aw9523b.c
t pcf8574 $INC test/test_pcf8574.c components/drivers/pcf8574_miroir.c
t banc_cmd $INC test/test_banc_cmd.c components/logique/banc_cmd.c
t led_etat $INC test/test_led_etat.c components/logique/led_etat.c
t verins_relais $INC test/test_verins_relais.c components/logique/verins_relais.c
t batterie_desactivee $INC -DBATTERY_LOW_SEUIL_V=0.0f test/test_batterie.c components/logique/batterie.c
t batterie_active $INC -DBATTERY_LOW_SEUIL_V=11.0f test/test_batterie.c components/logique/batterie.c
t batterie_seuil_cto $INC test/test_batterie.c components/logique/batterie.c
t ventilateur $INC test/test_ventilateur.c components/logique/ventilateur.c
t mesures $INC $COURSE test/test_mesures.c components/logique/mesures.c components/logique/niveau.c components/logique/presence.c components/logique/rapport.c $DRV $PB
t rapport $INC test/test_rapport.c components/logique/rapport.c $PB
t tri $INC test/test_tri.c components/logique/tri.c
t niveau $INC test/test_niveau.c components/logique/niveau.c
t presence $INC test/test_presence.c components/logique/presence.c
t periodes $INC test/test_periodes.c
t protocole $INC test/test_protocole.c components/transport/protocole.c components/transport/trame.c $PB
t trame $INC test/test_trame.c components/transport/trame.c
[ $ko -eq 0 ] && echo "TOUT EST VERT" || echo "AU MOINS UN TEST EN ECHEC"
exit $ko
