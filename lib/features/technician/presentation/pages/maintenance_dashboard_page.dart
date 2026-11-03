import 'package:flutter/material.dart';
import 'tests_screen.dart';
import 'logs_screen.dart';
import 'config_screen.dart';
import 'dart:async';
import 'dart:math';

class TechnicianDashboardScreen extends StatefulWidget {
  final String borneId;
  final String technicianName;

  const TechnicianDashboardScreen({
    super.key,
    required this.borneId,
    required this.technicianName,
  });

  @override
  State<TechnicianDashboardScreen> createState() =>
      _TechnicianDashboardScreenState();
}

class _TechnicianDashboardScreenState extends State<TechnicianDashboardScreen> {
  double _cpuUsage = 75.0;
  double _ramUsage = 56.0;
  double _temperature = 54.0;
  double _batteryLevel = 91.0;
  double _healthScore = 92.0;

  Map<String, double> _binLevels = {
    'Plastique': 75.2,
    'Papier': 92.2,
    'Autres': 55.5,
  };

  Timer? _sensorTimer;

  static const Color _greenPrimary = Color(0xFF00C853);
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
          final change = Random().nextDouble() * 10 - 5;
          return (value + change).clamp(0.0, 100.0);
        });
        _cpuUsage = (30 + Random().nextDouble() * 40).clamp(0, 100);
        _ramUsage = (50 + Random().nextDouble() * 30).clamp(0, 100);
        _temperature = (35 + Random().nextDouble() * 20).clamp(0, 100);
        _batteryLevel = (80 + Random().nextDouble() * 15).clamp(0, 100);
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

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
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

          // Santé Globale et Info
          Padding(
            padding: const EdgeInsets.fromLTRB(20, 0, 24, 6),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    const Text(
                      'MAINTENANCE',
                      style: TextStyle(
                        fontSize: 14,
                        fontWeight: FontWeight.bold,
                        color: Colors.grey,
                      ),
                    ),
                    const SizedBox(width: 8),
                    Text(
                      widget.borneId,
                      style: const TextStyle(fontSize: 14, color: Colors.grey),
                    ),
                  ],
                ),
                Row(
                  children: [
                    Text(
                      'SANTÉ GLOBALE: ${_healthScore.toStringAsFixed(0)}%',
                      style: const TextStyle(
                        fontSize: 14,
                        fontWeight: FontWeight.w600,
                        color: _greenPrimary,
                      ),
                    ),
                    const SizedBox(width: 8),
                    const Icon(Icons.check_circle, color: _greenPrimary, size: 20),
                  ],
                ),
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
                  // COLONNE GAUCHE : Diagnostic Rapide (Graphiques Circulaires)
                  Expanded(
                    flex: 1,
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        const Text(
                          'DIAGNOSTIC RAPIDE',
                          style: TextStyle(
                            fontSize: 16,
                            fontWeight: FontWeight.w900,
                            color: Colors.black87,
                          ),
                        ),
                        const SizedBox(height: 24),
                        Expanded(
                          child: Column(
                            children: [
                              Expanded(
                                child: Row(
                                  children: [
                                    Expanded(
                                      child: _buildCircularDiagnostic(
                                        label: 'CPU',
                                        value: _cpuUsage,
                                        color: _getDiagnosticColor(_cpuUsage),
                                      ),
                                    ),
                                    Expanded(
                                      child: _buildCircularDiagnostic(
                                        label: 'RAM',
                                        value: _ramUsage,
                                        color: _getDiagnosticColor(_ramUsage),
                                      ),
                                    ),
                                  ],
                                ),
                              ),
                              const SizedBox(height: 20),
                              Expanded(
                                child: Row(
                                  children: [
                                    Expanded(
                                      child: _buildCircularDiagnostic(
                                        label: 'TEMP.',
                                        value: _temperature,
                                        color: _getDiagnosticColor(_temperature),
                                      ),
                                    ),
                                    Expanded(
                                      child: _buildCircularDiagnostic(
                                        label: 'BATTERY',
                                        value: _batteryLevel,
                                        color: _getDiagnosticColor(_batteryLevel),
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

                  const SizedBox(width: 40),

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
                        const SizedBox(height: 24),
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

                        const SizedBox(height: 30),

                        // Boutons d'action (Positionnement corrigé)
                        Row(
                          children: [
                            Expanded(
                              child: _buildActionButton(
                                label: 'TESTS',
                                color: Colors.white,
                                textColor: _greenPrimary,
                                borderColor: _greenPrimary,
                                onPressed: () => Navigator.push(
                                  context,
                                  MaterialPageRoute(
                                    builder: (context) => const TechnicianTestsScreen(),
                                  ),
                                ),
                              ),
                            ),
                            const SizedBox(width: 12),
                            Expanded(
                              child: _buildActionButton(
                                label: 'LOGS',
                                color: _greenPrimary,
                                textColor: Colors.white,
                                onPressed: () => Navigator.push(
                                  context,
                                  MaterialPageRoute(
                                    builder: (context) => const TechnicianLogsScreen(),
                                  ),
                                ),
                              ),
                            ),
                            const SizedBox(width: 12),
                            Expanded(
                              child: _buildActionButton(
                                label: 'CONFIG',
                                color: Colors.white,
                                textColor: _greenPrimary,
                                borderColor: _greenPrimary,
                                onPressed: () => Navigator.push(
                                  context,
                                  MaterialPageRoute(
                                    builder: (context) => const TechnicianConfigScreen(),
                                  ),
                                ),
                              ),
                            ),
                            const SizedBox(width: 12),
                            Expanded(
                              child: _buildActionButton(
                                label: 'EXIT',
                                color: const Color.fromARGB(153, 246, 78, 78),
                                textColor: Color.fromARGB(221, 237, 3, 3),
                                onPressed: () => Navigator.pop(context),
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

  Widget _buildCircularDiagnostic({
    required String label,
    required double value,
    required Color color,
  }) {
    return Column(
      mainAxisAlignment: MainAxisAlignment.center,
      children: [
        Stack(
          alignment: Alignment.center,
          children: [
            SizedBox(
              width: 90,
              height: 90,
              child: CircularProgressIndicator(
                value: value / 100,
                backgroundColor: color.withOpacity(0.15),
                valueColor: AlwaysStoppedAnimation<Color>(color),
                strokeWidth: 8,
              ),
            ),
            Text(
              '${value.toStringAsFixed(0)}%',
              style: TextStyle(
                fontSize: 20,
                fontWeight: FontWeight.bold,
                color: color,
              ),
            ),
          ],
        ),
        const SizedBox(height: 12),
        Text(
          label,
          style: const TextStyle(
            fontSize: 14,
            fontWeight: FontWeight.w700,
            color: Colors.black87,
          ),
        ),
      ],
    );
  }

  Widget _buildBinRow({
    required String name,
    required double level,
    required Color color,
  }) {
    return Container(
      margin: const EdgeInsets.only(bottom: 16),
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
      decoration: BoxDecoration(
        color: Colors.grey[50],
        borderRadius: BorderRadius.circular(12),
        border: Border.all(color: Colors.grey[200]!),
      ),
      child: Row(
        children: [
          SizedBox(
            width: 70,
            child: Text(
              name,
              style: const TextStyle(
                fontSize: 15,
                fontWeight: FontWeight.w700,
                color: Colors.black87,
              ),
            ),
          ),
          Expanded(
            child: ClipRRect(
              borderRadius: BorderRadius.circular(8),
              child: LinearProgressIndicator(
                value: level / 100,
                backgroundColor: Colors.grey[300],
                valueColor: AlwaysStoppedAnimation<Color>(color),
                minHeight: 16,
              ),
            ),
          ),
          const SizedBox(width: 16),
          SizedBox(
            width: 55,
            child: Text(
              '${level.toStringAsFixed(1)}%',
              style: TextStyle(
                fontSize: 15,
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
        side: borderColor != null ? BorderSide(color: borderColor, width: 2) : null,
        padding: const EdgeInsets.symmetric(vertical: 14),
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(30),
        ),
      ),
      child: Text(
        label,
        style: const TextStyle(
          fontSize: 15,
          fontWeight: FontWeight.w800,
          letterSpacing: 0.5,
        ),
      ),
    );
  }
}