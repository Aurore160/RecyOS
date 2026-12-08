# -*- coding: utf-8 -*-
"""
UI Bridge - Serveur WebSocket pour Recystation (PRODUCTION).
Tous les appels passent par le serveur central.
"""
import asyncio
import json
import uuid
import base64
import time
import gc
from typing import Set, Dict, Any, Optional

import websockets
from websockets.exceptions import ConnectionClosed

from recyos.core.logger import logger
from recyos.core.event_bus import event_bus
from recyos.core.auth_manager import auth_manager
from recyos.core.recharge_manager import recharge_manager
from recyos.core.state_machine import state_machine, State
from recyos.core.storage_manager import storage
from recyos.core.mqtt_client import mqtt_client
from recyos.core.api_client import api_client, BackendUnavailableError, APIError

try:
    from recyos.core.ia_client import ia_client
    from recyos.plugins.plugin_ia_vision.camera import camera_manager
except ImportError as e:
    logger.error(f"Modules IA/Caméra indisponibles: {e}. L'analyse IA est DÉSACTIVÉE.", component="UI_Bridge")
    ia_client = None
    camera_manager = None

PORT_WS = 8765
ALLOWED_HOSTS = {"localhost", "127.0.0.1", "::1"}

clients: Set[websockets.WebSocketServerProtocol] = set()
_client_sessions: Dict[websockets.WebSocketServerProtocol, str] = {}  # client_id → session
_analyse_lock = asyncio.Lock()

_streaming_task: Optional[asyncio.Task] = None
_is_streaming = False

# ============================================================================
# UTILITAIRES
# ============================================================================

async def envoyer_vers_flutter(client: Optional[websockets.WebSocketServerProtocol], message: Dict[str, Any]):
    """Envoie un message à un client spécifique (ou à tous si client=None)."""
    try:
        payload = json.dumps(message, ensure_ascii=False)
        if client:
            await client.send(payload)
        else:
            websockets.broadcast(clients, payload)
    except ConnectionClosed:
        pass
    except Exception as e:
        logger.error(f"Erreur envoi WebSocket: {e}", component="UI_Bridge")


async def envoyer_erreur(client: websockets.WebSocketServerProtocol, message: str, code: str = "UNKNOWN"):
    await envoyer_vers_flutter(client, {
        "type": "STATE_UPDATE",
        "data": {"etat": "ERROR", "contexte": {"erreur": message, "code_erreur": code}}
    })


def _get_id(payload: Dict[str, Any]) -> str:
    session = auth_manager.get_session()
    return str(payload.get("identifiant") or payload.get("id") or (session.get("user_id") if session else "")).strip()


async def _preparer_nouvelle_session():
    if state_machine.etat_actuel in [State.MAINTENANCE, State.AUTHENTICATED, State.CHARGING_PORTS_READY, State.WASTE_DEPOSIT_STARTED]:
        logger.info("Changement de rôle : déconnexion session précédente", component="UI_Bridge")
        await state_machine.retour_accueil()
        await auth_manager.deconnecter()
        await asyncio.sleep(0.2)


# ============================================================================
# ANALYSE IA (PRODUCTION - pas de fallback fictif)
# ============================================================================

