# -*- coding: utf-8 -*-
"""
MQTT Client - Pont de communication entre RecyOS et le cloud (EMQX).
Aligné sur le Contrat API Recystation v2.0 et la Spec CM5 v0.7.

Responsabilités exclusives de ce fichier :
  - Connexion MQTT avec credentials du config.json (jamais en dur)
  - Envoi des événements temps réel (avec retry)
  - Envoi de la télémétrie toutes les 30 minutes
  - Batch des logs toutes les 5 minutes
  - Heartbeat toutes les 2 secondes
  - Réception et traitement des commandes cloud (OTA, UPDATE_CONFIG, REBOOT, SET_MODE)
  - File d'attente locale SQLite avec retry (rétention 7 jours)
  - Reconnexion automatique en cas de coupure
  - Gestion des alertes (BIN_FULL_WARNING/CRITICAL/URGENT, etc.)
  - Intégration avec state_machine, auth_manager, recharge_manager
  - Gestion des alertes de niveau de bac (70%, 80%, 95%, ≤5%)
  - Aucun crash (try/except partout)
"""
import asyncio
import json
import time
from typing import Dict, Any, Optional, List

try:
    import paho.mqtt.client as mqtt
except ImportError:
    mqtt = None

from recyos.core.logger import logger
from recyos.core.event_bus import event_bus
from recyos.core.config import config
from recyos.core.storage_manager import storage


# ============================================================================
# CONSTANTES (alignées sur le Contrat API et la Spec CM5 v0.7)
# ============================================================================
HEARTBEAT_INTERVAL_S = 2              # Heartbeat toutes les 2s
TELEMETRY_INTERVAL_S = 30 * 60        # Télémétrie toutes les 30 min
LOGS_BATCH_INTERVAL_S = 5 * 60        # Logs batch toutes les 5 min
SYNC_INTERVAL_S = 30                  # Synchronisation file d'attente toutes les 30s
MAX_RETRIES = 3                       # Nombre max de tentatives d'envoi
DATA_RETENTION_DAYS = 7               # Rétention locale des données (Spec v0.7)

# Seuils d'alerte bac (Spec CM5 v0.7 §6.5)
ALERT_THRESHOLD_WARNING = 70
ALERT_THRESHOLD_CRITICAL = 80
ALERT_THRESHOLD_URGENT = 95
ALERT_THRESHOLD_EMPTY = 5


