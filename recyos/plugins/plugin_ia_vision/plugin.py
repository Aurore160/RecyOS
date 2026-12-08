# -*- coding: utf-8 -*-
"""
Plugin IA Vision - Logique principale du plugin.

Écoute l'événement "image_a_analyser" sur l'Event Bus,
lance la classification, et publie le résultat sur "dechet_detecte".
"""
import asyncio
from recyos.core.logger import logger
from recyos.core.event_bus import event_bus
from .classifier import get_classifier

class PluginIAVision:
    def __init__(self, use_simulation: bool = True, model_path: str = None):
        """
        Initialise le plugin IA Vision.
        
        Args:
            use_simulation: True pour tester sans modèle réel
            model_path: Chemin vers le modèle TFLite (si use_simulation=False)
        """
        self.classifier = get_classifier(use_simulation, model_path)
        self.use_simulation = use_simulation
        
        mode = "SIMULATION" if use_simulation else "TFLITE"
        logger.info(f"Plugin IA Vision initialisé en mode {mode}", component="IA")
    
    async def demarrer(self):
        """Démarre le plugin en s'abonnant aux événements."""
        event_bus.subscribe("image_a_analyser", self.sur_image_a_analyser)
        logger.info("Plugin IA Vision en attente d'images à analyser", component="IA")
    
    async def sur_image_a_analyser(self, data):
        """
        Réagit quand une image doit être analysée.
        
        Args:
            data: Dict contenant "image_path" (optionnel en simulation)
        """
        image_path = data.get("image_path")
        
        logger.info(f"Analyse de l'image en cours: {image_path or 'simulation'}", component="IA")
        
        # Simule le temps de traitement (500ms comme dans les specs)
        await asyncio.sleep(0.5)
        
        # Lance la classification
        try:
            resultat = self.classifier.classifier(image_path)
            
            logger.info(
                f"Déchet identifié: {resultat['type']} "
                f"(confiance={resultat['confiance']:.1%}, "
                f"poids={resultat['poids_kg']}kg, "
                f"bac={resultat['bac_id']})",
                component="IA"
            )
            
            # Publie le résultat sur l'Event Bus
            await event_bus.publish("dechet_detecte", resultat)
            
        except Exception as e:
            logger.error(f"Erreur lors de la classification: {e}", component="IA")
            await event_bus.publish("erreur_ia", {"error": str(e)})


# Instance prête à l'emploi (en mode simulation par défaut)
plugin_ia = PluginIAVision(use_simulation=True)