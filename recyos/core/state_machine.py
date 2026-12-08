# -*- coding: utf-8 -*-
"""
StateMachine - Gestion des états de la borne Recystation.
Aligné sur la Spec CM5 v0.7 et le Contrat API.
"""
import asyncio
import time
from enum import Enum
from typing import Optional, Dict, Any
from recyos.core.logger import logger
from recyos.core.event_bus import event_bus
from recyos.core.auth_manager import auth_manager
from recyos.core.config import config

class State(str, Enum):
    IDLE = "IDLE"
    AUTHENTICATING = "AUTHENTICATING"
    AUTHENTICATED = "AUTHENTICATED"
    WASTE_DEPOSIT_STARTED = "WASTE_DEPOSIT_STARTED"
    ANALYZING = "ANALYZING"
    SORTING = "SORTING"
    REWARDING = "REWARDING"
    CHARGING_PORTS_READY = "CHARGING_PORTS_READY"
    CHARGING_STARTED = "CHARGING_STARTED"
    RECHARGING = "RECHARGING"
    ERROR = "ERROR"
    MAINTENANCE = "MAINTENANCE"
    VIDAGE = "VIDAGE"  
    OFFLINE = "OFFLINE"


TRANSITIONS_VALIDES = {
    State.IDLE: [State.AUTHENTICATING, State.AUTHENTICATED, State.MAINTENANCE, State.OFFLINE, State.ERROR, State.RECHARGING, State.WASTE_DEPOSIT_STARTED, State.CHARGING_PORTS_READY, State.VIDAGE],
    State.AUTHENTICATING: [State.AUTHENTICATED, State.IDLE, State.ERROR],
    State.AUTHENTICATED: [State.AUTHENTICATED, State.ANALYZING, State.RECHARGING, State.IDLE, State.ERROR, State.WASTE_DEPOSIT_STARTED, State.CHARGING_PORTS_READY, State.CHARGING_STARTED],
    State.WASTE_DEPOSIT_STARTED: [State.ANALYZING, State.REWARDING, State.AUTHENTICATED, State.IDLE, State.ERROR],
    State.ANALYZING: [State.SORTING, State.REWARDING, State.AUTHENTICATED, State.ERROR],
    State.SORTING: [State.REWARDING, State.ERROR],
    State.REWARDING: [State.WASTE_DEPOSIT_STARTED, State.AUTHENTICATED, State.RECHARGING, State.IDLE, State.ERROR],
    State.CHARGING_PORTS_READY: [State.RECHARGING, State.AUTHENTICATED, State.IDLE, State.CHARGING_STARTED, State.ERROR],
    State.CHARGING_STARTED: [State.AUTHENTICATED, State.IDLE, State.ERROR],
    State.RECHARGING: [State.AUTHENTICATED, State.IDLE, State.ERROR],
    State.ERROR: [State.IDLE, State.MAINTENANCE],
    State.MAINTENANCE: [State.IDLE, State.MAINTENANCE],
    State.VIDAGE: [State.IDLE, State.ERROR], 
    State.OFFLINE: [State.IDLE, State.AUTHENTICATING, State.ERROR],
}


TIMEOUTS = {
    State.IDLE: None, 
    State.AUTHENTICATING: 30, 
    State.AUTHENTICATED: 60,  # Augmenté à 60s pour laisser le temps à l'utilisateur
    State.WASTE_DEPOSIT_STARTED: 15, 
    State.ANALYZING: 10, 
    State.SORTING: 35,  
    State.REWARDING: 10,
    State.CHARGING_PORTS_READY: 30, 
    State.CHARGING_STARTED: None, 
    State.RECHARGING: None, 
    State.ERROR: 15, 
    State.MAINTENANCE: 900,  
    State.VIDAGE: 1800,      # 30 min max 
    State.OFFLINE: None,
}

