#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "lcd_esp.h"
#include "esp_log.h"
#include "esp_err.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "i2c_bus.h"
#include "i2c_bus_esp.h"
#include "lcd_hs.h"
#include "config_lcd.h"

static const char *TAG = "lcd";
#define LCD_HOTE SPI2_HOST

static esp_lcd_panel_handle_t s_panel;
static bool s_panel_pret, s_panel_essayee;
static lcd_hs_t s_hs;
/* Deux images completes, remplies une seule fois puis jamais modifiees : esp_lcd_panel_draw_bitmap() met le transfert en file (DMA) et rend la main
 * AVANT la fin de l'envoi ; reutiliser un tampon de ligne l'abimait (lettre « S » de SERVICE corrompue au premier essai, 26/11). 2 x 64,8 Ko de RAM. */
static uint16_t s_image_texte[LCD_LARGEUR * LCD_HAUTEUR];
static uint16_t s_image_noire[LCD_LARGEUR * LCD_HAUTEUR];
static bool s_images_pretes;

/* ---- retro-eclairage : PI4IOE5V6408 P7 (lecture-modification-ecriture : les autres broches de la puce ne sont pas touchees) ---- */
static bool pi4_lire(uint8_t reg, uint8_t *v)
{
    i2c_bus_t *b = i2c_bus_global();
    return i2c_bus_ecrire(b, LCD_PI4_ADRESSE, &reg, 1) && i2c_bus_lire(b, LCD_PI4_ADRESSE, v, 1);
}
static bool pi4_ecrire(uint8_t reg, uint8_t v)
{
    const uint8_t d[2] = { reg, v };
    return i2c_bus_ecrire(i2c_bus_global(), LCD_PI4_ADRESSE, d, 2);
}
static bool retro_eclairage(bool allume)
{
    const uint8_t bit = (uint8_t)(1u << LCD_PI4_BROCHE_RETRO);
    const bool haut = LCD_RETRO_ACTIF_HAUT ? allume : !allume;
    uint8_t sortie = 0, hz = 0, dir = 0;
    if (!pi4_lire(LCD_PI4_REG_SORTIE, &sortie) || !pi4_lire(LCD_PI4_REG_HAUTE_Z, &hz) || !pi4_lire(LCD_PI4_REG_DIRECTION, &dir)) return false;
    return pi4_ecrire(LCD_PI4_REG_SORTIE, haut ? (uint8_t)(sortie | bit) : (uint8_t)(sortie & ~bit))   /* niveau d'abord, puis la broche devient sortie */
        && pi4_ecrire(LCD_PI4_REG_HAUTE_Z, (uint8_t)(hz & ~bit))
        && pi4_ecrire(LCD_PI4_REG_DIRECTION, (uint8_t)(dir | bit));
}

/* ---- dalle ---- */
static bool dalle_init(void)
{
    if (s_panel_pret) return true;
    if (s_panel_essayee) return false;        /* un seul essai : un echec de configuration ne se corrige pas en reessayant */
    s_panel_essayee = true;
    const spi_bus_config_t bus = { .mosi_io_num = LCD_PIN_MOSI, .miso_io_num = -1, .sclk_io_num = LCD_PIN_SCK, .quadwp_io_num = -1, .quadhd_io_num = -1,
                                   .max_transfer_sz = LCD_LARGEUR * LCD_HAUTEUR * sizeof(uint16_t) };
    esp_err_t e = spi_bus_initialize(LCD_HOTE, &bus, SPI_DMA_CH_AUTO);
    if (e != ESP_OK) { ESP_LOGE(TAG, "SPI : %s", esp_err_to_name(e)); return false; }
    esp_lcd_panel_io_handle_t io = NULL;
    const esp_lcd_panel_io_spi_config_t io_cfg = { .dc_gpio_num = LCD_PIN_DC, .cs_gpio_num = LCD_PIN_CS, .pclk_hz = LCD_HORLOGE_HZ, .lcd_cmd_bits = 8,
                                                   .lcd_param_bits = 8, .spi_mode = 0, .trans_queue_depth = 4 };
    e = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOTE, &io_cfg, &io);
    if (e != ESP_OK) { ESP_LOGE(TAG, "io SPI : %s", esp_err_to_name(e)); return false; }
    const esp_lcd_panel_dev_config_t p_cfg = { .reset_gpio_num = LCD_PIN_RST_NON_PILOTE, .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB, .bits_per_pixel = 16 };
    e = esp_lcd_new_panel_st7789(io, &p_cfg, &s_panel);
    if (e != ESP_OK) { ESP_LOGE(TAG, "ST7789 : %s", esp_err_to_name(e)); return false; }
    /* pas de esp_lcd_panel_reset() : il enverrait une commande de reset logiciel seulement (pas de broche), mais on la saute : la puce sort du reset de G3 */
    if (esp_lcd_panel_init(s_panel) != ESP_OK) { ESP_LOGE(TAG, "init dalle"); return false; }
    esp_lcd_panel_invert_color(s_panel, LCD_INVERSER_COULEURS);
    esp_lcd_panel_swap_xy(s_panel, LCD_ECHANGER_XY);
    esp_lcd_panel_mirror(s_panel, LCD_MIROIR_X, LCD_MIROIR_Y);
    esp_lcd_panel_set_gap(s_panel, LCD_DECALAGE_X, LCD_DECALAGE_Y);
    esp_lcd_panel_disp_on_off(s_panel, true);
    s_panel_pret = true;
    ESP_LOGI(TAG, "dalle ST7789 prete (%dx%d, SPI %d Hz, G3 non pilote)", LCD_LARGEUR, LCD_HAUTEUR, LCD_HORLOGE_HZ);
    return true;
}

static uint16_t octets_permutes(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }   /* le ST7789 attend l'octet de poids fort d'abord */

static void preparer_images(void)
{
    if (s_images_pretes) return;
    uint16_t ligne[LCD_LARGEUR];
    for (int y = 0; y < LCD_HAUTEUR; y++) {
        lcd_hs_ligne(ligne, y);
        for (int x = 0; x < LCD_LARGEUR; x++) {
            s_image_texte[y * LCD_LARGEUR + x] = octets_permutes(ligne[x]);
            s_image_noire[y * LCD_LARGEUR + x] = octets_permutes(LCD_COULEUR_FOND);
        }
    }
    s_images_pretes = true;
}

static bool peindre(bool texte)
{
    preparer_images();
    return esp_lcd_panel_draw_bitmap(s_panel, 0, 0, LCD_LARGEUR, LCD_HAUTEUR, texte ? s_image_texte : s_image_noire) == ESP_OK;
}

static bool op_afficher(void)
{
    if (!dalle_init() || !peindre(true)) return false;
    return retro_eclairage(true);             /* allume apres la peinture : pas d'image parasite */
}
static bool op_eteindre(void)
{
    const bool eclairage = retro_eclairage(false);   /* l'ecran s'eteint d'abord */
    if (s_panel_pret) peindre(false);
    return eclairage;
}
static const lcd_hs_ops_t OPS = { op_afficher, op_eteindre };

void lcd_esp_afficher_hors_service(bool actif)
{
    static bool init;
    if (!init) { lcd_hs_init(&s_hs, &OPS); init = true; }
    const bool avant = s_hs.affiche, pret = s_hs.pret;
    lcd_hs_pas(&s_hs, actif);
    if (s_hs.pret && (!pret || avant != s_hs.affiche)) ESP_LOGI(TAG, "LCD : %s", s_hs.affiche ? "HORS SERVICE affiche" : "ecran eteint");
}
bool lcd_esp_affiche(void) { return s_hs.affiche; }
