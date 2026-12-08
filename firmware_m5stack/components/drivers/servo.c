#include "servo.h"
#include "config_servo.h"

_Static_assert(SERVO_US_180_DEG > SERVO_US_0_DEG, "plage d'impulsion du servo inversee");
_Static_assert(SERVO_US_180_DEG < SERVO_PERIODE_US, "impulsion plus longue que la periode");
_Static_assert(SERVO_ANGLE_MIN_DEG >= 0 && SERVO_ANGLE_MAX_DEG <= 180 && SERVO_ANGLE_MIN_DEG < SERVO_ANGLE_MAX_DEG, "butees du servo incoherentes");

int32_t servo_borner(int32_t a)
{
    if (a < SERVO_ANGLE_MIN_DEG) return SERVO_ANGLE_MIN_DEG;
    if (a > SERVO_ANGLE_MAX_DEG) return SERVO_ANGLE_MAX_DEG;
    return a;
}

uint32_t servo_impulsion_us(int32_t angle_deg)
{
    const uint32_t a = (uint32_t)servo_borner(angle_deg);
    return SERVO_US_0_DEG + (a * (SERVO_US_180_DEG - SERVO_US_0_DEG) + 90u) / 180u;
}

uint32_t servo_duty(uint32_t impulsion_us, unsigned bits)
{
    if (bits > 20) bits = 20;
    const uint64_t pleine = 1ULL << bits;
    uint64_t d = ((uint64_t)impulsion_us * pleine + SERVO_PERIODE_US / 2) / SERVO_PERIODE_US;
    if (d > pleine - 1) d = pleine - 1;
    return (uint32_t)d;
}