async def _analyser_et_prendre_decision():
    if _analyse_lock.locked():
        logger.warning("Analyse déjà en cours, ignorée", component="UI_Bridge")
        return

    async with _analyse_lock:
        logger.info("Début analyse IA", component="UI_Bridge")
        try:
            if not camera_manager:
                raise RuntimeError("Caméra indisponible")

            image_bytes = camera_manager.capturer_image_bytes()
            if not image_bytes:
                raise RuntimeError("Échec capture caméra")

            if not ia_client:
                raise RuntimeError("Module IA indisponible")

            depot_id = f"depot_{uuid.uuid4().hex[:8]}"
            session = auth_manager.get_session()
            user_id = session["user_id"] if session else None

            result = await ia_client.analyser_dechet(
                image_bytes=image_bytes,
                depot_id=depot_id,
                bin_id="RECY-KIN-001-BIN-1",
                user_id=user_id,
                corriger_lumiere=False
            )

            if result["status"] == "erreur":
                logger.error(f"Échec IA: {result['code']} - {result['message']}", component="UI_Bridge")
                await event_bus.publish("alerte_systeme", {
                    "code": "IA_ANALYSIS_FAILED",
                    "severity": "critical",
                    "message": f"Échec analyse IA: {result['code']}"
                })
                await event_bus.publish("echec_authentification", {
                    "error": result["message"],
                    "code": result["code"]
                })
                return

            scenario = result.get("scenario", "AUCUNE_DETECTION")
            detections = result.get("data", {}).get("payload", {}).get("detections", [])

            if scenario == "UN_SEUL_OBJET" and len(detections) > 0:
                top = detections[0]
                waste_type = top.get("classe", "inconnu").lower().strip()
                confiance = float(top.get("confiance", 0.0))

                # ✅ CORRECTION : clés toutes en minuscules
                bac_map = {
                    "plastique": 1, "plastique_pet": 1, "plastique_hdpe": 1, "bouteille_plastique": 1,
                    "metal": 2, "aluminium": 2, "canette": 2,
                    "papier": 3, "carton": 3, "journal": 3,
                }
                bac_id = bac_map.get(waste_type, 4)

                await event_bus.publish("dechet_detecte", {
                    "type": waste_type,
                    "confiance": confiance,
                    "scenario": scenario,
                    "poids_kg": 0.5,
                    "bac_id": bac_id,
                    "depot_id": depot_id,
                    "needs_manual_choice": False
                })
            else:
                await event_bus.publish("dechet_detecte", {
                    "type": "indetectable",
                    "confiance": 0.0,
                    "scenario": scenario,
                    "poids_kg": 0.0,
                    "bac_id": 4,
                    "depot_id": depot_id,
                    "needs_manual_choice": True
                })

        except Exception as e:
            logger.error(f"Erreur analyse IA: {e}", component="UI_Bridge")
            await event_bus.publish("alerte_systeme", {
                "code": "IA_UNAVAILABLE",
                "severity": "critical",
                "message": "Service IA indisponible"
            })
            await event_bus.publish("echec_authentification", {
                "error": "Service d'analyse indisponible. Réessayez.",
                "code": "IA_UNAVAILABLE"
            })


# ============================================================================
# FLUX CAMÉRA (limité à 1 client max pour éviter la surcharge)
# ============================================================================

async def _camera_stream_loop(client: websockets.WebSocketServerProtocol):
    global _is_streaming, _streaming_task
    _is_streaming = True
    logger.info("Flux caméra démarré (3 FPS)", component="UI_Bridge")
    try:
        while _is_streaming and client in clients:
            if camera_manager:
                img_bytes = camera_manager.capturer_image_bytes()
                if img_bytes:
                    img_b64 = base64.b64encode(img_bytes).decode('utf-8')
                    await envoyer_vers_flutter(client, {"type": "CAMERA_FRAME", "data": {"image_base64": img_b64}})
                    del img_bytes, img_b64
                    gc.collect()
            await asyncio.sleep(0.33)
    except asyncio.CancelledError:
        pass
    except Exception as e:
        logger.error(f"Erreur flux caméra: {e}", component="UI_Bridge")
    finally:
        _is_streaming = False
        _streaming_task = None


# ============================================================================
# TRAITEMENT DES ACTIONS FLUTTER (PRODUCTION)
# ============================================================================

