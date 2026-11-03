import 'package:flutter/material.dart';
import 'dart:async';
import 'auth_screen.dart'; // Assure-toi que ces imports correspondent à tes fichiers
import 'auth_page.dart';

class CitizenWelcomeScreen extends StatefulWidget {
  const CitizenWelcomeScreen({super.key});

  @override
  State<CitizenWelcomeScreen> createState() => _CitizenWelcomeScreenState();
}

class _CitizenWelcomeScreenState extends State<CitizenWelcomeScreen>
    with SingleTickerProviderStateMixin {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _yellowAccent = Color(0xFFFFC107);
  late AnimationController _animationController;
  late Animation<double> _bounceAnimation;
  late Animation<double> _rotateAnimation;

  @override
  void initState() {
    super.initState();
    _animationController = AnimationController(
      duration: const Duration(seconds: 2),
      vsync: this,
    )..repeat(reverse: true);

    _bounceAnimation = Tween<double>(begin: 0, end: 1).animate(
      CurvedAnimation(
        parent: _animationController,
        curve: Curves.easeInOut,
      ),
    );

    _rotateAnimation = Tween<double>(begin: 0, end: 0.1).animate(
      CurvedAnimation(
        parent: _animationController,
        curve: Curves.easeInOut,
      ),
    );
  }

  @override
  void dispose() {
    _animationController.dispose();
    super.dispose();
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

          // Contenu principal
          Expanded(
            child: Stack(
              children: [
                // Arrière-plan décoratif avec motifs
                Positioned.fill(
                  child: Opacity(
                    opacity: 0.03,
                    child: CustomPaint(
                      painter: WastePatternPainter(),
                    ),
                  ),
                ),

                // Feuilles décoratives animées
                AnimatedBuilder(
                  animation: _animationController,
                  builder: (context, child) {
                    return Transform.translate(
                      offset: Offset(0, _bounceAnimation.value * 10),
                      child: child,
                    );
                  },
                  child: Positioned(
                    top: 60,
                    left: 20,
                    child: Icon(Icons.eco,
                        size: 100, color: _greenPrimary.withOpacity(0.12)),
                  ),
                ),
                Positioned(
                  top: 150,
                  right: 40,
                  child: Icon(Icons.recycling,
                      size: 80, color: _greenPrimary.withOpacity(0.10)),
                ),
                Positioned(
                  bottom: 200,
                  left: 60,
                  child: Icon(Icons.delete_outline,
                      size: 90, color: _greenPrimary.withOpacity(0.10)),
                ),
                Positioned(
                  bottom: 120,
                  right: 30,
                  child: Icon(Icons.eco,
                      size: 110, color: _greenPrimary.withOpacity(0.12)),
                ),
                
                // NOUVELLES ICÔNES AJOUTÉES
                Positioned(
                  top: 250,
                  left: 40,
                  child: Icon(Icons.water_drop,
                      size: 70, color: _greenPrimary.withOpacity(0.08)),
                ),
                Positioned(
                  top: 100,
                  left: 150,
                  child: Icon(Icons.air,
                      size: 60, color: _greenPrimary.withOpacity(0.08)),
                ),
                Positioned(
                  bottom: 280,
                  right: 100,
                  child: Icon(Icons.solar_power,
                      size: 75, color: _greenPrimary.withOpacity(0.09)),
                ),
                Positioned(
                  top: 180,
                  left: 100,
                  child: Icon(Icons.battery_charging_full,
                      size: 65, color: _greenPrimary.withOpacity(0.08)),
                ),
                Positioned(
                  bottom: 80,
                  left: 120,
                  child: Icon(Icons.monetization_on,
                      size: 55, color: _yellowAccent.withOpacity(0.15)),
                ),

                // Contenu centré
                Center(
                  child: SingleChildScrollView(
                    padding: const EdgeInsets.all(24),
                    child: Column(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        // Animation déchet → RecyCoins
                        AnimatedBuilder(
                          animation: _animationController,
                          builder: (context, child) {
                            return Transform.rotate(
                              angle: _rotateAnimation.value,
                              child: child,
                            );
                          },
                          child: Row(
                            mainAxisAlignment: MainAxisAlignment.center,
                            children: [
                              // Icône déchet animée
                              TweenAnimationBuilder(
                                duration: const Duration(milliseconds: 1500),
                                tween: Tween<double>(begin: 0.8, end: 1.0),
                                builder: (context, double scale, child) {
                                  return Transform.scale(
                                    scale: scale,
                                    child: Container(
                                      width: 100,
                                      height: 100,
                                      decoration: BoxDecoration(
                                        color: _greenPrimary.withOpacity(0.1),
                                        borderRadius: BorderRadius.circular(20),
                                        boxShadow: [
                                          BoxShadow(
                                            color: _greenPrimary.withOpacity(0.2),
                                            blurRadius: 15,
                                            offset: const Offset(0, 8),
                                          ),
                                        ],
                                      ),
                                      child: Stack(
                                        alignment: Alignment.center,
                                        children: [
                                          CustomPaint(
                                            size: const Size(60, 70),
                                            painter: WasteBinPainter(),
                                          ),
                                        ],
                                      ),
                                    ),
                                  );
                                },
                              ),
                              const SizedBox(width: 25),
                              // Flèche animée
                              TweenAnimationBuilder(
                                duration: const Duration(milliseconds: 1000),
                                tween: Tween<double>(begin: 0, end: 1),
                                builder: (context, double value, child) {
                                  return Transform.translate(
                                    offset: Offset(value * 8, 0),
                                    child: Opacity(
                                      opacity: value,
                                      child: Container(
                                        padding: const EdgeInsets.all(12),
                                        decoration: BoxDecoration(
                                          color: Colors.grey[100],
                                          shape: BoxShape.circle,
                                        ),
                                        child: Icon(
                                          Icons.arrow_forward_rounded,
                                          size: 35,
                                          color: _greenPrimary.withOpacity(0.6),
                                        ),
                                      ),
                                    ),
                                  );
                                },
                              ),
                              const SizedBox(width: 25),
                              // Icône RecyCoins animée
                              TweenAnimationBuilder(
                                duration: const Duration(milliseconds: 1500),
                                tween: Tween<double>(begin: 0.8, end: 1.0),
                                builder: (context, double scale, child) {
                                  return Transform.scale(
                                    scale: scale,
                                    child: Container(
                                      width: 100,
                                      height: 100,
                                      decoration: BoxDecoration(
                                        color: _yellowAccent.withOpacity(0.15),
                                        borderRadius: BorderRadius.circular(20),
                                        boxShadow: [
                                          BoxShadow(
                                            color: _yellowAccent.withOpacity(0.3),
                                            blurRadius: 15,
                                            offset: const Offset(0, 8),
                                          ),
                                        ],
                                      ),
                                      child: Stack(
                                        alignment: Alignment.center,
                                        children: [
                                          CustomPaint(
                                            size: const Size(70, 70),
                                            painter: CoinsPainter(),
                                          ),
                                        ],
                                      ),
                                    ),
                                  );
                                },
                              ),
                            ],
                          ),
                        ),
                        const SizedBox(height: 30),

                        // Message principal
                        ShaderMask(
                          shaderCallback: (bounds) => const LinearGradient(
                            colors: [Color(0xFF00C853), Color(0xFF00A844)],
                          ).createShader(bounds),
                          child: const Text(
                            'Transforme tes déchets\nen récompenses !',
                            style: TextStyle(
                              fontSize: 32,
                              fontWeight: FontWeight.w900,
                              color: Colors.white,
                              height: 1.2,
                            ),
                            textAlign: TextAlign.center,
                          ),
                        ),
                        const SizedBox(height: 15),

                        // Texte explicatif
                        Container(
                          padding: const EdgeInsets.symmetric(horizontal: 30),
                          child: const Text(
                            'Scanner le QR code gravé sur la borne avec votre application Recystation, pour transformer vos déchets en RecyCoins et participer à la protection de l\'environnement.\n Alors que l\'aventure commence, chaque geste compte ! et si vous n\'avez pas de compte RecySTation veuillez telecharger l\'application sur PlayStore ou AppStore pour créer un compte.\n Vous pouvez quand même jetter directement votre déchet à la borne sans compte préalable.',
                            style: TextStyle(
                              fontSize: 16,
                              color: Colors.black54,
                              height: 1.4,
                            ),
                            textAlign: TextAlign.center,
                          ),
                        ),
                        const SizedBox(height: 30),

                        // Question
                        Container(
                          padding: const EdgeInsets.symmetric(
                              horizontal: 16, vertical: 10),
                          decoration: BoxDecoration(
                            color: _greenPrimary.withOpacity(0.05),
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(
                                color: _greenPrimary.withOpacity(0.2)),
                          ),
                          child: const Text(
                            'Vous n\'avez pas de téléphone sur vous ? Pas de panique !',
                            style: TextStyle(
                              fontSize: 18,
                              color: Colors.black87,
                              fontWeight: FontWeight.w700,
                            ),
                          ),
                        ),
                        const SizedBox(height: 25),

                        // Bouton Entrer mon identifiant
                        SizedBox(
                          width: MediaQuery.of(context).size.width * 0.70,
                          height: 70,
                          child: ElevatedButton.icon(
                            onPressed: () {
                              Navigator.push(
                                context,
                                MaterialPageRoute(
                                  builder: (context) => const CitizenIdScreen(),
                                ),
                              );
                            },
                            icon: const Icon(Icons.keyboard, size: 32),
                            label: const Text(
                              'ENTRER MON IDENTIFIANT',
                              style: TextStyle(
                                fontSize: 18,
                                fontWeight: FontWeight.w800,
                                letterSpacing: 1,
                              ),
                            ),
                            style: ElevatedButton.styleFrom(
                              backgroundColor: _greenPrimary,
                              foregroundColor: Colors.white,
                              padding: const EdgeInsets.symmetric(horizontal: 24),
                              shape: RoundedRectangleBorder(
                                borderRadius: BorderRadius.circular(35),
                              ),
                              elevation: 8,
                              shadowColor: _greenPrimary.withOpacity(0.4),
                            ),
                          ),
                        ),
                        const SizedBox(height: 15),

                        // Bouton Charger mon téléphone
                        SizedBox(
                          width: MediaQuery.of(context).size.width * 0.70,
                          height: 70,
                          child: ElevatedButton.icon(
                            onPressed: () {
                              Navigator.push(
                                context,
                                MaterialPageRoute(
                                  builder: (context) =>
                                      const CitizenOtpScreen(),
                                ),
                              );
                            },
                            icon: const Icon(Icons.phone_android, size: 32),
                            label: const Text(
                              'CHARGER MON TÉLÉPHONE',
                              style: TextStyle(
                                fontSize: 18,
                                fontWeight: FontWeight.w800,
                                letterSpacing: 1,
                              ),
                            ),
                            style: ElevatedButton.styleFrom(
                              backgroundColor: _yellowAccent,
                              foregroundColor: Colors.black87,
                              padding: const EdgeInsets.symmetric(horizontal: 24),
                              shape: RoundedRectangleBorder(
                                borderRadius: BorderRadius.circular(35),
                              ),
                              elevation: 8,
                              shadowColor: _yellowAccent.withOpacity(0.4),
                            ),
                          ),
                        ),

                        const SizedBox(height: 25),

                        // NOUVEAU : Bouton Retour à l'accueil principal
                        SizedBox(
                          width: MediaQuery.of(context).size.width * 0.70,
                          child: OutlinedButton.icon(
                            onPressed: () {
                              // Retourne à la première route (l'écran d'accueil principal de la borne)
                              Navigator.popUntil(context, (route) => route.isFirst);
                            },
                            icon: const Icon(Icons.home_rounded, size: 24),
                            label: const Text(
                              'RETOUR À L\'ACCUEIL',
                              style: TextStyle(
                                fontSize: 16,
                                fontWeight: FontWeight.w800,
                                letterSpacing: 1,
                              ),
                            ),
                            style: OutlinedButton.styleFrom(
                              foregroundColor: _greenPrimary,
                              side: const BorderSide(color: _greenPrimary, width: 2),
                              padding: const EdgeInsets.symmetric(vertical: 16),
                              shape: RoundedRectangleBorder(
                                borderRadius: BorderRadius.circular(35),
                              ),
                            ),
                          ),
                        ),
                      ],
                    ),
                  ),
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }
}

// Custom Painter - Poubelle en line art
class WasteBinPainter extends CustomPainter {
  @override
  void paint(Canvas canvas, Size size) {
    final paint = Paint()
      ..color = const Color(0xFF00C853)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 3
      ..strokeCap = StrokeCap.round;

    canvas.drawRect(
        Rect.fromLTWH(10, 30, size.width - 20, size.height - 30), paint);
    canvas.drawLine(Offset(5, 30), Offset(size.width - 5, 30), paint);
    canvas.drawLine(Offset(15, 20), Offset(size.width - 15, 20), paint);
    canvas.drawLine(Offset(20, 15), Offset(20, 20), paint);
    canvas.drawLine(
        Offset(size.width - 20, 15), Offset(size.width - 20, 20), paint);
    canvas.drawLine(Offset(size.width / 2 - 10, 50),
        Offset(size.width / 2 + 10, 50), paint);
    canvas.drawLine(Offset(size.width / 2 - 10, 65),
        Offset(size.width / 2 + 10, 65), paint);
    canvas.drawLine(Offset(size.width / 2 - 10, 80),
        Offset(size.width / 2 + 10, 80), paint);
  }

  @override
  bool shouldRepaint(covariant WasteBinPainter oldDelegate) => false;
}

// Custom Painter - Pièces en line art
class CoinsPainter extends CustomPainter {
  @override
  void paint(Canvas canvas, Size size) {
    final paint = Paint()
      ..color = const Color(0xFFFFC107)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 3
      ..strokeCap = StrokeCap.round;

    canvas.drawCircle(Offset(size.width / 2, size.height / 2 + 10), 30, paint);
    canvas.drawLine(Offset(size.width / 2 - 8, size.height / 2),
        Offset(size.width / 2 + 8, size.height / 2), paint);
    canvas.drawLine(Offset(size.width / 2 - 6, size.height / 2 + 10),
        Offset(size.width / 2 + 6, size.height / 2 + 10), paint);
    canvas.drawLine(Offset(size.width / 2 - 8, size.height / 2 + 20),
        Offset(size.width / 2 + 8, size.height / 2 + 20), paint);

    final paintSecondary = Paint()
      ..color = const Color(0xFFFFC107).withOpacity(0.5)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 2;
    canvas.drawCircle(
        Offset(size.width / 2 + 20, size.height / 2 - 10), 20, paintSecondary);
  }

  @override
  bool shouldRepaint(covariant CoinsPainter oldDelegate) => false;
}

// Pattern décoratif en arrière-plan
class WastePatternPainter extends CustomPainter {
  @override
  void paint(Canvas canvas, Size size) {
    final paint = Paint()
      ..color = const Color(0xFF00C853)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 2;

    for (int i = 0; i < 5; i++) {
      final x = (i * 150.0) % size.width;
      final y = (i * 120.0) % size.height;
      canvas.drawRect(Rect.fromLTWH(x, y, 40, 50), paint);
    }
  }

  @override
  bool shouldRepaint(covariant WastePatternPainter oldDelegate) => false;
}