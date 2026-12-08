#include <stdio.h>
#include "servo.h"
#include "config_servo.h"
static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
int main(void)
{
    /* butees */
    CHECK(servo_borner(-30) == SERVO_ANGLE_MIN_DEG && servo_borner(500) == SERVO_ANGLE_MAX_DEG && servo_borner(45) == 45);
    CHECK(servo_borner(-2147483647 - 1) == SERVO_ANGLE_MIN_DEG && servo_borner(2147483647) == SERVO_ANGLE_MAX_DEG);
    /* impulsions : 0 deg = 1000 us, 90 deg = 1500 us, jamais au-dela de la butee */
    CHECK(servo_impulsion_us(0) == 1000 && servo_impulsion_us(90) == 1500 && servo_impulsion_us(45) == 1250);
    CHECK(servo_impulsion_us(180) == servo_impulsion_us(SERVO_ANGLE_MAX_DEG) && servo_impulsion_us(-5) == 1000);
    for (int a = SERVO_ANGLE_MIN_DEG; a < SERVO_ANGLE_MAX_DEG; a++) CHECK(servo_impulsion_us(a) <= servo_impulsion_us(a + 1));   /* monotone */
    /* rapport cyclique : 14 bits, 20 ms = 16384 pas */
    CHECK(servo_duty(1000, 14) == 819);                 /* 1000 / 20000 * 16384 = 819,2 */
    CHECK(servo_duty(1500, 14) == 1229);                /* 1228,8 */
    CHECK(servo_duty(2000, 14) == 1638);                /* 1638,4 */
    CHECK(servo_duty(0, 14) == 0);
    CHECK(servo_duty(1000000, 14) == 16383);            /* borne a 2^bits - 1 */
    CHECK(servo_duty(1500, 99) == servo_duty(1500, 20)); /* resolution bornee */
    /* retour : la duree d'impulsion reconstruite est a 1,5 pas pres */
    for (int a = 0; a <= 90; a += 15) {
        const uint32_t d = servo_duty(servo_impulsion_us(a), SERVO_RESOLUTION_BITS);
        const uint32_t us = d * SERVO_PERIODE_US / (1u << SERVO_RESOLUTION_BITS);
        CHECK(us + 2 >= servo_impulsion_us(a) && us <= servo_impulsion_us(a) + 2);
    }
    printf("test_servo : %d verifications, %d echec(s)\n", checks, fails);
    return fails ? 1 : 0;
}
