#include "banc_console.h"
#include "config_banc.h"

#if RECYSTATION_BANC_CONSOLE

#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "driver/uart.h"
#include "driver/usb_serial_jtag.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "banc_cmd.h"
#include "aw9523b.h"
#include "config_aw9523b.h"
#include "chariot_esp.h"
#include "servo_esp.h"
#include "tache_mesures.h"
#include "config_mpu6050.h"
#include "i2c_bus_esp.h"
#include "rtc_esp.h"
#include "tache_logique.h"
#include "config_nema.h"

#define BANC_UART      UART_NUM_0
#define LIGNE_MAX      96
#define VITESSE_BANC   20          /* mm/s au demarrage : essai prudent du moteur */

static const char *TAG = "banc";

static void aide(void)
{
    printf("Commandes (console de banc, SANS securite) :\n"
           "  etat                 resume : bus I2C, relais, DI, chariot, presence, niveaux\n"
           "  di                   entrees DI1 a DI8 (bit 1 = signal present)\n"
           "  m18                  etat du M18 (DI%d)\n"
           "  niveau               derniers niveaux et presence\n"
           "  relais N 0|1         N = 1 ventilateur, 2 barre LED, 3 charge USB (DO4 refuse)\n"
           "  zero                 la position actuelle du chariot devient l'origine\n"
           "  deplacer MM          chariot a MM mm de l'origine (0 a 920)\n"
           "  vitesse V            vitesse du chariot en mm/s (1 a 100 ; %d au demarrage)\n"
           "  heure                lit l'heure de la RTC ; heure AAAAMMJJ HHMM la regle (UTC)\n"
           "  servo A              fond de la trappe a A degres (0 = ferme a 90 = ouvert)\n"
           "  mode N               SET_MODE comme le CM5 : 1 normal, 2 vidage, 3 maintenance (Ack dans le journal)\n"
           "  essai ACT VAL MS     TEST_ACTUATOR comme le CM5, AVEC les regles de securite (maintenance requise) : ACT 1 chariot (VAL = mm relatifs), 2 servo (VAL = deg),\n"
           "                       3 / 4 verins (VAL 1, -1 ou 0 = arret) ; MS = duree (1 a 5000) ; Ack dans le journal ; arret d'un verin : essai 3 0 0\n"
           "  verin N S            marche d'un verin SANS la limite de 5 s, pour mesurer sa course : N 1 plastique / 2 non recyclable, S 1 sens 1 (descendre) / -1 sens 2 (monter) / 0 arret ; maintenance requise ; a vide d'abord\n"
           "  led R V B            SET_LED comme le CM5 : LED RGB du StamPLC, composants 0 a 255 (128 et plus allume le canal) ; 0 0 0 eteint ; urgence = rouge, CM5 muet = magenta\n"
           "  abort                ABORT_CYCLE comme le CM5 : arrete l'essai ou le cycle en cours (Ack dans le journal)\n"
           "  urgence              EMERGENCY_STOP comme le CM5 (verrou d'urgence) ; reprise : CLEAR_EMERGENCY (refuse si non rearme : redemarrer)\n"
           "  cm5 1|0              simule les heartbeats du CM5 (sans cela : « hors service » 120 s apres le demarrage, commandes refusees)\n"
           "  arreter              arrete le chariot (et le homing)\n"
           "  homing               recherche de l'origine avec le M18\n"
           "  redemarrer           redemarre la carte\n", NEMA_M18_DI, VITESSE_BANC);
}

static const char *nom_homing(chariot_homing_t h)
{
    switch (h) {
    case CH_H_AUCUN: return "aucun"; case CH_H_APPROCHE_RAPIDE: return "approche rapide"; case CH_H_DEGAGE: return "degagement";
    case CH_H_RECUL: return "recul"; case CH_H_APPROCHE_LENTE: return "approche lente"; case CH_H_OK: return "OK"; default: return "ECHEC";
    }
}

