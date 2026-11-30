#include <stdbool.h>
#include "servo_esp.h"
#include "esp_log.h"
#include "driver/ledc.h"
#include "servo.h"
#include "config_servo.h"
#include "config_tri.h"

_Static_assert(TRI_SERVO_ANGLE_FERME_DEG >= SERVO_ANGLE_MIN_DEG && TRI_SERVO_ANGLE_FERME_DEG <= SERVO_ANGLE_MAX_DEG, "angle ferme hors des butees du servo");
_Static_assert(TRI_SERVO_ANGLE_OUVERT_DEG >= SERVO_ANGLE_MIN_DEG && TRI_SERVO_ANGLE_OUVERT_DEG <= SERVO_ANGLE_MAX_DEG, "angle ouvert hors des butees du servo");

#define LEDC_MODE    LEDC_LOW_SPEED_MODE
#define LEDC_TIMER   LEDC_TIMER_0
#define LEDC_CANAL   LEDC_CHANNEL_0

static const char *TAG = "servo";
static bool s_pret;
static volatile int s_angle = -1;

esp_err_t servo_esp_init(void)
{
    ledc_timer_config_t t = { .speed_mode = LEDC_MODE, .duty_resolution = LEDC_TIMER_14_BIT, .timer_num = LEDC_TIMER,
                              .freq_hz = 1000000 / SERVO_PERIODE_US, .clk_cfg = LEDC_AUTO_CLK };
    esp_err_t e = ledc_timer_config(&t);
    if (e != ESP_OK) return e;
    ledc_channel_config_t c = { .gpio_num = SERVO_PIN, .speed_mode = LEDC_MODE, .channel = LEDC_CANAL, .intr_type = LEDC_INTR_DISABLE,
                                .timer_sel = LEDC_TIMER, .duty = 0, .hpoint = 0 };     /* duty 0 : aucune impulsion tant qu'aucun angle n'est demande */
    e = ledc_channel_config(&c);
    if (e != ESP_OK) return e;
    s_pret = true;
    ESP_LOGI(TAG, "servo pret : G%d, %d Hz, %d a %d us (aucune impulsion avant le premier ordre)", SERVO_PIN, 1000000 / SERVO_PERIODE_US, SERVO_US_0_DEG, SERVO_US_180_DEG);
    return ESP_OK;
}

void servo_op_aller(int angle_deg)
{
    if (!s_pret) { ESP_LOGW(TAG, "servo non initialise : ordre %d deg ignore", angle_deg); return; }
    const int a = (int)servo_borner(angle_deg);
    if (a != angle_deg) ESP_LOGW(TAG, "angle %d deg hors des butees : ramene a %d", angle_deg, a);
    const uint32_t duty = servo_duty(servo_impulsion_us(a), SERVO_RESOLUTION_BITS);
    if (ledc_set_duty(LEDC_MODE, LEDC_CANAL, duty) != ESP_OK || ledc_update_duty(LEDC_MODE, LEDC_CANAL) != ESP_OK) {
        ESP_LOGE(TAG, "ecriture du rapport cyclique impossible");
        return;
    }
    s_angle = a;
}

int servo_esp_angle(void) { return s_angle; }
