import 'package:flutter/material.dart';
import 'deposit_screen.dart';
import 'deposit_page.dart';
import '../../../../recos_service.dart';

class WasteResultScreen extends StatelessWidget {
  final String wasteType;
  final double confidence;
  final int pointsGained;

WasteResultScreen({
    super.key,
    required this.wasteType,
    required this.confidence,
    this.pointsGained = 15,
  });

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _yellowAccent = Color(0xFFFFC107);

  final RecyOSService _recyService = RecyOSService();

  bool get _isClean => confidence >= 0.70 && wasteType != 'Non Recyclable';

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      body: Stack(
        children: [
          Positioned(
            top: 100,
            left: 30,
            child: Icon(Icons.eco,
                size: 80, color: _greenPrimary.withOpacity(0.08)),
          ),
          Positioned(
            top: 200,
            right: 50,
            child: Icon(Icons.eco,
                size: 60, color: _greenPrimary.withOpacity(0.06)),
          ),
          Positioned(
            bottom: 250,
            left: 50,
            child: Icon(Icons.eco,
                size: 70, color: _greenPrimary.withOpacity(0.07)),
          ),
          Positioned(
            bottom: 150,
            right: 40,
            child: Icon(Icons.eco,
                size: 90, color: _greenPrimary.withOpacity(0.08)),
          ),

          Column(
            children: [
              Padding(
                padding: const EdgeInsets.fromLTRB(20, 12, 20, 8),
                child: Row(
                  mainAxisAlignment: MainAxisAlignment.spaceBetween,
                  children: [
                    Row(
                      children: [
                        Icon(Icons.eco, size: 28, color: _greenPrimary),
                        const SizedBox(width: 8),
                        const Text(
                          'Recystation',
                          style: TextStyle(
                            fontSize: 22,
                            fontWeight: FontWeight.w800,
                            color: _greenPrimary,
                          ),
                        ),
                      ],
                    ),
                    const Row(
                      children: [
                        Text('FR',
                            style: TextStyle(fontWeight: FontWeight.w600)),
                        Text(' | ', style: TextStyle(color: Colors.grey)),
                        Text('LN', style: TextStyle(color: Colors.grey)),
                        Text(' | ', style: TextStyle(color: Colors.grey)),
                        Text('SW', style: TextStyle(color: Colors.grey)),
                      ],
                    ),
                  ],
                ),
              ),

              const Divider(height: 1, thickness: 1),

              Expanded(
                child: Padding(
                  padding: const EdgeInsets.all(24),
                  child: Column(
                    children: [
                      const SizedBox(height: 40),

                      Row(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: [
                          Stack(
                            alignment: Alignment.center,
                            children: [
                              Positioned(
                                left: -10,
                                child: Icon(
                                  Icons.eco,
                                  size: 70,
                                  color: Colors.green.withOpacity(0.5),
                                ),
                              ),
                              Positioned(
                                right: -10,
                                child: Transform.flip(
                                  flipX: true,
                                  child: Icon(
                                    Icons.eco,
                                    size: 70,
                                    color: Colors.green.withOpacity(0.5),
                                  ),
                                ),
                              ),
                              Container(
                                padding: const EdgeInsets.all(20),
                                decoration: BoxDecoration(
                                  color: _yellowAccent.withOpacity(0.15),
                                  borderRadius: BorderRadius.circular(20),
                                ),
                                child: const Icon(
                                  Icons.emoji_events,
                                  size: 70,
                                  color: _yellowAccent,
                                ),
                              ),
                            ],
                          ),
                          const SizedBox(width: 50),

                          Container(
                            width: 150,
                            height: 150,
                            decoration: BoxDecoration(
                              color: Colors.white,
                              shape: BoxShape.circle,
                              border: Border.all(
                                color: _yellowAccent,
                                width: 6,
                              ),
                              boxShadow: [
                                BoxShadow(
                                  color: _yellowAccent.withOpacity(0.3),
                                  blurRadius: 15,
                                  offset: const Offset(0, 4),
                                ),
                              ],
                            ),
                            child: Column(
                              mainAxisAlignment: MainAxisAlignment.center,
                              children: [
                                Text(
                                  '+$pointsGained',
                                  style: const TextStyle(
                                    fontSize: 44,
                                    fontWeight: FontWeight.bold,
                                    color: _yellowAccent,
                                  ),
                                ),
                                const Text(
                                  'RecyCoins',
                                  style: TextStyle(
                                    fontSize: 16,
                                    color: Colors.black54,
                                    fontWeight: FontWeight.w600,
                                  ),
                                ),
                              ],
                            ),
                          ),
                        ],
                      ),

                      const SizedBox(height: 60),

                      Row(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: [
                          Container(
                            padding: const EdgeInsets.symmetric(
                                horizontal: 24, vertical: 16),
                            decoration: BoxDecoration(
                              color: _greenPrimary,
                              borderRadius: BorderRadius.circular(30),
                            ),
                            child: Text(
                              '1 $wasteType recyclé${wasteType.toLowerCase().endsWith('e') ? 'e' : ''}',
                              style: const TextStyle(
                                fontSize: 16,
                                fontWeight: FontWeight.w600,
                                color: Colors.white,
                              ),
                            ),
                          ),
                          const SizedBox(width: 16),

                          Container(
                            padding: const EdgeInsets.symmetric(
                                horizontal: 20, vertical: 14),
                            decoration: BoxDecoration(
                              color: _isClean ? Colors.green : Colors.orange,
                              borderRadius: BorderRadius.circular(30),
                              boxShadow: [
                                BoxShadow(
                                  color:
                                      (_isClean ? Colors.green : Colors.orange)
                                          .withOpacity(0.3),
                                  blurRadius: 8,
                                  offset: const Offset(0, 4),
                                ),
                              ],
                            ),
                            child: Row(
                              mainAxisSize: MainAxisSize.min,
                              children: [
                                Icon(
                                  _isClean
                                      ? Icons.check_circle
                                      : Icons.warning_amber_rounded,
                                  color: Colors.white,
                                  size: 24,
                                ),
                                const SizedBox(width: 8),
                                Text(
                                  _isClean
                                      ? 'Propre et recyclable'
                                      : 'Impuretés détectées',
                                  style: const TextStyle(
                                    fontSize: 16,
                                    fontWeight: FontWeight.w600,
                                    color: Colors.white,
                                  ),
                                ),
                              ],
                            ),
                          ),
                        ],
                      ),

                      const Spacer(),

                      Row(
                        children: [
                          Expanded(
                            child: OutlinedButton(
                              onPressed: () {
                                _recyService.sendAction("CONTINUE_WASTE_DEPOSIT", {});
                                Navigator.pushReplacement(
                                  context,
                                  MaterialPageRoute(
                                    builder: (context) =>
                                        const UserWasteAnalysisScreen(),
                                  ),
                                );
                              },
                              style: OutlinedButton.styleFrom(
                                foregroundColor: _greenPrimary,
                                side: const BorderSide(
                                    color: _greenPrimary, width: 2),
                                padding:
                                    const EdgeInsets.symmetric(vertical: 18),
                                shape: RoundedRectangleBorder(
                                  borderRadius: BorderRadius.circular(30),
                                ),
                              ),
                              child: const Text(
                                'continuer',
                                style: TextStyle(
                                  fontSize: 18,
                                  fontWeight: FontWeight.w600,
                                ),
                              ),
                            ),
                          ),
                          const SizedBox(width: 20),
                          Expanded(
                            child: ElevatedButton(
                              onPressed: () {
                                _recyService.sendAction("FINISH_WASTE_DEPOSIT", {
                                  "total_recycoins": pointsGained,
                                  "waste_count": 1,
                                  "has_impurities": !_isClean,
                                });

                                Navigator.pushReplacement(
                                  context,
                                  MaterialPageRoute(
                                    builder: (context) => WasteFinalScreen(
                                      totalRecyCoins: pointsGained,
                                      wasteCount: 1,
                                      hasImpurities: !_isClean,
                                      isAnonymous: false,
                                    ),
                                  ),
                                );
                              },
                              style: ElevatedButton.styleFrom(
                                backgroundColor: _greenPrimary,
                                foregroundColor: Colors.white,
                                padding:
                                    const EdgeInsets.symmetric(vertical: 18),
                                shape: RoundedRectangleBorder(
                                  borderRadius: BorderRadius.circular(30),
                                ),
                                elevation: 4,
                              ),
                              child: const Text(
                                'terminer',
                                style: TextStyle(
                                  fontSize: 18,
                                  fontWeight: FontWeight.w600,
                                ),
                              ),
                            ),
                          ),
                        ],
                      ),
                      const SizedBox(height: 30),
                    ],
                  ),
                ),
              ),
            ],
          ),
        ],
      ),
    );
  }
}