# -*- coding: utf-8 -*-
"""
Camera Streamer - Streaming vidéo optimisé pour le technicien (Low RAM)
"""
import asyncio
import cv2
import base64
import numpy as np
from typing import Optional, Callable
from recyos.core.logger import logger

class CameraStreamer:
    def __init__(self, camera_index: int = 1, resolution: tuple = (640, 480)): # Résolution réduite pour économiser la RAM
        self.camera_index = camera_index
        self.resolution = resolution
        self.cap: Optional[cv2.VideoCapture] = None
        self.is_streaming = False
        self.frame_callback: Optional[Callable] = None
        self._stream_task: Optional[asyncio.Task] = None
        
    def initialize(self) -> bool:
        try:
            self.cap = cv2.VideoCapture(self.camera_index)
            if not self.cap.isOpened():
                logger.error(f"Impossible d'ouvrir la caméra {self.camera_index}", component="CameraStreamer")
                return False
            
            self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, self.resolution[0])
            self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, self.resolution[1])
            self.cap.set(cv2.CAP_PROP_BUFFERSIZE, 1) # Garde uniquement la dernière frame en mémoire
            
            for _ in range(3):
                self.cap.read()
            
            logger.info(f"Caméra {self.camera_index} initialisée: {self.resolution}", component="CameraStreamer")
            return True
        except Exception as e:
            logger.error(f"Erreur initialisation caméra: {e}", component="CameraStreamer")
            return False
    
    def capture_frame(self) -> Optional[bytes]:
        if not self.cap or not self.cap.isOpened():
            return None
        
        ret, frame = self.cap.read()
        if not ret or frame is None:
            return None
        
        # ✅ OPTIMISATION CRITIQUE : Qualité JPEG à 50 pour réduire drastiquement la taille et la RAM
        _, buffer = cv2.imencode('.jpg', frame, [cv2.IMWRITE_JPEG_QUALITY, 50])
        return buffer.tobytes()
    
    def capture_frame_with_analysis(self, ia_client) -> dict:
        frame_bytes = self.capture_frame()
        if not frame_bytes:
            return {"status": "error", "message": "Impossible de capturer l'image"}
        
        nparr = np.frombuffer(frame_bytes, np.uint8)
        frame = cv2.imdecode(nparr, cv2.IMREAD_COLOR)
        
        import uuid
        depot_id = f"test_tech_{uuid.uuid4().hex[:8]}"
        
        loop = asyncio.new_event_loop()
        asyncio.set_event_loop(loop)
        try:
            result = loop.run_until_complete(
                ia_client.analyser_dechet(
                    image_bytes=frame_bytes,
                    depot_id=depot_id,
                    bin_id="TEST_TECHNICIEN",
                    user_id="technicien_test"
                )
            )
        finally:
            loop.close()
        
        if result["status"] == "ok":
            detections = result.get("data", {}).get("payload", {}).get("detections", [])
            for det in detections:
                bbox = det.get("bbox_image", [0, 0, 0, 0])
                classe = det.get("classe", "inconnu")
                confiance = det.get("confiance", 0.0)
                confiante = det.get("confiante", False)
                
                x1, y1, x2, y2 = bbox
                color = (0, 255, 0) if confiante else (0, 0, 255)
                cv2.rectangle(frame, (x1, y1), (x2, y2), color, 2)
                cv2.putText(frame, f"{classe} {confiance*100:.0f}%", 
                           (x1, max(y1 - 10, 20)), 
                           cv2.FONT_HERSHEY_SIMPLEX, 0.6, color, 2)
        
        # Qualité 60 pour l'image annotée (un peu plus propre pour l'affichage statique)
        _, buffer_annotated = cv2.imencode('.jpg', frame, [cv2.IMWRITE_JPEG_QUALITY, 60])
        
        return {
            "status": "ok",
            "analysis": result,
            "annotated_image": base64.b64encode(buffer_annotated.tobytes()).decode('utf-8')
        }
    
    async def start_streaming(self, callback: Callable):
        if not self.cap:
            if not self.initialize():
                return
        
        self.frame_callback = callback
        self.is_streaming = True
        
        async def _stream_loop():
            while self.is_streaming:
                frame_bytes = self.capture_frame()
                if frame_bytes and self.frame_callback:
                    frame_b64 = base64.b64encode(frame_bytes).decode('utf-8')
                    await self.frame_callback(frame_b64)
                
                # ✅ OPTIMISATION : 0.2s = 5 FPS. Suffisant pour un diagnostic, divise la charge par 2
                await asyncio.sleep(0.2)  
        
        self._stream_task = asyncio.create_task(_stream_loop())
        logger.info("Streaming caméra démarré (5 FPS, Low Quality)", component="CameraStreamer")
    
    def stop_streaming(self):
        self.is_streaming = False
        if self._stream_task:
            self._stream_task.cancel()
        logger.info("Streaming caméra arrêté", component="CameraStreamer")
    
    def release(self):
        self.stop_streaming()
        if self.cap:
            self.cap.release()
            self.cap = None
        logger.info("Caméra libérée", component="CameraStreamer")

# Instance globale
camera_streamer = CameraStreamer()