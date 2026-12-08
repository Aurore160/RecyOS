# -*- coding: utf-8 -*-
import logging
import json
from datetime import datetime
from pathlib import Path

class Logger:
    def __init__(self, log_file="data/logs/recos.log"):
        # Crée le dossier s'il n'existe pas
        Path(log_file).parent.mkdir(parents=True, exist_ok=True)
        
        self.logger = logging.getLogger("recos")
        self.logger.setLevel(logging.DEBUG) # Autorise les logs de debug
        
        # Format JSON pour les logs
        class JSONFormatter(logging.Formatter):
            def format(self, record):
                return json.dumps({
                    "timestamp": datetime.fromtimestamp(record.created).isoformat(),
                    "level": record.levelname,
                    "component": getattr(record, "component", "Unknown"),
                    "message": record.getMessage()
                }, ensure_ascii=False)
        
        # Afficher dans la console
        ch = logging.StreamHandler()
        ch.setFormatter(JSONFormatter())
        self.logger.addHandler(ch)
        
        # Afficher aussi dans le fichier
        fh = logging.FileHandler(log_file, encoding="utf-8")
        fh.setFormatter(JSONFormatter())
        self.logger.addHandler(fh)
    
    def debug(self, message, component="Unknown"):
        self.logger.debug(message, extra={"component": component})
    
    def info(self, message, component="Unknown"):
        self.logger.info(message, extra={"component": component})
    
    def warning(self, message, component="Unknown"):
        self.logger.warning(message, extra={"component": component})
    
    def error(self, message, component="Unknown", exc_info=False):
        self.logger.error(message, extra={"component": component}, exc_info=exc_info)

# Instance globale prête à l'emploi
logger = Logger()