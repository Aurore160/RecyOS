# -*- coding: utf-8 -*-
import cv2
import time
from recyos.core.logger import logger

class CameraManager:
    def __init__(self):
        self.cap = None
        self._init_camera()

    def _init_camera(self):
        try:
            # 0 est la webcam par défaut. Sur Raspberry Pi, cela peut être 0 ou /dev/video0
            self.cap = cv2.VideoCapture(1)
            if not self.cap.isOpened():
                logger.error("Impossible d'ouvrir la caméra (index 0)", component="Camera")
            else:
                # Temps pour l'auto-focus et l'exposition
                time.sleep(1.5)
                logger.info("Caméra initialisée avec succès", component="Camera")
        except Exception as e:
            logger.error(f"Erreur initialisation caméra: {e}", component="Camera")

    def capturer_image_bytes(self) -> bytes:
        if not self.cap or not self.cap.isOpened():
            logger.error("Caméra non disponible pour la capture", component="Camera")
            return b""
        
        try:
            ret, frame = self.cap.read()
            if not ret or frame is None:
                logger.error("Échec de la lecture de la frame caméra", component="Camera")
                return b""
            
            # Encoder en JPEG (qualité 85% pour rester sous les 12 Mo)
            _, buffer = cv2.imencode('.jpg', frame, [int(cv2.IMWRITE_JPEG_QUALITY), 85])
            logger.info(f"Image capturée: {len(buffer)} bytes", component="Camera")
            return buffer.tobytes()
        except Exception as e:
            logger.error(f"Erreur capture image: {e}", component="Camera")
            return b""

    def release(self):
        if self.cap and self.cap.isOpened():
            self.cap.release()
            logger.info("Caméra libérée", component="Camera")

camera_manager = CameraManager()