#pragma once
#include "esp_err.h"
/* Servo MG996R du fond de la trappe : PWM 50 Hz sur G2 (LEDC, timer 0, canal 0). Non compile dans l'environnement de redaction : a essayer au banc.
 * Au demarrage AUCUNE impulsion n'est envoyee (rapport cyclique 0) : le servo n'est pas commande tant qu'aucun angle n'est demande ; apres le premier ordre,
 * l'impulsion est maintenue (le fond reste tenu a sa position). */
esp_err_t servo_esp_init(void);
/* Pour logique_ops_t.servo_aller : angle en degres, borne aux butees (config_servo.h). */
void servo_op_aller(int angle_deg);
/* Dernier angle commande, -1 si aucun. */
int servo_esp_angle(void);