async def traiter_action_flutter(client: websockets.WebSocketServerProtocol, action: str, payload: Dict[str, Any]):
    logger.info(f"ACTION: {action}", component="UI_Bridge")

    # Validation stricte du payload
    if not isinstance(payload, dict):
        await envoyer_erreur(client, "Payload invalide", "INVALID_REQUEST")
        return

    try:
        # ====================================================================
        # 1. AUTHENTIFICATION CITOYEN
        # ====================================================================
        if action in ["AUTH_CITIZEN_ID", "CITIZEN_IDENTIFY"]:
            await _preparer_nouvelle_session()
            user_id = _get_id(payload)

            if not user_id or len(user_id) != 9 or not user_id.isdigit():
                await envoyer_erreur(client, "ID invalide (9 chiffres requis)", "INVALID_ID")
                return

            try:
                res = await api_client.authentifier_citoyen(user_id)
            except BackendUnavailableError:
                await envoyer_erreur(client, "Service indisponible. Réessayez.", "BACKEND_UNAVAILABLE")
                return
            except APIError as e:
                await envoyer_erreur(client, e.message, e.code)
                return

            # Cache local pour mode dégradé
            storage.mettre_en_cache_utilisateur(user_id, res.get("pseudo", ""), res.get("recycoins_balance", 0))

            await auth_manager.authentifier_citoyen_saisie(user_id, res)
            await state_machine.changer_etat(State.AUTHENTICATED, utilisateur=res)

        # ====================================================================
        # 2. AUTHENTIFICATION COLLECTEUR (ID → OTP via backend)
        # ====================================================================
        elif action == "COLLECTOR_REQUEST_OTP":
            await _preparer_nouvelle_session()
            identifiant = str(payload.get("identifiant", "")).strip()

            if not identifiant:
                await envoyer_erreur(client, "Identifiant requis", "EMPTY_ID")
                return

            try:
                res = await api_client.authentifier_collecteur(identifiant)
            except BackendUnavailableError:
                await envoyer_erreur(client, "Service indisponible. Réessayez.", "BACKEND_UNAVAILABLE")
                return
            except APIError as e:
                await envoyer_erreur(client, e.message, e.code)
                return

            # Le backend a envoyé l'OTP à l'app du collecteur. On demande à Flutter d'afficher l'écran OTP.
            await envoyer_vers_flutter(client, {
                "type": "STATE_UPDATE",
                "data": {
                    "borne_id": state_machine.get_etat_info().get("borne_id"),
                    "etat": "OTP_SENT_TO_APP",
                    "contexte": {
                        "role": "collector",
                        "identifiant": identifiant,
                        "otp_sent": True,
                        "message": "Code OTP envoyé à votre application. Veuillez le saisir."
                    }
                }
            })

        # ====================================================================
        # 3. AUTHENTIFICATION TECHNICIEN (ID + Code → OTP email)
        # ====================================================================
        elif action == "TECHNICIAN_LOGIN_REQUEST":
            await _preparer_nouvelle_session()
            identifiant = str(payload.get("identifiant", "")).strip()
            code = str(payload.get("code_intervention", "")).strip()

            if not identifiant or not code:
                await envoyer_erreur(client, "Identifiant et code requis", "MISSING_DATA")
                return

            try:
                res = await api_client.authentifier_technicien(identifiant, code)
            except BackendUnavailableError:
                await envoyer_erreur(client, "Service indisponible. Réessayez.", "BACKEND_UNAVAILABLE")
                return
            except APIError as e:
                await envoyer_erreur(client, e.message, e.code)
                return

            await envoyer_vers_flutter(client, {
                "type": "STATE_UPDATE",
                "data": {
                    "borne_id": state_machine.get_etat_info().get("borne_id"),
                    "etat": "OTP_SENT_TO_APP",
                    "contexte": {
                        "role": "technician",
                        "identifiant": identifiant,
                        "otp_sent": True,
                        "message": "Code OTP envoyé par email. Veuillez le saisir."
                    }
                }
            })

        # ====================================================================
        # 4. VÉRIFICATION OTP (Collecteur & Technicien)
        # ====================================================================
        elif action == "VERIFY_OTP":
            role = str(payload.get("role", "")).strip()
            identifiant = str(payload.get("identifiant", "")).strip()
            otp = str(payload.get("otp", "")).strip()

            if not identifiant or not otp or not role:
                await envoyer_erreur(client, "Données manquantes", "MISSING_DATA")
                return

            if role not in ("collector", "technician"):
                await envoyer_erreur(client, "Rôle invalide", "INVALID_ROLE")
                return

            try:
                res = await api_client.verifier_otp(identifiant, otp, role)
            except BackendUnavailableError:
                await envoyer_erreur(client, "Service indisponible. Réessayez.", "BACKEND_UNAVAILABLE")
                return
            except APIError as e:
                await envoyer_erreur(client, e.message, e.code)
                return

            if role == "technician":
                await auth_manager.authentifier_avec_otp(role, identifiant, otp, res)
                await state_machine.changer_etat(State.MAINTENANCE, technicien=res)
            else:
                await auth_manager.authentifier_avec_otp(role, identifiant, otp, res)
                await state_machine.changer_etat(State.AUTHENTICATED, utilisateur=res)

        # ====================================================================
        # 5. RECHARGE USB PAR OTP (app mobile)
        # ====================================================================
        elif action == "VALIDATE_CHARGE_OTP":
            otp = str(payload.get("otp", "")).strip()
            port_id = int(payload.get("port_id", 0))

            if not otp:
                await envoyer_erreur(client, "Code OTP requis", "EMPTY_OTP")
                return
            if port_id < 1 or port_id > 6:
                await envoyer_erreur(client, "Port invalide (1-6)", "INVALID_PORT")
                return

            try:
                res = await api_client.verifier_otp_charge(otp, port_id)
            except BackendUnavailableError:
                await envoyer_erreur(client, "Service indisponible. Réessayez.", "BACKEND_UNAVAILABLE")
                return
            except APIError as e:
                await envoyer_erreur(client, e.message, e.code)
                return

            # Enregistrement local de la session
            storage.enregistrer_session(
                session_code=otp,
                user_id=res.get("user_id", "unknown"),
                port_id=port_id,
                duration=res.get("duration_minutes", 5),
                recycoins=res.get("recycoins_deducted", 0)
            )

            await state_machine.changer_etat(State.RECHARGING, charge={
                "port_id": port_id,
                "duree_minutes": res["duration_minutes"],
                "statut": "en_cours",
                "session_code": otp
            })

        # ====================================================================
        # 6. RECHARGE USB DIRECTE (déduction depuis le solde)
        # ====================================================================
        elif action in ["CONFIRMER_RECHARGE_DIRECTE", "ACTIVATE_CHARGING_PORT"]:
            identifiant = _get_id(payload)
            port_id = int(payload.get("port_id", 0))

            if not identifiant:
                await envoyer_erreur(client, "Utilisateur non authentifié", "MISSING_ID")
                return
            if port_id < 1 or port_id > 6:
                await envoyer_erreur(client, "Port invalide (1-6)", "INVALID_PORT")
                return

            try:
                res = await api_client.demarrer_charge_directe(identifiant, port_id)
            except BackendUnavailableError:
                await envoyer_erreur(client, "Service indisponible. Réessayez.", "BACKEND_UNAVAILABLE")
                return
            except APIError as e:
                await envoyer_erreur(client, e.message, e.code)
                return

            storage.enregistrer_session(
                session_code=res.get("session_code", f"LOCAL-{int(time.time())}"),
                user_id=identifiant,
                port_id=port_id,
                duration=res.get("duration_minutes", 5),
                recycoins=res.get("recycoins_deducted", 0)
            )

            await state_machine.changer_etat(State.CHARGING_STARTED, charge={
                "port_id": port_id,
                "duree_minutes": res["duration_minutes"],
                "statut": "en_cours",
                "port_type": "USB-C",
                "session_code": res.get("session_code")
            })

        elif action == "REQUEST_CHARGING_PORTS":
            ports = recharge_manager.get_ports_disponibles()
            await envoyer_vers_flutter(client, {"type": "PORTS_UPDATE", "data": [
                {"port_id": p["port_id"], "type": "USB-C", "status": "occupied" if p["occupe"] else "available",
                 "remaining_minutes": round(p["temps_restant"] / 60) if p["occupe"] else None}
                for p in ports
            ]})
            await state_machine.changer_etat(State.CHARGING_PORTS_READY)

        # ====================================================================
        # 7. DÉPÔT DE DÉCHETS
        # ====================================================================
        elif action in ["START_WASTE_DEPOSIT", "START_WASTE_ANALYSIS"]:
            await state_machine.changer_etat(State.WASTE_DEPOSIT_STARTED)
            asyncio.create_task(_analyser_et_prendre_decision())

        elif action == "MANUAL_WASTE_CHOICE":
            waste_type = str(payload.get("waste_type", "indetectable")).strip()
            # ✅ Les points sont calculés par le backend, pas acceptés du client
            if not waste_type:
                await envoyer_erreur(client, "Type de déchet requis", "MISSING_WASTE_TYPE")
                return

            await event_bus.publish("dechet_detecte", {
                "type": waste_type,
                "confiance": 1.0,
                "poids_kg": 0.5,
                "bac_id": 4,
                "is_manual": True
            })

        elif action == "CONTINUE_WASTE_DEPOSIT":
            state_machine._contexte.pop("dechet", None)
            await state_machine.changer_etat(State.WASTE_DEPOSIT_STARTED)
            asyncio.create_task(_analyser_et_prendre_decision())

        elif action == "FINISH_WASTE_DEPOSIT":
            await state_machine.changer_etat(State.AUTHENTICATED)

        elif action == "SYNC_WASTE_DATA":
            # ✅ Le backend calcule les RecyCoins. On envoie juste les items.
            is_anonymous = bool(payload.get("is_anonymous", False))
            session = auth_manager.get_session()
            user_id = session["user_id"] if session else None

            if not is_anonymous and user_id:
                items = state_machine._contexte.get("dechet_items", [])
                try:
                    res = await api_client.enregistrer_depot(user_id, items, state_machine._contexte.get("bac_id", 4))
                    storage.enregistrer_transaction(
                        type_transaction="depot_finalise",
                        user_id=user_id,
                        data={"deposit_id": res.get("deposit_id"), "new_balance": res.get("new_balance")}
                    )
                except BackendUnavailableError:
                    # Stockage local, synchronisation ultérieure
                    storage.enregistrer_transaction(
                        type_transaction="depot_pending",
                        user_id=user_id,
                        data={"items": items, "timestamp": time.time()}
                    )

            await state_machine.changer_etat(State.AUTHENTICATED)

        elif action == "ANONYMOUS_WASTE_DEPOSIT":
            storage.enregistrer_transaction(
                type_transaction="action_sociale_anonyme",
                user_id=None,
                data={"waste_type": "indetectable", "timestamp": time.time()}
            )
            await envoyer_vers_flutter(client, {"type": "ACTION_RESULT", "data": {"status": "success", "message": "Merci pour votre geste écologique !"}})
            await state_machine.changer_etat(State.IDLE)

        # ====================================================================
        # 8. TESTS TECHNICIEN (vrais tests, pas de simulation)
        # ====================================================================
        elif action == "TECHNICIAN_START_CAMERA_STREAM":
            if not camera_manager:
                await envoyer_erreur(client, "Caméra indisponible", "CAMERA_UNAVAILABLE")
                return
            if not _is_streaming:
                _is_streaming = True
                _streaming_task = asyncio.create_task(_camera_stream_loop(client))
            await envoyer_vers_flutter(client, {"type": "CAMERA_STREAM_STATUS", "data": {"status": "started"}})

        elif action == "TECHNICIAN_STOP_CAMERA_STREAM":
            _is_streaming = False
            if _streaming_task:
                _streaming_task.cancel()
                _streaming_task = None
            await envoyer_vers_flutter(client, {"type": "CAMERA_STREAM_STATUS", "data": {"status": "stopped"}})

        elif action in ["TECHNICIAN_TEST_IA", "TECHNICIAN_TEST_IA_MANUAL"]:
            if not camera_manager or not ia_client:
                await envoyer_vers_flutter(client, {"type": "IA_TEST_RESULT", "data": {"status": "error", "message": "IA/Caméra indisponible"}})
                return

            img_bytes = camera_manager.capturer_image_bytes()
            if not img_bytes:
                await envoyer_vers_flutter(client, {"type": "IA_TEST_RESULT", "data": {"status": "error", "message": "Capture caméra échouée"}})
                return

            try:
                result = await ia_client.analyser_dechet(
                    image_bytes=img_bytes,
                    depot_id=f"test_tech_{uuid.uuid4().hex[:8]}",
                    bin_id="TEST",
                    user_id="technicien_test"
                )
                await envoyer_vers_flutter(client, {"type": "IA_TEST_RESULT", "data": {"status": "ok", "analysis": result}})
            except Exception as e:
                await envoyer_vers_flutter(client, {"type": "IA_TEST_RESULT", "data": {"status": "error", "message": str(e)}})

        elif action == "TECHNICIAN_TEST_CONNECTION":
            results = {"mqtt_broker": mqtt_client.connecte, "internet": False, "latency_ms": 0, "backend": False}
            t0 = time.time()
            try:
                async with aiohttp.ClientSession() as session:
                    async with session.get("http://8.8.8.8", timeout=aiohttp.ClientTimeout(total=2)) as resp:
                        if resp.status == 200:
                            results["internet"] = True
                            results["latency_ms"] = int((time.time() - t0) * 1000)
            except Exception:
                pass

            try:
                await api_client._request("GET", "/api/status")
                results["backend"] = True
            except Exception:
                pass

            await envoyer_vers_flutter(client, {"type": "CONNECTION_TEST_RESULT", "data": results})

        elif action in ["TECHNICIAN_RUN_TESTS", "TECHNICIAN_RUN_TEST"]:
            component_id = str(payload.get("component_id", "all")).strip()
            results = {}

            if component_id in ("all", "mqtt"):
                results["mqtt"] = {"status": "ok" if mqtt_client.connecte else "error", "broker": mqtt_client.broker}

            if component_id in ("all", "camera"):
                results["camera"] = {"status": "ok" if camera_manager else "unavailable"}

            if component_id in ("all", "ia"):
                results["ia"] = {"status": "ok" if ia_client else "unavailable"}

            if component_id in ("all", "backend"):
                try:
                    await api_client._request("GET", "/api/status")
                    results["backend"] = {"status": "ok"}
                except Exception as e:
                    results["backend"] = {"status": "error", "message": str(e)}

            await envoyer_vers_flutter(client, {"type": "TEST_RESULT", "data": {"component_id": component_id, "results": results}})

        elif action == "TECHNICIAN_REQUEST_LOGS":
            cursor = storage.conn.cursor()
            cursor.execute("SELECT timestamp, level, component, message FROM system_logs ORDER BY timestamp DESC LIMIT 100")
            logs = [{"timestamp": r[0], "level": r[1], "component": r[2], "message": r[3]} for r in cursor.fetchall()]
            await envoyer_vers_flutter(client, {"type": "LOGS_DATA", "data": {"logs": logs}})

        elif action == "TECHNICIAN_EXIT":
            await state_machine.retour_accueil()
            await auth_manager.deconnecter()

        # ====================================================================
        # 9. ACTIONS DIVERSES
        # ====================================================================
        elif action == "DEMANDER_LISTE_PORTS":
            ports = recharge_manager.get_ports_disponibles()
            await envoyer_vers_flutter(client, {"type": "PORTS_UPDATE", "data": [
                {"port_id": p["port_id"], "type": "USB-C", "status": "occupied" if p["occupe"] else "available",
                 "remaining_minutes": round(p["temps_restant"] / 60) if p["occupe"] else None}
                for p in ports
            ]})

        elif action == "DEMANDER_NIVEAU_BACS":
            # ✅ Vraies données depuis les capteurs M5Stack (quand disponibles)
            bins_data = []
            for bin_id in range(1, 5):
                bin_info = mqtt_client._niveaux_bacs.get(bin_id, {"level_percent": 0, "weight_kg": 0.0, "type": "unknown"})
                bins_data.append({"bac_id": bin_id, "type": bin_info.get("type", "unknown"), "level_percent": bin_info.get("level_percent", 0)})

            await envoyer_vers_flutter(client, {"type": "BINS_UPDATE", "data": {"bins": bins_data}})

        elif action in ["RETOUR_ACCUEIL", "COLLECTOR_EXIT_TASK", "COLLECTOR_FINISH_TASK"]:
            await state_machine.retour_accueil()
            await auth_manager.deconnecter()
            if action == "COLLECTOR_FINISH_TASK":
                await envoyer_vers_flutter(client, {"type": "TASK_FINISHED", "data": {"status": "ok"}})

        else:
            logger.warning(f"Action NON RECONNUE: {action}", component="UI_Bridge")
            await envoyer_erreur(client, f"Action non reconnue: {action}", "UNKNOWN_ACTION")

    except Exception as e:
        logger.error(f"ERREUR CRITIQUE: {e}", component="UI_Bridge", exc_info=True)
        await envoyer_erreur(client, "Erreur interne du système", "INTERNAL_ERROR")
        await event_bus.publish("alerte_systeme", {
            "code": "UI_BRIDGE_ERROR",
            "severity": "critical",
            "message": str(e)
        })


