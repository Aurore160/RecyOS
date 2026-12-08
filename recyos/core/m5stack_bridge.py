# -*- coding: utf-8 -*-
"""
M5Stack Bridge - Communication UART avec le StamPLC (ESP32-S3).
Protocole : UART 921600 baud, COBS + Protobuf + CRC-16/CCITT-FALSE.
Aligné sur la Spec CM5 v0.7 et le Contrat API.

Responsabilités :
  - Liaison UART bidirectionnelle avec le StamPLC
  - Encodage/décodage COBS + CRC-16
  - Heartbeats bidirectionnels (2s)
  - Watchdog mutuel (5s de silence = mode dégradé)
  - Séquence de démarrage (SET_TIME → HOME → NORMAL)
  - Envoi des commandes (SORT_WASTE, START_COMPACTION, SET_MODE, etc.)
  - Traitement des SensorReport, ActivityStatus, Alert
  - Gestion des ACK (OK, BUSY, INVALID)
  - Règles métier : pas de compactage en VIDAGE/MAINTENANCE, pas de ventilateur (DO1)
  - Publication sur event_bus pour intégration avec mqtt_client et state_machine
"""
import asyncio
import struct
import time
from enum import IntEnum
from typing import Optional, Dict, Any, List, Callable

try:
    import serial
    import serial_asyncio
except ImportError:
    serial = None
    serial_asyncio = None

from recyos.core.logger import logger
from recyos.core.event_bus import event_bus
from recyos.core.config import config


# ============================================================================
# CONSTANTES (Spec CM5 v0.7)
# ============================================================================
BAUD_RATE = 921600
PROTOCOL_VERSION = 3
MAX_PAYLOAD_SIZE = 256
FRAME_DELIMITER = 0x00

HEARTBEAT_INTERVAL_S = 2.0
SILENCE_TIMEOUT_S = 5.0
ACK_TIMEOUT_S = 1.0
MAX_RETRIES = 2
CM5_BOOT_TIME_S = 120  # Décision CEO 28/11

# Timeouts métier
SORT_GUARD_S = 35       # Garde du tri (Spec §10)
COMPACTION_MAX_CYCLES = 2  # Max cycles par séquence (Spec §6.6)
COMPACTION_THRESHOLD = 80  # Seuil de compactage (Spec §6.6)
VIDAGE_MAX_DURATION_S = 1800  # 30 min max (Spec §6.8)


# ============================================================================
# ÉNUMÉRATIONS (alignées sur contrat.proto v3)
# ============================================================================
class Mode(IntEnum):
    NORMAL = 1
    VIDAGE = 2
    MAINTENANCE = 3

class SortState(IntEnum):
    IDLE = 1
    MOVING = 2
    OPENING = 3
    DROPPING = 4
    CLOSING = 5
    RETURNING = 6
    FAULT = 7

class CompactionState(IntEnum):
    IDLE = 1
    RUNNING = 2
    FAULT = 3

class SortResult(IntEnum):
    OK = 1
    OBSTACLE = 2
    TIMEOUT = 3
    ABORTED = 4

class AckStatus(IntEnum):
    OK = 1
    BUSY = 2
    INVALID = 3
    REFUSED_EMERGENCY = 4
    REFUSED_MODE = 5
    REFUSED_NOT_HOMED = 6

class AlertSeverity(IntEnum):
    INFO = 1
    WARNING = 2
    CRITICAL = 3

class AlertCode(IntEnum):
    EMERGENCY_TRIGGERED = 1
    EMERGENCY_CLEARED = 2
    NOT_HOMED = 3
    MOTOR_FAULT = 4
    BATTERY_LOW = 5
    DEGRADED_MODE = 6
    MOTOR_OVERCURRENT = 7
    TRAPDOOR_JAMMED = 8
    COMPACTION_OBSTACLE = 9
    CYCLE_TIMEOUT = 10
    BIN_FULL_WARNING = 11
    BIN_FULL_CRITICAL = 12
    BIN_FULL_URGENT = 13

class Actuator(IntEnum):
    CHARIOT = 1
    SERVO_TRAPPE = 2
    VERIN_COMPACTION = 3

class LiaisonState(IntEnum):
    INIT = 0
    WAITING_HEARTBEAT = 1
    CONNECTED = 2
    DEGRADED = 3
    LOST = 4


# ============================================================================
# COBS (Consistent Overhead Byte Stuffing)
# ============================================================================
def cobs_encode(data: bytes) -> bytes:
    """Encode les données avec COBS (remplace les 0x00 par des codes de longueur)."""
    output = bytearray()
    code_pos = 0
    output.append(0)  # Placeholder
    code = 1
    
    for byte in data:
        if byte == 0:
            output[code_pos] = code
            code_pos = len(output)
            output.append(0)
            code = 1
        else:
            output.append(byte)
            code += 1
            if code == 0xFF:
                output[code_pos] = code
                code_pos = len(output)
                output.append(0)
                code = 1
    
    output[code_pos] = code
    return bytes(output)

