"""Tests des règles de refus du contrat v3 (simulateur de référence)."""
import os
import sys
import unittest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [RACINE, os.path.dirname(os.path.abspath(__file__))]

from contracts.m5stack import contrat_pb2 as c
from faux_m5stack import EtatSimule


def cmd(t, **kw):
    return c.Command(type=t, **kw)


class RegleV3(unittest.TestCase):
    def setUp(self):
        self.e = EtatSimule()

    def test_tri_refuse_si_non_reference(self):
        r = self.e.appliquer(cmd(c.CMD_SORT_WASTE, sort_waste=c.SortWaste(bac=c.BAC_PLASTIQUE)))
        self.assertEqual(r, c.ACK_REFUSED_NOT_HOMED)

    def test_tri_ok_apres_home(self):
        self.assertEqual(self.e.appliquer(cmd(c.CMD_HOME, home=c.Home())), c.ACK_OK)
        r = self.e.appliquer(cmd(c.CMD_SORT_WASTE, sort_waste=c.SortWaste(bac=c.BAC_NON_RECYCLABLE)))
        self.assertEqual(r, c.ACK_OK)

    def test_urgence_refuse_et_impose_home(self):
        self.e.appliquer(cmd(c.CMD_HOME, home=c.Home()))
        self.e.appliquer(cmd(c.CMD_EMERGENCY_STOP, emergency_stop=c.EmergencyStop()))
        r = self.e.appliquer(cmd(c.CMD_SORT_WASTE, sort_waste=c.SortWaste(bac=c.BAC_PAPIER)))
        self.assertEqual(r, c.ACK_REFUSED_EMERGENCY)
        self.e.appliquer(cmd(c.CMD_CLEAR_EMERGENCY, clear_emergency=c.ClearEmergency()))
        r = self.e.appliquer(cmd(c.CMD_SORT_WASTE, sort_waste=c.SortWaste(bac=c.BAC_PAPIER)))
        self.assertEqual(r, c.ACK_REFUSED_NOT_HOMED)

    def test_papier_non_compacte(self):
        r = self.e.appliquer(cmd(c.CMD_START_COMPACTION, start_compaction=c.StartCompaction(bac=c.BAC_PAPIER)))
        self.assertEqual(r, c.ACK_INVALID)

    def test_test_actuator_reserve_maintenance(self):
        m = cmd(c.CMD_TEST_ACTUATOR, test_actuator=c.TestActuator(actuator=c.ACTUATOR_CARRIAGE, value=10, duration_ms=1000))
        self.assertEqual(self.e.appliquer(m), c.ACK_REFUSED_MODE)
        self.e.appliquer(cmd(c.CMD_SET_MODE, set_mode=c.SetMode(mode=c.MODE_MAINTENANCE)))
        self.assertEqual(self.e.appliquer(m), c.ACK_OK)

    def test_test_actuator_parametres(self):
        # decisions du CTO des 25/11 et 26/11 (miroir de essai.c)
        self.e.appliquer(cmd(c.CMD_SET_MODE, set_mode=c.SetMode(mode=c.MODE_MAINTENANCE)))

        def essai(actuator, value, duration_ms):
            return self.e.appliquer(cmd(c.CMD_TEST_ACTUATOR, test_actuator=c.TestActuator(actuator=actuator, value=value, duration_ms=duration_ms)))
        # chariot : 100 mm a 25 mm/s = 4 000 ms + 125 ms de rampe + 100 ms de marge
        self.assertEqual(essai(c.ACTUATOR_CARRIAGE, 100, 4225), c.ACK_OK)
        self.assertEqual(essai(c.ACTUATOR_CARRIAGE, 100, 4224), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_CARRIAGE, 100, 2000), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_CARRIAGE, 0, 1000), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_CARRIAGE, -101, 5000), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_CARRIAGE, -10, 625), c.ACK_OK)
        self.assertEqual(essai(c.ACTUATOR_CARRIAGE, 10, 0), c.ACK_INVALID)
        # servo : 0 a 90, refuse au-dela (pas borne)
        self.assertEqual(essai(c.ACTUATOR_TRAPDOOR_SERVO, 90, 1000), c.ACK_OK)
        self.assertEqual(essai(c.ACTUATOR_TRAPDOOR_SERVO, 91, 1000), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_TRAPDOOR_SERVO, 180, 1000), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_TRAPDOOR_SERVO, 45, 5001), c.ACK_INVALID)
        # verins : -1, 0, 1 ; la duree est ignoree pour l'arret
        self.assertEqual(essai(c.ACTUATOR_CYLINDER_PLASTIQUE, 1, 2000), c.ACK_OK)
        self.assertEqual(essai(c.ACTUATOR_CYLINDER_NON_RECYCLABLE, -1, 5000), c.ACK_OK)
        self.assertEqual(essai(c.ACTUATOR_CYLINDER_PLASTIQUE, 0, 0), c.ACK_OK)
        self.assertEqual(essai(c.ACTUATOR_CYLINDER_PLASTIQUE, 2, 1000), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_CYLINDER_PLASTIQUE, 1, 0), c.ACK_INVALID)
        self.assertEqual(essai(c.ACTUATOR_UNSPECIFIED, 1, 1000), c.ACK_INVALID)

    def test_ventilateur_nobeit_quau_stamplc(self):
        # decision 17/11 : DO1 (ventilateur) refuse meme en maintenance ; DO2 (eclairage) accepte
        self.e.appliquer(cmd(c.CMD_SET_MODE, set_mode=c.SetMode(mode=c.MODE_MAINTENANCE)))
        fan = cmd(c.CMD_SET_OUTPUT, set_output=c.SetOutput(output=c.OUTPUT_FAN, enabled=True))
        self.assertEqual(self.e.appliquer(fan), c.ACK_INVALID)
        lum = cmd(c.CMD_SET_OUTPUT, set_output=c.SetOutput(output=c.OUTPUT_LIGHT, enabled=True))
        self.assertEqual(self.e.appliquer(lum), c.ACK_OK)

    def test_barre_led_normal_et_maintenance_pas_vidage(self):
        # decision CTO 25/11
        lum = cmd(c.CMD_SET_OUTPUT, set_output=c.SetOutput(output=c.OUTPUT_LIGHT, enabled=True))
        self.assertEqual(self.e.appliquer(lum), c.ACK_OK)  # mode normal
        fan = cmd(c.CMD_SET_OUTPUT, set_output=c.SetOutput(output=c.OUTPUT_FAN, enabled=True))
        self.assertEqual(self.e.appliquer(fan), c.ACK_INVALID)
        self.e.appliquer(cmd(c.CMD_SET_MODE, set_mode=c.SetMode(mode=c.MODE_VIDAGE)))
        self.assertEqual(self.e.appliquer(lum), c.ACK_REFUSED_MODE)

    def test_charge_un_seul_port_logique(self):
        # decision CTO 25/11 : un seul relais (DO3) pour les deux convertisseurs
        p1 = cmd(c.CMD_SET_CHARGE_PORT, set_charge_port=c.SetChargePort(port_id=1, enabled=True))
        p2 = cmd(c.CMD_SET_CHARGE_PORT, set_charge_port=c.SetChargePort(port_id=2, enabled=True))
        self.assertEqual(self.e.appliquer(p1), c.ACK_OK)
        self.assertEqual(self.e.appliquer(p2), c.ACK_INVALID)

    def test_tri_refuse_hors_mode_normal(self):
        self.e.appliquer(cmd(c.CMD_HOME, home=c.Home()))
        self.e.appliquer(cmd(c.CMD_SET_MODE, set_mode=c.SetMode(mode=c.MODE_VIDAGE)))
        r = self.e.appliquer(cmd(c.CMD_SORT_WASTE, sort_waste=c.SortWaste(bac=c.BAC_PLASTIQUE)))
        self.assertEqual(r, c.ACK_REFUSED_MODE)

    def test_oneof_incoherent(self):
        r = self.e.appliquer(cmd(c.CMD_HOME, set_mode=c.SetMode(mode=c.MODE_NORMAL)))
        self.assertEqual(r, c.ACK_INVALID)

    def test_roundtrip_enveloppe(self):
        env = c.Envelope(protocol_version=3, message_id=1, session_id=1,
                         heartbeat=c.Heartbeat(source=c.HEARTBEAT_SOURCE_CM5, mode=c.MODE_NORMAL, cm5_reset_count=2))
        d = c.Envelope.FromString(env.SerializeToString())
        self.assertEqual(d.heartbeat.cm5_reset_count, 2)
        self.assertLessEqual(len(env.SerializeToString()), 256)

    def _mode(self, m):
        return self.e.appliquer(cmd(c.CMD_SET_MODE, set_mode=c.SetMode(mode=m)))

    def _compacter(self, bac):
        return self.e.appliquer(cmd(c.CMD_START_COMPACTION, start_compaction=c.StartCompaction(bac=bac)))

    def test_clear_emergency_exige_le_bouton_rearme(self):
        self.e.bouton_present = True
        self.e.appliquer(cmd(c.CMD_HOME, home=c.Home()))
        self.e.appliquer(cmd(c.CMD_EMERGENCY_STOP, emergency_stop=c.EmergencyStop()))
        self.e.bouton_ferme = False
        r = self.e.appliquer(cmd(c.CMD_CLEAR_EMERGENCY, clear_emergency=c.ClearEmergency()))
        self.assertEqual(r, c.ACK_REFUSED_EMERGENCY)
        self.assertTrue(self.e.urgence)
        self.e.bouton_ferme = True
        r = self.e.appliquer(cmd(c.CMD_CLEAR_EMERGENCY, clear_emergency=c.ClearEmergency()))
        self.assertEqual(r, c.ACK_OK)
        self.assertFalse(self.e.urgence)

    def test_maintenance_vers_normal_exige_home(self):
        self.assertEqual(self._mode(c.MODE_MAINTENANCE), c.ACK_OK)        # entrée permise sans référence
        self.assertEqual(self._mode(c.MODE_NORMAL), c.ACK_REFUSED_NOT_HOMED)
        self.e.appliquer(cmd(c.CMD_HOME, home=c.Home()))
        self.assertEqual(self._mode(c.MODE_NORMAL), c.ACK_OK)

    def test_vidage_vers_normal_sans_home(self):
        self.assertEqual(self._mode(c.MODE_VIDAGE), c.ACK_OK)
        self.assertEqual(self._mode(c.MODE_NORMAL), c.ACK_OK)

    def test_plafond_de_cycles_de_compactage(self):
        self.e.appliquer(cmd(c.CMD_HOME, home=c.Home()))
        self.assertEqual(self._compacter(c.BAC_PLASTIQUE), c.ACK_OK)
        self.assertEqual(self._compacter(c.BAC_PLASTIQUE), c.ACK_OK)
        self.assertEqual(self._compacter(c.BAC_PLASTIQUE), c.ACK_INVALID)
        self.assertEqual(self._compacter(c.BAC_NON_RECYCLABLE), c.ACK_OK)   # chaque bac a son compteur
        self._mode(c.MODE_VIDAGE)
        self._mode(c.MODE_NORMAL)                                           # le vidage remet à zéro
        self.assertEqual(self._compacter(c.BAC_PLASTIQUE), c.ACK_OK)


if __name__ == "__main__":
    unittest.main()
