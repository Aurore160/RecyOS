import 'dart:async';
import 'package:flutter/material.dart';
import 'tests_screen.dart';
import 'logs_screen.dart';
import 'config_screen.dart';
import '../../../../recos_service.dart';

class TechnicianDashboardScreen extends StatefulWidget {
  final String borneId;
  final String technicianName;

  const TechnicianDashboardScreen({
    super.key,
    required this.borneId,
    required this.technicianName,
  });

  @override
  State<TechnicianDashboardScreen> createState() => _TechnicianDashboardScreenState();
}

class _TechnicianDashboardScreenState extends State<TechnicianDashboardScreen> {
  final RecyOSService _recyService = RecyOSService();
  StreamSubscription? _dashboardSubscription; // ✅ Pour éviter le crash

  double _cpuUsage = 0.0;
  double _ramUsage = 0.0;
  double _temperature = 0.0;
  double _batteryLevel = 0.0;
  double _healthScore = 0.0;

  Map<String, double> _binLevels = {
    'Plastique': 0.0,
    'Papier': 0.0,
    'Non-recyclable': 0.0,
  };

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _redAlert = Color(0xFFEF5350);
  static const Color _orangeWarning = Color(0xFFFFA726);

  @override
  void initState() {
    super.initState();
    _recyService.sendAction("REQUEST_DASHBOARD_DATA", {"borne_id": widget.borneId});

    _dashboardSubscription = _recyService.messageStream.listen((data) {
      if (data['type'] == 'DASHBOARD_UPDATE' && data['data'] != null) {
        if (!mounted) return; // ✅ Sécurité anti-crash
        setState(() {
          final d = data['data'];
          _healthScore = (d['health_score'] ?? 0.0).toDouble();
          _cpuUsage = (d['cpu_usage'] ?? 0.0).toDouble();
          _ramUsage = (d['ram_usage'] ?? 0.0).toDouble();
          _temperature = (d['temperature'] ?? 0.0).toDouble();
          _batteryLevel = (d['battery_level'] ?? 0.0).toDouble();
          
          // ✅ Filtrage strict pour n'afficher QUE les 3 bacs demandés
          if (d['bin_levels'] != null) {
            final levels = d['bin_levels'] as Map<String, dynamic>;
            _binLevels = {
              'Plastique': (levels['Plastique'] ?? 0.0).toDouble(),
              'Papier': (levels['Papier'] ?? 0.0).toDouble(),
              'Non-recyclable': (levels['Non-recyclable'] ?? 0.0).toDouble(),
            };
          }
        });
      }
    });
  }

  @override
  void dispose() {
    _dashboardSubscription?.cancel(); // ✅ Annulation propre
    super.dispose();
  }

  void _sendTechnicianAction(String actionName) {
    _recyService.sendAction(actionName, {
      "borne_id": widget.borneId,
      "technician_name": widget.technicianName,
      "timestamp": DateTime.now().toIso8601String(),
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
          Padding(
            padding: const EdgeInsets.fromLTRB(20, 12, 20, 8),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    const Icon(Icons.eco, size: 26, color: _greenPrimary),
                    const SizedBox(width: 8),
                    const Text('Recystation', style: TextStyle(fontSize: 19, fontWeight: FontWeight.w700, color: _greenPrimary)),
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

          Padding(
            padding: const EdgeInsets.fromLTRB(20, 0, 24, 6),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    Text(widget.technicianName, style: const TextStyle(fontSize: 16, fontWeight: FontWeight.bold, color: Colors.black87)),
                    const SizedBox(width: 12),
                    const Text('•', style: TextStyle(fontSize: 16, color: Colors.grey)),
                    const SizedBox(width: 12),
                    Text(widget.borneId, style: const TextStyle(fontSize: 14, color: Colors.grey)),
                  ],
                ),
                Row(
                  children: [
                    Text('SANTÉ: ${_healthScore.toStringAsFixed(0)}%', style: const TextStyle(fontSize: 14, fontWeight: FontWeight.w600, color: _greenPrimary)),
                    const SizedBox(width: 8),
                    const Icon(Icons.check_circle, color: _greenPrimary, size: 20),
                  ],
                ),
              ],
            ),
          ),
          const Divider(height: 1, thickness: 1),