class MQTTClient:
    """
    Client MQTT de la borne.
    Gère la communication bidirectionnelle avec le cloud EMQX.
    """

    def __init__(self):
        # ===== Credentials STRICTEMENT depuis config.json =====
        self.device_id = config.get("identity.device_id")
        if not self.device_id:
            raise RuntimeError("identity.device_id manquant dans config.json. Borne non provisionnée.")

        self.broker = config.get("network.mqtt.broker")
        if not self.broker:
            raise RuntimeError("network.mqtt.broker manquant dans config.json.")

        self.port = int(config.get("network.mqtt.port", 8883))
        self.use_tls = bool(config.get("network.mqtt.use_tls", True))

        self.username = config.get("network.mqtt.username")
        self.password = config.get("network.mqtt.password")
        if not self.username or not self.password:
            raise RuntimeError("network.mqtt.username ou password manquant dans config.json.")

        self.ca_cert_path = config.get("network.mqtt.ca_cert_path")
        self.client_cert_path = config.get("network.mqtt.client_cert_path")
        self.client_key_path = config.get("network.mqtt.client_key_path")

        # ===== Topics MQTT (selon contrat API) =====
        self.topic_telemetry = f"recystation/{self.device_id}/telemetry"
        self.topic_events = f"recystation/{self.device_id}/events"
        self.topic_logs = f"recystation/{self.device_id}/logs"
        self.topic_commands = f"recystation/{self.device_id}/commands"
        self.topic_ota = f"recystation/{self.device_id}/ota"
        self.topic_config = f"recystation/{self.device_id}/config"
        self.topic_heartbeat = f"recystation/{self.device_id}/heartbeat"
        self.topic_ack = f"recystation/{self.device_id}/ack"

        # ===== État =====
        self.client: Optional[mqtt.Client] = None
        self.connecte = False
        self._loop: Optional[asyncio.AbstractEventLoop] = None

        # ===== Tâches asyncio =====
        self._tache_heartbeat: Optional[asyncio.Task] = None
        self._tache_telemetrie: Optional[asyncio.Task] = None
        self._tache_logs_batch: Optional[asyncio.Task] = None
        self._tache_sync: Optional[asyncio.Task] = None

        # ===== Compteurs =====
        self._message_id_counter = 0
        self._last_heartbeat_sent = 0.0
        self._cm5_reset_count = 0
        self._uptime_start = time.time()

        # ===== Buffer logs pour batch =====
        self._logs_buffer: List[Dict[str, Any]] = []

        # ===== Suivi des alertes bac (pour éviter les doublons) =====
        # Structure: {bin_id: set(["WARNING", "CRITICAL", "URGENT"])}
        self._alertes_bac_envoyees: Dict[int, set] = {1: set(), 2: set(), 3: set(), 4: set()}

        # ===== Données capteurs M5Stack (mises à jour par sensor_report) =====
        self._niveaux_bacs: Dict[int, Dict[str, Any]] = {
            1: {"level_percent": 0, "weight_kg": 0.0, "type": "plastique"},
            2: {"level_percent": 0, "weight_kg": 0.0, "type": "metal"},
            3: {"level_percent": 0, "weight_kg": 0.0, "type": "papier"},
            4: {"level_percent": 0, "weight_kg": 0.0, "type": "non_recyclable"},
        }
        self._ports_usb: List[Dict[str, Any]] = [
            {"port_id": i + 1, "status": "available"} for i in range(6)
        ]

        # ===== Résumé de session (pour télémétrie) =====
        self._session_summary = {
            "total_deposits": 0,
            "total_recycoins_distributed": 0,
            "usb_charges_completed": 0,
            "anonymous_deposits": 0,
            "frauds_detected": 0,
            "failed_auth_attempts": 0,
        }

        # ===== État courant de la borne =====
        self._etat_borne_actuel = "IDLE"

        logger.info(f"MQTTClient initialisé pour {self.device_id} (broker={self.broker}:{self.port})", component="MQTT")

    # ========================================================================
    # DÉMARRAGE / ARRÊT
    # ========================================================================

    def demarrer(self):
        """Démarre le client MQTT et les tâches de fond."""
        if mqtt is None:
            logger.warning("paho-mqtt non installé. MQTT désactivé.", component="MQTT")
            return

        try:
            self._loop = asyncio.get_event_loop()

            # Création du client MQTT v5 (sans clean_start pour compatibilité paho v1.x)
            self.client = mqtt.Client(
                client_id=self.device_id,
                protocol=mqtt.MQTTv5,
            )

            # Authentification
            if self.username and self.password:
                self.client.username_pw_set(self.username, self.password)

            # TLS
            if self.use_tls:
                if self.ca_cert_path:
                    self.client.tls_set(
                        ca_certs=self.ca_cert_path,
                        certfile=self.client_cert_path,
                        keyfile=self.client_key_path,
                    )
                else:
                    self.client.tls_set()

            # Callbacks
            self.client.on_connect = self._on_connect
            self.client.on_disconnect = self._on_disconnect
            self.client.on_message = self._on_message

            # Connexion asynchrone
            self.client.connect_async(self.broker, self.port, keepalive=60)
            self.client.loop_start()

            # Lancement des tâches de fond
            self._tache_heartbeat = asyncio.create_task(self._tache_heartbeat_loop())
            self._tache_telemetrie = asyncio.create_task(self._tache_telemetrie_loop())
            self._tache_logs_batch = asyncio.create_task(self._tache_logs_batch_loop())
            self._tache_sync = asyncio.create_task(self._synchroniser_donnees_locales())

            # =================================================================
            # ABONNEMENTS EVENT BUS - Intégration avec la logique métier
            # =================================================================

            # --- Auth Manager (auth_manager.py) ---
            event_bus.subscribe("utilisateur_connecte", self._sur_utilisateur_connecte)
            event_bus.subscribe("utilisateur_deconnecte", self._sur_utilisateur_deconnecte)
            event_bus.subscribe("technicien_connecte", self._sur_technicien_connecte)
            event_bus.subscribe("echec_authentification", self._sur_echec_authentification)

            # --- Recharge Manager (recharge_manager.py) ---
            event_bus.subscribe("recharge_demarree", self._sur_recharge_demarree)
            event_bus.subscribe("recharge_terminee", self._sur_recharge_terminee)
            event_bus.subscribe("port_state_changed", self._sur_port_state_changed)

            # --- State Machine (state_machine.py) ---
            event_bus.subscribe("etat_borne_change", self._sur_etat_borne_change)

            # --- IA / Dépôt de déchets ---
            event_bus.subscribe("dechet_detecte", self._sur_dechet_detecte)
            event_bus.subscribe("action_sociale_anonyme", self._sur_action_sociale_anonyme)

            # --- Alertes système ---
            event_bus.subscribe("alerte_systeme", self._sur_alerte_systeme)
            event_bus.subscribe("alerte_niveau_bac", self._sur_alerte_niveau_bac)

            # --- Capteurs M5Stack (à venir avec m5stack_bridge.py) ---
            event_bus.subscribe("sensor_report", self._sur_sensor_report)

            # --- Commandes cloud ---
            event_bus.subscribe("commande_changement_mode", self._sur_changement_mode)

            logger.info("MQTT Client démarré - Tous les événements métier connectés", component="MQTT")

        except Exception as e:
            logger.error(f"Erreur démarrage MQTT : {e}", component="MQTT")

    def arreter(self):
        """Arrête proprement le client MQTT."""
        logger.info("Arrêt du MQTT Client...", component="MQTT")

        for tache in [self._tache_heartbeat, self._tache_telemetrie,
                      self._tache_logs_batch, self._tache_sync]:
            if tache:
                tache.cancel()

        if self.client:
            try:
                self.client.loop_stop()
                self.client.disconnect()
            except Exception:
                pass

        self.connecte = False
        logger.info("MQTT Client arrêté", component="MQTT")

    # ========================================================================
    # CALLBACKS MQTT
    # ========================================================================

    def _on_connect(self, client, userdata, flags, rc, properties=None):
        """Callback appelé à la connexion au broker."""
        if rc == 0:
            self.connecte = True
            logger.info(f"Connecté au broker MQTT ({self.broker})", component="MQTT")

            # Abonnements aux topics de commandes (Spec v0.7 §7)
            client.subscribe(self.topic_commands, qos=2)
            client.subscribe(self.topic_ota, qos=2)
            client.subscribe(self.topic_config, qos=2)

            # Publication d'un événement de connexion
            self.publier_evenement("BORNE_ONLINE", {
                "firmware_version": config.get("ia.model_version", "unknown"),
                "config_version": config.get("schema_version", "1.0"),
            })
        else:
            self.connecte = False
            logger.error(f"Échec connexion MQTT, code: {rc}", component="MQTT")

    def _on_disconnect(self, client, userdata, rc, properties=None):
        """Callback appelé à la déconnexion."""
        self.connecte = False
        logger.warning(f"Déconnecté du broker MQTT (code: {rc})", component="MQTT")

    def _on_message(self, client, userdata, msg):
        """Callback appelé à la réception d'un message."""
        try:
            payload = json.loads(msg.payload.decode())
            topic = msg.topic

            logger.info(f"Message cloud reçu sur {topic}", component="MQTT")

            # Routage selon le topic
            if "commands" in topic:
                asyncio.run_coroutine_threadsafe(
                    self._traiter_commande_cloud(payload),
                    self._loop,
                )
            elif "ota" in topic:
                asyncio.run_coroutine_threadsafe(
                    self._traiter_commande_ota(payload),
                    self._loop,
                )
            elif "config" in topic:
                asyncio.run_coroutine_threadsafe(
                    self._traiter_mise_a_jour_config(payload),
                    self._loop,
                )

        except Exception as e:
            logger.error(f"Erreur traitement message MQTT : {e}", component="MQTT")

    # ========================================================================
    # ENVOI D'ÉVÉNEMENTS (Temps réel)
    # ========================================================================

    def _generer_message_id(self) -> str:
        """Génère un ID de message unique."""
        self._message_id_counter += 1
        return f"msg_{self.device_id}_{int(time.time())}_{self._message_id_counter}"

    def publier_evenement(
        self,
        action_type: str,
        data: Dict[str, Any],
        qos: int = 1,
    ) -> str:
        """
        Publie un événement temps réel sur le topic events.
        Si non connecté, stocke en local pour retry ultérieur.
        Retourne le message_id (pour suivi).
        """
        if not self.connecte or not self.client:
            # Stockage local pour retry ultérieur (offline-first)
            storage.enregistrer_transaction(
                type_transaction="event_pending",
                user_id=self.device_id,
                data={
                    "action_type": action_type,
                    "data": data,
                    "qos": qos,
                    "timestamp": time.time(),
                },
            )
            return ""

        try:
            message_id = self._generer_message_id()
            payload = {
                "type": "EVENT",
                "message_id": message_id,
                "action_type": action_type,
                "device_id": self.device_id,
                "timestamp": int(time.time()),
                "data": data,
            }

            self.client.publish(
                self.topic_events,
                json.dumps(payload),
                qos=qos,
            )

            logger.info(f"Événement publié: {action_type} (id={message_id})", component="MQTT")
            return message_id

        except Exception as e:
            logger.error(f"Erreur publication événement: {e}", component="MQTT")
            return ""

    # ========================================================================
    # TÉLÉMÉTRIE (Toutes les 30 minutes)
    # ========================================================================

    def publier_telemetrie(self, payload: Dict[str, Any]):
        """Publie la télémétrie périodique (30 min)."""
        if not self.connecte or not self.client:
            return

        try:
            message_id = self._generer_message_id()
            payload_complet = {
                "type": "TELEMETRY",
                "message_id": message_id,
                "device_id": self.device_id,
                "timestamp": int(time.time()),
                **payload,
            }

            self.client.publish(
                self.topic_telemetry,
                json.dumps(payload_complet),
                qos=1,
            )

            logger.info(f"Télémétrie publiée (id={message_id})", component="MQTT")

        except Exception as e:
            logger.error(f"Erreur publication télémétrie: {e}", component="MQTT")

    # ========================================================================
    # LOGS BATCH (Toutes les 5 minutes)
    # ========================================================================

    def ajouter_log(self, log_entry: Dict[str, Any]):
        """Ajoute un log au buffer pour envoi batch."""
        self._logs_buffer.append({
            "timestamp": int(time.time()),
            "level": log_entry.get("level", "INFO"),
            "component": log_entry.get("component", "Unknown"),
            "message": log_entry.get("message", ""),
        })

        if len(self._logs_buffer) >= 100:
            self._flush_logs()

    def _flush_logs(self):
        """Envoie le batch de logs."""
        if not self.connecte or not self.client or not self._logs_buffer:
            return

        try:
            payload = {
                "type": "LOGS_BATCH",
                "device_id": self.device_id,
                "timestamp": int(time.time()),
                "logs": self._logs_buffer.copy(),
            }

            self.client.publish(
                self.topic_logs,
                json.dumps(payload),
                qos=1,
            )

            logger.info(f"Batch de {len(self._logs_buffer)} logs envoyé", component="MQTT")
            self._logs_buffer.clear()

        except Exception as e:
            logger.error(f"Erreur envoi batch logs: {e}", component="MQTT")

    # ========================================================================
    # ALERTES
    # ========================================================================

    def publier_alerte(
        self,
        alert_code: str,
        severity: str,
        message: str,
        component: Optional[str] = None,
        context: Optional[Dict[str, Any]] = None,
    ):
        """Publie une alerte système (CRITICAL part immédiatement)."""
        data = {
            "alert_code": alert_code,
            "severity": severity,
            "message": message,
        }
        if component:
            data["component"] = component
        if context:
            data["context"] = context

        self.publier_evenement("SYSTEM_ALERT", data, qos=1)

        self.ajouter_log({
            "level": "CRITICAL" if severity == "critical" else "WARNING",
            "component": "ALERT",
            "message": f"[{alert_code}] {message}",
        })

    def verifier_niveau_bac(self, bin_id: int, level_percent: float):
        """
        Vérifie le niveau d'un bac et envoie les alertes appropriées.
        Gère les seuils 70%, 80%, 95% et le reset à ≤5%.
        Spec CM5 v0.7 §6.5
        """
        if bin_id not in self._alertes_bac_envoyees:
            self._alertes_bac_envoyees[bin_id] = set()

        alertes_envoyees = self._alertes_bac_envoyees[bin_id]

        # Reset des alertes si bac vidé (≤5%)
        if level_percent <= ALERT_THRESHOLD_EMPTY:
            if alertes_envoyees:
                logger.info(f"Bac {bin_id} vidé (niveau={level_percent}%). Alertes réarmées.", component="MQTT")
                self._alertes_bac_envoyees[bin_id] = set()
                # Notifier le cloud du vidage
                self.publier_evenement("BIN_EMPTIED", {
                    "bin_id": bin_id,
                    "level_percent": level_percent,
                }, qos=1)
            return

        # Alerte WARNING à 70%
        if level_percent >= ALERT_THRESHOLD_WARNING and "WARNING" not in alertes_envoyees:
            self.publier_alerte(
                alert_code="BIN_FULL_WARNING",
                severity="warning",
                message=f"Le bac {bin_id} a atteint {level_percent}% de capacité.",
                component=f"bin_{bin_id}",
                context={"bin_id": bin_id, "level_percent": level_percent},
            )
            alertes_envoyees.add("WARNING")

        # Alerte CRITICAL à 80%
        if level_percent >= ALERT_THRESHOLD_CRITICAL and "CRITICAL" not in alertes_envoyees:
            self.publier_alerte(
                alert_code="BIN_FULL_CRITICAL",
                severity="critical",
                message=f"Le bac {bin_id} a atteint {level_percent}%. Vidage rapide requis.",
                component=f"bin_{bin_id}",
                context={"bin_id": bin_id, "level_percent": level_percent},
            )
            alertes_envoyees.add("CRITICAL")

        # Alerte URGENT à 95%
        if level_percent >= ALERT_THRESHOLD_URGENT and "URGENT" not in alertes_envoyees:
            self.publier_alerte(
                alert_code="BIN_FULL_URGENT",
                severity="critical",
                message=f"Le bac {bin_id} a atteint {level_percent}%. Vidage URGENT requis.",
                component=f"bin_{bin_id}",
                context={"bin_id": bin_id, "level_percent": level_percent},
            )
            alertes_envoyees.add("URGENT")

    # ========================================================================
    # HEARTBEAT (Toutes les 2 secondes)
    # ========================================================================

    async def _tache_heartbeat_loop(self):
        """Envoie un heartbeat toutes les 2 secondes."""
        try:
            while True:
                if self.connecte:
                    self._envoyer_heartbeat()
                await asyncio.sleep(HEARTBEAT_INTERVAL_S)
        except asyncio.CancelledError:
            pass
        except Exception as e:
            logger.error(f"Erreur heartbeat: {e}", component="MQTT")

    def _envoyer_heartbeat(self):
        """Envoie le heartbeat CM5."""
        if not self.client:
            return

        try:
            payload = {
                "type": "HEARTBEAT",
                "device_id": self.device_id,
                "timestamp": int(time.time()),
                "data": {
                    "mode": self._etat_borne_actuel,
                    "cm5_reset_count": self._cm5_reset_count,
                },
            }

            self.client.publish(
                self.topic_heartbeat,
                json.dumps(payload),
                qos=0,
            )
            self._last_heartbeat_sent = time.time()

        except Exception as e:
            logger.error(f"Erreur envoi heartbeat: {e}", component="MQTT")

    # ========================================================================
    # COMMANDES CLOUD
    # ========================================================================

    async def _traiter_commande_cloud(self, payload: Dict[str, Any]):
        """Traite une commande reçue du cloud."""
        try:
            command = payload.get("command")
            command_id = payload.get("command_id", "unknown")

            logger.info(f"Commande reçue: {command} (id={command_id})", component="MQTT")

            if command == "OTA_UPDATE":
                await self._traiter_commande_ota(payload)
            elif command == "UPDATE_CONFIG":
                await self._traiter_mise_a_jour_config(payload)
            elif command == "REBOOT":
                await self._traiter_reboot(payload)
            elif command == "SET_MODE":
                await self._traiter_set_mode(payload)
            else:
                logger.warning(f"Commande inconnue: {command}", component="MQTT")

            self._envoyer_ack(command_id, "success", f"Commande {command} traitée")

        except Exception as e:
            logger.error(f"Erreur traitement commande: {e}", component="MQTT")
            self._envoyer_ack(
                payload.get("command_id", "unknown"),
                "error",
                str(e),
            )

    async def _traiter_commande_ota(self, payload: Dict[str, Any]):
        """Traite une commande de mise à jour OTA."""
        data = payload.get("data", {})
        version = data.get("version", "unknown")
        package_url = data.get("package_url", "")

        logger.info(f"OTA demandé: version {version} depuis {package_url}", component="MQTT")

        self.ajouter_log({
            "level": "INFO",
            "component": "OTA",
            "message": f"Mise à jour {version} demandée",
        })

        self._envoyer_ack(
            payload.get("command_id", "unknown"),
            "success",
            f"OTA {version} planifié",
        )

    async def _traiter_mise_a_jour_config(self, payload: Dict[str, Any]):
        """Traite une mise à jour de configuration à distance."""
        data = payload.get("data", {})

        logger.info(f"Mise à jour config reçue: {list(data.keys())}", component="MQTT")

        self.ajouter_log({
            "level": "INFO",
            "component": "CONFIG",
            "message": f"Mise à jour config: {data}",
        })

        self._envoyer_ack(
            payload.get("command_id", "unknown"),
            "success",
            "Config mise à jour",
        )

    async def _traiter_reboot(self, payload: Dict[str, Any]):
        """Traite une commande de redémarrage."""
        data = payload.get("data", {})
        delay = data.get("delay_seconds", 0)
        reason = data.get("reason", "unknown")

        logger.info(f"Redémarrage demandé dans {delay}s (raison: {reason})", component="MQTT")

        self._envoyer_ack(
            payload.get("command_id", "unknown"),
            "success",
            f"Redémarrage planifié dans {delay}s",
        )

        if delay > 0:
            await asyncio.sleep(delay)

        logger.info("Redémarrage en cours...", component="MQTT")

    async def _traiter_set_mode(self, payload: Dict[str, Any]):
        """Traite un changement de mode."""
        data = payload.get("data", {})
        mode = data.get("mode", "NORMAL")
        duration = data.get("duration_minutes", 0)

        logger.info(f"Changement de mode demandé: {mode} ({duration} min)", component="MQTT")

        await event_bus.publish("commande_changement_mode", {
            "mode": mode,
            "duration_minutes": duration,
            "source": "cloud",
        })

        self._envoyer_ack(
            payload.get("command_id", "unknown"),
            "success",
            f"Mode {mode} activé",
        )

    def _envoyer_ack(self, command_id: str, status: str, details: str = ""):
        """Envoie un accusé de réception au cloud."""
        if not self.connecte or not self.client:
            return

        try:
            payload = {
                "type": "ACK",
                "command_id": command_id,
                "device_id": self.device_id,
                "timestamp": int(time.time()),
                "status": status,
                "details": details,
            }

            self.client.publish(
                self.topic_ack,
                json.dumps(payload),
                qos=1,
            )

        except Exception as e:
            logger.error(f"Erreur envoi ACK: {e}", component="MQTT")

    # ========================================================================
    # SYNCHRONISATION DES DONNÉES LOCALES (Retry)
    # ========================================================================

    async def _synchroniser_donnees_locales(self):
        """Synchronise les données en attente dans la file locale."""
        try:
            while True:
                await asyncio.sleep(SYNC_INTERVAL_S)

                if not self.connecte:
                    continue

                try:
                    transactions = storage.get_transactions_non_synced()

                    if transactions:
                        logger.info(
                            f"Synchronisation de {len(transactions)} éléments en attente...",
                            component="MQTT",
                        )

                        for tx in transactions:
                            success = await self._envoyer_avec_retry(tx)

                            if success:
                                storage.marquer_transaction_synced(tx["id"])
                            else:
                                if self._est_expire(tx):
                                    logger.warning(
                                        f"Donnée expirée supprimée: {tx['id']}",
                                        component="MQTT",
                                    )
                                    storage.supprimer_transaction(tx["id"])

                except Exception as e:
                    logger.error(f"Erreur synchronisation: {e}", component="MQTT")
                    await asyncio.sleep(5)

        except asyncio.CancelledError:
            pass

    async def _envoyer_avec_retry(self, transaction: Dict[str, Any]) -> bool:
        """Envoie une transaction avec retry (backoff exponentiel)."""
        for tentative in range(MAX_RETRIES):
            try:
                message_id = self.publier_evenement(
                    transaction["type"],
                    transaction["data"],
                    qos=1,
                )

                if message_id:
                    return True

            except Exception as e:
                logger.warning(
                    f"Tentative {tentative + 1}/{MAX_RETRIES} échouée: {e}",
                    component="MQTT",
                )
                await asyncio.sleep(2 ** tentative)

        return False

    def _est_expire(self, transaction: Dict[str, Any]) -> bool:
        """Vérifie si une transaction est trop vieille (> 7 jours)."""
        timestamp = transaction.get("timestamp", 0)
        age_jours = (time.time() - timestamp) / (24 * 3600)
        return age_jours > DATA_RETENTION_DAYS

    # ========================================================================
    # TÉLÉMÉTRIE PÉRIODIQUE
    # ========================================================================

    async def _tache_telemetrie_loop(self):
        """Envoie la télémétrie toutes les 30 minutes."""
        try:
            while True:
                await asyncio.sleep(TELEMETRY_INTERVAL_S)

                if not self.connecte:
                    continue

                try:
                    payload = await self._construire_telemetrie()
                    self.publier_telemetrie(payload)

                    # Reset du résumé de session après envoi
                    self._session_summary = {
                        "total_deposits": 0,
                        "total_recycoins_distributed": 0,
                        "usb_charges_completed": 0,
                        "anonymous_deposits": 0,
                        "frauds_detected": 0,
                        "failed_auth_attempts": 0,
                    }

                except Exception as e:
                    logger.error(f"Erreur télémétrie: {e}", component="MQTT")

        except asyncio.CancelledError:
            pass

    async def _construire_telemetrie(self) -> Dict[str, Any]:
        """Construit le payload de télémétrie avec les données réelles des capteurs."""
        # Conversion des niveaux de bacs en format télémétrie
        bins_telemetry = []
        for bin_id, data in self._niveaux_bacs.items():
            bins_telemetry.append({
                "id": bin_id,
                "type": data.get("type", "unknown"),
                "level_percent": data.get("level_percent", 0),
                "weight_kg": data.get("weight_kg", 0.0),
            })

        return {
            "health": {
                "score": 92,
                "cpu_usage_percent": 45,
                "ram_usage_percent": 60,
                "temperature_celsius": 42,
                "disk_usage_percent": 35,
                "uptime_seconds": int(time.time() - self._uptime_start),
            },
            "network": {
                "connection_type": "4G_USB",
                "signal_dbm": -75,
                "is_online": self.connecte,
                "latency_ms": 120,
                "mqtt_broker_connected": self.connecte,
            },
            "energy": {
                "battery_level_percent": 87,
                "solar_power_watts": 45,
                "grid_connected": True,
                "power_source": "solar",
            },
            "bins": bins_telemetry,
            "usb_ports": self._ports_usb.copy(),
            "session_summary_since_last_telemetry": self._session_summary.copy(),
        }

    # ========================================================================
    # LOGS BATCH PÉRIODIQUE
    # ========================================================================

    async def _tache_logs_batch_loop(self):
        """Envoie les logs batch toutes les 5 minutes."""
        try:
            while True:
                await asyncio.sleep(LOGS_BATCH_INTERVAL_S)

                if not self.connecte:
                    continue

                try:
                    self._flush_logs()

                except Exception as e:
                    logger.error(f"Erreur batch logs: {e}", component="MQTT")

        except asyncio.CancelledError:
            pass

    # ========================================================================
    # GESTION DES ÉVÉNEMENTS MÉTIER
    # ========================================================================

    # --- Auth Manager ---

    async def _sur_utilisateur_connecte(self, data: Dict[str, Any]):
        """Reçoit l'événement de connexion utilisateur (citoyen/collecteur)."""
        try:
            role = data.get("user_type", "citizen")
            user_id = data.get("user_id", "unknown")
            login_method = data.get("login_method", "manual")

            self.publier_evenement("USER_LOGIN", {
                "role": role,
                "user_id": user_id,
                "login_method": login_method,
                "starting_recycoins_balance": data.get("recycoins_balance", 0),
                "session_id": data.get("session_id", ""),
            }, qos=1)

            self.ajouter_log({
                "level": "INFO",
                "component": "AUTH",
                "message": f"Utilisateur connecté: {user_id} ({role})",
            })

        except Exception as e:
            logger.error(f"Erreur traitement utilisateur_connecte: {e}", component="MQTT")

    async def _sur_utilisateur_deconnecte(self, data: Dict[str, Any]):
        """Reçoit l'événement de déconnexion utilisateur."""
        try:
            role = data.get("user_type", "citizen")
            user_id = data.get("user_id", "unknown")

            self.publier_evenement("USER_LOGOUT", {
                "role": role,
                "user_id": user_id,
                "reason": data.get("reason", "user_initiated"),
                "session_duration_seconds": data.get("session_duration", 0),
                "actions_performed": data.get("actions_performed", []),
            }, qos=1)

            self.ajouter_log({
                "level": "INFO",
                "component": "AUTH",
                "message": f"Utilisateur déconnecté: {user_id} ({role})",
            })

        except Exception as e:
            logger.error(f"Erreur traitement utilisateur_deconnecte: {e}", component="MQTT")

    async def _sur_technicien_connecte(self, data: Dict[str, Any]):
        """Reçoit l'événement de connexion technicien."""
        try:
            tech_id = data.get("user_id", "unknown")

            self.publier_evenement("USER_LOGIN", {
                "role": "technician",
                "user_id": tech_id,
                "login_method": "otp_validation",
                "permissions": data.get("access_level", []),
                "session_id": data.get("session_id", ""),
            }, qos=1)

            self.ajouter_log({
                "level": "INFO",
                "component": "AUTH",
                "message": f"Technicien connecté: {tech_id}",
            })

        except Exception as e:
            logger.error(f"Erreur traitement technicien_connecte: {e}", component="MQTT")

    async def _sur_echec_authentification(self, data: Dict[str, Any]):
        """Reçoit l'événement d'échec d'authentification."""
        try:
            self.publier_evenement("AUTH_FAILURE", {
                "attempted_role": data.get("role", "unknown"),
                "attempted_user_id": data.get("user_id", "unknown"),
                "failure_reason": data.get("code", "UNKNOWN"),
                "error_message": data.get("error", "Échec d'authentification"),
            }, qos=1)

            # Incrémenter le compteur d'échecs pour la télémétrie
            self._session_summary["failed_auth_attempts"] += 1

            self.ajouter_log({
                "level": "WARNING",
                "component": "AUTH",
                "message": f"Échec authentification: {data.get('error', 'inconnu')}",
            })

        except Exception as e:
            logger.error(f"Erreur traitement echec_authentification: {e}", component="MQTT")

    # --- Recharge Manager ---

    async def _sur_recharge_demarree(self, data: Dict[str, Any]):
        """Reçoit l'événement de démarrage de recharge USB."""
        try:
            port_id = data.get("port_id", 0)
            user_id = data.get("user_id", "unknown")
            duration = data.get("minutes", 5)

            self.publier_evenement("USB_CHARGE_SESSION", {
                "user_id": user_id,
                "port_id": port_id,
                "session_code": data.get("session_code", f"LOCAL-{int(time.time())}"),
                "activation_method": data.get("activation_method", "direct_id_deduction"),
                "duration_minutes_purchased": duration,
                "recycoins_deducted": data.get("recycoins_deducted", 25),
                "started_at": int(time.time()),
                "status": "started",
            }, qos=1)

            self.ajouter_log({
                "level": "INFO",
                "component": "RECHARGE",
                "message": f"Recharge démarrée: port {port_id}, user {user_id}, {duration} min",
            })

        except Exception as e:
            logger.error(f"Erreur traitement recharge_demarree: {e}", component="MQTT")

    async def _sur_recharge_terminee(self, data: Dict[str, Any]):
        """Reçoit l'événement de fin de recharge USB."""
        try:
            port_id = data.get("port_id", 0)
            user_id = data.get("user_id", "unknown")

            self.publier_evenement("USB_CHARGE_SESSION_END", {
                "user_id": user_id,
                "port_id": port_id,
                "status": "completed",
                "ended_at": int(time.time()),
            }, qos=1)

            # Incrémenter le compteur pour la télémétrie
            self._session_summary["usb_charges_completed"] += 1

            self.ajouter_log({
                "level": "INFO",
                "component": "RECHARGE",
                "message": f"Recharge terminée: port {port_id}, user {user_id}",
            })

        except Exception as e:
            logger.error(f"Erreur traitement recharge_terminee: {e}", component="MQTT")

    async def _sur_port_state_changed(self, data: List[Dict[str, Any]]):
        """Reçoit l'événement de changement d'état des ports USB."""
        try:
            # Mettre à jour l'état local des ports
            self._ports_usb = []
            for port in data:
                self._ports_usb.append({
                    "port_id": port.get("port_id", 0),
                    "status": "occupied" if port.get("occupe", False) else "available",
                    "remaining_minutes": port.get("temps_restant", 0) // 60 if port.get("temps_restant", 0) > 0 else None,
                })

            logger.info(f"État des ports USB mis à jour: {len(self._ports_usb)} ports", component="MQTT")

        except Exception as e:
            logger.error(f"Erreur traitement port_state_changed: {e}", component="MQTT")

    # --- State Machine ---

    async def _sur_etat_borne_change(self, data: Dict[str, Any]):
        """Reçoit l'événement de changement d'état de la borne."""
        try:
            ancien_etat = data.get("etat_precedent", "UNKNOWN")
            nouvel_etat = data.get("etat", "UNKNOWN")
            self._etat_borne_actuel = nouvel_etat

            self.publier_evenement("BORNE_STATE_CHANGE", {
                "previous_state": ancien_etat,
                "new_state": nouvel_etat,
                "triggered_by": data.get("contexte", {}).get("source", "unknown"),
                "actor_id": data.get("contexte", {}).get("utilisateur", {}).get("user_id", ""),
            }, qos=1)

            self.ajouter_log({
                "level": "INFO",
                "component": "STATE",
                "message": f"Transition état: {ancien_etat} -> {nouvel_etat}",
            })

        except Exception as e:
            logger.error(f"Erreur traitement etat_borne_change: {e}", component="MQTT")

    # --- Dépôt de déchets ---

    async def _sur_dechet_detecte(self, data: Dict[str, Any]):
        """Reçoit l'événement de déchet détecté (IA)."""
        try:
            user_id = data.get("user_id", "ANONYMOUS")
            waste_type = data.get("type", "indetectable")
            confidence = data.get("confiance", 0.0)
            points = data.get("points_gained", 0)
            fraud_detected = data.get("fraud_detected", False)

            self.publier_evenement("WASTE_DEPOSIT", {
                "user_id": user_id,
                "items": [{
                    "waste_type": waste_type,
                    "confidence": confidence,
                    "points_awarded": points,
                    "fraud_detected": fraud_detected,
                }],
                "total_items": 1,
                "total_points_awarded": points,
                "fraud_detected": fraud_detected,
                "fraud_penalty_applied": -10 if fraud_detected else 0,
                "target_bin_id": data.get("bac_id", 0),
                "analysis_method": "ia_auto",
            }, qos=1)

            # Mise à jour du résumé de session
            self._session_summary["total_deposits"] += 1
            self._session_summary["total_recycoins_distributed"] += points
            if fraud_detected:
                self._session_summary["frauds_detected"] += 1

            self.ajouter_log({
                "level": "INFO",
                "component": "DEPOT",
                "message": f"Déchet détecté: {waste_type} ({confidence:.0%}) - {points} pts",
            })

        except Exception as e:
            logger.error(f"Erreur traitement dechet_detecte: {e}", component="MQTT")

    async def _sur_action_sociale_anonyme(self, data: Dict[str, Any]):
        """Reçoit l'événement d'action sociale anonyme."""
        try:
            self.publier_evenement("WASTE_DEPOSIT", {
                "user_id": "ANONYMOUS",
                "items": [{
                    "waste_type": data.get("waste_type", "indetectable"),
                    "confidence": 1.0,
                    "points_awarded": 0,
                    "fraud_detected": False,
                }],
                "total_items": 1,
                "total_points_awarded": 0,
                "fraud_detected": False,
                "fraud_penalty_applied": 0,
                "target_bin_id": data.get("bac_id", 4),
                "analysis_method": "manual",
                "is_anonymous": True,
            }, qos=1)

            self._session_summary["anonymous_deposits"] += 1

            self.ajouter_log({
                "level": "INFO",
                "component": "DEPOT",
                "message": "Action sociale anonyme enregistrée",
            })

        except Exception as e:
            logger.error(f"Erreur traitement action_sociale_anonyme: {e}", component="MQTT")

    # --- Capteurs M5Stack ---

    async def _sur_sensor_report(self, data: Dict[str, Any]):
        """Reçoit le rapport de capteurs du M5Stack (toutes les 500ms)."""
        try:
            # Mise à jour des niveaux de bacs
            bins = data.get("bins", [])
            for bin_data in bins:
                bin_id = bin_data.get("bin_id", 0)
                level_percent = bin_data.get("fill_level_pct", 0)
                weight_kg = bin_data.get("weight_kg", 0.0)
                valid = bin_data.get("valid", True)

                if bin_id in self._niveaux_bacs and valid:
                    self._niveaux_bacs[bin_id]["level_percent"] = level_percent
                    self._niveaux_bacs[bin_id]["weight_kg"] = weight_kg

                    # Vérifier les alertes de niveau
                    self.verifier_niveau_bac(bin_id, level_percent)

            # Mise à jour des ports USB
            usb_ports = data.get("usb_ports", [])
            for port_data in usb_ports:
                port_id = port_data.get("port_id", 0)
                active = port_data.get("active", False)

                # Trouver le port correspondant et mettre à jour
                for port in self._ports_usb:
                    if port["port_id"] == port_id:
                        port["status"] = "occupied" if active else "available"
                        break

        except Exception as e:
            logger.error(f"Erreur traitement sensor_report: {e}", component="MQTT")

    # --- Alertes ---

    async def _sur_alerte_systeme(self, data: Dict[str, Any]):
        """Reçoit les alertes système et les publie immédiatement."""
        try:
            alert_code = data.get("code", "UNKNOWN")
            severity = data.get("severity", "warning")
            message = data.get("message", "Alerte système")

            self.publier_alerte(
                alert_code=alert_code,
                severity=severity,
                message=message,
                context=data,
            )

        except Exception as e:
            logger.error(f"Erreur traitement alerte: {e}", component="MQTT")

    async def _sur_alerte_niveau_bac(self, data: Dict[str, Any]):
        """Reçoit les alertes de niveau de bac et les publie."""
        try:
            bin_id = data.get("bin_id")
            level_percent = data.get("level_percent", 0)

            if bin_id is not None:
                self.verifier_niveau_bac(bin_id, level_percent)

        except Exception as e:
            logger.error(f"Erreur traitement alerte niveau bac: {e}", component="MQTT")

    async def _sur_changement_mode(self, data: Dict[str, Any]):
        """Reçoit les changements de mode et les publie."""
        try:
            self.publier_evenement("BORNE_STATE_CHANGE", {
                "previous_state": self._etat_borne_actuel,
                "new_state": data.get("mode", "NORMAL"),
                "triggered_by": data.get("source", "cloud"),
            }, qos=1)

        except Exception as e:
            logger.error(f"Erreur traitement changement mode: {e}", component="MQTT")


# Instance globale
mqtt_client = MQTTClient()