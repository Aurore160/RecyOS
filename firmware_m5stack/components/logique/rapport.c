#include "rapport.h"
#include <string.h>

#define V(x) ((uint32_t)recystation_comm_ValidBit_##x)

void rapport_init(rapport_mesures_t *m) { memset(m, 0, sizeof *m); }

void rapport_construire(const rapport_mesures_t *m, recystation_comm_SensorReport *o)
{
    static const uint32_t bit_niveau[RAPPORT_NB_BACS] = { V(VALID_NIVEAU_PLASTIQUE), V(VALID_NIVEAU_PAPIER), V(VALID_NIVEAU_NON_RECYCLABLE) };
    *o = (recystation_comm_SensorReport)recystation_comm_SensorReport_init_zero;
    uint32_t v = 0;

    o->levels_count = RAPPORT_NB_BACS;
    for (int i = 0; i < RAPPORT_NB_BACS; i++) {
        o->levels[i].bac = (recystation_comm_Bac)(i + 1);
        if (m->niveau[i].valide) {
            float p = m->niveau[i].pct;
            o->levels[i].fill_level_pct = p < 0.0f ? 0.0f : (p > 100.0f ? 100.0f : p);
            v |= bit_niveau[i];
        }
    }
    if (m->courant_valide)     { o->bus_current_a = m->courant_a;          v |= V(VALID_COURANT_BUS); }
    if (m->tension_valide)     { o->battery_voltage_v = m->tension_v;      v |= V(VALID_TENSION_BATTERIE); }
    if (m->trappe_valide)      { o->trapdoor_closed = m->trappe_fermee;    v |= V(VALID_TRAPPE); }
    if (m->presence_valide)    { o->presence_detected = m->presence;       v |= V(VALID_PRESENCE); }
    if (m->temperature_valide) { o->temperature_c = m->temperature_c;      v |= V(VALID_TEMPERATURE); }
    if (m->humidite_valide)    { o->humidity_pct = m->humidite_pct;        v |= V(VALID_HUMIDITE); }
    if (m->inclinaison_valide) { o->tilt_deg = m->inclinaison_deg;         v |= V(VALID_INCLINAISON); }
    o->emergency_active = m->urgence;
    o->di_state_mask = m->di_valide ? m->di_masque : 0u;
    o->charge_port_mask = m->charge_masque & 0x01u;
    o->fault_flags = m->fault_flags;
    o->valid_mask = v;
}
