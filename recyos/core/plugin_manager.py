# -*- coding: utf-8 -*-
"""
Plugin Manager - Gestion du cycle de vie des plugins

Rôles :
- Charger et démarrer les plugins
- Surveiller leur état
- Gérer les dépendances entre plugins
"""
import asyncio
from typing import Dict, Any, List

from recyos.core.logger import logger
from recyos.core.event_bus import event_bus


class Plugin:
    """Représente un plugin chargé dans le système."""
    def __init__(self, nom: str, instance: Any):
        self.nom = nom
        self.instance = instance
        self.actif = False
        self.date_demarrage = None


class PluginManager:
    def __init__(self):
        self.plugins: Dict[str, Plugin] = {}
        logger.info("Plugin Manager initialisé", component="PluginMgr")
    
    def enregistrer_plugin(self, nom: str, instance: Any) -> None:
        """Enregistre un plugin dans le gestionnaire."""
        self.plugins[nom] = Plugin(nom, instance)
        logger.info(f"Plugin enregistré : {nom}", component="PluginMgr")
    
    async def demarrer_plugin(self, nom: str) -> bool:
        """Démarre un plugin spécifique."""
        if nom not in self.plugins:
            logger.error(f"Plugin inconnu : {nom}", component="PluginMgr")
            return False
        
        plugin = self.plugins[nom]
        
        try:
            # Appelle la méthode demarrer() du plugin si elle existe
            if hasattr(plugin.instance, "demarrer"):
                if asyncio.iscoroutinefunction(plugin.instance.demarrer):
                    await plugin.instance.demarrer()
                else:
                    plugin.instance.demarrer()
            
            plugin.actif = True
            import time
            plugin.date_demarrage = time.time()
            
            logger.info(f"Plugin démarré : {nom}", component="PluginMgr")
            await event_bus.publish("plugin_demarre", {"nom": nom})
            return True
            
        except Exception as e:
            logger.error(f"Erreur au démarrage du plugin {nom} : {e}", component="PluginMgr")
            return False
    
    async def demarrer_tous(self) -> None:
        """Démarre tous les plugins enregistrés."""
        logger.info(f"Démarrage de {len(self.plugins)} plugins...", component="PluginMgr")
        
        for nom in self.plugins:
            await self.demarrer_plugin(nom)
    
    async def arreter_plugin(self, nom: str) -> None:
        """Arrête un plugin spécifique."""
        if nom in self.plugins and self.plugins[nom].actif:
            plugin = self.plugins[nom]
            
            try:
                if hasattr(plugin.instance, "arreter"):
                    if asyncio.iscoroutinefunction(plugin.instance.arreter):
                        await plugin.instance.arreter()
                    else:
                        plugin.instance.arreter()
                
                plugin.actif = False
                logger.info(f"Plugin arrêté : {nom}", component="PluginMgr")
            except Exception as e:
                logger.error(f"Erreur à l'arrêt du plugin {nom} : {e}", component="PluginMgr")
    
    def get_etat_plugins(self) -> List[Dict[str, Any]]:
        """Retourne l'état de tous les plugins."""
        return [
            {
                "nom": nom,
                "actif": plugin.actif,
                "date_demarrage": plugin.date_demarrage
            }
            for nom, plugin in self.plugins.items()
        ]


# Instance globale
plugin_manager = PluginManager()