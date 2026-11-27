#include "tache_logique.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "transport.h"
#include "securite.h"
#include "logique.h"
#include "logique_pb.h"
#include "rapport.h"
#include "aw9523b.h"
#include "reset_cm5.h"
#include "i2c_bus_esp.h"
#include "mesures.h"
#include "tache_mesures.h"
#include "chariot_esp.h"
#include "servo_esp.h"
#include "lcd_esp.h"
#include "led_esp.h"
#include "pcf8574_miroir.h"
#include "batterie.h"
#include "ventilateur.h"
#include "config_ventilateur.h"
#include "config_sorties.h"
#include "config_securite.h"
#include "ina226.h"
#include "verins_relais.h"
#include "config_led.h"
#include "rtc_esp.h"
#include "ota_esp.h"
#include "config_banc.h"
#include <string.h>

#include "config_periodes.h"                /* periodes de la liaison : une seule source (test/test_periodes.c verifie leur coherence) */
#define PERIODE_MS            SECURITE_PAS_PERIODE_MS
#define FIRMWARE_VERSION      0x00010000u   /* 1.0.0 */
#define FILE_COMMANDES        8
#define RAPPORT_PERIODE_MS    SENSOR_REPORT_PERIODE_MS    /* SensorReport et ActivityStatus (repetition) */
#define READ_SENSORS_MIN_MS   1000u         /* READ_SENSORS : au plus 1 par seconde, sinon BUSY (decision du 24/11) */
#define I2C_DEFAUT_RETENTE_MS 5000u         /* bus en defaut : une seule tentative de lecture toutes les 5 s (chaque echec coute jusqu'a ~100 ms a la tache) */
#define AW_RELAIS_ECLAIRAGE   2             /* DO2 : barre LED */
#define AW_RELAIS_CHARGE      3             /* DO3 : convertisseurs USB (un relais pour les deux) */

static const char *TAG = "logique";

typedef struct { uint32_t id; recystation_comm_Command cmd; int8_t banc_verin; int8_t banc_sens; } msg_cmd_t;   /* banc_verin != 0 : marche longue d'un verin demandee par la console (1 ou 2), sens 1 ou -1 */

static QueueHandle_t s_file;
static volatile bool s_hb_cm5;              /* ecrit par la tache de reception, lu et efface par la tache logique */
#if RECYSTATION_BANC_CONSOLE
static volatile bool s_cm5_simule;          /* console de banc : heartbeat du CM5 simule a chaque pas */
#define ID_CONSOLE 0xFFFFFFFFu               /* identifiant des commandes injectees par la console : pas d'Ack sur la liaison */
#endif
static bool s_self_test_ok;
static logique_t s_logique;
static bool s_rapport_demande;              /* READ_SENSORS accepte : rapport immediat apres l'Ack */
static uint32_t s_t_read_sensors_ms; static bool s_read_sensors_vu;
static uint32_t s_t_i2c_essai_ms;
static batterie_t s_batterie;
static ventilateur_t s_ventilo; static bool s_ventilo_applique;   /* DO1 : niveau deja ecrit (le relais n'est touche que sur changement : le banc peut le commander a la main) */               /* alerte BATTERY_LOW (desactivee tant que BATTERY_LOW_SEUIL_V = 0) */
static uint64_t s_epoch_recu_s;             /* SET_TIME : dernier instant recu du CM5 (aussi ecrit dans la RTC RX8130CE) */
static uint32_t s_epoch_recu_ms;

/* --- appeles dans la tache de reception : copier seulement --- */
static void gest_commande(void *ctx, uint32_t id, const recystation_comm_Command *c)
{
    (void)ctx;
    msg_cmd_t m = { .id = id, .cmd = *c };
    if (xQueueSend(s_file, &m, 0) != pdTRUE) transport_repondre(id, recystation_comm_AckStatus_ACK_BUSY);   /* file pleine */
}
static void gest_heartbeat(void *ctx, const recystation_comm_Heartbeat *h) { (void)ctx; (void)h; s_hb_cm5 = true; }
static const protocole_gestionnaires_t GEST = { gest_commande, gest_heartbeat, NULL };