def cobs_decode(data: bytes) -> bytes:
    """Décode les données COBS."""
    output = bytearray()
    i = 0
    
    while i < len(data):
        code = data[i]
        i += 1
        
        for _ in range(code - 1):
            if i >= len(data):
                raise ValueError("Données COBS invalides: trame tronquée")
            output.append(data[i])
            i += 1
        
        if code < 0xFF and i < len(data):
            output.append(0)
    
    if output and output[-1] == 0:
        output = output[:-1]
    
    return bytes(output)


# ============================================================================
# CRC-16/CCITT-FALSE
# ============================================================================
def crc16_ccitt(data: bytes, crc: int = 0xFFFF) -> int:
    """Calcule le CRC-16/CCITT-FALSE."""
    for byte in data:
        crc ^= (byte << 8)
        for _ in range(8):
            if crc & 0x8000:
                crc = (crc << 1) ^ 0x1021
            else:
                crc <<= 1
            crc &= 0xFFFF
    return crc


# ============================================================================
# ENCODAGE/DÉCODAGE DES TRAMES (format binaire du contrat.proto)
# ============================================================================
def encode_frame(message_id: int, session_id: int, uptime_ms: int, payload: bytes) -> bytes:
    """
    Construit une trame complète : 0x00 | COBS(Enveloppe + Payload + CRC) | 0x00
    Enveloppe : protocol_version(1) + message_id(4) + session_id(4) + uptime_ms(8)
    """
    if len(payload) > MAX_PAYLOAD_SIZE:
        raise ValueError(f"Payload trop grand: {len(payload)} > {MAX_PAYLOAD_SIZE}")
    
    envelope = struct.pack('<BIQQ', PROTOCOL_VERSION, message_id, session_id, uptime_ms)
    content = envelope + payload
    crc = crc16_ccitt(content)
    frame_content = content + struct.pack('<H', crc)
    cobs_encoded = cobs_encode(frame_content)
    return bytes([FRAME_DELIMITER]) + cobs_encoded + bytes([FRAME_DELIMITER])

def decode_frame(frame: bytes) -> Optional[Dict[str, Any]]:
    """
    Parse une trame reçue du StamPLC.
    Retourne None si la trame est invalide.
    """
    try:
        if len(frame) < 2 or frame[0] != FRAME_DELIMITER or frame[-1] != FRAME_DELIMITER:
            return None
        
        cobs_data = frame[1:-1]
        decoded = cobs_decode(cobs_data)
        
        if len(decoded) < 19:  # 1+4+4+8 + 2 (CRC)
            return None
        
        protocol_version = decoded[0]
        message_id, session_id, uptime_ms = struct.unpack('<IIQ', decoded[1:17])
        
        if protocol_version != PROTOCOL_VERSION:
            return None
        
        payload = decoded[17:-2]
        received_crc = struct.unpack('<H', decoded[-2:])[0]
        calculated_crc = crc16_ccitt(decoded[:-2])
        
        if received_crc != calculated_crc:
            return None
        
        return {
            'message_id': message_id,
            'session_id': session_id,
            'uptime_ms': uptime_ms,
            'payload': payload
        }
    except Exception:
        return None


# ============================================================================
# ENCODAGE DES COMMANDES CM5 → STAMPLC
# ============================================================================
def encode_heartbeat(mode: Mode, cm5_reset_count: int) -> bytes:
    """Type 0x01 : Heartbeat CM5"""
    return struct.pack('<BBI', 0x01, mode.value, cm5_reset_count)

def encode_set_time(epoch: int) -> bytes:
    """Type 0x02 : SET_TIME"""
    return struct.pack('<BQ', 0x02, epoch)

def encode_home() -> bytes:
    """Type 0x03 : HOME"""
    return struct.pack('<B', 0x03)

def encode_set_mode(mode: Mode) -> bytes:
    """Type 0x04 : SET_MODE"""
    return struct.pack('<BB', 0x04, mode.value)

def encode_sort_waste(bin_id: int) -> bytes:
    """Type 0x05 : SORT_WASTE"""
    return struct.pack('<BB', 0x05, bin_id)

def encode_start_compaction(bin_id: int) -> bytes:
    """Type 0x06 : START_COMPACTION"""
    return struct.pack('<BB', 0x06, bin_id)

def encode_test_actuator(actuator: Actuator, value: int, duration_ms: int) -> bytes:
    """Type 0x07 : TEST_ACTUATOR"""
    return struct.pack('<BBhi', 0x07, actuator.value, value, duration_ms)

def encode_set_output(output_id: int, state: bool) -> bytes:
    """Type 0x08 : SET_OUTPUT"""
    return struct.pack('<BBB', 0x08, output_id, 1 if state else 0)