          Expanded(
            child: Padding(
              padding: const EdgeInsets.all(24),
              child: Row(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Expanded(
                    flex: 1,
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        const SizedBox(height: 20),
                        const Text('DIAGNOSTIC RAPIDE', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w900, color: Colors.black87)),
                        const SizedBox(height: 24),
                        Expanded(
                          child: Column(
                            children: [
                              Expanded(
                                child: Row(
                                  children: [
                                    Expanded(child: _buildCircularDiagnostic(label: 'CPU', value: _cpuUsage, color: _getDiagnosticColor(_cpuUsage))),
                                    const SizedBox(width: 16), // ✅ Plus d'espace
                                    Expanded(child: _buildCircularDiagnostic(label: 'RAM', value: _ramUsage, color: _getDiagnosticColor(_ramUsage))),
                                  ],
                                ),
                              ),
                              const SizedBox(height: 24), // ✅ Plus d'espace
                              Expanded(
                                child: Row(
                                  children: [
                                    Expanded(child: _buildCircularDiagnostic(label: 'TEMP.', value: _temperature, color: _getDiagnosticColor(_temperature))),
                                    const SizedBox(width: 16), // ✅ Plus d'espace
                                    Expanded(child: _buildCircularDiagnostic(label: 'BATTERY', value: _batteryLevel, color: _getDiagnosticColor(_batteryLevel))),
                                  ],
                                ),
                              ),
                            ],
                          ),
                        ),
                      ],
                    ),
                  ),
                  const SizedBox(width: 32), // ✅ Plus d'espace entre les colonnes
                  Expanded(
                    flex: 1,
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        const SizedBox(height: 20),
                        const Text('ÉTAT DES BACS', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w900, color: Colors.black87)),
                        const SizedBox(height: 24),
                        Expanded(
                          child: ListView(
                            children: _binLevels.entries.map((entry) {
                              return _buildBinRow(name: entry.key, level: entry.value, color: _getBinColor(entry.value));
                            }).toList(),
                          ),
                        ),
                        const SizedBox(height: 24),
                        Row(
                          children: [
                            Expanded(
                              child: _buildActionButton(
                                label: 'TESTS',
                                color: Colors.white,
                                textColor: _greenPrimary,
                                borderColor: _greenPrimary,
                                onPressed: () {
                                  _sendTechnicianAction("TECHNICIAN_RUN_TESTS");
                                  Navigator.push(context, MaterialPageRoute(builder: (context) => const TechnicianTestsScreen()));
                                },
                              ),
                            ),
                            const SizedBox(width: 12),
                            Expanded(
                              child: _buildActionButton(
                                label: 'LOGS',
                                color: _greenPrimary,
                                textColor: Colors.white,
                                onPressed: () {
                                  _sendTechnicianAction("TECHNICIAN_REQUEST_LOGS");
                                  Navigator.push(context, MaterialPageRoute(builder: (context) => const TechnicianLogsScreen()));
                                },
                              ),
                            ),
                            const SizedBox(width: 12),
                            Expanded(
                              child: _buildActionButton(
                                label: 'CONFIG',
                                color: Colors.white,
                                textColor: _greenPrimary,
                                borderColor: _greenPrimary,
                                onPressed: () {
                                  _sendTechnicianAction("TECHNICIAN_UPDATE_CONFIG");
                                  Navigator.push(context, MaterialPageRoute(builder: (context) => const TechnicianConfigScreen()));
                                },
                              ),
                            ),
                            const SizedBox(width: 12),
                            Expanded(
                              child: _buildActionButton(
                                label: 'EXIT',
                                color: const Color.fromARGB(153, 246, 78, 78),
                                textColor: const Color.fromARGB(221, 237, 3, 3),
                                onPressed: () {
                                  _sendTechnicianAction("TECHNICIAN_EXIT");
                                  Navigator.popUntil(context, (route) => route.isFirst);
                                },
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

  Widget _buildCircularDiagnostic({required String label, required double value, required Color color}) {
    return Column(
      mainAxisAlignment: MainAxisAlignment.center,
      children: [
        Stack(
          alignment: Alignment.center,
          children: [
            SizedBox(
              width: 95, // ✅ Légèrement plus grand pour mieux respirer
              height: 95,
              child: CircularProgressIndicator(
                value: value > 100 ? 1.0 : value / 100,
                backgroundColor: color.withOpacity(0.15),
                valueColor: AlwaysStoppedAnimation<Color>(color),
                strokeWidth: 8,
              ),
            ),
            Text('${value.toStringAsFixed(0)}%', style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold, color: color)),
          ],
        ),
        const SizedBox(height: 12),
        Text(label, style: const TextStyle(fontSize: 14, fontWeight: FontWeight.w700, color: Colors.black87)),
      ],
    );
  }

  Widget _buildBinRow({required String name, required double level, required Color color}) {
    return Padding(
      padding: const EdgeInsets.only(bottom: 28), // ✅ Beaucoup plus d'espace entre les bacs
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Text(name, style: const TextStyle(fontSize: 15, fontWeight: FontWeight.w700, color: Colors.black87)),
              Text('${level.toStringAsFixed(1)}%', style: TextStyle(fontSize: 15, fontWeight: FontWeight.bold, color: color)),
            ],
          ),
          const SizedBox(height: 8),
          ClipRRect(
            borderRadius: BorderRadius.circular(10), // ✅ Barre plus arrondie
            child: LinearProgressIndicator(
              value: level > 100 ? 1.0 : level / 100, 
              backgroundColor: Colors.grey[200], 
              valueColor: AlwaysStoppedAnimation<Color>(color), 
              minHeight: 24, // ✅ Barre plus épaisse pour mieux "respirer"
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildActionButton({required String label, required Color color, required Color textColor, Color? borderColor, required VoidCallback onPressed}) {
    return ElevatedButton(
      onPressed: onPressed,
      style: ElevatedButton.styleFrom(
        backgroundColor: color,
        foregroundColor: textColor,
        elevation: 0,
        side: borderColor != null ? BorderSide(color: borderColor, width: 2) : null,
        padding: const EdgeInsets.symmetric(vertical: 16),
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(30)),
      ),
      child: Text(label, style: const TextStyle(fontSize: 15, fontWeight: FontWeight.w800, letterSpacing: 0.5)),
    );
  }
}