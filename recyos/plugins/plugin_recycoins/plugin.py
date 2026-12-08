# -*- coding: utf-8 -*-
"""
Plugin RecyCoins - Logique de récompense des citoyens

Rôles :
- Écouter les dépôts de déchets détectés par l'IA
- Calculer les RecyCoins selon le type et le poids
- Publier les récompenses attribuées
- Enregistrer les transactions dans le Storage Manager
"""
import asyncio
from typing import Dict, Any

from recyos.core.logger import logger
from recyos.core.event_bus import event_bus
from recyos.core.config import config


class PluginRecyCoins:
    def __init__(self):
        # Tarifs par type de déchet (RecyCoins par kg)
        self.tarifs = {
            "plastique_PET": 20,
            "plastique_HDPE": 18,
            "aluminium": 35,
            "verre": 10,
            "papier": 8,
            "organique": 5,
            "indetectable": 0
        }
        
        # Bonus pour bon tri (confiance IA > 90%)
        self.bonus_confiance = 1.2
        
        # Malus pour confiance faible (entre 70% et 80%)
        self.malus_confiance = 0.8
        
        logger.info("Plugin RecyCoins initialisé", component="RecyCoins")
    
    async def demarrer(self):
        """Démarre le plugin en s'abonnant aux événements."""
        event_bus.subscribe("dechet_detecte", self.sur_dechet_detecte)
        event_bus.subscribe("utilisateur_connecte", self.sur_utilisateur_connecte)
        logger.info("Plugin RecyCoins en attente de dépôts", component="RecyCoins")
    
    async def sur_utilisateur_connecte(self, data: Dict[str, Any]):
        """Réagit quand un utilisateur se connecte."""
        user_id = data.get("user_id")
        solde = data.get("recycoins_balance", 0)
        logger.info(
            f"Utilisateur {user_id} connecté avec {solde} RecyCoins",
            component="RecyCoins"
        )
    
    async def sur_dechet_detecte(self, data: Dict[str, Any]):
        """
        Calcule et attribue les RecyCoins quand un déchet est détecté.
        """
        type_dechet = data.get("type", "indetectable")
        poids_kg = data.get("poids_kg", 0.5)
        confiance = data.get("confiance", 0.5)
        
        # 1. Récupère l'utilisateur connecté
        from recyos.core.auth_manager import auth_manager
        session = auth_manager.get_session()
        
        if not session:
            logger.warning("Aucun utilisateur connecté, RecyCoins non attribués", component="RecyCoins")
            return
        
        user_id = session["user_id"]
        
        # 2. Calcule les RecyCoins de base
        tarif_kg = self.tarifs.get(type_dechet, 0)
        recycoins_base = poids_kg * tarif_kg
        
        # 3. Applique les modificateurs selon la confiance IA
        if confiance >= 0.90:
            multiplicateur = self.bonus_confiance
            logger.info("Bonus de confiance appliqué (+20%)", component="RecyCoins")
        elif confiance < 0.80:
            multiplicateur = self.malus_confiance
            logger.info("Malus de confiance appliqué (-20%)", component="RecyCoins")
        else:
            multiplicateur = 1.0
        
        recycoins_finaux = round(recycoins_base * multiplicateur, 1)
        
        # 4. Vérifie que le déchet est recyclable
        if tarif_kg == 0:
            logger.info(
                f"Déchet non-recyclable ou indétectable, 0 RecyCoins attribués",
                component="RecyCoins"
            )
            await event_bus.publish("recycoins_attribues", {
                "user_id": user_id,
                "recycoins": 0,
                "raison": "Déchet non-recyclable"
            })
            return
        
        # 5. Attribue les RecyCoins
        logger.info(
            f"Attribution de {recycoins_finaux} RecyCoins à {user_id} "
            f"({type_dechet}, {poids_kg}kg, confiance {confiance:.1%})",
            component="RecyCoins"
        )
        
        # 6. Enregistre la transaction localement
        try:
            from recyos.core.storage_manager import storage
            storage.enregistrer_transaction(
                type_transaction="recycoins_attribues",
                user_id=user_id,
                data={
                    "type_dechet": type_dechet,
                    "poids_kg": poids_kg,
                    "confiance": confiance,
                    "recycoins": recycoins_finaux
                }
            )
        except Exception as e:
            logger.error(f"Erreur enregistrement transaction : {e}", component="RecyCoins")
        
        # 7. Publie l'événement pour l'UI et le cloud
        await event_bus.publish("recycoins_attribues", {
            "user_id": user_id,
            "recycoins": recycoins_finaux,
            "type_dechet": type_dechet,
            "poids_kg": poids_kg
        })
        
        # 8. Propose la recharge après le dépôt
        try:
            from recyos.core.recharge_manager import recharge_manager
            await recharge_manager.proposer_recharge_apres_depot(user_id, recycoins_finaux)
        except Exception:
            pass


# Instance globale
plugin_recycoins = PluginRecyCoins()