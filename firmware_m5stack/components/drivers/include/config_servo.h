#pragma once
/* Servo MG996R de la trappe (fond ouvrant), signal PWM 50 Hz sur G2. TOUTES LES VALEURS SONT [PROPOSITION] : a regler au banc (T6, T7). */
#define SERVO_PIN                 2
#define SERVO_PERIODE_US          20000     /* 50 Hz */
#define SERVO_RESOLUTION_BITS     14        /* LEDC : 20 ms = 16384 pas, soit 1,2 us par pas */
/* Largeur d'impulsion : 0 deg = 1000 us, 180 deg = 2000 us (plage courante des servos ; le MG996R accepte souvent 500 a 2500 us : butees mecaniques a verifier avant d'elargir). */
#define SERVO_US_0_DEG            1000
#define SERVO_US_180_DEG          2000
/* Butees LOGICIELLES : le firmware n'envoie jamais un angle hors de cette plage (le fond de la trappe n'a que 90 deg de course). Doit contenir TRI_SERVO_ANGLE_* de config_tri.h (verifie a la compilation dans main/servo_esp.c). */
#define SERVO_ANGLE_MIN_DEG       0
#define SERVO_ANGLE_MAX_DEG       90