static void afficher_energie(const mesures_t *m)
{
    const bool recente = ina226_recente(&m->energie, (uint32_t)(esp_timer_get_time() / 1000));
    if (recente && m->energie.tension_valide) printf("batterie (INA226) : %.2f V", (double)m->energie.tension_v); else printf("batterie (INA226) : invalide");
    if (recente && m->energie.courant_valide) printf(", courant %.3f A\n", (double)m->energie.courant_a); else printf(", courant invalide (shunt non renseigne ou lecture impossible)\n");
    if (lm75b_recente(&m->carte, (uint32_t)(esp_timer_get_time() / 1000)) && m->carte.valide) printf("carte (LM75B) : %.1f C\n", (double)m->carte.temperature_c); else printf("carte (LM75B) : invalide\n");
    { const uint32_t n = (uint32_t)(esp_timer_get_time() / 1000); float t, h;
      if (mesures_air_temperature(m, n, &t) && mesures_air_humidite(m, n, &h)) printf("zone technique (BME680) : %.1f C, %.0f %% d'humidite\n", (double)t, (double)h); else printf("zone technique (BME680) : capteur absent ou illisible\n");
      if (mpu6050_recente(&m->incl, n) && m->incl.valide) printf("inclinaison (MPU6050) : %.1f deg\n", (double)m->incl.inclinaison_deg); else printf("inclinaison (MPU6050) : %s\n", MPU6050_ACTIF ? "capteur absent ou illisible" : "ecarte (MPU6050_ACTIF = 0)"); }
}

static void afficher_etat(void)
{
    uint8_t di = 0;
    const bool di_ok = aw9523b_lire_di(aw9523b_global(), &di);
    printf("bus I2C : %s\n", i2c_bus_en_defaut(i2c_bus_global()) ? "EN DEFAUT" : "ok");
    printf("relais : DO1=%d DO2=%d DO3=%d\n", aw9523b_relais_actif(aw9523b_global(), 1), aw9523b_relais_actif(aw9523b_global(), 2), aw9523b_relais_actif(aw9523b_global(), 3));
    if (di_ok) printf("DI : 0x%02X (DI1 a DI8 = bits 0 a 7)\n", di); else printf("DI : illisibles\n");
    int32_t pos; uint32_t v; bool mv; chariot_homing_t h;
    chariot_esp_etat(&pos, &v, &mv, &h);
    printf("chariot : %d mm, %s, vitesse %u mm/s, homing : %s\n", (int)pos, mv ? "EN MOUVEMENT" : "arrete", (unsigned)v, nom_homing(h));
    if (h == CH_H_OK || h == CH_H_ECHEC) chariot_esp_homing_acquitter();       /* resultat lu : on l'efface */
    { const int sa = servo_esp_angle(); if (sa >= 0) printf("servo : %d deg\n", sa); else printf("servo : jamais commande (aucune impulsion)\n"); }
    mesures_t m; tache_mesures_instantane(&m);
    afficher_energie(&m);
    printf("presence : %s\n", m.presence.valide ? (m.presence.presente ? "oui" : "non") : "invalide");
    for (int i = 0; i < 3; i++) {
        static const char *nom[3] = { "plastique", "papier", "non recyclable" };
        if (m.niveau_fait[i] && m.niveau[i].valide) printf("niveau %s : %d mm, %.0f %%\n", nom[i], (int)m.niveau[i].distance_mm, (double)m.niveau[i].pct);
        else printf("niveau %s : invalide\n", nom[i]);
    }
}

