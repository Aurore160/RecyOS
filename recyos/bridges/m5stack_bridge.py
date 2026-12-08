# -*- coding: utf-8 -*-
"""
M5Stack Bridge - Pont de communication RPi <-> M5Stack.
Connexion NON-BLOQUANTE : le bridge démarre même si le M5Stack n'est pas là.
"""
import asyncio
import socket
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent.parent))
from contracts.m5stack import contrat_pb2
from RecyOS_core.transport import envoyer_message, recevoir_message
from recyos.core.logger import logger
from recyos.core.event_bus import event_bus

HOTE = "127.0.0.1"
PORT = 9000

class M5StackBridge:
    def __init__(self):
        self.sock = None
        self.connecte = False
        self._message_id = 1
        self._send_lock = asyncio.Lock()

    async def connecter(self):
        """Maintient la connexion et redémarre l'écoute après chaque reconnexion."""
        while True:
            try:
                self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                self.sock.settimeout(5)
                await asyncio.get_running_loop().run_in_executor(
                    None, self.sock.connect, (HOTE, PORT)
                )
                self.sock.settimeout(None)
                self.connecte = True
                logger.info(f"Connecté au M5Stack sur {HOTE}:{PORT}", component="Bridge")
                await self.ecouter()
            except OSError as erreur:
                logger.warning(f"M5Stack indisponible: {erreur}", component="Bridge")
            finally:
                self.connecte = False
                if self.sock:
                    self.sock.close()
                    self.sock = None
                await asyncio.sleep(3)

    async def ecouter(self):
        """Écoute les messages du M5Stack."""
        while self.connecte:
            try:
                loop = asyncio.get_event_loop()
                envelope = await loop.run_in_executor(None, recevoir_message, self.sock)
                type_msg = envelope.WhichOneof("payload")

                if type_msg == "sensor_report":
                    rapport = envelope.sensor_report
                    logger.info(
                        f"SensorReport: bac={rapport.bac_id}, "
                        f"remplissage={rapport.fill_level_pct}%",
                        component="Bridge"
                    )
                    await event_bus.publish("sensor_report", {
                        "bac_id": rapport.bac_id,
                        "fill_level_pct": rapport.fill_level_pct,
                        "motor_current_a": rapport.motor_current_a,
                        "trapdoor_closed": rapport.trapdoor_closed,
                        "battery_voltage": rapport.battery_voltage
                    })

                elif type_msg == "heartbeat":
                    hb = envelope.heartbeat
                    logger.info(
                        f"Heartbeat: urgence={hb.emergency_active}, "
                        f"self_test={hb.self_test_ok}",
                        component="Bridge"
                    )
                    await event_bus.publish("heartbeat", {
                        "emergency_active": hb.emergency_active,
                        "self_test_ok": hb.self_test_ok
                    })

                elif type_msg == "ack":
                    ack = envelope.ack
                    statut = contrat_pb2.AckStatus.Name(ack.status)
                    logger.info(f"Ack reçu: msg_id={ack.acked_message_id}, statut={statut}", component="Bridge")

                elif type_msg == "alert":
                    alerte = envelope.alert
                    logger.error(
                        f"ALERTE M5Stack: {contrat_pb2.AlertCode.Name(alerte.code)}",
                        component="Bridge"
                    )

            except (ConnectionError, OSError, ValueError) as e:
                logger.error(f"Connexion M5Stack perdue: {e}", component="Bridge")
                self.connecte = False
                break

    async def envoyer_commande(self, type_cmd, **kwargs):
        """Envoie une commande au M5Stack."""
        if not self.connecte:
            logger.error("Impossible d'envoyer: pas connecté au M5Stack", component="Bridge")
            return

        commande = contrat_pb2.Command(type=type_cmd)

        if type_cmd == contrat_pb2.CMD_OPEN_TRAPDOOR:
            commande.open_trapdoor.bac_id = kwargs.get("bac_id", 1)
        elif type_cmd == contrat_pb2.CMD_START_COMPACTION:
            commande.start_compaction.bac_id = kwargs.get("bac_id", 1)
        elif type_cmd == contrat_pb2.CMD_SET_LED:
            commande.set_led.led_id = kwargs.get("led_id", 1)
            commande.set_led.red = kwargs.get("red", 0)
            commande.set_led.green = kwargs.get("green", 255)
            commande.set_led.blue = kwargs.get("blue", 0)
        elif type_cmd == contrat_pb2.CMD_READ_SENSORS:
            commande.read_sensors.SetInParent()
        elif type_cmd == contrat_pb2.CMD_SET_CHARGE_PORT:
            commande.set_charge_port.port_id = kwargs.get("port_id", 1)
            commande.set_charge_port.enabled = kwargs.get("enabled", False)
        elif type_cmd == contrat_pb2.CMD_EMERGENCY_STOP:
            commande.emergency_stop.SetInParent()
        else:
            raise ValueError(f"Type de commande M5Stack non pris en charge: {type_cmd}")

        envelope = contrat_pb2.Envelope(
            protocol_version=1,
            message_id=self._message_id,
            session_id=99,
            command=commande
        )
        self._message_id += 1

        async with self._send_lock:
            await asyncio.get_running_loop().run_in_executor(
                None, envoyer_message, self.sock, envelope
            )
        logger.info(f"Commande envoyée: {contrat_pb2.CommandType.Name(type_cmd)}", component="Bridge")

    async def demarrer(self):
        """Démarre le bridge en arrière-plan (NON-BLOQUANT)."""
        # On lance la connexion en tâche de fond
        asyncio.create_task(self.connecter())
        
        # On s'abonne aux commandes des plugins
        event_bus.subscribe("envoyer_commande_m5stack", self._sur_commande_plugin)
        
        logger.info("M5Stack Bridge démarré (connexion en arrière-plan)", component="Bridge")

    async def _sur_commande_plugin(self, data):
        type_cmd = data.get("type")
        kwargs = {k: v for k, v in data.items() if k != "type"}
        await self.envoyer_commande(type_cmd, **kwargs)

bridge = M5StackBridge()