/* --- dans la tache logique --- */
static void publier_evenements(uint32_t evt)
{
    ESP_LOGW(TAG, "evenements 0x%08x", (unsigned)evt);
    logique_pb_alerte_t a[LOGIQUE_PB_ALERTES_MAX];
    int n = logique_pb_alertes(evt, a);
    for (int i = 0; i < n; i++) transport_envoyer_alerte(a[i].severite, a[i].code, a[i].detail);
}

static uint32_t maintenant_ms(void);

/* Ack d'une commande. Commande injectee par la console de banc (pas de CM5) : l'Ack n'est pas emis sur la liaison, il est ecrit dans le journal. */
static void repondre(uint32_t id, recystation_comm_AckStatus statut)
{
#if RECYSTATION_BANC_CONSOLE
    if (id == ID_CONSOLE) {
        const char *nom = statut == recystation_comm_AckStatus_ACK_OK ? "OK" : statut == recystation_comm_AckStatus_ACK_REFUSED_EMERGENCY ? "REFUSED_EMERGENCY" :
                          statut == recystation_comm_AckStatus_ACK_INVALID ? "INVALID" : statut == recystation_comm_AckStatus_ACK_BUSY ? "BUSY" :
                          statut == recystation_comm_AckStatus_ACK_REFUSED_MODE ? "REFUSED_MODE" : statut == recystation_comm_AckStatus_ACK_REFUSED_NOT_HOMED ? "REFUSED_NOT_HOMED" : "autre";
        ESP_LOGW(TAG, "console : Ack = %s", nom);
        return;
    }
#endif
    transport_repondre(id, statut);
}

/* Barre LED (DO2) et charge USB (DO3) : relais de l'AW9523B. Rendent false si l'ecriture echoue (la logique re-essaie au pas suivant). */
static bool op_eclairage(bool allume) { return aw9523b_relais(aw9523b_global(), AW_RELAIS_ECLAIRAGE, allume); }
static bool op_charge(bool actif)     { return aw9523b_relais(aw9523b_global(), AW_RELAIS_CHARGE, actif); }

/* Contacteur de puissance (DO4) : branche seulement si SEC_CONTACTEUR_PRESENT. coupure = true : puissance coupee. Un echec d'ecriture est reessaye au pas suivant (la securite rappelle chaque cycle). */
#if SEC_CONTACTEUR_PRESENT
static void op_coupure_puissance(bool coupure)
{
    (void)aw9523b_relais(aw9523b_global(), AW_RELAIS_CONTACTEUR_NUM, DO4_EXCITE_POUR_ALIMENTER ? !coupure : coupure);
}
#define OP_COUPURE op_coupure_puissance
#else
#define OP_COUPURE NULL                                      /* DO4 : contacteur absent du pilote (T14), jamais commande */
#endif

/* DI1 = circuit du bouton d'arret d'urgence, lu seulement si SEC_BOUTON_URGENCE_PRESENT. Illisible = circuit ouvert (urgence) : jamais de "tout va bien" par defaut. */
#if SEC_BOUTON_URGENCE_PRESENT
static bool op_di1_ferme(void)
{
    uint8_t di = 0;
    if (!aw9523b_lire_di(aw9523b_global(), &di)) return false;
    return (((di & 1u) != 0) == (DI1_PRESENT_QUAND_FERME != 0));
}
#define OP_DI1 op_di1_ferme
#else
#define OP_DI1 NULL                                          /* DI1 ignoree tant que le bouton d'urgence est absent */
#endif

