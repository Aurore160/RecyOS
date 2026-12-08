# -*- coding: utf-8 -*-
"""
Protocole de communication CM5 ↔ StamPLC
UART 921600 baud, COBS + Protobuf + CRC-16/CCITT-FALSE
"""
import struct
from typing import Tuple, Optional

# Constantes du protocole
PROTOCOL_VERSION = 3
MAX_PROTOBUF_SIZE = 256
FRAME_DELIMITER = 0x00

def cobs_encode(data: bytes) -> bytes:
    """
    Encode les données avec COBS (Consistent Overhead Byte Stuffing)
    Remplace tous les 0x00 par des codes de longueur
    """
    output = bytearray()
    code_pos = 0
    output.append(0)  # Placeholder pour le premier code
    code = 1
    
    for byte in data:
        if byte == 0:
            output[code_pos] = code
            code_pos = len(output)
            output.append(0)  # Nouveau placeholder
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
    """Décode les données COBS"""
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
    
    # Retirer le dernier 0x00 si présent
    if output and output[-1] == 0:
        output = output[:-1]
    
    return bytes(output)

def crc16_ccitt(data: bytes, crc: int = 0xFFFF) -> int:
    """Calcule le CRC-16/CCITT-FALSE"""
    for byte in data:
        crc ^= (byte << 8)
        for _ in range(8):
            if crc & 0x8000:
                crc = (crc << 1) ^ 0x1021
            else:
                crc <<= 1
            crc &= 0xFFFF
    return crc

def build_frame(message_id: int, session_id: int, uptime_ms: int, payload: bytes) -> bytes:
    """
    Construit une trame complète : 0x00 | COBS(Enveloppe + Payload + CRC) | 0x00
    """
    if len(payload) > MAX_PROTOBUF_SIZE:
        raise ValueError(f"Payload trop grand: {len(payload)} > {MAX_PROTOBUF_SIZE}")
    
    # Enveloppe : protocol_version(1) + message_id(4) + session_id(4) + uptime_ms(8)
    envelope = struct.pack('<BIQQ', PROTOCOL_VERSION, message_id, session_id, uptime_ms)
    
    # Contenu complet : enveloppe + payload
    content = envelope + payload
    
    # Calculer le CRC sur le contenu
    crc = crc16_ccitt(content)
    
    # Ajouter le CRC
    frame_content = content + struct.pack('<H', crc)
    
    # Encoder avec COBS
    cobs_encoded = cobs_encode(frame_content)
    
    # Encadrer avec 0x00
    frame = bytes([FRAME_DELIMITER]) + cobs_encoded + bytes([FRAME_DELIMITER])
    
    return frame

def parse_frame(frame: bytes) -> Optional[dict]:
    """
    Parse une trame reçue du StamPLC
    Retourne None si la trame est invalide
    """
    try:
        # Vérifier les délimiteurs
        if len(frame) < 2 or frame[0] != FRAME_DELIMITER or frame[-1] != FRAME_DELIMITER:
            return None
        
        # Extraire les données COBS
        cobs_data = frame[1:-1]
        
        # Décoder COBS
        decoded = cobs_decode(cobs_data)
        
        # Vérifier la taille minimale (enveloppe + CRC)
        if len(decoded) < 19:  # 1+4+4+8 + 2 (CRC)
            return None
        
        # Extraire l'enveloppe
        protocol_version = decoded[0]
        message_id, session_id, uptime_ms = struct.unpack('<IQQ', decoded[1:17])
        
        # Vérifier le protocol version
        if protocol_version != PROTOCOL_VERSION:
            return None
        
        # Extraire le payload et le CRC
        payload = decoded[17:-2]
        received_crc = struct.unpack('<H', decoded[-2:])[0]
        
        # Vérifier le CRC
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