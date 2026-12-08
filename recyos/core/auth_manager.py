# -*- coding: utf-8 -*-
"""
Auth Manager - Gestion robuste, dynamique et sécurisée des authentifications et des OTP.
Conçu pour être évolutif : ajoute un nouveau rôle sans modifier la logique de validation.
"""
import asyncio
import time
import random
from typing import Optional, Dict, Any
from recyos.core.logger import logger
from recyos.core.event_bus import event_bus

class AuthManager:
    def __init__(self):
        self.session_actuelle: Optional[Dict[str, Any]] = None
        self.derniere_activite: float = 0
        self.timeout_secondes: int = 60
        # Stockage sécurisé des OTP avec expiration (5 minutes)
        self.otp_store: Dict[str, Dict[str, Any]] = {}

    def _generer_otp(self, role: str, identifiant: str) -> str:
        """Génère et stocke un OTP de manière dynamique et sécurisée."""
        otp = f"{random.randint(100000, 999999)}"
        self.otp_store[f"{role}_{identifiant}"] = {
            "otp": otp,
            "expires_at": time.time() + 300  # Expire dans 5 minutes
        }
        logger.info(f"OTP généré pour {role} ({identifiant}): {otp}", component="Auth")
        return otp

    def _valider_otp(self, role: str, identifiant: str, otp_saisi: str) -> bool:
        """Valide un OTP en vérifiant l'existence et l'expiration."""
        key = f"{role}_{identifiant}"
        record = self.otp_store.get(key)
        
        if not record:
            logger.warning(f"OTP introuvable pour {key}", component="Auth")
            return False
            
        if time.time() > record["expires_at"]:
            logger.warning(f"OTP expiré pour {key}", component="Auth")
            del self.otp_store[key]
            return False
            
        if record["otp"] != otp_saisi:
            logger.warning(f"OTP incorrect pour {key}", component="Auth")
            return False
            
        # OTP valide : on le supprime pour éviter la réutilisation (One-Time Use)
        del self.otp_store[key]
        return True

    async def authentifier_citoyen_saisie(self, identifiant_9_chiffres: str):
        logger.info(f"Citoyen : authentification par saisie (ID: {identifiant_9_chiffres})", component="Auth")
        id_str = str(identifiant_9_chiffres).strip()
        if len(id_str) != 9 or not id_str.isdigit():
            erreur = {"status": "error", "error": "Identifiant invalide : doit faire 9 chiffres", "code": "INVALID_ID"}
            await event_bus.publish("echec_authentification", erreur)
            return erreur
        
        await asyncio.sleep(0.3) # Simulation appel API
        reponse = {"status": "ok", "user_id": id_str, "user_name": "Jean Kasa", "user_type": "citizen", "recycoins_balance": 500}
        self.session_actuelle = reponse
        self.derniere_activite = time.time()
        await event_bus.publish("utilisateur_connecte", reponse)
        return reponse

    async def authentifier_citoyen_qrcode(self, bin_token: str, user_token: str):
        logger.info("Citoyen : authentification par QR Code", component="Auth")
        if not bin_token or not user_token:
            erreur = {"status": "error", "error": "Tokens QR code manquants", "code": "INVALID_QR"}
            await event_bus.publish("echec_authentification", erreur)
            return erreur
        
        await asyncio.sleep(0.3)
        reponse = {"status": "ok", "user_id": "QR_USER_123", "user_name": "Marie Citoyenne", "user_type": "citizen", "recycoins_balance": 1250}
        self.session_actuelle = reponse
        self.derniere_activite = time.time()
        await event_bus.publish("utilisateur_connecte", reponse)
        return reponse

    async def demander_otp(self, role: str, identifiant: str) -> str:
        """Point d'entrée unique pour générer un OTP (utilisé pour l'envoi initial et le renvoi)."""
        return self._generer_otp(role, identifiant)

    async def authentifier_avec_otp(self, role: str, identifiant: str, otp_saisi: str):
        """Validation générique et robuste pour technicien ou collecteur."""
        if not self._valider_otp(role, identifiant, otp_saisi):
            erreur = {"status": "error", "error": "OTP invalide ou expiré", "code": "INVALID_OTP"}
            await event_bus.publish("echec_authentification", erreur)
            return erreur

        await asyncio.sleep(0.3)
        if role == "collector":
            reponse = {"status": "ok", "user_id": str(identifiant), "user_name": "Marie Videur", "user_type": "collector", "zone": "gombe-north"}
        elif role == "technician":
            reponse = {"status": "ok", "user_id": str(identifiant), "user_name": "Tech Maintenance", "user_type": "technician", "access_level": "full"}
        else:
            return {"status": "error", "error": "Rôle inconnu", "code": "UNKNOWN_ROLE"}
            
        self.session_actuelle = reponse
        self.derniere_activite = time.time()
        
        if role == "technician":
            await event_bus.publish("technicien_connecte", reponse)
        else:
            await event_bus.publish("utilisateur_connecte", reponse)
            
        return reponse

    async def deconnecter(self):
        if self.session_actuelle:
            await event_bus.publish("utilisateur_deconnecte", self.session_actuelle)
            self.session_actuelle = None

    def get_session(self) -> Optional[Dict[str, Any]]:
        return self.session_actuelle

# Instance globale unique
auth_manager = AuthManager()