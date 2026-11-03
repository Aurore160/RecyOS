import 'package:flutter/material.dart';
import 'dart:async';
import 'dart:math';
import 'result_screen.dart'; // Assure-toi que ce chemin correspond à ton fichier de résultat
import 'unknown_waste_screen.dart';

class UserWasteAnalysisScreen extends StatefulWidget {
  const UserWasteAnalysisScreen({super.key});

  @override
  State<UserWasteAnalysisScreen> createState() =>
      _UserWasteAnalysisScreenState();
}

class _UserWasteAnalysisScreenState extends State<UserWasteAnalysisScreen>
    with SingleTickerProviderStateMixin {
  static const Color _greenPrimary = Color(0xFF00C853);

  late AnimationController _controller;
  late Animation<double> _rotationAnimation;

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

    // Lancer la simulation de l'analyse IA au chargement de l'écran
    _simulateAIAnalysis();
  }

  @override
  void dispose() {
    _controller.dispose();
    _autoAdvanceTimer?.cancel();
    super.dispose();
  }

  // Simulation de la communication avec la borne / le serveur
  Future<void> _simulateAIAnalysis() async {
    // 1. Simuler le temps de traitement de l'IA (entre 2 et 4 secondes)
    final processingTime = 2 + Random().nextInt(3);
    await Future.delayed(Duration(seconds: processingTime));

    if (!mounted) return;

    // 2. Générer un résultat aléatoire pour la simulation
    final wasteTypes = ['Plastique', 'Papier / Carton', 'Non Recyclable'];
    final randomWaste = wasteTypes[Random().nextInt(wasteTypes.length)];

    // Score de confiance aléatoire entre 60% et 99% (pour tester le fallback < 70%)
    final randomConfidence = 0.60 + (Random().nextDouble() * 0.39);

    setState(() {
      _isProcessing = false;
      _wasteType = randomWaste;
      _confidenceScore = randomConfidence;
      _statusMessage = 'Déchet identifié';

      // 3. Vérifier la confiance de l'IA
      if (_confidenceScore! < 0.70) {
        // Confiance trop faible : on affiche le bouton de choix manuel
        _showManualChoice = true;
      } else {
        // Confiance bonne : on programme la redirection automatique dans 5 secondes
        _autoAdvanceTimer = Timer(const Duration(seconds: 5), () {
          if (mounted) {
            _navigateToResult();
          }
        });
      }
    });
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

  // Icône dynamique selon le type de déchet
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
                    Icon(Icons.eco,
                        size: 28, color: Colors.white.withOpacity(0.9)),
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
              // Titre dynamique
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

              // Animation ou Résultat
              if (_isProcessing) ...[
                // Animation de scannage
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
                              Icons.psychology, // Icône représentant l'analyse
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
                // Résultat de l'IA
                Container(
                  padding:
                      const EdgeInsets.symmetric(horizontal: 24, vertical: 20),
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
                              color: _confidenceScore! >= 0.70
                                  ? _greenPrimary
                                  : Colors.orange,
                            ),
                          ),
                        ],
                      ),
                    ],
                  ),
                ),
              ],

              // Bouton de choix manuel (apparaît uniquement si confiance < 70%)
              if (_showManualChoice) ...[
                const SizedBox(height: 30),
                ElevatedButton.icon(
                  onPressed: () {
                    // TODO: Ouvrir un bottom sheet ou une nouvelle page pour que l'utilisateur choisisse
                    // Pour la simulation, on considère que l'utilisateur confirme et on passe à la suite
                    Navigator.pushReplacement(
                      context,
                      MaterialPageRoute(
                        builder: (context) => const ManualChoiceScreen(),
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
                    padding: const EdgeInsets.symmetric(
                        horizontal: 30, vertical: 16),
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

          // Indicateur de progression (disparaît ou se fige une fois l'analyse terminée)
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
            child: _isProcessing
                ? const LinearProgressIndicator(
                    valueColor: AlwaysStoppedAnimation<Color>(Colors.white),
                    backgroundColor: Colors.white24,
                    minHeight: 6,
                  )
                : const SizedBox
                    .shrink(), // On le cache quand c'est fini pour un UI plus propre
          ),
        ],
      ),
    );
  }
}
