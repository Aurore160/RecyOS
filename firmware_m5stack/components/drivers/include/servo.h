#pragma once
#include <stdint.h>

/* Servo de la trappe : conversions angle -> largeur d'impulsion -> rapport cyclique LEDC. Module sans materiel : testable sur PC (test/test_servo.c). */

/* Angle borne a [SERVO_ANGLE_MIN_DEG, SERVO_ANGLE_MAX_DEG]. */
int32_t servo_borner(int32_t angle_deg);
/* Largeur d'impulsion en us pour un angle (borne d'abord). */
uint32_t servo_impulsion_us(int32_t angle_deg);
/* Rapport cyclique LEDC (0 a 2^bits - 1) pour une largeur d'impulsion, arrondi au plus proche. */
uint32_t servo_duty(uint32_t impulsion_us, unsigned bits);
