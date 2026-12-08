# -*- coding: utf-8 -*-
import asyncio
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from recyos.core.logger import logger
from recyos.core.config import config
from recyos.core.event_bus import event_bus
from recyos.core.health_monitor import health
from recyos.core.auth_manager import auth_manager
from recyos.core.recharge_manager import recharge_manager
from recyos.core.storage_manager import storage
from recyos.core.mqtt_client import mqtt_client
from recyos.core.plugin_manager import plugin_manager
from recyos.core.state_machine import state_machine
from recyos.core.ui_bridge import demarrer_ui_bridge

from recyos.bridges.m5stack_bridge import bridge
from recyos.plugins.plugin_ia_vision.plugin import plugin_ia
from recyos.plugins.plugin_recycoins.plugin import plugin_recycoins

async def main():
    logger.info("=== Démarrage de RecOS ===", component="Main")
    logger.info(f"Device: {config.get('device.id')} | Zone: {config.get('device.zone')}", component="Main")

    await health.demarrer()
    await bridge.demarrer()
    mqtt_client.demarrer()
    
    plugin_manager.enregistrer_plugin("ia_vision", plugin_ia)
    plugin_manager.enregistrer_plugin("recycoins", plugin_recycoins)
    await plugin_manager.demarrer_tous()

    await state_machine.demarrer()
    await demarrer_ui_bridge()

    try:
        logger.info("RecOS opérationnel. En attente des actions Flutter...", component="Main")
        while True:
            await asyncio.sleep(1)
    except KeyboardInterrupt:
        logger.info("Arrêt de RecOS demandé.", component="Main")
        mqtt_client.arreter()
        storage.close()

if __name__ == "__main__":
    asyncio.run(main())