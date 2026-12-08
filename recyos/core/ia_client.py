# -*- coding: utf-8 -*-
import aiohttp
import json
from recyos.core.logger import logger
from recyos.core.config import config

class IAClient:
    def __init__(self):
        self.base_url = config.get("ia.base_url", "http://127.0.0.1:8100")
        self.timeout = aiohttp.ClientTimeout(total=15) # 15 secondes max
        logger.info(f"IA Client initialisé : {self.base_url}", component="IA")

    async def analyser_dechet(self, image_bytes: bytes, depot_id: str, bin_id: str = None, user_id: str = None, corriger_lumiere: bool = False) -> dict:
        contexte = {
            "depot_id": depot_id,
            "bin_id": bin_id or "RECY-KIN-001-BIN-1",
            "user_id": user_id
        }
        
        data = aiohttp.FormData()
        data.add_field('image', image_bytes, filename='capture.jpg', content_type='image/jpeg')
        data.add_field('contexte', json.dumps(contexte))
        data.add_field('corriger_lumiere', str(corriger_lumiere).lower())

        try:
            async with aiohttp.ClientSession(timeout=self.timeout) as session:
                async with session.post(f"{self.base_url}/analyser", data=data) as response:
                    if response.status == 200:
                        result = await response.json()
                        payload = result.get("payload", {})
                        observations = payload.get("observations", {})
                        
                        return {
                            "status": "ok",
                            "scenario": observations.get("scenario", "AUCUNE_DETECTION"),
                            "data": result,
                            "depot_id": depot_id
                        }
                    elif response.status == 413:
                        return {"status": "erreur", "code": "IMAGE_TROP_LOURDE", "message": "Image > 12 Mo"}
                    elif response.status == 503:
                        return {"status": "erreur", "code": "MODELE_INDISPONIBLE", "message": "Plugin IA non chargé"}
                    elif response.status == 400:
                        err_data = await response.json()
                        return {"status": "erreur", "code": err_data.get("code", "CONTEXTE_INVALIDE"), "message": err_data.get("message", "Erreur d'appel")}
                    else:
                        return {"status": "erreur", "code": "ERREUR_HTTP", "message": f"Code HTTP {response.status}"}
        except aiohttp.ClientError as e:
            logger.error(f"Erreur de connexion au plugin IA: {e}", component="IA")
            return {"status": "erreur", "code": "CONNEXION_ECHOUEE", "message": "Impossible de contacter le service IA"}
        except Exception as e:
            logger.error(f"Erreur inattendue lors de l'analyse IA: {e}", component="IA")
            return {"status": "erreur", "code": "ERREUR_INTERNE", "message": str(e)}

ia_client = IAClient()