import 'dart:async';
import 'dart:convert';
import 'package:web_socket_channel/web_socket_channel.dart';
import 'package:web_socket_channel/status.dart' as status;

enum ConnectionStatus { disconnected, connecting, connected, offline_mode }

class RecyOSService {
  // 1. SINGLETON : Garantit qu'il n'y a qu'une seule instance de connexion dans toute l'app
  static final RecyOSService _instance = RecyOSService._internal();
  factory RecyOSService() => _instance;
  RecyOSService._internal(); // Constructeur privé

  // URL de connexion (127.0.0.1 pour le test local, sera le même sur la Raspberry Pi)
  final String wsUrl = "ws://127.0.0.1:8765"; 
  
  // Token d'authentification envoyé au premier message
  final String _authToken = "recy_ui_secret_token_2026"; 

  WebSocketChannel? _channel;
  Timer? _reconnectTimer;
  int _reconnectAttempts = 0;
  final int _maxReconnectAttempts = 10;

  // Contrôleurs de flux pour informer l'UI des changements d'état et des messages
  final StreamController<ConnectionStatus> _statusController = StreamController<ConnectionStatus>.broadcast();
  final StreamController<Map<String, dynamic>> _messageController = StreamController<Map<String, dynamic>>.broadcast();

  Stream<ConnectionStatus> get statusStream => _statusController.stream;
  Stream<Map<String, dynamic>> get messageStream => _messageController.stream;

  ConnectionStatus _currentStatus = ConnectionStatus.disconnected;

  // ============================================================
  // CONNEXION
  // ============================================================
  void connect() {
    if (_currentStatus == ConnectionStatus.connected || _currentStatus == ConnectionStatus.connecting) return;

    _updateStatus(ConnectionStatus.connecting);
    print("🔌 Tentative de connexion à RecyOS sur $wsUrl ...");

    try {
      _channel = WebSocketChannel.connect(Uri.parse(wsUrl));

      _channel!.stream.listen(
        (message) {
          print("📩 BRUT REÇU DU SERVEUR : $message"); 
          _handleMessage(message);
        },
        onError: (error) {
          print("❌ Erreur WebSocket: $error");
          _handleDisconnect();
        },
        onDone: () {
          print("⚠️ Connexion WebSocket fermée par le serveur.");
          _handleDisconnect();
        },
        cancelOnError: false, // Ne pas tuer le stream en cas d'erreur unique
      );

      // Envoi du token d'authentification dès la connexion établie
      _sendAuthMessage();

      _updateStatus(ConnectionStatus.connected);
      _reconnectAttempts = 0; 
      print("✅ Connecté à RecyOS avec succès !");
    } catch (e) {
      print("❌ Échec de la connexion : $e");
      _handleError(e);
    }
  }

  // ============================================================
  // ENVOI DE DONNÉES
  // ============================================================
  void _sendAuthMessage() {
    final authMessage = jsonEncode({
      "type": "AUTH",
      "token": _authToken,
    });
    print("📤 ENVOI AUTH : $authMessage");
    _channel?.sink.add(authMessage);
  }

  void sendAction(String action, Map<String, dynamic> payload) {
    if (_currentStatus != ConnectionStatus.connected) {
      print("⚠️ Impossible d'envoyer l'action '$action'. État actuel : $_currentStatus");
      return;
    }

    final message = jsonEncode({
      "type": "ACTION",
      "action": action,
      "payload": payload,
      "timestamp": DateTime.now().toIso8601String(),
    });
    
    print("📤 ENVOI VERS SERVEUR : $message"); 
    _channel?.sink.add(message);
  }

  // ============================================================
  // RÉCEPTION DE DONNÉES
  // ============================================================
  void _handleMessage(dynamic message) {
    try {
      print("🔄 Tentative de décryptage JSON : $message");
      final data = jsonDecode(message) as Map<String, dynamic>;
      print("✅ JSON Décrypté avec succès : $data"); 
      
      if (!data.containsKey('type')) {
        print("⚠️ Message ignoré : pas de clé 'type'");
        return;
      }
      
      _messageController.add(data);
    } catch (e) {
      print("⛔ ERREUR FATALE de parsing JSON : $e");
      print("Le message reçu était : $message");
    }
  }

  // ============================================================
  // GESTION DES ERREURS ET DÉCONNEXIONS
  // ============================================================
  void _handleError(dynamic error) {
    print("❌ Erreur WebSocket: $error");
    _handleDisconnect();
  }

  void _handleDisconnect() {
    _updateStatus(ConnectionStatus.disconnected);
    _channel?.sink.close(status.goingAway);
    _channel = null;

    if (_reconnectAttempts < _maxReconnectAttempts) {
      _reconnectAttempts++;
      final delay = Duration(seconds: _reconnectAttempts * 2); 
      print("🔄 Reconnexion dans ${delay.inSeconds}s... (Tentative $_reconnectAttempts/$_maxReconnectAttempts)");
      
      _reconnectTimer = Timer(delay, () {
        if (_reconnectAttempts >= _maxReconnectAttempts) {
          _updateStatus(ConnectionStatus.offline_mode);
          print("⚠️ Mode dégradé (Offline-First) activé.");
        } else {
          connect();
        }
      });
    }
  }

  void _updateStatus(ConnectionStatus newStatus) {
    if (_currentStatus != newStatus) {
      _currentStatus = newStatus;
      if (!_statusController.isClosed) {
        _statusController.add(newStatus);
      }
    }
  }

  // ============================================================
  // NETTOYAGE
  // ============================================================
  void dispose() {
    _reconnectTimer?.cancel();
    _channel?.sink.close();
    _statusController.close();
    _messageController.close();
  }
}