import 'package:flutter/material.dart';
import 'deposit_screen.dart';

class WasteFinalScreen extends StatelessWidget {
  final int totalRecyCoins;
  final int wasteCount;
  final bool hasImpurities;
  final bool isAnonymous;

  const WasteFinalScreen({
    super.key,
    required this.totalRecyCoins,
    required this.wasteCount,
    required this.hasImpurities,
    required this.isAnonymous,
  });

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _greenDark = Color(0xFF006400);
  static const Color _yellowAccent = Color(0xFFFFC107);
  static const Color _orangeAccent = Color(0xFFFF8C00);

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      body: Stack(
        children: [
          // Feuilles décoratives en arrière-plan
          Positioned(
            top: 100,
            left: 30,
            child: Icon(Icons.eco, size: 80, color: _greenPrimary.withOpacity(0.08)),
          ),
          Positioned(
            top: 200,
            right: 50,
            child: Icon(Icons.eco, size: 60, color: _greenPrimary.withOpacity(0.06)),
          ),
          Positioned(
            bottom: 250,
            left: 50,
            child: Icon(Icons.eco, size: 70, color: _greenPrimary.withOpacity(0.07)),
          ),
          Positioned(
            bottom: 150,
            right: 40,
            child: Icon(Icons.eco, size: 90, color: _greenPrimary.withOpacity(0.08)),
          ),

          // Contenu principal
          Column(
            children: [
              // Header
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

              const Divider(height: 1, thickness: 1),

              // Contenu
              Expanded(
                child: Padding(
                  padding: const EdgeInsets.all(24),
                  child: Column(
                    children: [
                      const SizedBox(height: 30),

                      // 1. Badge médaille vert avec check
                      Container(
                        width: 140,
                        height: 140,
                        decoration: BoxDecoration(
                          color: _greenPrimary,
                          shape: BoxShape.circle,
                          boxShadow: [
                            BoxShadow(
                              color: _greenPrimary.withOpacity(0.3),
                              blurRadius: 20,
                              offset: const Offset(0, 8),
                            ),
                          ],
                        ),
                        child: Center(
                          child: Container(
                            width: 90,
                            height: 90,
                            decoration: BoxDecoration(
                              color: _yellowAccent,
                              shape: BoxShape.circle,
                            ),
                            child: const Icon(
                              Icons.check,
                              size: 60,
                              color: _greenPrimary,
                            ),
                          ),
                        ),
                      ),

                      const SizedBox(height: 30),

                      // 2. Bandeau "Félicitation Héros"
                      Container(
                        padding: const EdgeInsets.symmetric(horizontal: 32, vertical: 12),
                        decoration: BoxDecoration(
                          color: _orangeAccent,
                          borderRadius: BorderRadius.circular(30),
                          boxShadow: [
                            BoxShadow(
                              color: _orangeAccent.withOpacity(0.3),
                              blurRadius: 10,
                              offset: const Offset(0, 4),
                            ),
                          ],
                        ),
                        child: Text(
                          isAnonymous ? 'Félicitation Héros Anonyme 🦸' : 'Félicitation Héros 🦸',
                          style: const TextStyle(
                            fontSize: 20,
                            fontWeight: FontWeight.bold,
                            color: Colors.white,
                          ),
                        ),
                      ),

                      const SizedBox(height: 20),

                      // Message selon le cas (anonyme ou identifié)
                      if (isAnonymous)
                        Container(
                          padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 10),
                          margin: const EdgeInsets.symmetric(horizontal: 40),
                          decoration: BoxDecoration(
                            color: Colors.orange.withOpacity(0.1),
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(color: Colors.orange.withOpacity(0.3)),
                          ),
                          child: const Text(
                            'Aucun RecyCoin crédité. Identifie-toi la prochaine fois pour en gagner !',
                            style: TextStyle(
                              fontSize: 14,
                              color: Colors.orange,
                              fontWeight: FontWeight.w600,
                            ),
                            textAlign: TextAlign.center,
                          ),
                        )
                      else
                        Text(
                          'Tu as accumulé $totalRecyCoins RecyCoins !',
                          style: const TextStyle(
                            fontSize: 18,
                            fontWeight: FontWeight.w600,
                            color: _yellowAccent,
                          ),
                        ),

                      const SizedBox(height: 20),

                      // Message d'amélioration si impuretés détectées
                      if (hasImpurities)
                        Container(
                          padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 12),
                          margin: const EdgeInsets.symmetric(horizontal: 40),
                          decoration: BoxDecoration(
                            color: Colors.orange.withOpacity(0.1),
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(color: Colors.orange.withOpacity(0.3)),
                          ),
                          child: const Row(
                            mainAxisAlignment: MainAxisAlignment.center,
                            children: [
                              Icon(Icons.tips_and_updates, color: Colors.orange, size: 20),
                              SizedBox(width: 8),
                              Expanded(
                                child: Text(
                                  'Continue à améliorer la qualité de ton tri !',
                                  style: TextStyle(
                                    fontSize: 14,
                                    color: Colors.orange,
                                    fontWeight: FontWeight.w600,
                                  ),
                                  textAlign: TextAlign.center,
                                ),
                              ),
                            ],
                          ),
                        ),

                      const SizedBox(height: 40),

                      // 3. Capsules d'information
                      Row(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: [
                          // Capsule 1 : Nombre de déchets recyclés
                          Container(
                            padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 16),
                            decoration: BoxDecoration(
                              color: _greenPrimary,
                              borderRadius: BorderRadius.circular(30),
                            ),
                            child: Text(
                              '$wasteCount déchet${wasteCount > 1 ? 's' : ''} recyclé${wasteCount > 1 ? 's' : ''}',
                              style: const TextStyle(
                                fontSize: 16,
                                fontWeight: FontWeight.w600,
                                color: Colors.white,
                              ),
                            ),
                          ),
                          const SizedBox(width: 16),
                          // Capsule 2 : État du tri
                          Container(
                            padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 16),
                            decoration: BoxDecoration(
                              color: hasImpurities ? Colors.orange : _greenDark,
                              borderRadius: BorderRadius.circular(30),
                            ),
                            child: Text(
                              hasImpurities ? 'Tri à améliorer' : 'Tri de qualité',
                              style: const TextStyle(
                                fontSize: 16,
                                fontWeight: FontWeight.w600,
                                color: Colors.white,
                              ),
                            ),
                          ),
                        ],
                      ),

                      const Spacer(),

                      // 4. Boutons Continuer et Valider
                      Row(
                        children: [
                          // Bouton CONTINUER (outline)
                          Expanded(
                            child: OutlinedButton(
                              onPressed: () {
                                Navigator.pushReplacement(
                                  context,
                                  MaterialPageRoute(
                                    builder: (context) => const UserWasteAnalysisScreen(),
                                  ),
                                );
                              },
                              style: OutlinedButton.styleFrom(
                                foregroundColor: _greenPrimary,
                                side: const BorderSide(color: _greenPrimary, width: 2),
                                padding: const EdgeInsets.symmetric(vertical: 18),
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
                          // Bouton VALIDER (plein)
                          Expanded(
                            child: ElevatedButton(
                              onPressed: () {
                                _showSyncDialog(context);
                              },
                              style: ElevatedButton.styleFrom(
                                backgroundColor: _greenPrimary,
                                foregroundColor: Colors.white,
                                padding: const EdgeInsets.symmetric(vertical: 18),
                                shape: RoundedRectangleBorder(
                                  borderRadius: BorderRadius.circular(30),
                                ),
                                elevation: 4,
                              ),
                              child: const Text(
                                'Valider',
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

  void _showSyncDialog(BuildContext context) {
    showDialog(
      context: context,
      barrierDismissible: false,
      builder: (context) => AlertDialog(
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(20)),
        contentPadding: const EdgeInsets.all(24),
        content: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            Container(
              padding: const EdgeInsets.all(20),
              decoration: BoxDecoration(
                color: _greenPrimary.withOpacity(0.1),
                shape: BoxShape.circle,
              ),
              child: const Icon(
                Icons.sync,
                size: 60,
                color: _greenPrimary,
              ),
            ),
            const SizedBox(height: 20),
            const Text(
              'Félicitations !',
              style: TextStyle(
                fontSize: 24,
                fontWeight: FontWeight.bold,
                color: Colors.black87,
              ),
            ),
            const SizedBox(height: 12),
            Text(
              isAnonymous
                  ? 'Tes déchets ont été enregistrés anonymement.'
                  : 'Tes $totalRecyCoins RecyCoins ont été synchronisés avec succès !',
              style: const TextStyle(
                fontSize: 16,
                color: Colors.black54,
              ),
              textAlign: TextAlign.center,
            ),
            const SizedBox(height: 8),
            const Text(
              'Tu les retrouveras sur ton compte.',
              style: TextStyle(
                fontSize: 14,
                color: Colors.black45,
              ),
              textAlign: TextAlign.center,
            ),
          ],
        ),
        actions: [
          Center(
            child: ElevatedButton(
              onPressed: () {
                Navigator.pop(context); // Fermer le dialog
                Navigator.popUntil(context, (route) => route.isFirst); // Retour à l'accueil
              },
              style: ElevatedButton.styleFrom(
                backgroundColor: _greenPrimary,
                foregroundColor: Colors.white,
                padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 14),
                shape: RoundedRectangleBorder(
                  borderRadius: BorderRadius.circular(30),
                ),
              ),
              child: const Text(
                'Super !',
                style: TextStyle(
                  fontSize: 16,
                  fontWeight: FontWeight.bold,
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }
}
