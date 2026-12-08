# -*- coding: utf-8 -*-
"""
Health Monitor - Surveillance de la santé système de la borne.

Surveille CPU, RAM, et publie des alertes si les seuils sont dépassés.
"""
import asyncio
import psutil
from recyos.core.logger import logger
from recyos.core.event_bus import event_bus

class HealthMonitor:
    def __init__(self, intervalle_secondes=10):
        self.intervalle = intervalle_secondes
        self.seuil_cpu = 90       # % max
        self.seuil_ram = 85       # % max

    async def surveiller(self):
        """Boucle de surveillance infinie."""
        logger.info("Health Monitor démarré", component="Health")

        while True:
            # psutil bloque pendant l'intervalle demandé ; dans une coroutine,
            # une lecture instantanée évite de geler les autres services.
            cpu = psutil.cpu_percent(interval=None)
            ram = psutil.virtual_memory().percent
            disque = psutil.disk_usage("/").percent if psutil.disk_usage("/").total > 0 else 0

            # Log normal
            logger.info(
                f"Santé système: CPU={cpu}%, RAM={ram}%, Disque={disque}%",
                component="Health"
            )

            # Alertes si seuils dépassés
            if cpu > self.seuil_cpu:
                logger.error(f"ALERTE: CPU trop élevé ({cpu}%)", component="Health")
                await event_bus.publish("alerte_systeme", {
                    "type": "cpu_eleve", "valeur": cpu
                })

            if ram > self.seuil_ram:
                logger.error(f"ALERTE: RAM trop élevée ({ram}%)", component="Health")
                await event_bus.publish("alerte_systeme", {
                    "type": "ram_elevee", "valeur": ram
                })

            # Publie les métriques pour le cloud
            await event_bus.publish("metriques_systeme", {
                "cpu_percent": cpu,
                "ram_percent": ram,
                "disque_percent": disque
            })

            await asyncio.sleep(self.intervalle)

    async def demarrer(self):
        """Lance la surveillance en tâche de fond."""
        asyncio.create_task(self.surveiller())

# Instance prête à l'emploi
health = HealthMonitor(intervalle_secondes=10)
