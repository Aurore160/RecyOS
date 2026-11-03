import 'package:flutter/material.dart';
import 'dart:async';
import 'dart:math';

class CollectorDashboardScreen extends StatefulWidget {
  final String borneId;

  const CollectorDashboardScreen({
    super.key,
    required this.borneId,
  });

  @override
  State<CollectorDashboardScreen> createState() =>
      _CollectorDashboardScreenState();
}

class _CollectorDashboardScreenState extends State<CollectorDashboardScreen> {
  double _cpuUsage = 45.0;
  double _ramUsage = 60.0;
  double _temperature = 42.0;
  double _batteryLevel = 85.0;
  double _healthScore = 92.0;

  Map<String, double> _binLevels = {
    'Plastique': 75.0,
   // 'Metal': 45.0,
    'Papier': 90.0,
    'Autres': 60.0,
  };

  Timer? _sensorTimer;

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _greenLight = Color(0xFFE8F5E9);
  static const Color _redAlert = Color(0xFFEF5350);
  static const Color _orangeWarning = Color(0xFFFFA726);
  static const Color _pinkButton = Color(0xFFF4C2C2);

  @override
  void initState() {
    super.initState();
    _startSensorSimulation();
  }

  @override
  void dispose() {
    _sensorTimer?.cancel();
    super.dispose();
  }

  void _startSensorSimulation() {
    _sensorTimer = Timer.periodic(const Duration(seconds: 3), (timer) {
      setState(() {
        _binLevels.updateAll((key, value) {
          final random = Random();
          final change = random.nextDouble() * 10 - 5;
          return (value + change).clamp(0.0, 100.0);
        });
        _cpuUsage = 30 + Random().nextDouble() * 40;
        _ramUsage = 50 + Random().nextDouble() * 30;
        _temperature = 35 + Random().nextDouble() * 20;
        _batteryLevel = 80 + Random().nextDouble() * 15;
      });
    });
  }

  Color _getBinColor(double level) {
    if (level < 60) return _greenPrimary;
    if (level < 80) return _orangeWarning;
    return _redAlert;
  }

  Color _getDiagnosticColor(double value) {
    if (value < 50) return _greenPrimary;
    if (value < 80) return _orangeWarning;
    return _redAlert;
  }