def encode_abort_cycle() -> bytes:
    """Type 0x09 : ABORT_CYCLE"""
    return struct.pack('<B', 0x09)

def encode_emergency_stop() -> bytes:
    """Type 0x0A : EMERGENCY_STOP"""
    return struct.pack('<B', 0x0A)

def encode_clear_emergency() -> bytes:
    """Type 0x0B : CLEAR_EMERGENCY"""
    return struct.pack('<B', 0x0B)

def encode_read_sensors() -> bytes:
    """Type 0x0C : READ_SENSORS"""
    return struct.pack('<B', 0x0C)

def encode_set_led(led_id: int, r: int, g: int, b: int) -> bytes:
    """Type 0x0D : SET_LED"""
    return struct.pack('<BBBBBB', 0x0D, led_id, r, g, b, 0, 0)

def encode_set_charge_port(port_id: int, enable: bool) -> bytes:
    """Type 0x0E : SET_CHARGE_PORT"""
    return struct.pack('<BBB', 0x0E, port_id, 1 if enable else 0)


# ============================================================================
# DÉCODAGE DES MESSAGES STAMPLC → CM5
# ============================================================================
def decode_sensor_report(payload: bytes) -> Optional[Dict[str, Any]]:
    """Décode un SensorReport (type 0x64 = 100)."""
    try:
        if payload[0] != 0x64:
            return None
        
        offset = 1
        timestamp_ms = struct.unpack_from('<Q', payload, offset)[0]; offset += 8
        valid_mask = struct.unpack_from('<I', payload, offset)[0]; offset += 4
        fault_flags = struct.unpack_from('<I', payload, offset)[0]; offset += 4
        
        # Nombre de bacs (variable)
        num_bins = struct.unpack_from('<B', payload, offset)[0]; offset += 1
        bins = []
        for _ in range(num_bins):
            bin_id = struct.unpack_from('<B', payload, offset)[0]; offset += 1
            fill_level_pct = struct.unpack_from('<f', payload, offset)[0]; offset += 4
            weight_kg = struct.unpack_from('<f', payload, offset)[0]; offset += 4
            bins.append({
                "bin_id": bin_id,
                "fill_level_pct": fill_level_pct,
                "weight_kg": weight_kg,
                "valid": bool(valid_mask & (1 << (bin_id - 1))) if bin_id <= 32 else False
            })
        
        bus_current_a = struct.unpack_from('<f', payload, offset)[0]; offset += 4
        battery_voltage = struct.unpack_from('<f', payload, offset)[0]; offset += 4
        
        flags_byte = payload[offset]; offset += 1
        emergency_active = bool(flags_byte & 0x01)
        trapdoor_closed = bool(flags_byte & 0x02)
        presence_detected = bool(flags_byte & 0x04)
        
        temperature_c = struct.unpack_from('<f', payload, offset)[0]; offset += 4
        humidity_pct = struct.unpack_from('<f', payload, offset)[0]; offset += 4
        tilt_deg = struct.unpack_from('<f', payload, offset)[0]; offset += 4
        
        # Ports USB (variable)
        num_usb = struct.unpack_from('<B', payload, offset)[0]; offset += 1
        usb_ports = []
        for _ in range(num_usb):
            port_id = struct.unpack_from('<B', payload, offset)[0]; offset += 1
            active = bool(struct.unpack_from('<B', payload, offset)[0]); offset += 1
            usb_ports.append({"port_id": port_id, "active": active})
        
        return {
            "timestamp_ms": timestamp_ms,
            "valid_mask": valid_mask,
            "fault_flags": fault_flags,
            "bins": bins,
            "bus_current_a": bus_current_a,
            "battery_voltage": battery_voltage,
            "emergency_active": emergency_active,
            "trapdoor_closed": trapdoor_closed,
            "presence_detected": presence_detected,
            "temperature_c": temperature_c,
            "humidity_pct": humidity_pct,
            "tilt_deg": tilt_deg,
            "usb_ports": usb_ports
        }
    except Exception as e:
        logger.error(f"Erreur décodage SensorReport: {e}", component="M5StackBridge")
        return None