static void executer(const banc_cmd_t *c)
{
    switch (c->type) {
    case BANC_VIDE: break;
    case BANC_AIDE: aide(); break;
    case BANC_ETAT: afficher_etat(); break;
    case BANC_DI: {
        uint8_t di = 0;
        if (aw9523b_lire_di(aw9523b_global(), &di)) { printf("DI : 0x%02X  DI1..DI8 =", di); for (int i = 0; i < 8; i++) printf(" %d", (di >> i) & 1); printf("\n"); }
        else printf("DI illisibles (AW9523B muette ou bus en defaut)\n");
        break; }
    case BANC_M18: {
        bool a = false;
        if (chariot_esp_m18(&a)) printf("M18 : %s\n", a ? "detecte" : "libre"); else printf("M18 illisible\n");
        break; }
    case BANC_NIVEAU: {
        mesures_t m; tache_mesures_instantane(&m);
        afficher_energie(&m);
        printf("presence : %s\n", m.presence.valide ? (m.presence.presente ? "oui" : "non") : "invalide");
        for (int i = 0; i < 3; i++) {
            if (m.niveau_fait[i] && m.niveau[i].valide) printf("bac %d : %d mm, %.0f %%\n", i + 1, (int)m.niveau[i].distance_mm, (double)m.niveau[i].pct);
            else printf("bac %d : invalide\n", i + 1);
        }
        break; }
    case BANC_RELAIS:
        { const bool ok = aw9523b_relais(aw9523b_global(), c->a, c->b != 0);
        if (ok) printf("relais DO%d = %d\n", (int)c->a, (int)c->b);
        else if (aw9523b_global()->refus_intervalle) printf("relais DO%d : REFUSE, intervalle minimum entre deux commutations non ecoule (%u ms), reessayer\n", (int)c->a, (unsigned)AW9523B_RELAIS_INTERVALLE_MIN_MS);
        else printf("relais DO%d : ecriture IMPOSSIBLE (AW9523B muette ou bus en defaut)\n", (int)c->a);
    }
        break;
    case BANC_ZERO: printf(chariot_esp_zero() ? "origine = position actuelle\n" : "refuse : mouvement ou homing en cours\n"); break;
    case BANC_DEPLACER: printf(chariot_esp_deplacer(c->a) ? "deplacement vers %d mm\n" : "refuse (homing en cours ou pilote absent) : %d mm\n", (int)c->a); break;
    case BANC_VITESSE: chariot_esp_vitesse((uint32_t)c->a); printf("vitesse %d mm/s (appliquee au prochain deplacement)\n", (int)c->a); break;
    case BANC_HEURE: {
        rtc_date_t d; uint64_t e = 0;
        if (c->a != 0) {                                           /* reglage : AAAAMMJJ HHMM (UTC) */
            d.an = (int)(c->a / 10000); d.mois = (int)(c->a / 100 % 100); d.jour = (int)(c->a % 100);
            d.heure = (int)(c->b / 100); d.minute = (int)(c->b % 100); d.seconde = 0;
            if (!rtc_date_vers_epoch(&d, &e)) { printf("date impossible (ex : 31 avril)\n"); break; }
            printf(rtc_esp_regler(e) ? "heure reglee\n" : "reglage de l'heure EN ECHEC\n");
        }
        switch (rtc_esp_lire(&e)) {
        case RTC_OK: if (rtc_epoch_vers_date(e, &d)) printf("RTC : %04d-%02d-%02d %02d:%02d:%02d UTC (epoch %llu)\n", d.an, d.mois, d.jour, d.heure, d.minute, d.seconde, (unsigned long long)e); break;
        case RTC_PERDUE: printf("RTC : heure perdue (VLF) : a regler (heure AAAAMMJJ HHMM)\n"); break;
        case RTC_INVALIDE: printf("RTC : registres incoherents\n"); break;
        default: printf("RTC : muette sur le bus I2C\n"); break;
        }
        break; }
    case BANC_SERVO: servo_op_aller((int)c->a); printf("servo a %d deg\n", (int)c->a); break;
    case BANC_ESSAI: printf(tache_logique_console_essai((int)c->a, c->b, (uint32_t)c->c) ? "essai %d %d %d ms transmis a la logique : voir « console : Ack » dans le journal, puis etat\n" : "file de la logique pleine : recommencer\n", (int)c->a, (int)c->b, (int)c->c); break;
    case BANC_MODE: printf(tache_logique_console_mode((int)c->a) ? "mode %d transmis a la logique : voir « console : Ack » dans le journal\n" : "file de la logique pleine : recommencer\n", (int)c->a); break;
    case BANC_VERIN: printf(tache_logique_console_verin((int)c->a, (int)c->b) ? "verin %d sens %d transmis (voir « console : » dans le journal ; arret : verin %d 0 ; limite de la garde : 60 s)\n" : "file de la logique pleine : reessayer\n", (int)c->a, (int)c->b, (int)c->a); break;
    case BANC_LED: printf(tache_logique_console_led((int)c->a, (int)c->b, (int)c->c) ? "SET_LED %d %d %d transmis : voir « console : Ack » dans le journal\n" : "file de la logique pleine : reessayer\n", (int)c->a, (int)c->b, (int)c->c); break;
    case BANC_ABORT: printf(tache_logique_console_abort() ? "ABORT_CYCLE transmis : voir « console : Ack » dans le journal\n" : "file de la logique pleine : reessayer\n"); break;
    case BANC_URGENCE: printf(tache_logique_console_urgence() ? "EMERGENCY_STOP transmis : voir « console : Ack » dans le journal\n" : "file de la logique pleine : reessayer\n"); break;
    case BANC_REPRISE: printf(tache_logique_console_reprise() ? "CLEAR_EMERGENCY transmis : voir « console : Ack » dans le journal\n" : "file de la logique pleine : reessayer\n"); break;
    case BANC_CM5: tache_logique_console_cm5(c->a != 0); printf(c->a ? "heartbeats du CM5 SIMULES (securite de liaison contournee)\n" : "simulation du CM5 arretee\n"); break;
    case BANC_ARRETER: chariot_op_arreter(); printf("chariot arrete\n"); break;
    case BANC_HOMING: printf(chariot_esp_homing() ? "homing lance : tapez etat pour le suivre\n" : "homing impossible (M18 illisible ou pilote absent)\n"); break;
    case BANC_REDEMARRER: printf("redemarrage...\n"); vTaskDelay(pdMS_TO_TICKS(100)); esp_restart(); break;
    case BANC_ARGUMENT: printf("argument absent, invalide ou hors plage : tapez aide\n"); break;
    default: printf("commande inconnue : tapez aide\n"); break;
    }
}

