import 'package:flutter/material.dart';
import 'dart:async';
import 'result_screen.dart';
import 'unknown_waste_screen.dart'; // Ton import d'origine conservé
import '../../../../recos_service.dart';

class UserWasteAnalysisScreen extends StatefulWidget {
  const UserWasteAnalysisScreen({super.key});

  @override
  State<UserWasteAnalysisScreen> createState() => _UserWasteAnalysisScreenState();
}

class _UserWasteAnalysisScreenState extends State<UserWasteAnalysisScreen>
    with SingleTickerProviderStateMixin {
  static const Color _greenPrimary = Color(0xFF00C853);

  late AnimationController _controller;
  late Animation<double> _rotationAnimation;

  final RecyOSService _recyService = RecyOSService();
  StreamSubscription<Map<String, dynamic>>? _messageSubscription;

  // États de l'analyse
  bool _isProcessing = true;
  String _statusMessage = 'Scannage du déchet en cours...';
  String? _wasteType;
  double? _confidenceScore;
  bool _showManualChoice = false;
  Timer? _autoAdvanceTimer;

  @override
  void initState() {
    super.initState();
    _controller = AnimationController(
      duration: const Duration(seconds: 2),
      vsync: this,
    )..repeat();

    _rotationAnimation = Tween<double>(begin: 0, end: 1).animate(_controller);

    // 1. Demander au système de démarrer l'analyse
    _recyService.sendAction("START_WASTE_ANALYSIS", {
      "timestamp": DateTime.now().toIso8601String(),
    });

    // 2. Écouter la réponse du système (Corrigé pour correspondre aux logs RecyOS)
    _messageSubscription = _recyService.messageStream.listen((data) {
      if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
        final etat = data['data']['etat'].toString();

        if (etat == 'ANALYZING') {
          if (mounted) {
            setState(() {
              _statusMessage = 'Analyse en cours...';
            });
          }
        } else if (etat == 'REWARDING') {
          final contexte = data['data']['contexte'] ?? {};
          final dechet = contexte['dechet'] ?? {};
          final detectedWaste = dechet['type'] ?? 'Inconnu';
          final confidence = (dechet['confiance'] ?? 0.0).toDouble();

          if (mounted) {
            setState(() {
              _isProcessing = false;
              _wasteType = detectedWaste;
              _confidenceScore = confidence;
              _statusMessage = 'Déchet identifié';

              if (_confidenceScore! < 0.70) {
                _showManualChoice = true;
              } else {
                _autoAdvanceTimer = Timer(const Duration(seconds: 2), () {
                  if (mounted) {
                    _navigateToResult();
                  }
                });
              }
            });
          }
        }
      }
    });
  }

  @override
  void dispose() {
    _controller.dispose();
    _autoAdvanceTimer?.cancel();
    _messageSubscription?.cancel();
    super.dispose();
  }

  void _navigateToResult() {
    Navigator.pushReplacement(
      context,
      MaterialPageRoute(
        builder: (context) => WasteResultScreen(
          wasteType: _wasteType ?? 'Inconnu',
          confidence: _confidenceScore ?? 0.0,
        ),
      ),
    );
  }

  IconData _getWasteIcon(String type) {
    switch (type) {
      case 'Plastique':
        return Icons.water_drop;
      case 'Papier / Carton':
        return Icons.description;
      default:
        return Icons.block;
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: _greenPrimary,
      body: Column(
        children: [
          // Header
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
                      style: TextStyle(
                        fontSize: 22,
                        fontWeight: FontWeight.w800,
                        color: Colors.white,
                      ),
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

          const Spacer(),

          // Contenu central
          Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              Text(
                _statusMessage,
                style: const TextStyle(
                  fontSize: 28,
                  fontWeight: FontWeight.bold,
                  color: Colors.white,
                ),
                textAlign: TextAlign.center,
              ),
              const SizedBox(height: 40),

              if (_isProcessing) ...[
                AnimatedBuilder(
                  animation: _rotationAnimation,
                  builder: (context, child) {
                    return Transform.rotate(
                      angle: _rotationAnimation.value * 2 * 3.14159,
                      child: Container(
                        width: 180,
                        height: 180,
                        decoration: BoxDecoration(
                          color: Colors.white.withOpacity(0.2),
                          shape: BoxShape.circle,
                          border: Border.all(
                            color: Colors.white.withOpacity(0.5),
                            width: 4,
                          ),
                        ),
                        child: Stack(
                          alignment: Alignment.center,
                          children: [
                            Container(
                              width: 140,
                              height: 140,
                              decoration: BoxDecoration(
                                color: Colors.white.withOpacity(0.3),
                                shape: BoxShape.circle,
                              ),
                            ),
                            const Icon(
                              Icons.psychology,
                              size: 120,
                              color: Colors.white,
                            ),
                          ],
                        ),
                      ),
                    );
                  },
                ),
              ] else ...[
                Container(
                  padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 20),
                  decoration: BoxDecoration(
                    color: Colors.white,
                    borderRadius: BorderRadius.circular(20),
                    boxShadow: [
                      BoxShadow(
                        color: Colors.black.withOpacity(0.15),
                        blurRadius: 15,
                        offset: const Offset(0, 8),
                      ),
                    ],
                  ),
                  child: Row(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      Container(
                        padding: const EdgeInsets.all(16),
                        decoration: BoxDecoration(
                          color: _greenPrimary.withOpacity(0.1),
                          borderRadius: BorderRadius.circular(16),
                        ),
                        child: Icon(
                          _getWasteIcon(_wasteType!),
                          color: _greenPrimary,
                          size: 40,
                        ),
                      ),
                      const SizedBox(width: 20),
                      Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          const Text(
                            'DÉCHET DÉTECTÉ',
                            style: TextStyle(
                              fontSize: 12,
                              color: Colors.black54,
                              fontWeight: FontWeight.w600,
                              letterSpacing: 1,
                            ),
                          ),
                          const SizedBox(height: 4),
                          Text(
                            _wasteType!.toUpperCase(),
                            style: const TextStyle(
                              fontSize: 24,
                              fontWeight: FontWeight.bold,
                              color: Colors.black87,
                            ),
                          ),
                          const SizedBox(height: 4),
                          Text(
                            'Confiance IA: ${(_confidenceScore! * 100).toStringAsFixed(1)}%',
                            style: TextStyle(
                              fontSize: 14,
                              fontWeight: FontWeight.w600,
                              color: _confidenceScore! >= 0.70 ? _greenPrimary : Colors.orange,
                            ),
                          ),
                        ],
                      ),
                    ],
                  ),
                ),
              ],

              if (_showManualChoice) ...[
                const SizedBox(height: 30),
                ElevatedButton.icon(
                  onPressed: () {
                    Navigator.pushReplacement(
                      context,
                      MaterialPageRoute(
                        builder: (context) => ManualChoiceScreen(), // Note: Vérifie que ManualChoiceScreen est bien accessible via tes imports
                      ),
                    );
                  },
                  icon: const Icon(Icons.edit_note, size: 24),
                  label: const Text(
                    'CHOIX MANUEL',
                    style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                  ),
                  style: ElevatedButton.styleFrom(
                    backgroundColor: Colors.white,
                    foregroundColor: Colors.black87,
                    padding: const EdgeInsets.symmetric(horizontal: 30, vertical: 16),
                    shape: RoundedRectangleBorder(
                      borderRadius: BorderRadius.circular(30),
                    ),
                    elevation: 4,
                  ),
                ),
                const SizedBox(height: 10),
                const Text(
                  'L\'IA n\'est pas sûre. Veuillez confirmer le type de déchet.',
                  style: TextStyle(
                    fontSize: 14,
                    color: Colors.white70,
                    fontStyle: FontStyle.italic,
                  ),
                  textAlign: TextAlign.center,
                ),
              ],
            ],
          ),

          const Spacer(),

          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
            child: _isProcessing
                ? const LinearProgressIndicator(
                    valueColor: AlwaysStoppedAnimation<Color>(Colors.white),
                    backgroundColor: Colors.white24,
                    minHeight: 6,
                  )
                : const SizedBox.shrink(),
          ),
        ],
      ),
    );
  }
}