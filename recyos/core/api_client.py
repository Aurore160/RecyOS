# -*- coding: utf-8 -*-
"""
API Client - Communication HTTP avec le backend central Recystation.
Remplace toutes les simulations par de vrais appels au serveur.
En cas d'indisponibilité du serveur : lève une exception explicite.
"""
import asyncio
import json
import time
from typing import Dict, Any, Optional
import aiohttp

from recyos.core.logger import logger
from recyos.core.config import config


class BackendUnavailableError(Exception):
    """Le serveur central est injoignable."""
    pass


class APIError(Exception):
    """Le serveur a retourné une erreur métier."""
    def __init__(self, code: str, message: str):
        self.code = code
        self.message = message
        super().__init__(message)


class APIClient:
    """Client HTTP pour le serveur central Recystation."""

    def __init__(self):
        self.base_url = config.get("network.api.base_url")
        self.api_key = config.get("network.api.api_key")
        self.timeout = int(config.get("network.api.timeout_seconds", 10))
        self.device_id = config.get("identity.device_id")
        self._session: Optional[aiohttp.ClientSession] = None

        if not self.base_url:
            raise RuntimeError("network.api.base_url manquant dans config.json")
        if not self.api_key:
            raise RuntimeError("network.api.api_key manquant dans config.json")

        logger.info(f"APIClient initialisé → {self.base_url}", component="API")

    async def _get_session(self) -> aiohttp.ClientSession:
        if self._session is None or self._session.closed:
            self._session = aiohttp.ClientSession(
                timeout=aiohttp.ClientTimeout(total=self.timeout),
                headers={
                    "Content-Type": "application/json",
                    "X-Borne-API-Key": self.api_key,
                    "X-Device-ID": self.device_id,
                }
            )
        return self._session

    async def close(self):
        if self._session and not self._session.closed:
            await self._session.close()

    async def _request(self, method: str, path: str, payload: Optional[Dict] = None) -> Dict[str, Any]:
        """Fait un appel HTTP vers le backend. Lève BackendUnavailableError ou APIError."""
        session = await self._get_session()
        url = f"{self.base_url}{path}"

        try:
            async with session.request(method, url, json=payload) as resp:
                body = await resp.json()

                if resp.status == 200:
                    if body.get("status") == "success":
                        return body.get("data", {})
                    else:
                        raise APIError(
                            body.get("error_code", "UNKNOWN"),
                            body.get("message", "Erreur inconnue")
                        )
                elif resp.status == 401:
                    raise APIError("UNAUTHORIZED", "Non authentifié")
                elif resp.status == 403:
                    raise APIError("FORBIDDEN", "Accès refusé")
                elif resp.status == 404:
                    raise APIError("DEVICE_NOT_FOUND", f"Route {path} introuvable")
                else:
                    raise APIError(
                        body.get("error_code", "HTTP_ERROR"),
                        body.get("message", f"HTTP {resp.status}")
                    )

        except aiohttp.ClientError as e:
            logger.error(f"Serveur injoignable sur {url}: {e}", component="API")
            raise BackendUnavailableError(f"Serveur injoignable: {e}")
        except asyncio.TimeoutError:
            logger.error(f"Timeout sur {url} ({self.timeout}s)", component="API")
            raise BackendUnavailableError(f"Timeout après {self.timeout}s")

    # ========================================================================
    # AUTHENTIFICATION
    # ========================================================================

    async def authentifier_citoyen(self, user_id: str) -> Dict[str, Any]:
        """Authentifie un citoyen par ID 9 chiffres. Retourne pseudo + solde."""
        return await self._request("POST", "/api/auth/citizen", {"user_id": user_id})

    async def authentifier_collecteur(self, user_id: str) -> Dict[str, Any]:
        """Déclenche l'envoi d'OTP au collecteur. Retourne les infos de session."""
        return await self._request("POST", "/api/auth/collector", {"user_id": user_id})

    async def authentifier_technicien(self, user_id: str, intervention_code: str) -> Dict[str, Any]:
        """Vérifie ID + code d'intervention. Déclenche l'envoi d'OTP par email."""
        return await self._request("POST", "/api/auth/technician", {
            "user_id": user_id,
            "intervention_code": intervention_code
        })

    async def verifier_otp(self, user_id: str, otp: str, role: str) -> Dict[str, Any]:
        """Valide un OTP. Retourne les infos de session en cas de succès."""
        return await self._request("POST", "/api/auth/verify-otp", {
            "user_id": user_id,
            "otp": otp,
            "role": role
        })

    async def renvoyer_otp(self, user_id: str, role: str) -> Dict[str, Any]:
        """Renvoie un OTP."""
        return await self._request("POST", "/api/auth/resend-otp", {
            "user_id": user_id,
            "role": role
        })

    # ========================================================================
    # RECHARGE USB
    # ========================================================================

    async def verifier_otp_charge(self, otp: str, port_id: int) -> Dict[str, Any]:
        """Valide un OTP de charge (généré par l'app mobile). Retourne la session."""
        return await self._request("POST", "/api/charge/verify-otp", {
            "otp": otp,
            "port_id": port_id
        })

    async def demarrer_charge_directe(self, user_id: str, port_id: int) -> Dict[str, Any]:
        """Démarre une charge avec déduction immédiate (5 min par défaut)."""
        return await self._request("POST", "/api/charge/direct-start", {
            "user_id": user_id,
            "port_id": port_id
        })

    async def terminer_charge(self, session_code: str, actual_duration_minutes: int) -> Dict[str, Any]:
        """Termine une session de charge et retourne le rapport."""
        return await self._request("POST", "/api/charge/end", {
            "session_code": session_code,
            "actual_duration_minutes": actual_duration_minutes
        })

    # ========================================================================
    # DÉPÔT DE DÉCHETS
    # ========================================================================

    async def enregistrer_depot(self, user_id: str, items: list, bin_id: int) -> Dict[str, Any]:
        """Enregistre un dépôt. Le backend calcule les RecyCoins (JAMAIS côté borne)."""
        return await self._request("POST", "/api/waste/deposit", {
            "user_id": user_id,
            "items": items,
            "bin_id": bin_id
        })

    # ========================================================================
    # TÉLÉMÉTRIE & ÉVÉNEMENTS (fallback si MQTT down)
    # ========================================================================

    async def envoyer_telemetrie(self, payload: Dict[str, Any]) -> Dict[str, Any]:
        return await self._request("POST", "/api/borne/telemetry", payload)

    async def envoyer_evenement(self, payload: Dict[str, Any]) -> Dict[str, Any]:
        return await self._request("POST", "/api/borne/events", payload)

    async def envoyer_logs(self, payload: Dict[str, Any]) -> Dict[str, Any]:
        return await self._request("POST", "/api/borne/logs", payload)


# Instance globale
api_client = APIClient()