/* READ_SENSORS : reponse immediate depuis les dernieres valeurs (pas de mesure neuve) ; le rapport part juste apres l'Ack. */
static sec_ack_t op_commande_autre(const logique_cmd_t *c)
{
    if (c->base.type != SEC_CMD_READ_SENSORS) return SEC_ACK_INVALID;      /* SET_LED et TEST_ACTUATOR sont traitees dans logique.c */
    const uint32_t now = maintenant_ms();
    if (s_read_sensors_vu && (uint32_t)(now - s_t_read_sensors_ms) < READ_SENSORS_MIN_MS) return SEC_ACK_BUSY;
    s_read_sensors_vu = true; s_t_read_sensors_ms = now; s_rapport_demande = true;
    return SEC_ACK_OK;
}

/* Verins : ordre de la garde -> octet de relais du PCF8574T (IN1 a IN4 = P4 a P7, actifs a 0), voir config_verins.h. Octet incoherent : tout est coupe et on rend false. */
static bool op_appliquer_verins(const verin_sens_t sens[GARDE_NB_VERINS])
{
    if (!pcf8574_global()->pret) return true;        /* PCF8574T absent : pas de relais a commander (les essais de verin sont refuses) ; surtout pas d'acces au bus toutes les 100 ms */
    uint8_t octet = 0;
    const bool coherent = verins_relais_octet(sens, &octet);     /* octet = repos si incoherent */
    const bool ecrit = pcf8574_ecrire_relais(pcf8574_global(), octet);
    return coherent && ecrit;
}
static bool op_verins_disponibles(void) { return pcf8574_global()->pret; }

/* Pilotes de la logique. Pointeurs volontairement a NULL : coupure_puissance (DO4, contacteur absent, T14), di1_circuit_ferme (pas de bouton d'urgence dans le pilote). commande_autre ne traite que READ_SENSORS (voir Commandes_a_concevoir). */
static const logique_ops_t OPS = {
    .reset_cm5 = reset_cm5_appliquer, .coupure_puissance = OP_COUPURE, .afficher_hors_service = lcd_esp_afficher_hors_service,
    .chariot_deplacer = chariot_op_deplacer, .chariot_arreter = chariot_op_arreter, .chariot_arrive = chariot_op_arrive, .servo_aller = servo_op_aller, .homing_lancer = chariot_op_homing_lancer,
    .eclairage = op_eclairage, .charge_usb = op_charge, .di1_circuit_ferme = OP_DI1,
    .publier_evenements = publier_evenements, .commande_autre = op_commande_autre,
    .appliquer_verins = op_appliquer_verins, .verins_disponibles = op_verins_disponibles,   /* relais des verins (PCF8574T), table du 27/11 : a verifier au banc, a vide */
    .appliquer_led = led_esp_appliquer,                          /* SET_LED + couleurs imposees (urgence, CM5 muet) : LED RGB du StamPLC (PI4IOE5V6408) */
    .chariot_deplacer_relatif = chariot_op_deplacer_relatif,     /* TEST_ACTUATOR chariot (26/11) ; essais des verins : relais PCF8574T (27/11) */
};

