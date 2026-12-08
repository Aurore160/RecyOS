# -*- coding: utf-8 -*-
"""
Définition des messages CM5 ↔ StamPLC
Simule le contrat Protobuf v3
"""
from enum import IntEnum
from typing import Optional, List, Dict, Any
import struct

# ============================================================================
# ÉNUMÉRATIONS
# ============================================================================

class MessageType(IntEnum):
    """Types de messages"""
    # Commandes CM5 → StamPLC
    SORT_WASTE = 1
    START_COMPACTION = 2
    HOME = 3
    SET_MODE = 4
    TEST_ACTUATOR = 5
    SET_OUTPUT = 6
    ABORT_CYCLE = 7
    EMERGENCY_STOP = 8
    CLEAR_EMERGENCY = 9
    READ_SENSORS = 10
    SET_TIME = 11
    SET_LED = 12
    SET_CHARGE_PORT = 13
    HEARTBEAT = 14
    
    # Messages StamPLC → CM5
    SENSOR_REPORT = 100
    ACTIVITY_STATUS = 101
    ALERT = 102
    
    # Réponses
    ACK = 200

class Mode(IntEnum):
    """Modes de fonctionnement"""
    NORMAL = 1
    VIDAGE = 2
    MAINTENANCE = 3

class SortState(IntEnum):
    """État du tri"""
    IDLE = 0
    MOVING = 1
    OPENING = 2
    DROPPING = 3
    CLOSING = 4
    RETURNING = 5
    FAULT = 6

class CompactionState(IntEnum):
    """État du compactage"""
    IDLE = 0
    RUNNING = 1
    FAULT = 2

class AckStatus(IntEnum):
    """Statut d'acknowledgement"""
    ACK_OK = 0
    REFUSED_EMERGENCY = 1
    REFUSED_MODE = 2
    REFUSED_NOT_HOMED = 3
    BUSY = 4
    INVALID = 5

class AlertSeverity(IntEnum):
    """Sévérité d'une alerte"""
    INFO = 0
    WARNING = 1
    CRITICAL = 2

class AlertCode(IntEnum):
    """Codes d'alerte"""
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

class SortResult(IntEnum):
    """Résultat d'un tri"""
    OK = 0
    OBSTACLE = 1
    TIMEOUT = 2
    ABORTED = 3

# ============================================================================
# MESSAGES CM5 → STAMPLC
# ============================================================================

def encode_sort_waste(bin_id: int) -> bytes:
    """Encode la commande SORT_WASTE"""
    return struct.pack('<BB', MessageType.SORT_WASTE, bin_id)

def encode_start_compaction(bin_id: int) -> bytes:
    """Encode la commande START_COMPACTION"""
    return struct.pack('<BB', MessageType.START_COMPACTION, bin_id)

def encode_home() -> bytes:
    """Encode la commande HOME"""
    return struct.pack('<B', MessageType.HOME)

def encode_set_mode(mode: Mode) -> bytes:
    """Encode la commande SET_MODE"""
    return struct.pack('<BB', MessageType.SET_MODE, mode.value)

def encode_test_actuator(actuator: str, value: int, duration_ms: int) -> bytes:
    """Encode la commande TEST_ACTUATOR"""
    actuator_id = {'chariot': 1, 'servo': 2, 'verin': 3}.get(actuator, 0)
    return struct.pack('<BBBhI', MessageType.TEST_ACTUATOR, actuator_id, 0, value, duration_ms)

def encode_set_output(output_id: int, state: bool) -> bytes:
    """Encode la commande SET_OUTPUT"""
    return struct.pack('<BBB', MessageType.SET_OUTPUT, output_id, 1 if state else 0)

def encode_abort_cycle() -> bytes:
    """Encode la commande ABORT_CYCLE"""
    return struct.pack('<B', MessageType.ABORT_CYCLE)

def encode_emergency_stop() -> bytes:
    """Encode la commande EMERGENCY_STOP"""
    return struct.pack('<B', MessageType.EMERGENCY_STOP)

def encode_clear_emergency() -> bytes:
    """Encode la commande CLEAR_EMERGENCY"""
    return struct.pack('<B', MessageType.CLEAR_EMERGENCY)

def encode_read_sensors() -> bytes:
    """Encode la commande READ_SENSORS"""
    return struct.pack('<B', MessageType.READ_SENSORS)

