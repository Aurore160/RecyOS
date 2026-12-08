# -*- coding: utf-8 -*-
"""
Classificateur de déchets - Interface commune pour le vrai modèle TFLite et le simulateur.
"""
import random
from typing import Dict, Optional

class SimulatedClassifier:
    """
    Simulateur de classificateur pour tester le pipeline sans modèle réel.
    Retourne des résultats aléatoires mais réalistes.
    """
    
    TYPES_DECHETS = [
        ("plastique_PET", 0.92),
        ("plastique_HDPE", 0.88),
        ("aluminium", 0.95),
        ("verre", 0.90),
        ("papier", 0.85),
        ("indetectable", 0.30)
    ]
    
    def classifier(self, image_path: Optional[str] = None) -> Dict:
        """
        Simule la classification d'une image.
        
        Args:
            image_path: Chemin vers l'image (ignoré en mode simulation)
            
        Returns:
            Dict avec type, confiance, et poids estimé
        """
        type_dechet, confiance_base = random.choice(self.TYPES_DECHETS)
        
        # Ajoute un peu de variance à la confiance
        confiance = confiance_base + random.uniform(-0.05, 0.05)
        confiance = max(0.0, min(1.0, confiance))  # Clamp entre 0 et 1
        
        # Poids estimé aléatoire (entre 0.1 et 2.0 kg)
        poids_kg = random.uniform(0.1, 2.0)
        
        return {
            "type": type_dechet,
            "confiance": round(confiance, 3),
            "poids_kg": round(poids_kg, 2),
            "bac_id": self._determiner_bac(type_dechet)
        }
    
    def _determiner_bac(self, type_dechet: str) -> int:
        """Détermine dans quel bac le déchet doit aller."""
        if "plastique" in type_dechet:
            return 1
        elif type_dechet == "aluminium":
            return 2
        elif type_dechet == "verre":
            return 3
        else:
            return 4  # Papier ou autres


class TFLiteClassifier:
    """
    Classificateur TFLite réel - À implémenter quand le modèle sera prêt.
    
    Pour l'instant, cette classe lève une erreur si on essaie de l'utiliser.
    """
    
    def __init__(self, model_path: str):
        """
        Charge le modèle TFLite.
        
        Args:
            model_path: Chemin vers le fichier .tflite
        """
        # TODO: Charger le modèle avec tflite-runtime
        # import tflite_runtime.interpreter as tflite
        # self.interpreter = tflite.Interpreter(model_path=model_path)
        # self.interpreter.allocate_tensors()
        
        raise NotImplementedError(
            "Le modèle TFLite n'est pas encore disponible. "
            "Utilisez SimulatedClassifier pour tester."
        )
    
    def classifier(self, image_path: str) -> Dict:
        """
        Classifie une image avec le modèle TFLite.
        
        Args:
            image_path: Chemin vers l'image à analyser
            
        Returns:
            Dict avec type, confiance, poids, et bac_id
        """
        # TODO: Prétraiter l'image, lancer l'inférence, parser le résultat
        raise NotImplementedError("Modèle TFLite non implémenté")


def get_classifier(use_simulation: bool = True, model_path: str = None):
    """
    Factory pour obtenir le bon classificateur.
    
    Args:
        use_simulation: True pour utiliser le simulateur, False pour TFLite
        model_path: Chemin vers le modèle (si use_simulation=False)
        
    Returns:
        Instance du classificateur
    """
    if use_simulation:
        return SimulatedClassifier()
    else:
        return TFLiteClassifier(model_path)