static uint32_t maintenant_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void traiter(const msg_cmd_t *m)
{
#if RECYSTATION_BANC_CONSOLE
    if (m->banc_verin != 0) {                       /* console : marche d'un verin sans la limite de 5 s (mesure de la course) */
        const sec_ack_t a = logique_banc_verin(&s_logique, m->banc_verin == 1 ? SEC_VERIN_PLASTIQUE : SEC_VERIN_NON_RECYCLABLE, m->banc_sens > 0 ? VERIN_SENS_1 : VERIN_SENS_2, maintenant_ms());
        ESP_LOGI(TAG, "console : marche du verin %d, sens %d -> ack %d (arret : essai %d 0 0)", (int)m->banc_verin, (int)m->banc_sens, (int)a, 2 + (int)m->banc_verin);
        repondre(m->id, logique_pb_ack(a));
        return;
    }
#endif
    logique_cmd_t c; uint64_t epoch = 0;
    if (!logique_pb_vers_cmd(&m->cmd, &c, &epoch)) { ESP_LOGW(TAG, "commande type=%d incoherente -> ACK_INVALID", (int)m->cmd.type); repondre(m->id, recystation_comm_AckStatus_ACK_INVALID); return; }
    if (c.base.type == SEC_CMD_SET_TIME) {          /* envoye par le CM5 a chaque demarrage de liaison : garde en RAM puis ecrit dans la RTC [PROPOSITION] */
        rtc_date_t dv;
        if (!rtc_epoch_vers_date(epoch, &dv)) {      /* hors 2000..2099 : la puce ne sait pas le stocker */
            ESP_LOGW(TAG, "SET_TIME %llu hors 2000..2099 -> ACK_INVALID", (unsigned long long)epoch);
            repondre(m->id, recystation_comm_AckStatus_ACK_INVALID);
            return;
        }
        s_epoch_recu_s = epoch; s_epoch_recu_ms = maintenant_ms();
        if (!rtc_esp_regler(epoch)) ESP_LOGW(TAG, "SET_TIME : ecriture de la RTC en echec (heure gardee en RAM seulement)");   /* l'Ack reste OK : l'heure est acceptee */
        repondre(m->id, recystation_comm_AckStatus_ACK_OK);
        return;
    }
    const sec_ack_t ack = logique_commande(&s_logique, &c, maintenant_ms());
    ESP_LOGI(TAG, "commande type=%d param=%d valeur=%d -> ack %d", (int)c.base.type, c.base.param, (int)c.valeur, (int)ack);
    repondre(m->id, logique_pb_ack(ack));
}

static void envoyer_heartbeat(void)
{
    recystation_comm_Heartbeat h = recystation_comm_Heartbeat_init_zero;
    h.emergency_active = securite_urgence_active();
    h.self_test_ok = s_self_test_ok;
    h.firmware_version = FIRMWARE_VERSION;
    h.mode = (recystation_comm_OperatingMode)securite_mode(securite_instance());
    h.cm5_reset_count = securite_cm5_reset_count(securite_instance());
    transport_envoyer_heartbeat(&h);                 /* la source STAMPLC est forcee par protocole.c */
}

/* Mesures disponibles aujourd'hui : verrou d'urgence, presence (RCWL) et niveaux (JSN) via tache_mesures, DI et relais (AW9523B), defaut I2C. Courant, tension, temperature, humidite,
 * inclinaison et trappe restent INVALIDES (pas de pilote / pas de capteur) : le CM5 les ignore grace a valid_mask. */
static void envoyer_rapport(uint32_t now)
{
    rapport_mesures_t m; rapport_init(&m);
    m.urgence = securite_urgence_active();
    m.charge_masque = (s_logique.charge_connu && s_logique.charge_applique) ? 1u : 0u;
    const bool i2c_defaut = i2c_bus_en_defaut(i2c_bus_global());
    if (i2c_defaut) m.fault_flags |= RAPPORT_DEFAUT_I2C;
    if (s_batterie.basse) m.fault_flags |= RAPPORT_DEFAUT_BATTERIE;
    if (!i2c_defaut || (uint32_t)(now - s_t_i2c_essai_ms) >= I2C_DEFAUT_RETENTE_MS) {
        if (i2c_defaut) s_t_i2c_essai_ms = now;
        uint8_t di = 0;
        if (aw9523b_lire_di(aw9523b_global(), &di)) { m.di_valide = true; m.di_masque = di; }
        if (i2c_bus_en_defaut(i2c_bus_global())) m.fault_flags |= RAPPORT_DEFAUT_I2C;
    }
    tache_mesures_remplir(&m, now);                  /* presence (100 ms) et niveaux (un bac par 500 ms) : taches de mesure */
    recystation_comm_SensorReport r;
    rapport_construire(&m, &r);
    transport_envoyer_rapport(&r);
}

