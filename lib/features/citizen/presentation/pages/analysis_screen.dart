import 'package:flutter/material.dart';
import 'deposit_screen.dart'; // Conserve ton import d'origine
import 'charging_ports_screen.dart';

class UserDashboardScreen extends StatelessWidget {
  final String userName;
  final int recyCoins;

  const UserDashboardScreen({
    super.key,
    required this.userName,
    required this.recyCoins,
  });

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _yellowAccent = Color(0xFFFFC107);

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

          // Contenu principal avec Stack pour l'arrière-plan animé
          Expanded(
            child: Padding(
              padding: const EdgeInsets.all(24),
              child: Stack(
                children: [
                  // 1. Arrière-plan animé (icônes éparpillées)
                  const _AnimatedBackground(),

                  // 2. Contenu au premier plan
                  Center(
                    // FittedBox garantit qu'il n'y a jamais de débordement (overflow) sur les petits écrans
                    child: FittedBox(
                      fit: BoxFit.scaleDown,
                      child: Column(
                        mainAxisSize: MainAxisSize.min,
                        children: [
                          // LIGNE 1 : Zone Déchet (500px) + Infos Utilisateur & RecyCoins
                          Row(
                            mainAxisSize: MainAxisSize.min,
                            crossAxisAlignment: CrossAxisAlignment.center,
                            children: [
                              // Zone "Tu peux jeter tes déchets" (Largeur fixe 500px)
                              Container(
                                width: 500,
                                height: 250,
                                decoration: BoxDecoration(
                                  color: Colors.grey[50],
                                  borderRadius: BorderRadius.circular(20),
                                  border: Border.all(
                                      color: _greenPrimary, width: 3),
                                ),
                                child: Column(
                                  mainAxisAlignment: MainAxisAlignment.center,
                                  children: [
                                    const Text(
                                      'TU PEUX JETER TES DÉCHETS\nDANS LA POUBELLE',
                                      style: TextStyle(
                                        fontSize: 22,
                                        fontWeight: FontWeight.w600,
                                        color: Colors.black87,
                                      ),
                                      textAlign: TextAlign.center,
                                    ),
                                    const SizedBox(height: 20),
                                    Icon(
                                      Icons.delete,
                                      size: 80,
                                      color: _greenPrimary.withOpacity(1.0),
                                    ),
                                  ],
                                ),
                              ),

                              const SizedBox(width: 40),

                              // Zone Infos Utilisateur & RecyCoins
                              Column(
                                crossAxisAlignment: CrossAxisAlignment.start,
                                children: [
                                  // Message de bienvenue agrandi
                                  Row(
                                    children: [
                                      const Text(
                                        'Bonjour, ',
                                        style: TextStyle(
                                            fontSize: 35,
                                            color: Colors.black87),
                                      ),
                                      Text(
                                        userName,
                                        style: const TextStyle(
                                          fontSize: 40, // Taille agrandie
                                          fontWeight: FontWeight.w900,
                                          color: _greenPrimary,
                                        ),
                                      ),
                                      const SizedBox(width: 12),
                                      const Icon(Icons.emoji_events,
                                          color: _yellowAccent, size: 50),
                                    ],
                                  ),
                                  const SizedBox(height: 30),

                                  // Carte RecyCoins
                                  Container(
                                    width: 420,
                                    padding: const EdgeInsets.symmetric(
                                        vertical: 20, horizontal: 24),
                                    decoration: BoxDecoration(
                                      color: Colors.grey[100],
                                      borderRadius: BorderRadius.circular(16),
                                      border:
                                          Border.all(color: Colors.grey[300]!),
                                    ),
                                    child: Row(
                                      children: [
                                        Container(
                                          padding: const EdgeInsets.all(16),
                                          decoration: const BoxDecoration(
                                            color: _yellowAccent,
                                            shape: BoxShape.circle,
                                          ),
                                          child: const Icon(
                                              Icons.toll_rounded,
                                              color: Colors.white,
                                              size: 40),
                                        ),
                                        const SizedBox(width: 20),
                                        Column(
                                          crossAxisAlignment:
                                              CrossAxisAlignment.start,
                                          children: [
                                            const Text(
                                              'Tes RecyCoins',
                                              style: TextStyle(
                                                  fontSize: 16,
                                                  color: Colors.black54),
                                            ),
                                            Text(
                                              recyCoins
                                                  .toString()
                                                  .replaceAllMapped(
                                                    RegExp(
                                                        r'(\d{1,3})(?=(\d{3})+(?!\d))'),
                                                    (Match m) => '${m[1]},',
                                                  ),
                                              style: const TextStyle(
                                                fontSize: 40,
                                                fontWeight: FontWeight.bold,
                                                color: Colors.black87,
                                              ),
                                            ),
                                          ],
                                        ),
                                      ],
                                    ),
                                  ),
                                ],
                              ),
                            ],
                          ),

                          const SizedBox(height: 40),

                          // LIGNE 2 : Les 3 boutons en ligne horizontale
                          Row(
                            mainAxisSize: MainAxisSize.min,
                            children: [
                              _buildActionButton(
                                context: context,
                                label: 'JE JETTE MON DÉCHET',
                                icon: Icons.delete_outline,
                                color: _greenPrimary,
                                textColor: Colors.white,
                                onPressed: () {
                                  Navigator.push(
                                    context,
                                    MaterialPageRoute(
                                      builder: (context) =>
                                          const UserWasteAnalysisScreen(), // Nom préservé
                                    ),
                                  );
                                },
                              ),
                              const SizedBox(width: 20),
                              _buildActionButton(
                                context: context,
                                label: 'CHARGER MON TÉLÉPHONE',
                                icon: Icons.usb,
                                color: _yellowAccent,
                                textColor: Colors.white,
                                onPressed: () {
                                  Navigator.push(
                                    context,
                                    MaterialPageRoute(
                                      builder: (context) =>
                                          const ChargingPortsScreen(),
                                    ),
                                  );
                                },
                              ),
                              const SizedBox(width: 20),
                              _buildActionButton(
                                context: context,
                                label: 'ANNULER',
                                icon: Icons.close,
                                color: Colors.red[200]!,
                                textColor: Colors.red[900]!,
                                borderColor: Colors.grey[400]!,
                                onPressed: () {
                                  Navigator.popUntil(
                                      context, (route) => route.isFirst);
                                },
                              ),
                            ],
                          ),
                        ],
                      ),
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

  // Widget helper pour les boutons afin de garder le code propre
  Widget _buildActionButton({
    required BuildContext context,
    required String label,
    required IconData icon,
    required Color color,
    required Color textColor,
    Color? borderColor,
    required VoidCallback onPressed,
  }) {
    return SizedBox(
      width: 280, // Largeur contrôlée pour l'alignement horizontal
      height: 65,
      child: ElevatedButton.icon(
        onPressed: onPressed,
        icon: Icon(icon, size: 28),
        label: FittedBox(
          fit: BoxFit.scaleDown,
          child: Text(
            label,
            style: const TextStyle(
              fontSize: 18,
              fontWeight: FontWeight.bold,
            ),
          ),
        ),
        style: ElevatedButton.styleFrom(
          backgroundColor: color,
          foregroundColor: textColor,
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(16),
            side: borderColor != null
                ? BorderSide(color: borderColor, width: 2)
                : BorderSide.none,
          ),
          elevation: 4,
        ),
      ),
    );
  }
}

// ============================================================================
// WIDGET D'ARRIÈRE-PLAN ANIMÉ
// ============================================================================
class _AnimatedBackground extends StatefulWidget {
  const _AnimatedBackground();

  @override
  State<_AnimatedBackground> createState() => _AnimatedBackgroundState();
}

class _AnimatedBackgroundState extends State<_AnimatedBackground>
    with TickerProviderStateMixin {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _yellowAccent = Color(0xFFFFC107);

  late AnimationController _floatController;
  late AnimationController _rotateController;
  late Animation<Offset> _floatAnim1;
  late Animation<Offset> _floatAnim2;
  late Animation<double> _rotateAnim;

  @override
  void initState() {
    super.initState();
    // Animation de flottement (haut/bas, gauche/droite)
    _floatController = AnimationController(
      vsync: this,
      duration: const Duration(seconds: 10),
    )..repeat(reverse: true);

    // Animation de rotation lente
    _rotateController = AnimationController(
      vsync: this,
      duration: const Duration(seconds: 16),
    )..repeat(reverse: true);

    _floatAnim1 = Tween<Offset>(
      begin: Offset.zero,
      end: const Offset(0.1, 0.1),
    ).animate(
        CurvedAnimation(parent: _floatController, curve: Curves.easeInOut));

    _floatAnim2 = Tween<Offset>(
      begin: Offset.zero,
      end: const Offset(-0.1, 0.12),
    ).animate(
        CurvedAnimation(parent: _floatController, curve: Curves.easeInOut));

    _rotateAnim = Tween<double>(begin: 0, end: 0.30).animate(
      CurvedAnimation(parent: _rotateController, curve: Curves.linear),
    );
  }

  @override
  void dispose() {
    _floatController.dispose();
    _rotateController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Stack(
      children: [
        // 1. Haut Droite - Flottement
        Positioned(
          top: 40,
          right: 40,
          child: SlideTransition(
            position: _floatAnim1,
            child: Icon(Icons.eco,
                size: 140, color: _greenPrimary.withOpacity(0.1)),
          ),
        ),
        // 2. Bas Gauche - Rotation + Flottement
        Positioned(
          bottom: 60,
          left: 40,
          child: AnimatedBuilder(
            animation: _rotateAnim,
            builder: (context, child) {
              return Transform.rotate(
                angle: _rotateAnim.value,
                child: SlideTransition(
                  position: _floatAnim2,
                  child: Icon(Icons.recycling,
                      size: 160, color: _greenPrimary.withOpacity(0.1)),
                ),
              );
            },
          ),
        ),
        // 3. Haut Gauche - Flottement inverse
        Positioned(
          top: 150,
          left: 60,
          child: SlideTransition(
            position: _floatAnim2,
            child: Icon(Icons.delete_outline,
                size: 110, color: _greenPrimary.withOpacity(0.07)),
          ),
        ),
        // 4. Bas Droite - Statique (filigrane large)
        Positioned(
          bottom: 40,
          right: 100,
          child: Icon(Icons.toll_rounded,
              size: 150, color: _yellowAccent.withOpacity(0.09)),
        ),
        // 5. Centre Droite - Flottement
        Positioned(
          top: 250,
          right: 80,
          child: SlideTransition(
            position: _floatAnim1,
            child: Icon(Icons.battery_charging_full,
                size: 100, color: _greenPrimary.withOpacity(0.07)),
          ),
        ),
        // 6. Centre Gauche - Rotation inverse
        Positioned(
          top: 300,
          left: 20,
          child: AnimatedBuilder(
            animation: _rotateAnim,
            builder: (context, child) {
              return Transform.rotate(
                angle: -_rotateAnim.value,
                child: Icon(Icons.solar_power,
                    size: 90, color: _greenPrimary.withOpacity(0.05)),
              );
            },
          ),
        ),
      ],
    );
  }
}