def encode_set_time(epoch: int) -> bytes:
    """Encode la commande SET_TIME"""
    return struct.pack('<BQ', MessageType.SET_TIME, epoch)

def encode_set_led(led_id: int, r: int, g: int, b: int, blink: bool) -> bytes:
    """Encode la commande SET_LED"""
    return struct.pack('<BBBBB?', MessageType.SET_LED, led_id, r, g, b, blink)

def encode_set_charge_port(port_id: int, enable: bool, duration_minutes: int) -> bytes:
    """Encode la commande SET_CHARGE_PORT"""
    return struct.pack('<BB?I', MessageType.SET_CHARGE_PORT, port_id, enable, duration_minutes)

def encode_heartbeat(mode: Mode, cm5_reset_count: int) -> bytes:
    """Encode le heartbeat CM5"""
    return struct.pack('<BBI', MessageType.HEARTBEAT, mode.value, cm5_reset_count)

# ============================================================================
# MESSAGES STAMPLC → CM5
# ============================================================================

def decode_sensor_report(payload: bytes) -> Dict[str, Any]:
    """Décode un SensorReport"""
    # Format simplifié - à adapter selon le vrai Protobuf
    msg_type = payload[0]
    if msg_type != MessageType.SENSOR_REPORT:
        return {}
    
    # Extraction basique des données
    data = {
        'timestamp': struct.unpack('<Q', payload[1:9])[0],
        'bins': [],
        'bus_current_a': 0.0,
        'battery_voltage': 0.0,
        'emergency_active': False,
        'presence_detected': False,
        'temperature_c': 0.0,
        'humidity_pct': 0.0,
        'fault_flags': 0,
        'valid_mask': 0
    }
    
    # Parser les bacs (3 bacs max)
    offset = 9
    for i in range(3):
        if offset + 8 <= len(payload):
            bin_data = struct.unpack('<Bff?', payload[offset:offset+8])
            data['bins'].append({
                'bin_id': bin_data[0],
                'fill_level_pct': bin_data[1],
                'weight_kg': bin_data[2],
                'valid': bin_data[3]
            })
            offset += 8
    
    return data

def decode_activity_status(payload: bytes) -> Dict[str, Any]:
    """Décode un ActivityStatus"""
    msg_type = payload[0]
    if msg_type != MessageType.ACTIVITY_STATUS:
        return {}
    
    return {
        'mode': payload[1] if len(payload) > 1 else Mode.NORMAL,
        'homed': payload[2] if len(payload) > 2 else False,
        'sort_state': payload[3] if len(payload) > 3 else SortState.IDLE,
        'compaction_state': payload[4] if len(payload) > 4 else CompactionState.IDLE,
        'current_bin': payload[5] if len(payload) > 5 else 0,
        'compaction_cycle': payload[6] if len(payload) > 6 else 0,
        'last_sort_result': payload[7] if len(payload) > 7 else SortResult.OK
    }

def decode_alert(payload: bytes) -> Dict[str, Any]:
    """Décode une Alert"""
    msg_type = payload[0]
    if msg_type != MessageType.ALERT:
        return {}
    
    return {
        'severity': payload[1] if len(payload) > 1 else AlertSeverity.INFO,
        'code': payload[2] if len(payload) > 2 else 0,
        'text': payload[3:67].decode('utf-8', errors='ignore').rstrip('\x00') if len(payload) > 3 else ""
    }

def decode_heartbeat(payload: bytes) -> Dict[str, Any]:
    """Décode un heartbeat StamPLC"""
    msg_type = payload[0]
    if msg_type != MessageType.HEARTBEAT:
        return {}
    
    return {
        'emergency_active': payload[1] if len(payload) > 1 else False,
        'autotest_ok': payload[2] if len(payload) > 2 else False,
        'firmware_version': struct.unpack('<I', payload[3:7])[0] if len(payload) > 6 else 0,
        'mode': payload[7] if len(payload) > 7 else Mode.NORMAL
    }

def decode_ack(payload: bytes) -> Dict[str, Any]:
    """Décode un ACK"""
    msg_type = payload[0]
    if msg_type != MessageType.ACK:
        return {}
    
    return {
        'acked_message_id': struct.unpack('<I', payload[1:5])[0] if len(payload) > 4 else 0,
        'status': payload[5] if len(payload) > 5 else AckStatus.ACK_OK
    }