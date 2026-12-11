import 'package:flutter/material.dart';
import 'result_screen.dart';
import '../../../../recos_service.dart';

class ManualChoiceScreen extends StatelessWidget {
  ManualChoiceScreen({super.key});

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _greenDark = Color(0xFF00A844);
  static const Color _yellowAccent = Color(0xFFFFC107);
  static const Color _redAlert = Color(0xFFEF5350);

  final RecyOSService _recyService = RecyOSService();

  static const List<Map<String, dynamic>> wasteTypes = [
    {
      'label': 'Plastique',
      'icon': Icons.waterfall_chart,
      'color': Color(0xFF00C853),
    },
    {
      'label': 'Papier / Carton',
      'icon': Icons.description,
      'color': Color(0xFF006400),
    },
    {
      'label': 'Non Recyclable',
      'icon': Icons.block,
      'color': Color(0xFFEF5350),
    },
  ];

  @override
  Widget build(BuildContext context) {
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

          Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              const Padding(
                padding: EdgeInsets.symmetric(horizontal: 40),
                child: Text(
                  'L\'IA n\'est pas sûre du type de déchet.',
                  style: TextStyle(
                    fontSize: 26,
                    fontWeight: FontWeight.bold,
                    color: Colors.white,
                  ),
                  textAlign: TextAlign.center,
                ),
              ),
              const SizedBox(height: 16),
              const Padding(
                padding: EdgeInsets.symmetric(horizontal: 60),
                child: Text(
                  'Aidez, l\'IA à plus connaitre les types de déchets en lui rendant plus intelligents et autonomes par une meilleure analyse et une plus grande précision.\n Si vous êtes sûr(e) du type de déchet, veuillez le confirmer ci-dessous :',
                  style: TextStyle(
                    fontSize: 16,
                    color: Colors.white70,
                  ),
                  textAlign: TextAlign.center,
                ),
              ),
              const SizedBox(height: 50),

              Padding(
                padding: const EdgeInsets.symmetric(horizontal: 40),
                child: Row(
                  mainAxisAlignment: MainAxisAlignment.center,
                  children: wasteTypes.map((waste) {
                    return _buildChoiceCard(
                      context: context,
                      icon: waste['icon'] as IconData,
                      label: waste['label'] as String,
                      color: waste['color'] as Color,
                      wasteType: waste['label'] as String,
                    );
                  }).toList(),
                ),
              ),
            ],
          ),

          const Spacer(),

          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
            child: SizedBox(
              width: 500,
              height: 55,
              child: OutlinedButton(
                onPressed: () => Navigator.pop(context),
                style: OutlinedButton.styleFrom(
                  foregroundColor: Colors.white,
                  side: const BorderSide(color: Colors.white, width: 2),
                  shape: RoundedRectangleBorder(
                    borderRadius: BorderRadius.circular(30),
                  ),
                ),
                child: const Text(
                  'ANNULER',
                  style: TextStyle(
                    fontSize: 18,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildChoiceCard({
    required BuildContext context,
    required IconData icon,
    required String label,
    required Color color,
    required String wasteType,
  }) {
    return Expanded(
      child: GestureDetector(
        onTap: () {
          final points = wasteType == 'Non Recyclable' ? 0 : 15;

          _recyService.sendAction("MANUAL_WASTE_CHOICE", {
            "waste_type": wasteType,
            "confidence": 1.0,
            "points_gained": points,
            "timestamp": DateTime.now().toIso8601String(),
          });

          Navigator.pushReplacement(
            context,
            MaterialPageRoute(
              builder: (context) => WasteResultScreen(
                wasteType: wasteType,
                confidence: 1.0,
                pointsGained: points,
              ),
            ),
          );
        },
        child: Container(
          margin: const EdgeInsets.symmetric(horizontal: 10),
          padding: const EdgeInsets.symmetric(vertical: 15, horizontal: 8),
          decoration: BoxDecoration(
            color: Colors.white,
            borderRadius: BorderRadius.circular(20),
            boxShadow: [
              BoxShadow(
                color: Colors.black.withOpacity(0.15),
                blurRadius: 15,
                offset: const Offset(0, 6),
              ),
            ],
          ),
          child: Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              Container(
                padding: const EdgeInsets.all(20),
                decoration: BoxDecoration(
                  color: color.withOpacity(0.15),
                  shape: BoxShape.circle,
                ),
                child: Icon(
                  icon,
                  size: 60,
                  color: color,
                ),
              ),
              const SizedBox(height: 20),
              Text(
                label,
                style: TextStyle(
                  fontSize: 18,
                  fontWeight: FontWeight.bold,
                  color: color,
                ),
                textAlign: TextAlign.center,
              ),
            ],
          ),
        ),
      ),
    );
  }
}