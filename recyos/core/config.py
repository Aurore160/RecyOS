# -*- coding: utf-8 -*-
import yaml
from pathlib import Path

class Config:
    def __init__(self, config_file=None):
        self.local_config_file = None
        if config_file is None:
            # Remonte jusqu'au dossier racine RecyOS
            base_dir = Path(__file__).parent.parent.parent
            config_file = base_dir / "config" / "default_config.yaml"
            self.local_config_file = base_dir / "config" / "local_config.yaml"
        
        self.config_file = Path(config_file)
        self.data = self._load()
    
    def _default(self):
        return {
            "device": {
                "id": "RECY-KIN-001",
                "zone": "gombe-north"
            },
            "m5stack": {
                "uart_port": "/dev/ttyAMA0",
                "baud_rate": 921600
            },
            "recharge": {
                "nombre_ports": 2,
                "cout_par_5min": 20
            }
        }
    
    def _deep_merge(self, base, override):
        """Fusionne récursivement la config par défaut avec la config locale."""
        result = base.copy()
        for key, value in override.items():
            if key in result and isinstance(result[key], dict) and isinstance(value, dict):
                result[key] = self._deep_merge(result[key], value)
            else:
                result[key] = value
        return result

    def _load(self):
        default_data = self._default()
        for config_file in (self.config_file, self.local_config_file):
            if config_file is None or not config_file.exists():
                continue
            try:
                with open(config_file, "r", encoding="utf-8") as f:
                    loaded_data = yaml.safe_load(f)
                    if isinstance(loaded_data, dict):
                        default_data = self._deep_merge(default_data, loaded_data)
            except (OSError, yaml.YAMLError):
                # Une configuration locale invalide ne doit pas empêcher la borne de démarrer.
                continue
        return default_data
    
    def get(self, key, default=None):
        keys = key.split(".")
        value = self.data
        for k in keys:
            if isinstance(value, dict) and k in value:
                value = value[k]
            else:
                return default
        return value

# Instance globale prête à l'emploi
config = Config()