def decode_activity_status(payload: bytes) -> Optional[Dict[str, Any]]:
    """Décode un ActivityStatus (type 0x65 = 101)."""
    try:
        if payload[0] != 0x65 or len(payload) < 10:
            return None
        
        offset = 1
        mode = Mode(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        homed = bool(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        sort_state = SortState(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        sort_bin_id = struct.unpack_from('<B', payload, offset)[0]; offset += 1
        last_sort_result = SortResult(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        compaction_state = CompactionState(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        compaction_bin_id = struct.unpack_from('<B', payload, offset)[0]; offset += 1
        compaction_cycle = struct.unpack_from('<B', payload, offset)[0]; offset += 1
        
        return {
            "mode": mode,
            "homed": homed,
            "sort_state": sort_state,
            "sort_bin_id": sort_bin_id,
            "last_sort_result": last_sort_result,
            "compaction_state": compaction_state,
            "compaction_bin_id": compaction_bin_id,
            "compaction_cycle": compaction_cycle
        }
    except Exception as e:
        logger.error(f"Erreur décodage ActivityStatus: {e}", component="M5StackBridge")
        return None

def decode_alert(payload: bytes) -> Optional[Dict[str, Any]]:
    """Décode une Alert (type 0x66 = 102)."""
    try:
        if payload[0] != 0x66 or len(payload) < 4:
            return None
        
        offset = 1
        severity = AlertSeverity(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        code = AlertCode(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        text_len = struct.unpack_from('<B', payload, offset)[0]; offset += 1
        text = payload[offset:offset+text_len].decode('utf-8', errors='ignore')
        
        return {
            "severity": severity,
            "code": code,
            "text": text
        }
    except Exception as e:
        logger.error(f"Erreur décodage Alert: {e}", component="M5StackBridge")
        return None

def decode_ack(payload: bytes) -> Optional[Dict[str, Any]]:
    """Décode un ACK (type 0xC8 = 200)."""
    try:
        if payload[0] != 0xC8 or len(payload) < 6:
            return None
        
        offset = 1
        acked_message_id = struct.unpack_from('<I', payload, offset)[0]; offset += 4
        status = AckStatus(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        details_len = struct.unpack_from('<B', payload, offset)[0]; offset += 1
        details = payload[offset:offset+details_len].decode('utf-8', errors='ignore') if details_len > 0 else ""
        
        return {
            "acked_message_id": acked_message_id,
            "status": status,
            "details": details
        }
    except Exception as e:
        logger.error(f"Erreur décodage ACK: {e}", component="M5StackBridge")
        return None

def decode_heartbeat(payload: bytes) -> Optional[Dict[str, Any]]:
    """Décode un heartbeat StamPLC (type 0x01)."""
    try:
        if payload[0] != 0x01 or len(payload) < 8:
            return None
        
        offset = 1
        emergency_active = bool(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        autotest_ok = bool(struct.unpack_from('<B', payload, offset)[0]); offset += 1
        firmware_version = struct.unpack_from('<I', payload, offset)[0]; offset += 4
        cm5_reset_count = struct.unpack_from('<I', payload, offset)[0] if len(payload) >= offset + 4 else 0
        
        return {
            "emergency_active": emergency_active,
            "autotest_ok": autotest_ok,
            "firmware_version": firmware_version,
            "cm5_reset_count": cm5_reset_count
        }
    except Exception as e:
        logger.error(f"Erreur décodage heartbeat StamPLC: {e}", component="M5StackBridge")
        return None


# ============================================================================
# CLASSE PRINCIPALE : M5StackBridge
# ============================================================================
class M5StackBridge:
    """
    Pont de communication UART entre le CM5 (RecyOS) et le StamPLC (M5Stack).
    Gère : encodage/décodage, heartbeats, watchdog, retry, machine d'états.
    """
    
    def __init__(self, port: str = "/dev/ttyUSB0"):
        self.port = port
        self.reader: Optional[asyncio.StreamReader] = None
        self.writer: Optional[asyncio.StreamWriter] = None
        
        # État de la liaison
        self.liaison_state = LiaisonState.INIT
        self.mode = Mode.NORMAL
        self.is_homed = False
        self.emergency_active = False
        
        # Compteurs
        self.message_id_counter = 0
        self.session_id = int(time.time()) & 0xFFFFFFFF
        self.cm5_reset_count = 0
        self.start_time = time.time()
        
        # Timers
        self.last_heartbeat_sent = 0.0
        self.last_heartbeat_received = 0.0
        
        # Données reçues du StamPLC
        self.sensor_data: Dict[str, Any] = {}
        self.activity_status: Dict[str, Any] = {}
        
        # Callbacks pour les commandes en attente d'ACK
        self.pending_acks: Dict[int, asyncio.Future] = {}
        
        # Tâches asyncio
        self.heartbeat_task: Optional[asyncio.Task] = None
        self.read_task: Optional[asyncio.Task] = None
        self.watchdog_task: Optional[asyncio.Task] = None
        
        # Compteur de cycles de compactage en cours
        self._compaction_cycle_count = 0
        
        logger.info(f"M5StackBridge initialisé sur port {port}", component="M5StackBridge")
    
    # ========================================================================
    # GESTION DE LA LIAISON
    # ========================================================================
    
    async def demarrer(self):
        """Démarre la communication avec le StamPLC."""
        if serial_asyncio is None:
            logger.error("serial_asyncio non installé. M5StackBridge désactivé.", component="M5StackBridge")
            return
        
        try:
            self.reader, self.writer = await serial_asyncio.open_serial_connection(
                url=self.port,
                baudrate=BAUD_RATE,
                bytesize=8,
                parity='N',
                stopbits=1,
                timeout=0
            )
            
            logger.info(f"Liaison UART établie sur {self.port} à {BAUD_RATE} baud", component="M5StackBridge")
            
            # Attendre le démarrage du CM5 (120s selon décision CEO)
            logger.info(f"Attente du démarrage CM5 ({CM5_BOOT_TIME_S}s)...", component="M5StackBridge")
            await asyncio.sleep(CM5_BOOT_TIME_S)
            
            # Passer en état WAITING_HEARTBEAT
            self.liaison_state = LiaisonState.WAITING_HEARTBEAT
            
            # Démarrer les tâches de fond
            self.read_task = asyncio.create_task(self._read_loop())
            self.heartbeat_task = asyncio.create_task(self._heartbeat_loop())
            self.watchdog_task = asyncio.create_task(self._watchdog_loop())
            
            logger.info("M5StackBridge opérationnel", component="M5StackBridge")
            
        except Exception as e:
            logger.error(f"Erreur démarrage M5StackBridge: {e}", component="M5StackBridge")
            await event_bus.publish("alerte_systeme", {
                "code": "M5STACK_BRIDGE_ERROR",
                "severity": "critical",
                "message": f"Erreur démarrage bridge: {e}"
            })
    
    async def arreter(self):
        """Arrête proprement la communication."""
        logger.info("Arrêt du M5StackBridge...", component="M5StackBridge")
        
        for t in [self.heartbeat_task, self.read_task, self.watchdog_task]:
            if t:
                t.cancel()
        
        if self.writer:
            try:
                self.writer.close()
            except Exception:
                pass
        
        self.liaison_state = LiaisonState.LOST
        logger.info("M5StackBridge arrêté", component="M5StackBridge")
    
    # ========================================================================
    # ENVOI DE TRAMES
    # ========================================================================
    
    def _next_message_id(self) -> int:
        """Génère le prochain ID de message (incrémental)."""
        self.message_id_counter = (self.message_id_counter + 1) & 0xFFFFFFFF
        return self.message_id_counter
    
    def _current_uptime_ms(self) -> int:
        return int((time.time() - self.start_time) * 1000) & 0xFFFFFFFFFFFFFFFF
    
    async def _send_frame(self, frame: bytes):
        """Envoie une trame sur le port série."""
        try:
            self.writer.write(frame)
            await self.writer.drain()
        except Exception as e:
            logger.error(f"Erreur envoi trame: {e}", component="M5StackBridge")
            self.liaison_state = LiaisonState.LOST
    
    async def send_command(self, command_name: str, **kwargs) -> Dict[str, Any]:
        """
        Envoie une commande au StamPLC et attend l'ACK.
        Retourne {"status": "ok"|"busy"|"invalid"|"error", "details": "..."}
        """
        # ====================================================================
        # RÈGLES MÉTIER (Spec CM5 v0.7)
        # ====================================================================
        
        # Règle 1 : Interdiction de trier/compacter en mode VIDAGE ou MAINTENANCE
        if command_name in ["SORT_WASTE", "START_COMPACTION"] and self.mode in [Mode.VIDAGE, Mode.MAINTENANCE]:
            logger.warning(f"Commande {command_name} refusée: Mode {self.mode.name}", component="M5StackBridge")
            return {"status": "error", "details": f"Refusé en mode {self.mode.name}"}
        
        # Règle 2 : Interdiction de commander le ventilateur (DO1) - Spec §6.11
        if command_name == "SET_OUTPUT" and kwargs.get("output_id") == 1:
            logger.error("Tentative de commande du ventilateur (DO1) bloquée. INVALID garanti.", component="M5StackBridge")
            return {"status": "invalid", "details": "Ventilateur géré uniquement par StamPLC"}
        
        # Règle 3 : Max 2 cycles de compactage par séquence - Spec §6.6
        if command_name == "START_COMPACTION":
            if self._compaction_cycle_count >= COMPACTION_MAX_CYCLES:
                logger.warning(f"Compactage refusé: {self._compaction_cycle_count}/{COMPACTION_MAX_CYCLES} cycles déjà effectués", component="M5StackBridge")
                return {"status": "invalid", "details": f"Max {COMPACTION_MAX_CYCLES} cycles atteint"}
        
        # Construire le payload de la commande
        payload = self._build_command_payload(command_name, **kwargs)
        if payload is None:
            return {"status": "error", "details": f"Commande inconnue: {command_name}"}
        
        # Encoder la trame
        msg_id = self._next_message_id()
        frame = encode_frame(msg_id, self.session_id, self._current_uptime_ms(), payload)
        
        # Créer une Future pour l'ACK
        ack_future = asyncio.get_event_loop().create_future()
        self.pending_acks[msg_id] = ack_future
        
        # Envoyer la trame
        await self._send_frame(frame)
        
        # Attendre l'ACK avec timeout
        try:
            await asyncio.wait_for(ack_future, timeout=ACK_TIMEOUT_S)
            return {"status": "ok", "details": "ACK reçu"}
        except asyncio.TimeoutError:
            # Retry logic (max 2 fois) - Spec §7
            for retry in range(MAX_RETRIES):
                logger.info(f"Retry {retry+1}/{MAX_RETRIES} pour {command_name}", component="M5StackBridge")
                
                msg_id = self._next_message_id()
                ack_future = asyncio.get_event_loop().create_future()
                self.pending_acks[msg_id] = ack_future
                
                frame = encode_frame(msg_id, self.session_id, self._current_uptime_ms(), payload)
                await self._send_frame(frame)
                
                try:
                    await asyncio.wait_for(ack_future, timeout=ACK_TIMEOUT_S)
                    return {"status": "ok", "details": "ACK reçu après retry"}
                except asyncio.TimeoutError:
                    continue
            
            logger.error(f"Échec envoi commande {command_name} après {MAX_RETRIES} retries", component="M5StackBridge")
            return {"status": "error", "details": "Timeout après retries"}
    
    def _build_command_payload(self, command_name: str, **kwargs) -> Optional[bytes]:
        """Construit le payload binaire d'une commande."""
        if command_name == "HEARTBEAT":
            return encode_heartbeat(self.mode, self.cm5_reset_count)
        elif command_name == "SET_TIME":
            return encode_set_time(kwargs.get("epoch", int(time.time())))
        elif command_name == "HOME":
            return encode_home()
        elif command_name == "SET_MODE":
            return encode_set_mode(kwargs.get("mode", Mode.NORMAL))
        elif command_name == "SORT_WASTE":
            return encode_sort_waste(kwargs.get("bin_id", 1))
        elif command_name == "START_COMPACTION":
            return encode_start_compaction(kwargs.get("bin_id", 1))
        elif command_name == "TEST_ACTUATOR":
            return encode_test_actuator(
                kwargs.get("actuator", Actuator.CHARIOT),
                kwargs.get("value", 0),
                kwargs.get("duration_ms", 1000)
            )
        elif command_name == "SET_OUTPUT":
            return encode_set_output(kwargs.get("output_id", 0), kwargs.get("state", False))
        elif command_name == "ABORT_CYCLE":
            return encode_abort_cycle()
        elif command_name == "EMERGENCY_STOP":
            return encode_emergency_stop()
        elif command_name == "CLEAR_EMERGENCY":
            return encode_clear_emergency()
        elif command_name == "READ_SENSORS":
            return encode_read_sensors()
        elif command_name == "SET_LED":
            return encode_set_led(
                kwargs.get("led_id", 0),
                kwargs.get("r", 0), kwargs.get("g", 0), kwargs.get("b", 0)
            )
        elif command_name == "SET_CHARGE_PORT":
            return encode_set_charge_port(kwargs.get("port_id", 1), kwargs.get("enable", False))
        return None
    
    # ========================================================================
    # BOUCLES ASYNCHRONES
    # ========================================================================
    
    async def _heartbeat_loop(self):
        """Envoie un heartbeat toutes les 2 secondes."""
        try:
            while True:
                if self.liaison_state in [LiaisonState.WAITING_HEARTBEAT, LiaisonState.CONNECTED]:
                    payload = encode_heartbeat(self.mode, self.cm5_reset_count)
                    msg_id = self._next_message_id()
                    frame = encode_frame(msg_id, self.session_id, self._current_uptime_ms(), payload)
                    await self._send_frame(frame)
                    self.last_heartbeat_sent = time.time()
                
                await asyncio.sleep(HEARTBEAT_INTERVAL_S)
        except asyncio.CancelledError:
            pass
        except Exception as e:
            logger.error(f"Erreur heartbeat loop: {e}", component="M5StackBridge")
    
    async def _watchdog_loop(self):
        """Surveille le silence du StamPLC (5s = mode dégradé)."""
        try:
            while True:
                await asyncio.sleep(1.0)
                
                if self.liaison_state == LiaisonState.CONNECTED:
                    silence = time.time() - self.last_heartbeat_received
                    
                    if silence > SILENCE_TIMEOUT_S:
                        logger.warning(f"Silence StamPLC détecté ({silence:.1f}s)", component="M5StackBridge")
                        self.liaison_state = LiaisonState.DEGRADED
                        
                        await event_bus.publish("m5stack_silence_detected", {
                            "silence_duration_s": silence
                        })
                        await event_bus.publish("alerte_systeme", {
                            "code": "M5STACK_SILENCE",
                            "severity": "warning",
                            "message": f"Silence StamPLC: {silence:.1f}s"
                        })
        except asyncio.CancelledError:
            pass
        except Exception as e:
            logger.error(f"Erreur watchdog loop: {e}", component="M5StackBridge")
    
    async def _read_loop(self):
        """Boucle de lecture des trames reçues du StamPLC."""
        buffer = bytearray()
        
        try:
            while True:
                try:
                    data = await asyncio.wait_for(self.reader.read(1024), timeout=1.0)
                except asyncio.TimeoutError:
                    continue
                
                if not data:
                    continue
                
                buffer.extend(data)
                
                # Chercher les trames complètes (délimitées par 0x00)
                while FRAME_DELIMITER in buffer:
                    start = buffer.find(FRAME_DELIMITER)
                    end = buffer.find(FRAME_DELIMITER, start + 1)
                    
                    if end == -1:
                        # Trame incomplète, garder le buffer
                        buffer = buffer[start:]
                        break
                    
                    frame = bytes(buffer[start:end+1])
                    buffer = buffer[end+1:]
                    
                    # Parser la trame
                    parsed = decode_frame(frame)
                    if parsed:
                        await self._handle_message(parsed)
        
        except asyncio.CancelledError:
            logger.info("Read loop annulé", component="M5StackBridge")
        except Exception as e:
            logger.error(f"Erreur read loop: {e}", component="M5StackBridge")
            self.liaison_state = LiaisonState.LOST
    
    # ========================================================================
    # TRAITEMENT DES MESSAGES REÇUS
    # ========================================================================
    
    async def _handle_message(self, parsed: Dict[str, Any]):
        """Traite un message reçu du StamPLC."""
        self.last_heartbeat_received = time.time()
        
        # Transition d'état de liaison
        if self.liaison_state == LiaisonState.WAITING_HEARTBEAT:
            self.liaison_state = LiaisonState.CONNECTED
            logger.info("Liaison CONNECTED (1er heartbeat reçu)", component="M5StackBridge")
            await self._initial_sequence()
        
        elif self.liaison_state == LiaisonState.DEGRADED:
            self.liaison_state = LiaisonState.CONNECTED
            logger.info("Liaison rétablie (DEGRADED → CONNECTED)", component="M5StackBridge")
            await event_bus.publish("alerte_systeme", {
                "code": "M5STACK_RESTORED",
                "severity": "info",
                "message": "Liaison StamPLC rétablie"
            })
        
        # Router selon le type de message
        payload = parsed['payload']
        if not payload:
            return
        
        msg_type = payload[0]
        
        if msg_type == 0x01:  # Heartbeat StamPLC
            hb = decode_heartbeat(payload)
            if hb:
                self.emergency_active = hb["emergency_active"]
                self.cm5_reset_count = hb.get("cm5_reset_count", 0)
                logger.debug(f"Heartbeat StamPLC: emergency={self.emergency_active}, fw=0x{hb['firmware_version']:08X}", component="M5StackBridge")
        
        elif msg_type == 0x64:  # SensorReport
            report = decode_sensor_report(payload)
            if report:
                await self._handle_sensor_report(report)
        
        elif msg_type == 0x65:  # ActivityStatus
            status = decode_activity_status(payload)
            if status:
                await self._handle_activity_status(status)
        
        elif msg_type == 0x66:  # Alert
            alert = decode_alert(payload)
            if alert:
                await self._handle_alert(alert)
        
        elif msg_type == 0xC8:  # ACK
            ack = decode_ack(payload)
            if ack:
                await self._handle_ack(ack)
    
    async def _handle_sensor_report(self, report: Dict[str, Any]):
        """Traite un SensorReport du StamPLC."""
        self.sensor_data = report
        
        # Publication sur event_bus pour mqtt_client et autres
        await event_bus.publish("sensor_report", report)
        
        # Vérifier les alertes de niveau de bac (Spec §6.5)
        for bin_data in report.get("bins", []):
            bin_id = bin_data.get("bin_id", 0)
            level = bin_data.get("fill_level_pct", 0)
            if bin_id > 0:
                await event_bus.publish("alerte_niveau_bac", {
                    "bin_id": bin_id,
                    "level_percent": level
                })
        
        # Alerte urgence si active
        if report.get("emergency_active") and not self.emergency_active:
            await event_bus.publish("alerte_systeme", {
                "code": "EMERGENCY_TRIGGERED",
                "severity": "critical",
                "message": "Arrêt d'urgence activé"
            })
        self.emergency_active = report.get("emergency_active", False)
        
        # Alerte batterie basse (fault_flags bit 3)
        if report.get("fault_flags", 0) & 0x08:
            await event_bus.publish("alerte_systeme", {
                "code": "BATTERY_LOW",
                "severity": "critical",
                "message": f"Batterie basse: {report.get('battery_voltage', 0):.2f}V"
            })
        
        # Alerte mode dégradé (fault_flags bits 0, 1, 2)
        if report.get("fault_flags", 0) & 0x07:
            await event_bus.publish("alerte_systeme", {
                "code": "DEGRADED_MODE",
                "severity": "warning",
                "message": f"Mode dégradé: fault_flags=0x{report.get('fault_flags', 0):02X}"
            })
        
        # Réveil écran si présence détectée (Spec §6.10)
        if report.get("presence_detected"):
            await event_bus.publish("presence_detected", True)
    
    async def _handle_activity_status(self, status: Dict[str, Any]):
        """Traite un ActivityStatus du StamPLC."""
        old_mode = self.mode
        self.mode = status.get("mode", Mode.NORMAL)
        self.is_homed = status.get("homed", False)
        self.activity_status = status
        
        # Publication pour state_machine
        await event_bus.publish("activity_status", status)
        
        # Si le mode a changé côté StamPLC, synchroniser
        if old_mode != self.mode:
            logger.info(f"Mode StamPLC changé: {old_mode.name} → {self.mode.name}", component="M5StackBridge")
            await event_bus.publish("commande_changement_mode", {
                "mode": self.mode.name,
                "source": "stamplc"
            })
        
        # Gestion du compteur de cycles de compactage
        if status.get("compaction_state") == CompactionState.IDLE:
            self._compaction_cycle_count = 0
        elif status.get("compaction_state") == CompactionState.RUNNING:
            self._compaction_cycle_count = status.get("compaction_cycle", 1)
        
        # Gestion du résultat de tri (garde de 35s - Spec §10)
        if status.get("sort_state") == SortState.IDLE and status.get("last_sort_result") == SortResult.TIMEOUT:
            logger.warning("Tri TIMEOUT (garde 35s dépassée)", component="M5StackBridge")
            await event_bus.publish("alerte_systeme", {
                "code": "CYCLE_TIMEOUT",
                "severity": "warning",
                "message": "Cycle de tri expiré (35s)"
            })
    
    async def _handle_alert(self, alert: Dict[str, Any]):
        """Traite une Alert du StamPLC."""
        severity_map = {
            AlertSeverity.INFO: "info",
            AlertSeverity.WARNING: "warning",
            AlertSeverity.CRITICAL: "critical"
        }
        
        await event_bus.publish("alerte_systeme", {
            "code": alert["code"].name if hasattr(alert["code"], 'name') else str(alert["code"]),
            "severity": severity_map.get(alert["severity"], "warning"),
            "message": alert.get("text", "")
        })
        
        logger.warning(f"Alerte StamPLC: [{alert['severity'].name}] {alert.get('text', '')}", component="M5StackBridge")
    
    async def _handle_ack(self, ack: Dict[str, Any]):
        """Traite un ACK du StamPLC."""
        msg_id = ack["acked_message_id"]
        status = ack["status"]
        
        if msg_id in self.pending_acks:
            future = self.pending_acks[msg_id]
            
            if status == AckStatus.OK:
                future.set_result(True)
            elif status == AckStatus.BUSY:
                # BUSY = "attends" (Spec §11)
                logger.info("StamPLC BUSY. Attente...", component="M5StackBridge")
                # Ne pas résoudre le future, laisser timeout
            elif status == AckStatus.INVALID:
                # INVALID = "arrête" (Spec §11)
                logger.error("StamPLC INVALID. Commande rejetée.", component="M5StackBridge")
                future.set_result(False)
            else:
                logger.warning(f"ACK status inattendu: {status}", component="M5StackBridge")
                future.set_result(False)
            
            del self.pending_acks[msg_id]
    
    # ========================================================================
    # SÉQUENCE DE DÉMARRAGE (Spec §3)
    # ========================================================================
    
    async def _initial_sequence(self):
        """Séquence de démarrage : SET_TIME → HOME (si nécessaire) → NORMAL."""
        logger.info("Séquence de démarrage: SET_TIME → HOME → NORMAL", component="M5StackBridge")
        
        # 1. SET_TIME (synchroniser la RTC du StamPLC)
        result = await self.send_command("SET_TIME", epoch=int(time.time()))
        if result["status"] == "ok":
            logger.info("SET_TIME réussi", component="M5StackBridge")
        else:
            logger.error(f"SET_TIME échoué: {result['details']}", component="M5StackBridge")
        
        # 2. HOME (si pas encore référencé)
        if not self.is_homed:
            result = await self.send_command("HOME")
            if result["status"] == "ok":
                self.is_homed = True
                logger.info("HOME réussi", component="M5StackBridge")
            else:
                logger.error(f"HOME échoué: {result['details']}", component="M5StackBridge")
                await event_bus.publish("alerte_systeme", {
                    "code": "NOT_HOMED",
                    "severity": "warning",
                    "message": "Référencement HOME échoué"
                })
        
        # 3. Passer en mode NORMAL
        result = await self.send_command("SET_MODE", mode=Mode.NORMAL)
        if result["status"] == "ok":
            self.mode = Mode.NORMAL
            logger.info("Mode NORMAL activé", component="M5StackBridge")
        else:
            logger.error(f"Échec activation mode NORMAL: {result['details']}", component="M5StackBridge")


# Instance globale
m5stack_bridge = M5StackBridge()