static logique_activite_t s_act_envoyee; static bool s_act_vue;
static void envoyer_activite(bool force)
{
    logique_activite_t a; logique_activite(&s_logique, &a);
    if (!force && s_act_vue && memcmp(&a, &s_act_envoyee, sizeof a) == 0) return;
    recystation_comm_ActivityStatus msg; logique_pb_activite(&a, &msg);
    if (transport_envoyer_activite(&msg)) { s_act_envoyee = a; s_act_vue = true; }
}

static void tache(void *arg)
{
    (void)arg;
    uint32_t t_hb = maintenant_ms() - HEARTBEAT_PERIODE_MS;
    uint32_t t_rapport = maintenant_ms();
    uint32_t pas_faits = 0; bool ota_validee = false;
    TickType_t reveil = xTaskGetTickCount();
    for (;;) {
        msg_cmd_t m;
        while (xQueueReceive(s_file, &m, 0) == pdTRUE) traiter(&m);
#if RECYSTATION_BANC_CONSOLE
        if (s_cm5_simule) s_hb_cm5 = true;
#endif
        if (s_hb_cm5) { s_hb_cm5 = false; logique_heartbeat_cm5_recu(&s_logique); }
        uint32_t now = maintenant_ms();
        logique_pas(&s_logique, now);
        {   /* batterie : derniere tension du bus (INA226) ; alerte une seule fois par descente */
            mesures_t mm; tache_mesures_instantane(&mm);
            const bool v_ok = ina226_recente(&mm.energie, now) && mm.energie.tension_valide;
            if (batterie_pas(&s_batterie, v_ok, mm.energie.tension_v, now)) publier_evenements(LOGIQUE_EVT_BATTERIE_BASSE);
            /* ventilateur DO1 : regule d'apres la zone technique (BME680) ; sans mesure ou actionneurs interdits (urgence, CM5 muet) : eteint */
            float t_air = 0.0f, h_air = 0.0f;
            const bool t_ok = mesures_air_temperature(&mm, now, &t_air), h_ok = mesures_air_humidite(&mm, now, &h_air);
            const bool voulu = ventilateur_voulu(&s_ventilo, t_ok, t_air, h_ok, h_air, s_logique.interdits, now);
            if (voulu != s_ventilo_applique && aw9523b_relais(aw9523b_global(), AW_RELAIS_VENTILATEUR_NUM, voulu)) s_ventilo_applique = voulu;
        }
        if (s_logique.homing_en_cours) {                              /* homing termine par le pilote : a annoncer a la logique depuis CETTE tache */
            const chariot_homing_t h = chariot_esp_homing_etat();
            if (h == CH_H_OK || h == CH_H_ECHEC) { chariot_esp_homing_acquitter(); logique_homing_termine(&s_logique, h == CH_H_OK); }
        }
        { logique_activite_t a; logique_activite(&s_logique, &a); tache_mesures_bloque(mesures_bloque_masque(&a)); }   /* bacs occupes : pas de mesure JSN dedans */
        transport_pas();
        if ((uint32_t)(now - t_hb) >= HEARTBEAT_PERIODE_MS) { t_hb = now; envoyer_heartbeat(); }
        const bool periode = (uint32_t)(now - t_rapport) >= RAPPORT_PERIODE_MS;
        envoyer_activite(periode);                                  /* a chaque changement, et toutes les 500 ms */
        if (periode || s_rapport_demande) {
            if (periode) t_rapport = now;
            s_rapport_demande = false;
            envoyer_rapport(now);
        }
        if (!ota_validee && ++pas_faits * PERIODE_MS >= OTA_VALIDATION_APRES_MS) { ota_validee = true; ota_esp_valider(); }   /* boucle saine depuis 10 s : on garde ce firmware */
        vTaskDelayUntil(&reveil, pdMS_TO_TICKS(PERIODE_MS));
    }
}

