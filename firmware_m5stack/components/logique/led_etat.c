#include "led_etat.h"
#include "config_led.h"

void led_etat_init(led_etat_t *e) { e->demande_rgb = 0; e->appliquee_connue = false; e->appliquee = 0; }

bool led_etat_demander(led_etat_t *e, uint32_t led_id, uint32_t rouge, uint32_t vert, uint32_t bleu)
{
    if (!e || led_id != (uint32_t)LED_ID_VALIDE || rouge > 255u || vert > 255u || bleu > 255u) return false;
    e->demande_rgb = (rouge << 16) | (vert << 8) | bleu;
    return true;
}

uint32_t led_etat_couleur(const led_etat_t *e, bool urgence, bool hors_service)
{
    if (urgence) return LED_URGENCE_RGB;
    if (hors_service) return LED_HORS_SERVICE_RGB;
    return e->demande_rgb;
}

uint8_t led_etat_canaux(uint32_t rgb)
{
    return (uint8_t)((((rgb >> 16) & 0xFFu) >= (uint32_t)LED_SEUIL_CANAL ? 4u : 0u) |
                     (((rgb >> 8) & 0xFFu) >= (uint32_t)LED_SEUIL_CANAL ? 2u : 0u) |
                     ((rgb & 0xFFu) >= (uint32_t)LED_SEUIL_CANAL ? 1u : 0u));
}

bool led_etat_a_ecrire(const led_etat_t *e, bool urgence, bool hors_service, uint8_t *canaux)
{
    const uint8_t c = led_etat_canaux(led_etat_couleur(e, urgence, hors_service));
    *canaux = c;
    return !e->appliquee_connue || e->appliquee != c;
}

void led_etat_ecrit(led_etat_t *e, uint8_t canaux, bool succes)
{
    if (succes) { e->appliquee = canaux; e->appliquee_connue = true; }
}
