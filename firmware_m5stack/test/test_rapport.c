#include <stdio.h>
#include <string.h>
#include "rapport.h"
#include "pb_decode.h"
#include "pb_encode.h"
static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
int main(void)
{
    rapport_mesures_t m; recystation_comm_SensorReport r;
    /* 1. tout invalide : aucun bit, valeurs a zero (jamais "0 %" valide) ; l'arret d'urgence est toujours connu */
    rapport_init(&m); m.urgence = true;
    rapport_construire(&m, &r);
    CHECK(r.valid_mask == 0 && r.levels_count == 3 && r.emergency_active && r.di_state_mask == 0 && r.charge_port_mask == 0 && r.fault_flags == 0);
    CHECK(r.levels[0].bac == recystation_comm_Bac_BAC_PLASTIQUE && r.levels[1].bac == recystation_comm_Bac_BAC_PAPIER && r.levels[2].bac == recystation_comm_Bac_BAC_NON_RECYCLABLE);
    CHECK(r.levels[0].fill_level_pct == 0.0f && r.bus_current_a == 0.0f);
    /* 2. valeurs invalides ignorees meme si elles ne sont pas a zero dans la structure */
    rapport_init(&m); m.niveau[1].pct = 55.0f; m.courant_a = 3.0f; m.temperature_c = 20.0f; m.di_masque = 0xFF; m.charge_masque = 1;
    rapport_construire(&m, &r);
    CHECK(r.valid_mask == 0 && r.levels[1].fill_level_pct == 0.0f && r.bus_current_a == 0.0f && r.temperature_c == 0.0f && r.di_state_mask == 0 && r.charge_port_mask == 1);
    /* 3. tout valide */
    rapport_init(&m);
    m.niveau[0].valide = m.niveau[1].valide = m.niveau[2].valide = true; m.niveau[0].pct = 10.5f; m.niveau[1].pct = 120.0f; m.niveau[2].pct = -3.0f;
    m.courant_valide = m.tension_valide = m.trappe_valide = m.presence_valide = m.temperature_valide = m.humidite_valide = m.inclinaison_valide = true;
    m.courant_a = 1.25f; m.tension_v = 24.1f; m.trappe_fermee = true; m.presence = true; m.temperature_c = 31.5f; m.humidite_pct = 60.0f; m.inclinaison_deg = 2.5f;
    m.di_valide = true; m.di_masque = 0x81; m.charge_masque = 0xFF; m.fault_flags = RAPPORT_DEFAUT_I2C;
    rapport_construire(&m, &r);
    CHECK(r.valid_mask == 0x3FF);
    CHECK(r.levels[0].fill_level_pct == 10.5f && r.levels[1].fill_level_pct == 100.0f && r.levels[2].fill_level_pct == 0.0f);   /* bornees a 0..100 */
    CHECK(r.bus_current_a == 1.25f && r.battery_voltage_v == 24.1f && r.trapdoor_closed && r.presence_detected && r.temperature_c == 31.5f && r.humidity_pct == 60.0f && r.tilt_deg == 2.5f);
    CHECK(r.di_state_mask == 0x81 && r.charge_port_mask == 1 && r.fault_flags == RAPPORT_DEFAUT_I2C);
    /* 4. un bit a la fois */
    rapport_init(&m); m.presence_valide = true; m.presence = false; rapport_construire(&m, &r);
    CHECK(r.valid_mask == recystation_comm_ValidBit_VALID_PRESENCE && !r.presence_detected);       /* "personne" valide, different d'invalide */
    rapport_init(&m); m.niveau[2].valide = true; m.niveau[2].pct = 40.0f; rapport_construire(&m, &r);
    CHECK(r.valid_mask == recystation_comm_ValidBit_VALID_NIVEAU_NON_RECYCLABLE);
    /* 5. le rapport tient dans une trame : encodage nanopb, taille <= 256 octets, relecture identique */
    rapport_init(&m); m.niveau[0].valide = true; m.niveau[0].pct = 33.0f; m.courant_valide = true; m.courant_a = 2.0f; m.di_valide = true; m.di_masque = 0x05;
    rapport_construire(&m, &r);
    recystation_comm_Envelope e = recystation_comm_Envelope_init_zero; e.which_payload = recystation_comm_Envelope_sensor_report_tag; e.payload.sensor_report = r;
    uint8_t buf[256]; pb_ostream_t s = pb_ostream_from_buffer(buf, sizeof buf);
    CHECK(pb_encode(&s, recystation_comm_Envelope_fields, &e) && s.bytes_written <= 256);
    recystation_comm_Envelope d = recystation_comm_Envelope_init_zero; pb_istream_t in = pb_istream_from_buffer(buf, s.bytes_written);
    CHECK(pb_decode(&in, recystation_comm_Envelope_fields, &d) && d.payload.sensor_report.valid_mask == r.valid_mask && d.payload.sensor_report.levels[0].fill_level_pct == 33.0f && d.payload.sensor_report.di_state_mask == 5);
    printf("test_rapport %s (%d verifications)\n", fails ? "ECHEC" : "OK", checks);
    return fails ? 1 : 0;
}