  void _finishTask() {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Confirmer la fin de tâche'),
        content: const Text('Avez-vous vidé tous les bacs ?'),
        actions: [
          TextButton(
              onPressed: () => Navigator.pop(context),
              child: const Text('Annuler')),
          ElevatedButton(
            onPressed: () {
              Navigator.pop(context);
              Navigator.pop(context);
            },
            style: ElevatedButton.styleFrom(backgroundColor: _greenPrimary),
            child: const Text('Confirmer'),
          ),
        ],
      ),
    );
  }

  void _exitTask() {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Quitter sans terminer'),
        content:
            const Text('Les données actuelles seront envoyées au serveur.'),
        actions: [
          TextButton(
              onPressed: () => Navigator.pop(context),
              child: const Text('Annuler')),
          ElevatedButton(
            onPressed: () {
              Navigator.pop(context);
              Navigator.pop(context);
            },
            style: ElevatedButton.styleFrom(backgroundColor: _pinkButton),
            child: const Text('Quitter'),
          ),
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      body: Column(
        children: [
          // Header avec logo et langue
          Padding(
            padding: const EdgeInsets.fromLTRB(20, 12, 20, 8),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    Icon(Icons.eco, size: 26, color: _greenPrimary),
                    const SizedBox(width: 8),
                    const Text(
                      'Recystation',
                      style: TextStyle(
                        fontSize: 19,
                        fontWeight: FontWeight.w700,
                        color: _greenPrimary,
                      ),
                    ),
                  ],
                ),
                const Row(
                  children: [
                    Text('FR', style: TextStyle(fontWeight: FontWeight.w600)),
                    Text(' | ', style: TextStyle(color: Colors.grey)),
                    Text('LN', style: TextStyle(color: Colors.grey)),
                    Text(' | ', style: TextStyle(color: Colors.grey)),
                    Text('SW', style: TextStyle(color: Colors.grey)),
                  ],
                ),
              ],
            ),
          ),

          // Identité du videur et santé globale sur une même ligne
          Padding(
            padding: const EdgeInsets.fromLTRB(20, 0, 24, 6),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    const Text(
                      'VIDEUR',
                      style: TextStyle(
                        fontSize: 14,
                        fontWeight: FontWeight.bold,
                        color: Colors.grey,
                      ),
                    ),
                    const SizedBox(width: 8),
                    Text(
                      widget.borneId,
                      style: const TextStyle(
                        fontSize: 14,
                        color: Colors.grey,
                      ),
                    ),
                  ],
                ),
                const SizedBox(width: 50),
                Text(
                  'SANTÉ GLOBALE: ${_healthScore.toStringAsFixed(0)}%',
                  style: const TextStyle(
                    fontSize: 14,
                    fontWeight: FontWeight.w600,
                    color: _greenPrimary,
                  ),
                ),
                
                const Icon(Icons.check_circle, color: _greenPrimary, size: 20),
              ],
            ),
          ),

          const Divider(height: 1, thickness: 1),

          // Contenu principal
          Expanded(
            child: Padding(
              padding: const EdgeInsets.all(24),
              child: Row(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  // COLONNE GAUCHE : Diagnostic Rapide
                  Expanded(
                    flex: 1,
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        const SizedBox(height: 20),
                        const Text(
                          'DIAGNOSTIC RAPIDE',
                          style: TextStyle(
                            fontSize: 16,
                            fontWeight: FontWeight.w900,
                            color: Colors.black87,
                          ),
                        ),
                        const SizedBox(height: 16),

                        // Grille 2x2 compacte
                        Expanded(
                          child: Column(
                            children: [
                              Expanded(
                                child: Row(
                                  children: [
                                    Expanded(
                                      child: _buildDiagnosticCard(
                                        icon: Icons.memory,
                                        label: 'CPU',
                                        value: _cpuUsage,
                                        color: _getDiagnosticColor(_cpuUsage),
                                      ),
                                    ),
                                    const SizedBox(width: 10),
                                    Expanded(
                                      child: _buildDiagnosticCard(
                                        icon: Icons.storage,
                                        label: 'RAM',
                                        value: _ramUsage,
                                        color: _getDiagnosticColor(_ramUsage),
                                      ),
                                    ),
                                  ],
                                ),
                              ),
                              const SizedBox(height: 10),
                              Expanded(
                                child: Row(
                                  children: [
                                    Expanded(
                                      child: _buildDiagnosticCard(
                                        icon: Icons.thermostat,
                                        label: 'TEMP.',
                                        value: _temperature,
                                        color:
                                            _getDiagnosticColor(_temperature),
                                      ),
                                    ),
                                    const SizedBox(width: 10),
                                    Expanded(
                                      child: _buildDiagnosticCard(
                                        icon: Icons.battery_charging_full,
                                        label: 'BATTERY',
                                        value: _batteryLevel,
                                        color:
                                            _getDiagnosticColor(_batteryLevel),
                                      ),
                                    ),
                                  ],
                                ),
                              ),
                            ],
                          ),
                        ),
                      ],
                    ),
                  ),

                  const SizedBox(width: 25),

                  // COLONNE DROITE : État des Bacs
                  Expanded(
                    flex: 1,
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        const Text(
                          'ÉTAT DES BACS',
                          style: TextStyle(
                            fontSize: 16,
                            fontWeight: FontWeight.w900,
                            color: Colors.black87,
                          ),
                        ),
                        const SizedBox(height: 16),

                        // Liste des bacs avec barres horizontales
                        Expanded(
                          child: Column(
                            children: _binLevels.entries.map((entry) {
                              return Expanded(
                                child: _buildBinRow(
                                  name: entry.key,
                                  level: entry.value,
                                  color: _getBinColor(entry.value),
                                ),
                              );
                            }).toList(),
                          ),
                        ),

                        const SizedBox(height: 20),

                        // Boutons d'action
                        Row(
                          children: [
                            
                            const SizedBox(width: 18),
                            Expanded(
                              child: _buildActionButton(
                                label: 'TERMINER LA TÂCHE',
                                color: _greenPrimary,
                                textColor: Colors.white,
                                onPressed: _finishTask,
                              ),
                            ),
                            
                            
                            const SizedBox(width: 18),
                            Expanded(
                              child: _buildActionButton(
                                label: 'EXIT',
                                color: const Color.fromARGB(153, 246, 78, 78),
                                textColor: Color.fromARGB(221, 237, 3, 3),
                                onPressed: _exitTask,
                              ),
                            ),
                          ],
                        ),
                      ],
                    ),
                  ),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildDiagnosticCard({
    required IconData icon,
    required String label,
    required double value,
    required Color color,
  }) {
    return Container(
      decoration: BoxDecoration(
        border: Border.all(color: color.withOpacity(0.5), width: 1.5),
        borderRadius: BorderRadius.circular(8),
      ),
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(icon, size: 28, color: color),
          const SizedBox(height: 4),
          Text(
            label,
            style: TextStyle(
              fontSize: 12,
              fontWeight: FontWeight.w600,
              color: color,
            ),
          ),
          Text(
            '${value.toStringAsFixed(0)}%',
            style: TextStyle(
              fontSize: 16,
              fontWeight: FontWeight.bold,
              color: color,
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildBinRow({
    required String name,
    required double level,
    required Color color,
  }) {
    return Container(
      margin: const EdgeInsets.only(bottom: 12),
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
      decoration: BoxDecoration(
        color: Colors.grey[50],
        borderRadius: BorderRadius.circular(8),
      ),
      child: Row(
        children: [
          SizedBox(
            width: 60,
            child: Text(
              name,
              style: const TextStyle(
                fontSize: 14,
                fontWeight: FontWeight.w600,
                color: Colors.black87,
              ),
            ),
          ),
          Expanded(
            child: ClipRRect(
              borderRadius: BorderRadius.circular(6),
              child: LinearProgressIndicator(
                value: level / 100,
                backgroundColor: Colors.grey[300],
                valueColor: AlwaysStoppedAnimation<Color>(color),
                minHeight: 20,
              ),
            ),
          ),
          const SizedBox(width: 12),
          SizedBox(
            width: 50,
            child: Text(
              '${level.toStringAsFixed(1)}%',
              style: TextStyle(
                fontSize: 14,
                fontWeight: FontWeight.bold,
                color: color,
              ),
              textAlign: TextAlign.right,
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildActionButton({
    required String label,
    required Color color,
    required Color textColor,
    Color? borderColor,
    required VoidCallback onPressed,
  }) {
    return ElevatedButton(
      onPressed: onPressed,
      style: ElevatedButton.styleFrom(
        backgroundColor: color,
        foregroundColor: textColor,
        elevation: 0,
        side: borderColor != null
            ? BorderSide(color: borderColor, width: 2)
            : null,
        padding: const EdgeInsets.symmetric(vertical: 12),
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(25),
        ),
      ),
      child: Text(
        label,
        style: const TextStyle(
          fontSize: 14,
          fontWeight: FontWeight.w700,
        ),
      ),
    );
  }
}
