import 'package:flutter/material.dart';
import '../collector/presentation/pages/collector_auth_screen.dart';
import '../technician/presentation/pages/tech_login_screen.dart';

class RoleSelectionScreen extends StatelessWidget {
  const RoleSelectionScreen({super.key});

  // Couleurs exactes de la maquette
  static const Color _greenLight = Color(0xFF00C853);
  static const Color _greenDark = Color(0xFF006400);
  static const Color _pinkButton = Color(0xFFF4C2C2);

  @override
  Widget build(BuildContext context) {
    final screenWidth = MediaQuery.of(context).size.width;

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
                        fontWeight: FontWeight.w900,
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
            'Quel est votre Rôle ??',
            style: TextStyle(
              fontSize: 40,
              fontWeight: FontWeight.w900,
              color: Colors.black87,
            ),
          ),

          const SizedBox(height: 8),

          // Sous-titre
          const Text(
            'Cliquez sur votre rôle',
            style: TextStyle(
              fontSize: 20,
              color: Colors.black54,
            ),
          ),

          const SizedBox(height: 60),

          // Boutons de rôle côte à côte
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 60),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                // Bouton Technicien
                Expanded(
                  child: _buildRoleButton(
                    icon: Icons.build,
                    label: 'Technicien',
                    subtitle: 'S\'occupe principalement des tâches techniques',
                    backgroundColor: _greenLight,
                    onTap: () {
                      Navigator.push(
                        context,
                        MaterialPageRoute(
                          builder: (context) => const TechnicianLoginScreen(),
                        ),
                      );
                    },
                  ),
                ),

                const SizedBox(width: 30),

                // Bouton Videur
                Expanded(
                  child: _buildRoleButton(
                    icon: Icons.auto_delete_outlined,
                    label: 'Videur',
                    subtitle: 'S\'occupe principalement des tâches de vidage',
                    backgroundColor: _greenDark,
                    onTap: () {
                      Navigator.push(
                        context,
                        MaterialPageRoute(
                          builder: (context) =>
                              const AuthenticationMethodScreen(),
                        ),
                      );
                    },
                  ),
                ),
              ],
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
                'RETOUR A L\'ECRAN D\'ACCUEIL',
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

  Widget _buildRoleButton({
    required IconData icon,
    double iconsize = 40.0,
    required String label,
    required String subtitle,
    required Color backgroundColor,
    required VoidCallback onTap,
  }) {
    return GestureDetector(
      onTap: onTap,
      child: Container(
        padding: const EdgeInsets.symmetric(vertical: 35, horizontal: 25),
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
                      fontSize: 24,
                      fontWeight: FontWeight.w800,
                      color: Colors.white,
                    ),
                  ),
                  const SizedBox(height: 5),
                  Text(
                    subtitle,
                    style: const TextStyle(
                      fontSize: 12,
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
