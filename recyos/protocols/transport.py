# protocols/transport.py
import struct
from typing import Optional, Type, TypeVar
from google.protobuf.message import Message
from . import contrat_pb2  

# ============================================================
# UTILITAIRES COBS & CRC-16
# ============================================================

def cobs_encode(data: bytes) -> bytes:
    output = bytearray()
    code_pos = 0
    output.append(0)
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

def crc16_ccitt(data: bytes, crc: int = 0xFFFF) -> int:
    for byte in data:
        crc ^= (byte << 8)
        for _ in range(8):
            if crc & 0x8000:
                crc = (crc << 1) ^ 0x1021
            else:
                crc <<= 1
            crc &= 0xFFFF
    return crc

# ============================================================
# ENCODAGE / DÉCODAGE DES TRAMES
# ============================================================

T = TypeVar('T', bound=Message)

def encode_frame(envelope: contrat_pb2.Envelope) -> bytes:
    """
    Encode un message Envelope Protobuf en trame série :
    0x00 | COBS(Protobuf + CRC-16) | 0x00
    """
    protobuf_bytes = envelope.SerializeToString()
    crc = crc16_ccitt(protobuf_bytes)
    
    # Assembler les données à encoder avec COBS
    payload_with_crc = protobuf_bytes + struct.pack('<H', crc)
    cobs_encoded = cobs_encode(payload_with_crc)
    
    # Encadrer avec les délimiteurs 0x00
    return b'\x00' + cobs_encoded + b'\x00'

def decode_frame(raw_bytes: bytes) -> Optional[contrat_pb2.Envelope]:
    """
    Décode une trame série brute en message Envelope Protobuf.
    Retourne None si la trame est invalide (mauvais CRC, COBS corrompu, etc.)
    """
    if len(raw_bytes) < 2 or raw_bytes[0] != 0x00 or raw_bytes[-1] != 0x00:
        return None
    
    try:
        cobs_data = raw_bytes[1:-1]
        decoded = cobs_decode(cobs_data)
        
        if len(decoded) < 2: # Au moins 2 octets pour le CRC
            return None
            
        protobuf_bytes = decoded[:-2]
        received_crc = struct.unpack('<H', decoded[-2:])[0]
        
        # Vérification du CRC
        calculated_crc = crc16_ccitt(protobuf_bytes)
        if received_crc != calculated_crc:
            return None # CRC invalide, on ignore silencieusement
            
        envelope = contrat_pb2.Envelope()
        envelope.ParseFromString(protobuf_bytes)
        return envelope
        
    except Exception:
        # Erreur de parsing COBS ou Protobuf
        return None

def create_envelope(message_id: int, session_id: int, uptime_ms: int, payload_message: Message) -> contrat_pb2.Envelope:
    """
    Helper pour créer facilement une Enveloppe avec le bon payload.
    """
    envelope = contrat_pb2.Envelope()
    envelope.protocol_version = 3
    envelope.message_id = message_id
    envelope.session_id = session_id
    envelope.device_uptime_ms = uptime_ms
    
    # Mapper le type de message au bon champ 'oneof' de l'enveloppe
    if isinstance(payload_message, contrat_pb2.Command):
        envelope.command.CopyFrom(payload_message)
    elif isinstance(payload_message, contrat_pb2.Heartbeat):
        envelope.heartbeat.CopyFrom(payload_message)
    elif isinstance(payload_message, contrat_pb2.Ack):
        envelope.ack.CopyFrom(payload_message)
    elif isinstance(payload_message, contrat_pb2.SensorReport):
        envelope.sensor_report.CopyFrom(payload_message)
    elif isinstance(payload_message, contrat_pb2.ActivityStatus):
        envelope.activity_status.CopyFrom(payload_message)
    elif isinstance(payload_message, contrat_pb2.Alert):
        envelope.alert.CopyFrom(payload_message)
    else:
        raise ValueError("Type de payload non supporté dans l'enveloppe")
        
    return envelope