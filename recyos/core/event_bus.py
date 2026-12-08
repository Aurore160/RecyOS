# -*- coding: utf-8 -*-
import asyncio

class EventBus:
    def __init__(self):
        # Dictionnaire qui stocke les abonnements : { "nom_evenement": [liste_de_fonctions] }
        self.subscribers = {}
    
    def subscribe(self, event_name, callback):
        """Abonne une fonction (callback) à un événement"""
        if event_name not in self.subscribers:
            self.subscribers[event_name] = []
        self.subscribers[event_name].append(callback)
    
    async def publish(self, event_name, data=None):
        """Envoie un événement à toutes les fonctions abonnées"""
        if event_name not in self.subscribers:
            return
        
        for callback in self.subscribers[event_name]:
            try:
                # Si la fonction est asynchrone, on l'attend (await)
                if asyncio.iscoroutinefunction(callback):
                    await callback(data)
                else:
                    # Sinon on l'appelle normalement
                    callback(data)
            except Exception as e:
                print(f"ERREUR dans le subscriber de '{event_name}': {e}")

# On crée une instance prête à l'emploi
event_bus = EventBus()