import 'package:flutter/material.dart';
import 'dart:async';
import '../../../screens/home_screen.dart';
import '../../../../recos_service.dart';

class ChargingActiveScreen extends StatefulWidget {
  final int portId;
  final String portType;
  final int durationMinutes;

  const ChargingActiveScreen({
    super.key,
    required this.portId,
    required this.portType,
    required this.durationMinutes,
  });

  @override
  State<ChargingActiveScreen> createState() => _ChargingActiveScreenState();
}

class _ChargingActiveScreenState extends State<ChargingActiveScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _redAlert = Color(0xFFEF5350);
  static const Color _orangeWarning = Color(0xFFFFA726);

  final RecyOSService _recyService = RecyOSService();
  StreamSubscription<Map<String, dynamic>>? _messageSubscription;

  late int _remainingSeconds;
  late Timer _localTimer;
  bool _isCharging = true;

  @override
  void initState() {
    super.initState();
    _remainingSeconds = widget.durationMinutes * 60;

    _localTimer = Timer.periodic(const Duration(seconds: 1), (timer) {
      if (_remainingSeconds > 0 && _isCharging) {
        setState(() {
          _remainingSeconds--;
        });
      } else if (_remainingSeconds == 0) {
        _chargingComplete();
      }
    });

    _messageSubscription = _recyService.messageStream.listen((data) {
      if (data['type'] == 'CHARGING_UPDATE' && data['data'] != null) {
        if (mounted) {
          setState(() {
            _remainingSeconds = data['data']['remaining_seconds'];
          });
        }
      } else if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
        final etat = data['data']['etat'].toString();
        if (etat == 'CHARGING_ABORTED') {
          _chargingComplete();
        }
      }
    });
  }

  @override
  void dispose() {
    _localTimer.cancel();
    _messageSubscription?.cancel();
    super.dispose();
  }

  Color _getGaugeColor(double progress) {
    if (progress > 0.50) return Colors.white;
    if (progress > 0.25) return _orangeWarning;
    return _redAlert;
  }

  void _chargingComplete() {
    if (_isCharging) {
      setState(() {
        _isCharging = false;
      });
      _localTimer.cancel();

      if (mounted) {
        showDialog(
          context: context,
          barrierDismissible: false,
          builder: (context) => AlertDialog(
            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(20)),
            content: Column(
              mainAxisSize: MainAxisSize.min,
              children: [
                Icon(Icons.power_off, size: 60, color: _redAlert),
                const SizedBox(height: 16),
                const Text(
                  'Charge Terminée',
                  style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold),
                ),
                const SizedBox(height: 8),
                Text('Le port ${widget.portId} a été désactivé.', style: const TextStyle(fontSize: 14)),
              ],
            ),
            actions: [
              ElevatedButton(
                onPressed: () {
                  Navigator.pop(context);
                  Navigator.popUntil(context, (route) => route.isFirst);
                },
                style: ElevatedButton.styleFrom(
                  backgroundColor: _greenPrimary,
                  foregroundColor: Colors.white,
                  padding: const EdgeInsets.symmetric(horizontal: 30, vertical: 12),
                ),
                child: const Text('OK'),
              ),
            ],
          ),
        );
      }
    }
  }

  void _cancelCharging() {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(20)),
        title: const Text('Arrêter la charge ?'),
        content: const Text('Voulez-vous vraiment arrêter la charge en cours ?\nLe port sera désactivé.'),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context),
            child: const Text('Non'),
          ),
          ElevatedButton(
            onPressed: () {
              Navigator.pop(context);
              setState(() {
                _isCharging = false;
              });
              _localTimer.cancel();

              _recyService.sendAction("DEACTIVATE_CHARGING_PORT", {"port_id": widget.portId});

              if (mounted) {
                ScaffoldMessenger.of(context).showSnackBar(
                  const SnackBar(content: Text('Port désactivé avec succès'), backgroundColor: _greenPrimary),
                );
                Navigator.popUntil(context, (route) => route.isFirst);
              }
            },
            style: ElevatedButton.styleFrom(
              backgroundColor: _redAlert,
              foregroundColor: Colors.white,
              padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 12),
            ),
            child: const Text('Oui, arrêter'),
          ),
        ],
      ),
    );
  }

  String _formatTime(int totalSeconds) {
    final minutes = totalSeconds ~/ 60;
    final seconds = totalSeconds % 60;
    return '${minutes.toString().padLeft(2, '0')}:${seconds.toString().padLeft(2, '0')}';
  }

  @override
  Widget build(BuildContext context) {
    final totalSeconds = widget.durationMinutes * 60;
    final progress = _remainingSeconds / totalSeconds;
    final currentColor = _isCharging ? _getGaugeColor(progress) : _redAlert;

    return Scaffold(
      backgroundColor: _greenPrimary,
      body: Column(
        children: [
          Padding(
            padding: const EdgeInsets.fromLTRB(20, 12, 20, 8),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    Icon(Icons.eco, size: 28, color: Colors.white.withOpacity(0.9)),
                    const SizedBox(width: 8),
                    const Text(
                      'Recystation',
                      style: TextStyle(fontSize: 22, fontWeight: FontWeight.w800, color: Colors.white),
                    ),
                  ],
                ),
                const Row(
                  children: [
                    Text('FR', style: TextStyle(color: Colors.white70)),
                    Text(' | ', style: TextStyle(color: Colors.white54)),
                    Text('LN', style: TextStyle(color: Colors.white54)),
                    Text(' | ', style: TextStyle(color: Colors.white54)),
                    Text('SW', style: TextStyle(color: Colors.white54)),
                  ],
                ),
              ],
            ),
          ),

          const Divider(height: 1, thickness: 1, color: Colors.white24),

          Expanded(
            child: SingleChildScrollView(
              padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 20),
              child: Column(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  const SizedBox(height: 20),
                  const Text(
                    'Charge en Cours',
                    style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: Colors.white),
                  ),
                  const SizedBox(height: 8),
                  Text(
                    'Port ${widget.portId} - ${widget.portType}',
                    style: TextStyle(fontSize: 16, color: Colors.white.withOpacity(0.8)),
                  ),
                  const SizedBox(height: 40),

                  Stack(
                    alignment: Alignment.center,
                    children: [
                      SizedBox(
                        width: 220,
                        height: 220,
                        child: CircularProgressIndicator(
                          value: progress,
                          backgroundColor: Colors.white.withOpacity(0.2),
                          valueColor: AlwaysStoppedAnimation<Color>(currentColor),
                          strokeWidth: 16,
                          strokeCap: StrokeCap.round,
                        ),
                      ),
                      Column(
                        mainAxisSize: MainAxisSize.min,
                        children: [
                          Icon(
                            _isCharging ? Icons.battery_charging_full : Icons.battery_alert,
                            size: 50,
                            color: currentColor,
                          ),
                          const SizedBox(height: 12),
                          Text(
                            _formatTime(_remainingSeconds),
                            style: TextStyle(
                              fontSize: 42,
                              fontWeight: FontWeight.bold,
                              color: currentColor,
                              fontFeatures: const [FontFeature.tabularFigures()],
                            ),
                          ),
                          const SizedBox(height: 4),
                          Text(
                            _isCharging ? 'TEMPS RESTANT' : 'TERMINÉ',
                            style: TextStyle(
                              fontSize: 14,
                              color: currentColor.withOpacity(0.9),
                              fontWeight: FontWeight.w600,
                              letterSpacing: 1.5,
                            ),
                          ),
                        ],
                      ),
                    ],
                  ),

                  const SizedBox(height: 40),

                  Container(
                    width: double.infinity,
                    padding: const EdgeInsets.all(16),
                    margin: const EdgeInsets.symmetric(horizontal: 20),
                    decoration: BoxDecoration(
                      color: Colors.white.withOpacity(0.15),
                      borderRadius: BorderRadius.circular(16),
                    ),
                    child: const Row(
                      children: [
                        Icon(Icons.info_outline, color: Colors.white, size: 24),
                        SizedBox(width: 12),
                        Expanded(
                          child: Text(
                            'Vous pouvez quitter cet écran. La charge continuera en arrière-plan et d\'autres utilisateurs peuvent utiliser la borne.',
                            style: TextStyle(fontSize: 14, color: Colors.white, height: 1.4),
                          ),
                        ),
                      ],
                    ),
                  ),

                  const SizedBox(height: 40),

                  Row(
                    children: [
                      Expanded(
                        child: ElevatedButton.icon(
                          onPressed: _isCharging ? _cancelCharging : null,
                          icon: const Icon(Icons.power_off, size: 20),
                          label: const Text(
                            'ARRÊTER',
                            style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                          ),
                          style: ElevatedButton.styleFrom(
                            backgroundColor: _isCharging ? _redAlert : Colors.grey,
                            foregroundColor: Colors.white,
                            padding: const EdgeInsets.symmetric(vertical: 16),
                            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(30)),
                          ),
                        ),
                      ),
                      const SizedBox(width: 16),
                      Expanded(
                        child: ElevatedButton.icon(
                          onPressed: () {
                            Navigator.pushReplacement(
                              context,
                              MaterialPageRoute(builder: (context) => const HomeScreen()),
                            );
                          },
                          icon: const Icon(Icons.home, size: 20),
                          label: const Text(
                            'QUITTER',
                            style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                          ),
                          style: ElevatedButton.styleFrom(
                            backgroundColor: Colors.white,
                            foregroundColor: _greenPrimary,
                            padding: const EdgeInsets.symmetric(vertical: 16),
                            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(30)),
                          ),
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 20),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }
}