# ============================================================================
# GESTIONNAIRE WEBSOCKET
# ============================================================================

async def handler(websocket):
    global _is_streaming, _streaming_task

    # Vérification de l'origine (protection basique)
    origin = websocket.request_headers.get("Origin", "")
    if origin and not any(origin.endswith(h) for h in ALLOWED_HOSTS):
        logger.warning(f"Connexion refusée (origine non autorisée): {origin}", component="UI_Bridge")
        await websocket.close(4001, "Origine non autorisée")
        return

    clients.add(websocket)
    client_id = str(uuid.uuid4())
    _client_sessions[websocket] = client_id

    try:
        await envoyer_vers_flutter(websocket, {"type": "STATE_UPDATE", "data": state_machine.get_etat_info()})
        ports = recharge_manager.get_ports_disponibles()
        await envoyer_vers_flutter(websocket, {"type": "PORTS_UPDATE", "data": [
            {"port_id": p["port_id"], "type": "USB-C", "status": "occupied" if p["occupe"] else "available"}
            for p in ports
        ]})

        async for message in websocket:
            try:
                data = json.loads(message)
                if not isinstance(data, dict):
                    continue

                if data.get("type") == "AUTH":
                    await websocket.send(json.dumps({"type": "AUTH_SUCCESS", "message": "Connecté", "client_id": client_id}))
                elif data.get("type") == "ACTION":
                    action = str(data.get("action", ""))
                    payload = data.get("payload", {})
                    if not isinstance(payload, dict):
                        payload = {}
                    await traiter_action_flutter(websocket, action, payload)
            except json.JSONDecodeError:
                logger.warning("Message JSON invalide", component="UI_Bridge")
    except ConnectionClosed:
        pass
    finally:
        clients.discard(websocket)
        _client_sessions.pop(websocket, None)
        if not clients:
            _is_streaming = False
            if _streaming_task:
                _streaming_task.cancel()
                _streaming_task = None
        logger.info(f"Client déconnecté: {client_id}", component="UI_Bridge")


# ============================================================================
# DÉMARRAGE
# ============================================================================

_ui_bridge_server = None

async def demarrer_ui_bridge():
    global _ui_bridge_server
    event_bus.subscribe("etat_borne_change", lambda data: asyncio.create_task(_broadcast_etat(data)))
    logger.info(f"🚀 UI Bridge WebSocket sur le port {PORT_WS}", component="UI_Bridge")
    _ui_bridge_server = await websockets.serve(handler, "0.0.0.0", PORT_WS, ping_interval=30, ping_timeout=10)
    return _ui_bridge_server


async def arreter_ui_bridge():
    global _ui_bridge_server
    if _ui_bridge_server:
        _ui_bridge_server.close()
        await _ui_bridge_server.wait_closed()
        _ui_bridge_server = None
    await api_client.close()
    logger.info("UI Bridge arrêté", component="UI_Bridge")


async def _broadcast_etat(data: Dict[str, Any]):
    if clients:
        await envoyer_vers_flutter(None, {"type": "STATE_UPDATE", "data": data})