static void tache_console(void *arg)
{
    (void)arg;
    char ligne[LIGNE_MAX]; int n = 0;
    printf("\nconsole de banc prete : tapez aide\n");
    for (;;) {
        /* Le port COM de la carte est le USB-Serial-JTAG natif (rst:0x15 USB_UART_CHIP_RESET) : c'est lui qu'il faut lire. L'UART0 (G43/G44) reste lu aussi, au cas ou. */
        uint8_t o;
        if (usb_serial_jtag_read_bytes(&o, 1, pdMS_TO_TICKS(50)) != 1 && uart_read_bytes(BANC_UART, &o, 1, 0) != 1) continue;
        if (o == '\r' || o == '\n') {
            if (n == 0) continue;               /* CR LF : une seule ligne */
            ligne[n] = '\0'; n = 0;
            printf("\n");
            const banc_cmd_t c = banc_analyser(ligne);
            executer(&c);
        } else if (o == 0x08 || o == 0x7F) {    /* retour arriere */
            if (n > 0) { n--; printf("\b \b"); }
        } else if (o >= 0x20 && o < 0x7F && n < LIGNE_MAX - 1) {
            ligne[n++] = (char)o; printf("%c", o);
        }
        fflush(stdout);
    }
}

esp_err_t banc_console_demarrer(void)
{
    esp_err_t e = uart_driver_install(BANC_UART, 256, 0, 0, NULL, 0);
    if (e != ESP_OK) return e;
    usb_serial_jtag_driver_config_t usb = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    e = usb_serial_jtag_driver_install(&usb);
    if (e != ESP_OK) return e;
    chariot_esp_vitesse(VITESSE_BANC);
    ESP_LOGW(TAG, "CONSOLE DE BANC ACTIVE : elle contourne la securite (RECYSTATION_BANC_CONSOLE = 0 pour un firmware livre)");
    if (xTaskCreate(tache_console, "banc", 4096, NULL, 2, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    return ESP_OK;
}

#else

esp_err_t banc_console_demarrer(void) { return ESP_OK; }

#endif
