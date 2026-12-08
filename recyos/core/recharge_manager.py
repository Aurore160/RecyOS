# -*- coding: utf-8 -*-
"""
Recharge Manager - Gestion de la recharge de téléphones via RecyCoins
"""
import asyncio
import time
from typing import List, Dict, Any, Optional

from recyos.core.logger import logger
from recyos.core.event_bus import event_bus
from recyos.core.config import config


class PortUSB:
    """Représente un port USB physique de la borne."""
    def __init__(self, port_id: int):
        self.port_id = port_id
        self.occupe = False
        self.utilisateur_id: Optional[str] = None
        self.temps_restant_secondes = 0
        self.heure_debut: Optional[float] = None
    
    def liberer(self):
        """Réinitialise l'état du port."""
        self.occupe = False
        self.utilisateur_id = None
        self.temps_restant_secondes = 0
        self.heure_debut = None


class RechargeManager:
    """Gestionnaire centralisé de la fonctionnalité de recharge USB."""
    
    def __init__(self):
        self.nombre_ports = config.get("recharge.nombre_ports", 2)
        self.cout_par_5min = config.get("recharge.cout_par_5min", 20)
        self.duree_defaut_min = 5  # Durée par défaut si pas de choix via l'app
        
        self.ports = [PortUSB(i + 1) for i in range(self.nombre_ports)]
        self.codes_prepayes: Dict[str, Dict[str, Any]] = {}
        
        logger.info(
            f"Recharge Manager initialisé : {self.nombre_ports} ports, "
            f"{self.cout_par_5min} RecyCoins / {self.duree_defaut_min} min",
            component="Recharge"
        )
    
    async def valider_code_prepaye(self, code: str, port_id: int) -> Dict[str, Any]:
        """Valide un code pré-payé (OTP) et lance la recharge."""
        logger.info(f"Validation OTP pré-payé : {code} sur port {port_id}", component="Recharge")
        
        if code not in self.codes_prepayes:
            return {"status": "error", "error": "Code OTP invalide ou inconnu."}
        
        info_code = self.codes_prepayes[code]
        if time.time() > info_code["expiration"]:
            del self.codes_prepayes[code]
            return {"status": "error", "error": "Ce code OTP a expiré."}
        
        port = self._get_port(port_id)
        if port is None:
            return {"status": "error", "error": "Port inexistant."}
        if port.occupe:
            return {"status": "error", "error": "Ce port est déjà occupé."}
        
        # Lancement de la recharge
        secondes = int(info_code["minutes"] * 60)
        port.occupe = True
        port.utilisateur_id = info_code["user_id"]
        port.temps_restant_secondes = secondes
        port.heure_debut = time.time()
        
        del self.codes_prepayes[code]
        
        await event_bus.publish("envoyer_commande_m5stack", {"type": 5, "port_id": port_id, "enabled": True})
        await event_bus.publish("recharge_demarree", {"port_id": port_id, "minutes": info_code["minutes"], "user_id": info_code["user_id"]})
        
        asyncio.create_task(self._timer_recharge(port))
        await event_bus.publish("port_state_changed", self.get_ports_disponibles())
        
        return {"status": "ok", "minutes": info_code["minutes"]}

    async def recharger_par_identifiant(self, identifiant: str, port_id: int) -> Dict[str, Any]:
        """Déduit les RecyCoins et lance la recharge (appelé APRÈS confirmation de l'utilisateur)."""
        minutes_defaut = self.duree_defaut_min
        cout = self.cout_par_5min
        
        port = self._get_port(port_id)
        if port is None:
            return {"status": "error", "error": "Port inexistant."}
        if port.occupe:
            return {"status": "error", "error": "Ce port est déjà occupé."}
        
        solde_actuel = await self._verifier_solde_utilisateur(identifiant)
        if solde_actuel < cout:
            return {
                "status": "error",
                "error": f"Solde insuffisant. Il vous faut {cout} RecyCoins pour {minutes_defaut} min.",
                "solde_actuel": solde_actuel,
                "cout_necessaire": cout
            }
        
        nouveau_solde = await self._deduire_recycoins(identifiant, cout)
        
        port.occupe = True
        port.utilisateur_id = identifiant
        port.temps_restant_secondes = minutes_defaut * 60
        port.heure_debut = time.time()
        
        await event_bus.publish("envoyer_commande_m5stack", {"type": 5, "port_id": port_id, "enabled": True})
        await event_bus.publish("recharge_demarree", {"port_id": port_id, "minutes": minutes_defaut, "user_id": identifiant})
        
        asyncio.create_task(self._timer_recharge(port))
        await event_bus.publish("port_state_changed", self.get_ports_disponibles())
        
        return {"status": "ok", "minutes": minutes_defaut, "cout": cout, "nouveau_solde": nouveau_solde}

    async def demander_info_recharge(self, identifiant: str) -> Dict[str, Any]:
        """Renvoie les infos à l'UI pour affichage du modal de confirmation (PAS de déduction)."""
        solde_actuel = await self._verifier_solde_utilisateur(identifiant)
        return {
            "status": "ok",
            "duree_minutes": self.duree_defaut_min,
            "cout_recycoins": self.cout_par_5min,
            "solde_actuel": solde_actuel,
            "peut_recharger": solde_actuel >= self.cout_par_5min
        }

    def _get_port(self, port_id: int) -> Optional[PortUSB]:
        for port in self.ports:
            if port.port_id == port_id:
                return port
        return None
    
    def get_ports_disponibles(self) -> List[Dict[str, Any]]:
        return [
            {
                "port_id": port.port_id,
                "occupe": port.occupe,
                "temps_restant": port.temps_restant_secondes
            }
            for port in self.ports
        ]
    
    async def _verifier_solde_utilisateur(self, identifiant: str) -> float:
        await asyncio.sleep(0.2)
        return 50.0  # Simulation
    
    async def _deduire_recycoins(self, identifiant: str, montant: float) -> float:
        await asyncio.sleep(0.2)
        solde_actuel = await self._verifier_solde_utilisateur(identifiant)
        return solde_actuel - montant

    async def _timer_recharge(self, port: PortUSB):
        try:
            while port.temps_restant_secondes > 0:
                await asyncio.sleep(1)
                port.temps_restant_secondes -= 1
                if port.temps_restant_secondes > 0 and port.temps_restant_secondes % 30 == 0:
                    logger.info(f"Port {port.port_id} : {port.temps_restant_secondes}s restantes", component="Recharge")
            
            logger.info(f"Recharge terminée sur port {port.port_id}", component="Recharge")
            await event_bus.publish("envoyer_commande_m5stack", {"type": 5, "port_id": port.port_id, "enabled": False})
            await event_bus.publish("recharge_terminee", {"port_id": port.port_id, "user_id": port.utilisateur_id})
            port.liberer()
            await event_bus.publish("port_state_changed", self.get_ports_disponibles())
        except asyncio.CancelledError:
            logger.warning(f"Timer annulé pour le port {port.port_id}", component="Recharge")
            port.liberer()
            await event_bus.publish("port_state_changed", self.get_ports_disponibles())


recharge_manager = RechargeManager()