class StateMachine:
    def __init__(self):
        self._etat_actuel: State = State.IDLE
        self._etat_precedent: Optional[State] = None
        self._dernier_changement: float = time.time()
        self._contexte: Dict[str, Any] = {}
        self._task_timeout: Optional[asyncio.Task] = None
        self._est_en_ligne: bool = True
        self._borne_id = config.get("identity.device_id", "RECY-KIN-001")
        logger.info(f"StateMachine initialisée - Borne: {self._borne_id}", component="StateMachine")

    @property
    def etat_actuel(self) -> State: return self._etat_actuel

    def get_etat_info(self) -> Dict[str, Any]:
        return {
            "borne_id": self._borne_id, "etat": self._etat_actuel.value,
            "etat_precedent": self._etat_precedent.value if self._etat_precedent else None,
            "temps_dans_etat_s": round(time.time() - self._dernier_changement, 1),
            "contexte": self._contexte.copy(), "en_ligne": self._est_en_ligne
        }

    async def changer_etat(self, nouvel_etat: State, **contexte) -> bool:
        if nouvel_etat not in TRANSITIONS_VALIDES.get(self._etat_actuel, []):
            logger.warning(f"Transition refusée: {self._etat_actuel.value} -> {nouvel_etat.value}", component="StateMachine")
            return False
        
        if self._task_timeout:
            self._task_timeout.cancel()
            self._task_timeout = None
            
        self._etat_precedent = self._etat_actuel
        self._etat_actuel = nouvel_etat
        self._dernier_changement = time.time()
        if contexte: self._contexte.update(contexte)
        self._contexte["borne_id"] = self._borne_id
        
        await event_bus.publish("etat_borne_change", self.get_etat_info())
        logger.info(f"Transition: {self._etat_precedent.value} -> {nouvel_etat.value}", component="StateMachine")
        
        if nouvel_etat == State.IDLE: self._contexte.clear()
        elif nouvel_etat == State.AUTHENTICATED:
            session = auth_manager.get_session()
            if session: self._contexte["utilisateur"] = session
        elif nouvel_etat == State.MAINTENANCE:
            session = auth_manager.get_session()
            if session: self._contexte["technicien"] = session
        elif nouvel_etat == State.ERROR:
            logger.error(f"État ERREUR: {self._contexte.get('erreur', 'inconnue')}", component="StateMachine")
            
        await self._demarrer_timeout()
        return True

    async def _demarrer_timeout(self):
        timeout = TIMEOUTS.get(self._etat_actuel)
        if timeout is None: return
        async def _timeout_callback():
            try:
                await asyncio.sleep(timeout)
                if self._etat_actuel == State.VIDAGE:
                    logger.warning("Timeout VIDAGE (30 min). Retour forcé en IDLE.", component="StateMachine")
                await self.retour_accueil()
            except asyncio.CancelledError: pass
        self._task_timeout = asyncio.create_task(_timeout_callback())

    async def retour_accueil(self): 
        # Si on est en VIDAGE ou MAINTENANCE, il faut passer par IDLE
        if self._etat_actuel in [State.VIDAGE, State.MAINTENANCE]:
            await self.changer_etat(State.IDLE)
        else:
            await self.changer_etat(State.IDLE)
    
    async def signaler_erreur(self, message: str, code: str = "UNKNOWN"):
        self._contexte.clear()
        self._contexte["erreur"] = message
        self._contexte["code_erreur"] = code
        await self.changer_etat(State.ERROR)

    async def demarrer(self):
        event_bus.subscribe("utilisateur_connecte", self._sur_utilisateur_connecte)
        event_bus.subscribe("technicien_connecte", self._sur_technicien_connecte)
        event_bus.subscribe("echec_authentification", self._sur_echec_auth)
        event_bus.subscribe("dechet_detecte", self._sur_dechet_detecte)
        event_bus.subscribe("commande_changement_mode", self._sur_changement_mode_cloud)
        logger.info("StateMachine démarrée", component="StateMachine")

    async def _sur_utilisateur_connecte(self, data: Dict[str, Any]):
        if self._etat_actuel in [State.IDLE, State.AUTHENTICATING, State.AUTHENTICATED]:
            await self.changer_etat(State.AUTHENTICATED, utilisateur=data)

    async def _sur_technicien_connecte(self, data: Dict[str, Any]):
        if self._etat_actuel in [State.IDLE, State.AUTHENTICATING, State.AUTHENTICATED, State.MAINTENANCE]:
            await self.changer_etat(State.MAINTENANCE, technicien=data)

    async def _sur_echec_auth(self, data: Dict[str, Any]):
        await self.signaler_erreur(data.get("error", "Échec"), code=data.get("code", "AUTH_FAILED"))

    async def _sur_dechet_detecte(self, data: Dict[str, Any]):
        if self._etat_actuel in [State.ANALYZING, State.WASTE_DEPOSIT_STARTED]:
            self._contexte["dechet"] = data
            await self.changer_etat(State.REWARDING)

    async def _sur_changement_mode_cloud(self, data: Dict[str, Any]):
        mode_str = data.get("mode", "NORMAL").upper()
        if mode_str == "VIDAGE":
            await self.changer_etat(State.VIDAGE, source="cloud")
        elif mode_str == "MAINTENANCE":
            await self.changer_etat(State.MAINTENANCE, source="cloud")
        elif mode_str == "NORMAL":
            await self.retour_accueil()

state_machine = StateMachine()