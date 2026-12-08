# -*- coding: utf-8 -*-
"""
Storage Manager - Gestion robuste de la base de données SQLite locale (Offline-First).
Aligné sur le Contrat API et la Spec CM5 v0.7.
"""
import sqlite3
import json
import time
from pathlib import Path
from typing import List, Dict, Any, Optional
from recyos.core.logger import logger
from recyos.core.config import config

class StorageManager:
    def __init__(self, db_path: str = "data/recos.db"):
        Path(db_path).parent.mkdir(parents=True, exist_ok=True)
        self.db_path = db_path
        self.conn = None
        self._init_db()
        logger.info(f"Storage Manager initialisé (DB: {db_path})", component="Storage")
    
    def _init_db(self):
        self.conn = sqlite3.connect(self.db_path, check_same_thread=False)
        self.conn.row_factory = sqlite3.Row
        
        # CRITIQUE : Mode WAL pour survivre aux coupures de courant (Spec RecyOS §11.2)
        self.conn.execute("PRAGMA journal_mode=WAL;")
        self.conn.execute("PRAGMA synchronous=NORMAL;")
        
        cursor = self.conn.cursor()
        
        # 1. Transactions (dépôts, recharges, actions sociales, événements MQTT)
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS transactions (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                timestamp REAL NOT NULL,
                type TEXT NOT NULL,
                user_id TEXT,
                data TEXT,
                synced INTEGER DEFAULT 0,
                message_id TEXT UNIQUE
            )
        """)
        
        # 2. Cache Utilisateurs (Pour authentification hors ligne)
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS local_users_cache (
                user_id TEXT PRIMARY KEY,
                user_name TEXT,
                last_known_balance REAL,
                last_seen REAL NOT NULL
            )
        """)

        # 3. Sessions en attente (Charge USB, Vidage) - Pour résilience
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS pending_sessions (
                session_code TEXT PRIMARY KEY,
                user_id TEXT,
                port_id INTEGER,
                started_at REAL,
                duration_minutes INTEGER,
                recycoins_deducted REAL,
                status TEXT DEFAULT 'active'
            )
        """)

        # 4. Logs Système (Batch 5 min)
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS system_logs (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                timestamp REAL NOT NULL,
                level TEXT NOT NULL,
                component TEXT NOT NULL,
                message TEXT,
                synced INTEGER DEFAULT 0
            )
        """)

        # 5. Métriques Système (Télémétrie 15 min)
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS system_metrics (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                timestamp REAL NOT NULL,
                cpu_usage REAL,
                ram_usage REAL,
                temperature REAL,
                synced INTEGER DEFAULT 0
            )
        """)
        
        self.conn.commit()
        self.nettoyer_donnees_anciennes()
        logger.info("Tables de la base de données créées/vérifiées (Mode WAL activé)", component="Storage")

    def mettre_en_cache_utilisateur(self, user_id: str, user_name: str, solde: float):
        cursor = self.conn.cursor()
        cursor.execute("""
            INSERT OR REPLACE INTO local_users_cache (user_id, user_name, last_known_balance, last_seen)
            VALUES (?, ?, ?, ?)
        """, (user_id, user_name, solde, time.time()))
        self.conn.commit()

    def get_utilisateur_cache(self, user_id: str) -> Optional[Dict[str, Any]]:
        cursor = self.conn.cursor()
        thirty_days_ago = time.time() - (30 * 24 * 3600)
        cursor.execute("""
            SELECT user_id, user_name, last_known_balance FROM local_users_cache 
            WHERE user_id = ? AND last_seen > ?
        """, (user_id, thirty_days_ago))
        row = cursor.fetchone()
        return {"user_id": row[0], "user_name": row[1], "last_known_balance": row[2]} if row else None

    def enregistrer_transaction(self, type_transaction: str, user_id: Optional[str], data: Dict, message_id: Optional[str] = None) -> int:
        cursor = self.conn.cursor()
        cursor.execute("""
            INSERT INTO transactions (timestamp, type, user_id, data, synced, message_id)
            VALUES (?, ?, ?, ?, 0, ?)
        """, (time.time(), type_transaction, user_id, json.dumps(data), message_id))
        self.conn.commit()
        return cursor.lastrowid

    def get_transactions_non_synced(self) -> List[Dict]:
        cursor = self.conn.cursor()
        cursor.execute("SELECT id, timestamp, type, user_id, data, message_id FROM transactions WHERE synced = 0 ORDER BY timestamp ASC")
        return [{"id": row["id"], "timestamp": row["timestamp"], "type": row["type"], "user_id": row["user_id"], "data": json.loads(row["data"]), "message_id": row["message_id"]} for row in cursor.fetchall()]

    def marquer_transaction_synced(self, transaction_id: int):
        cursor = self.conn.cursor()
        cursor.execute("UPDATE transactions SET synced = 1 WHERE id = ?", (transaction_id,))
        self.conn.commit()

    def supprimer_transaction(self, transaction_id: int):
        cursor = self.conn.cursor()
        cursor.execute("DELETE FROM transactions WHERE id = ?", (transaction_id,))
        self.conn.commit()

    def enregistrer_session(self, session_code: str, user_id: str, port_id: int, duration: int, recycoins: float):
        cursor = self.conn.cursor()
        cursor.execute("""
            INSERT OR REPLACE INTO pending_sessions (session_code, user_id, port_id, started_at, duration_minutes, recycoins_deducted, status)
            VALUES (?, ?, ?, ?, ?, ?, 'active')
        """, (session_code, user_id, port_id, time.time(), duration, recycoins))
        self.conn.commit()

    def get_session(self, session_code: str) -> Optional[Dict]:
        cursor = self.conn.cursor()
        cursor.execute("SELECT * FROM pending_sessions WHERE session_code = ?", (session_code,))
        row = cursor.fetchone()
        return dict(row) if row else None

    def update_session_status(self, session_code: str, status: str):
        cursor = self.conn.cursor()
        cursor.execute("UPDATE pending_sessions SET status = ? WHERE session_code = ?", (status, session_code))
        self.conn.commit()

    def enregistrer_log(self, level: str, component: str, message: str):
        cursor = self.conn.cursor()
        cursor.execute("INSERT INTO system_logs (timestamp, level, component, message, synced) VALUES (?, ?, ?, ?, 0)", (time.time(), level, component, message))
        self.conn.commit()

    def enregistrer_metrique(self, cpu: float, ram: float, temp: float):
        cursor = self.conn.cursor()
        cursor.execute("INSERT INTO system_metrics (timestamp, cpu_usage, ram_usage, temperature, synced) VALUES (?, ?, ?, ?, 0)", (time.time(), cpu, ram, temp))
        self.conn.commit()

    def nettoyer_donnees_anciennes(self, jours_retention: int = 7): # Spec v0.7: 7 jours
        cutoff_time = time.time() - (jours_retention * 24 * 3600)
        cursor = self.conn.cursor()
        
        cursor.execute("DELETE FROM transactions WHERE synced = 1 AND timestamp < ?", (cutoff_time,))
        cursor.execute("DELETE FROM system_logs WHERE synced = 1 AND timestamp < ?", (cutoff_time,))
        cursor.execute("DELETE FROM system_metrics WHERE synced = 1 AND timestamp < ?", (cutoff_time,))
        cursor.execute("DELETE FROM local_users_cache WHERE last_seen < ?", (cutoff_time,))
        cursor.execute("DELETE FROM pending_sessions WHERE started_at < ? AND status != 'active'", (cutoff_time,))
        
        self.conn.commit()
        logger.info(f"Nettoyage des données de plus de {jours_retention} jours effectué", component="Storage")

    def close(self):
        if self.conn:
            self.conn.close()

storage = StorageManager()