esp_err_t tache_logique_demarrer(bool self_test_ok)
{
    s_self_test_ok = self_test_ok;
    s_file = xQueueCreate(FILE_COMMANDES, sizeof(msg_cmd_t));
    if (!s_file) return ESP_ERR_NO_MEM;
    logique_init(&s_logique, &OPS, securite_instance(), maintenant_ms());
    batterie_init(&s_batterie);
    ventilateur_init(&s_ventilo);
    esp_err_t e = transport_init(&GEST);
    if (e != ESP_OK) { ESP_LOGE(TAG, "UART : %s", esp_err_to_name(e)); return e; }
    if (xTaskCreate(tache, "logique", 6144, NULL, 5, NULL) != pdTRUE) return ESP_ERR_NO_MEM;
    return ESP_OK;
}

#if RECYSTATION_BANC_CONSOLE
static bool console_envoyer(const recystation_comm_Command *c)
{
    msg_cmd_t m = { .id = ID_CONSOLE, .cmd = *c };
    return xQueueSend(s_file, &m, 0) == pdTRUE;
}
bool tache_logique_console_essai(int actionneur, int32_t valeur, uint32_t duree_ms)
{
    recystation_comm_Command c = recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_TEST_ACTUATOR;
    c.which_params = recystation_comm_Command_test_actuator_tag;
    c.params.test_actuator.actuator = (recystation_comm_Actuator)actionneur;
    c.params.test_actuator.value = valeur;
    c.params.test_actuator.duration_ms = duree_ms;
    return console_envoyer(&c);
}
bool tache_logique_console_mode(int mode)
{
    recystation_comm_Command c = recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_SET_MODE;
    c.which_params = recystation_comm_Command_set_mode_tag;
    c.params.set_mode.mode = (recystation_comm_OperatingMode)mode;
    return console_envoyer(&c);
}
bool tache_logique_console_verin(int verin, int sens)
{
    if (sens == 0) return tache_logique_console_essai(2 + verin, 0, 0);          /* arret : l'essai d'arret habituel (passe toujours) */
    msg_cmd_t m = { .id = ID_CONSOLE, .banc_verin = (int8_t)verin, .banc_sens = (int8_t)sens };
    return xQueueSend(s_file, &m, 0) == pdTRUE;
}
bool tache_logique_console_led(int rouge, int vert, int bleu)
{
    recystation_comm_Command c = recystation_comm_Command_init_zero;
    c.type = recystation_comm_CommandType_CMD_SET_LED;
    c.which_params = recystation_comm_Command_set_led_tag;
    c.params.set_led.led_id = (uint32_t)LED_ID_VALIDE;
    c.params.set_led.red = (uint32_t)rouge; c.params.set_led.green = (uint32_t)vert; c.params.set_led.blue = (uint32_t)bleu;
    return console_envoyer(&c);
}
static bool console_sans_parametre(recystation_comm_CommandType type, pb_size_t tag)
{
    recystation_comm_Command c = recystation_comm_Command_init_zero;
    c.type = type;
    c.which_params = tag;                       /* message vide du bon type : meme verification que pour une trame du CM5 */
    return console_envoyer(&c);
}
bool tache_logique_console_abort(void) { return console_sans_parametre(recystation_comm_CommandType_CMD_ABORT_CYCLE, recystation_comm_Command_abort_cycle_tag); }
bool tache_logique_console_urgence(void) { return console_sans_parametre(recystation_comm_CommandType_CMD_EMERGENCY_STOP, recystation_comm_Command_emergency_stop_tag); }
bool tache_logique_console_reprise(void) { return console_sans_parametre(recystation_comm_CommandType_CMD_CLEAR_EMERGENCY, recystation_comm_Command_clear_emergency_tag); }
void tache_logique_console_cm5(bool vivant) { s_cm5_simule = vivant; }
#endif
