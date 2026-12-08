#include "led_esp.h"
#include "config_led.h"
#include "i2c_bus.h"
#include "i2c_bus_esp.h"

static bool pi4_lire(uint8_t reg, uint8_t *v)
{
    i2c_bus_t *b = i2c_bus_global();
    return i2c_bus_ecrire(b, LED_PI4_ADRESSE, &reg, 1) && i2c_bus_lire(b, LED_PI4_ADRESSE, v, 1);
}
static bool pi4_ecrire(uint8_t reg, uint8_t v)
{
    const uint8_t d[2] = { reg, v };
    return i2c_bus_ecrire(i2c_bus_global(), LED_PI4_ADRESSE, d, 2);
}

bool led_esp_appliquer(bool rouge, bool vert, bool bleu)
{
    const uint8_t masque = (uint8_t)((1u << LED_PI4_BROCHE_ROUGE) | (1u << LED_PI4_BROCHE_VERT) | (1u << LED_PI4_BROCHE_BLEU));
    uint8_t voulu = 0;                                           /* bits des canaux a allumer */
    if (rouge) voulu |= (uint8_t)(1u << LED_PI4_BROCHE_ROUGE);
    if (vert)  voulu |= (uint8_t)(1u << LED_PI4_BROCHE_VERT);
    if (bleu)  voulu |= (uint8_t)(1u << LED_PI4_BROCHE_BLEU);
    const uint8_t niveau = LED_ACTIF_HAUT ? voulu : (uint8_t)(masque & ~voulu);
    uint8_t sortie = 0, hz = 0, dir = 0;
    if (!pi4_lire(LED_PI4_REG_SORTIE, &sortie) || !pi4_lire(LED_PI4_REG_HAUTE_Z, &hz) || !pi4_lire(LED_PI4_REG_DIRECTION, &dir)) return false;
    return pi4_ecrire(LED_PI4_REG_SORTIE, (uint8_t)((sortie & ~masque) | niveau))     /* niveau d'abord, puis les broches deviennent des sorties */
        && pi4_ecrire(LED_PI4_REG_HAUTE_Z, (uint8_t)(hz & ~masque))
        && pi4_ecrire(LED_PI4_REG_DIRECTION, (uint8_t)(dir | masque));
}
