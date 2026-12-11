import 'package:flutter/material.dart';
import 'collector_login_screen.dart';
import '../../../technician/presentation/pages/tech_otp_screen.dart';

class AuthenticationMethodScreen extends StatelessWidget {
  const AuthenticationMethodScreen({super.key});

  // Couleurs exactes de la maquette
  static const Color _greenLight = Color(0xFF00C853);
  static const Color _greenDark = Color(0xFF006400);
  static const Color _pinkButton = Color(0xFFF4C2C2);

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      body: Column(
        children: [
          // Header avec logo et sélecteur de langue
          Padding(
            padding: const EdgeInsets.all(20),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                // Logo Recystation
                Row(
                  children: [
                    Icon(
                      Icons.eco,
                      size: 28,
                      color: _greenLight,
                    ),
                    const SizedBox(width: 10),
                    const Text(
                      'Recystation',
                      style: TextStyle(
                        fontSize: 20,
                        fontWeight: FontWeight.w700,
                        color: _greenLight,
                      ),
                    ),
                  ],
                ),

                // Sélecteur de langue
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

          const SizedBox(height: 40),

          // Titre principal
          const Text(
            'Choisissez une méthode d\'authentification',
            style: TextStyle(
              fontSize: 32,
              fontWeight: FontWeight.w900,
              color: Colors.black87,
            ),
            textAlign: TextAlign.center,
          ),

          const SizedBox(height: 8),

          // Sous-titre
          const Text(
            'Cliquez sur une méthode d\'authentification',
            style: TextStyle(
              fontSize: 18,
              color: Colors.black54,
            ),
          ),

          const SizedBox(height: 50),

          // Boutons d'authentification centrés avec largeur limitée
          Center(
            child: Container(
              constraints: const BoxConstraints(maxWidth: 600),
              child: Column(
                children: [
                  // Bouton Scanner via l'APP
                  _buildAuthButton(
                    icon: Icons.qr_code_scanner,
                    label: 'Scanner via l\'APP',
                    subtitle: 'Rapide - Requiert caméra fonctionnelle',
                    backgroundColor: _greenLight,
                    onTap: () {
                      Navigator.push(
                        context,
                        MaterialPageRoute(
                          builder: (context) => const OtpVerificationScreen(
                            role: 'collector',
                            identifiant: '',
                          ),
                        ),
                      );
                    },
                  ),

                  const SizedBox(height: 20),

                  // Bouton SAISIR IDENTIFIANT MANUELLEMENT
                  _buildAuthButton(
                    icon: Icons.keyboard,
                    label: 'SAISIR IDENTIFIANT MANUELLEMENT.',
                    subtitle: 'Backup - Requiert réception OTP',
                    backgroundColor: _greenDark,
                    onTap: () {
                      Navigator.push(
                        context,
                        MaterialPageRoute(
                          builder: (context) => const CollectorLoginScreen(),
                        ),
                      );
                    },
                  ),
                ],
              ),
            ),
          ),

          const Spacer(),

          // Bouton Retour
          Padding(
            padding: const EdgeInsets.only(bottom: 40),
            child: ElevatedButton(
              onPressed: () {
                Navigator.pop(context);
              },
              style: ElevatedButton.styleFrom(
                backgroundColor: const Color.fromARGB(153, 246, 78, 78),
                padding: const EdgeInsets.symmetric(
                  horizontal: 60,
                  vertical: 15,
                ),
                shape: RoundedRectangleBorder(
                  borderRadius: BorderRadius.circular(30),
                ),
                elevation: 0,
              ),
              child: const Text(
                'RETOUR A L\'ECRAN PRECEDENT',
                style: TextStyle(
                  fontSize: 16,
                  fontWeight: FontWeight.w900,
                  color: Color.fromARGB(221, 237, 3, 3),
                  letterSpacing: 1,
                ),
              ),
            ),
          ),

          const SizedBox(height: 20),
        ],
      ),
    );
  }

  Widget _buildAuthButton({
    required IconData icon,
    required String label,
    required String subtitle,
    required Color backgroundColor,
    required VoidCallback onTap,
  }) {
    return GestureDetector(
      onTap: onTap,
      child: Container(
        width: double.infinity,
        padding: const EdgeInsets.symmetric(vertical: 25, horizontal: 30),
        decoration: BoxDecoration(
          color: backgroundColor,
          borderRadius: BorderRadius.circular(50),
          boxShadow: [
            BoxShadow(
              color: backgroundColor.withOpacity(0.3),
              blurRadius: 10,
              offset: const Offset(0, 4),
            ),
          ],
        ),
        child: Row(
          children: [
            // Icône dans un cercle blanc
            Container(
              width: 50,
              height: 50,
              decoration: const BoxDecoration(
                color: Colors.white,
                shape: BoxShape.circle,
              ),
              child: Icon(
                icon,
                size: 28,
                color: backgroundColor,
              ),
            ),

            const SizedBox(width: 20),

            // Texte
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    label,
                    style: const TextStyle(
                      fontSize: 20,
                      fontWeight: FontWeight.w800,
                      color: Colors.white,
                    ),
                  ),
                  const SizedBox(height: 4),
                  Text(
                    subtitle,
                    style: const TextStyle(
                      fontSize: 11,
                      color: Colors.white,
                      fontWeight: FontWeight.w400,
                    ),
                  ),
                ],
              ),
            ),
          ],
        ),
      ),
    );
  }
}