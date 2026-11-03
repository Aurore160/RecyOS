import 'package:flutter/material.dart';
import '../widgets/language_selector.dart';
import '../citizen/presentation/pages/analysis_page.dart';
import 'choice_screen.dart';

class HomeScreen extends StatefulWidget {
  const HomeScreen({super.key});

  @override
  State<HomeScreen> createState() => _HomeScreenState();
}

class _HomeScreenState extends State<HomeScreen> {
  String _selectedLanguage = 'FR';

  // Couleurs officielles Recystation (à confirmer)
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _greenDark = Color(0xFF00A844);
  static const Color _yellowAccent = Color(0xFFFFC107);
  static const Color _yellowDark = Color(0xFFFFA000);

  @override
  Widget build(BuildContext context) {
    final screenWidth = MediaQuery.of(context).size.width;

    return Scaffold(
      body: Row(
        children: [
          // ============================================================
          // PANNEAU GAUCHE - VERT (1/3 de l'écran)
          // ============================================================
          Expanded(
            flex: 1,
            child: LayoutBuilder(
              builder: (context, constraints) {
                return Container(
                  color: _greenPrimary,
                  child: SingleChildScrollView(
                    padding: EdgeInsets.zero,
                    child: ConstrainedBox(
                      constraints: BoxConstraints(
                        minHeight: constraints.maxHeight,
                      ),
                      child: Stack(
                        children: [
                          // Fleurs décoratives en arrière-plan
                          Positioned(
                            top: 100,
                            right: 20,
                            child: Icon(
                              Icons.eco,
                              size: 120,
                              color: _greenDark.withValues(alpha: 0.3),
                            ),
                          ),
                          Positioned(
                            bottom: 150,
                            right: 40,
                            child: Icon(
                              Icons.eco,
                              size: 100,
                              color: _greenDark.withValues(alpha: 0.25),
                            ),
                          ),
                          Positioned(
                            bottom: 80,
                            right: 10,
                            child: Icon(
                              Icons.eco,
                              size: 80,
                              color: _greenDark.withValues(alpha: 0.2),
                            ),
                          ),

                          // Contenu principal
                          Column(
                            mainAxisAlignment: MainAxisAlignment.center,
                            crossAxisAlignment: CrossAxisAlignment.start,
                            children: [
                              // Logo feuille stylisé
                              Padding(
                                padding: const EdgeInsets.only(
                                  left: 40,
                                  top: 60,
                                  bottom: 20,
                                ),
                                child: Icon(
                                  Icons.eco,
                                  size: 80,
                                  color: _greenDark.withValues(alpha: 0.6),
                                ),
                              ),

                              const SizedBox(height: 20),

                              // "Bienvenue(s) sur" en cursive
                              Padding(
                                padding:
                                    const EdgeInsets.symmetric(horizontal: 7),
                                child: Text(
                                  'Bienvenue(s) sur',
                                  style: TextStyle(
                                    fontSize: screenWidth * 0.035,
                                    fontStyle: FontStyle.italic,
                                    color: Colors.white,
                                    fontFamily:
                                        'DancingScript', // Police cursive
                                    fontWeight: FontWeight.w400,
                                  ),
                                ),
                              ),

                              const SizedBox(height: 20),

                              // Logo RECYSTATION (image)
                              Padding(
                                padding:
                                    const EdgeInsets.symmetric(horizontal: 15),
                                child: Container(
                                  height: screenWidth *
                                      0.08, // Ajuster la hauteur selon ton logo
                                  child: Image.asset(
                                    'assets/images/logo.png',
                                    fit: BoxFit.contain,
                                    errorBuilder: (context, error, stackTrace) {
                                      // Fallback si l'image n'est pas trouvée
                                      return Text(
                                        'RECYSTATION',
                                        style: TextStyle(
                                          fontSize: screenWidth * 0.055,
                                          fontWeight: FontWeight.w900,
                                          color: Colors.white,
                                          letterSpacing: 2,
                                        ),
                                      );
                                    },
                                  ),
                                ),
                              ),

                              const SizedBox(height: 30),

                              // Description
                              Padding(
                                padding:
                                    const EdgeInsets.symmetric(horizontal: 25),
                                child: Text(
                                  'Recystation est une infrastructure\n'
                                  'environnementale intelligente déployée à '
                                  'Kinshasa (RDC) pour :'
                                  ' Gérer la collecte, la valorisation et le tri des déchets solides recyclables.',
                                  style: TextStyle(
                                    fontSize: screenWidth * 0.018,
                                    color: Colors.white.withValues(alpha: 0.95),
                                    height: 1,
                                  ),
                                ),
                              ),
                            ],
                          ),
                        ],
                      ),
                    ),
                  ),
                );
              },
            ),
          ),

          // ============================================================
          // PANNEAU DROIT - BLANC (2/3 de l'écran)
          // ============================================================
          Expanded(
            flex: 2,
            child: Container(
              color: Colors.white,
              child: Column(
                children: [
                  // --- BARRE SUPÉRIEURE ---
                  Container(
                    padding: const EdgeInsets.symmetric(
                      horizontal: 30,
                      vertical: 15,
                    ),
                    child: Row(
                      mainAxisAlignment: MainAxisAlignment.end,
                      children: [
                        // Bouton Espace Technique
                        OutlinedButton.icon(
                          onPressed: _showTechnicalSpaceDialog,
                          icon: const Icon(
                            Icons.settings,
                            size: 25,
                            color: Colors.redAccent,
                          ),
                          label: const Text(
                            'ESPACE TECHNIQUE',
                            style: TextStyle(
                              fontSize: 12,
                              fontWeight: FontWeight.w700,
                              letterSpacing: 1,
                            ),
                          ),
                          style: OutlinedButton.styleFrom(
                            foregroundColor: Colors.redAccent,
                            side: const BorderSide(
                              color: Color(0xFFFFEBEE),
                            ),
                            backgroundColor: const Color(0xFFFFEBEE),
                            shape: RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(20),
                            ),
                            padding: const EdgeInsets.symmetric(
                              horizontal: 20,
                              vertical: 12,
                            ),
                          ),
                        ),

                        const SizedBox(width: 20),

                        // Sélecteur de langue
                        LanguageSelector(
                          selectedLanguage: _selectedLanguage,
                          onLanguageChanged: (lang) {
                            setState(() {
                              _selectedLanguage = lang;
                            });
                          },
                        ),
                      ],
                    ),
                  ),

                  const Divider(height: 1, thickness: 1),

                  // --- CONTENU PRINCIPAL ---
                  Expanded(
                    child: LayoutBuilder(
                      builder: (context, constraints) {
                        final circleSize =
                            (constraints.maxWidth * 0.42).clamp(170.0, 300.0);

                        return SingleChildScrollView(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 24,
                            vertical: 24,
                          ),
                          child: ConstrainedBox(
                            constraints: BoxConstraints(
                              minHeight: constraints.maxHeight - 48,
                            ),
                            child: Column(
                              mainAxisAlignment: MainAxisAlignment.center,
                              children: [
                                // Titre principal
                                Text(
                                  'JETTEZ VOTRE DECHET MAINTENANT !!',
                                  style: TextStyle(
                                    fontSize: screenWidth * 0.028,
                                    fontWeight: FontWeight.w900,
                                    color: Colors.black87,
                                    letterSpacing: 1,
                                  ),
                                ),

                                const SizedBox(height: 40),

                                // Icône poubelle dans cercle vert
                                Container(
                                  width: circleSize,
                                  height: circleSize,
                                  decoration: const BoxDecoration(
                                    color: _greenPrimary,
                                    shape: BoxShape.circle,
                                  ),
                                  child: Stack(
                                    alignment: Alignment.center,
                                    children: [
                                      // Flèches qui tombent (en haut)
                                      Positioned(
                                        top: 15,
                                        child: Row(
                                          mainAxisSize: MainAxisSize.min,
                                          children: [
                                            _buildArrow(),
                                            const SizedBox(width: 20),
                                            _buildArrow(),
                                            const SizedBox(width: 20),
                                            _buildArrow(),
                                          ],
                                        ),
                                      ),

                                      // Icône poubelle
                                      const Icon(
                                        Icons.delete_outline,
                                        size: 120,
                                        color: Colors.white,
                                      ),
                                    ],
                                  ),
                                ),

                                const SizedBox(height: 50),

                                // Texte secondaire
                                Text(
                                  'VOUS pouvez aussi',
                                  style: TextStyle(
                                    fontSize: screenWidth * 0.015,
                                    color: Colors.black54,
                                  ),
                                ),

                                const SizedBox(height: 10),

                                Text(
                                  'GAGNER DES RECYCOINS',
                                  style: TextStyle(
                                    fontSize: screenWidth * 0.018,
                                    fontWeight: FontWeight.w800,
                                    color: Colors.black87,
                                    letterSpacing: 1,
                                  ),
                                ),

                                const SizedBox(height: 30),

                                // Bouton jaune RecyCoins
                                ElevatedButton.icon(
                                  onPressed: () {
                                    // TODO: Navigation vers l'écran de gain de RecyCoins
                                    _navigateToRecycoinsScreen();
                                  },
                                  icon: const Icon(
                                    Icons.toll_rounded,
                                    size: 28,
                                    color: Color.fromARGB(255, 10, 222, 24),
                                  ),
                                  label: const Text(
                                    'CLIQUE ICI POUR GAGNER DE RECYCOINS',
                                    style: TextStyle(
                                      fontSize: 18,
                                      fontWeight: FontWeight.w800,
                                      color: Colors.white,
                                      letterSpacing: 1,
                                    ),
                                  ),
                                  style: ElevatedButton.styleFrom(
                                    backgroundColor: _yellowAccent,
                                    foregroundColor: Colors.white,
                                    padding: const EdgeInsets.symmetric(
                                      horizontal: 50,
                                      vertical: 20,
                                    ),
                                    shape: RoundedRectangleBorder(
                                      borderRadius: BorderRadius.circular(30),
                                    ),
                                    elevation: 4,
                                    shadowColor:
                                        _yellowDark.withValues(alpha: 0.5),
                                  ),
                                ),
                              ],
                            ),
                          ),
                        );
                      },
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

  // Widget pour les flèches qui tombent
  Widget _buildArrow() {
    return const Icon(
      Icons.arrow_downward,
      size: 30,
      color: Colors.white,
    );
  }

  // Dialog pour l'espace technique
  void _showTechnicalSpaceDialog() {
    showDialog(
      context: context,
      builder: (dialogContext) => AlertDialog(
        title: const Text('Espace Technique'),
        content: const Text(
          'Accès réservé aux techniciens de maintenance.\n'
          'Veuillez vous authentifier avec votre badge.',
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(dialogContext),
            child: const Text('Annuler'),
          ),
          ElevatedButton(
            onPressed: () {
              Navigator.pop(dialogContext);
              Navigator.push(
                context,
                MaterialPageRoute(
                  builder: (context) => const RoleSelectionScreen(),
                ),
              );
            },
            child: const Text('S\'authentifier'),
          ),
        ],
      ),
    );
  }

  // Navigation vers l'écran RecyCoins
  void _navigateToRecycoinsScreen() {
    Navigator.push(
      context,
      MaterialPageRoute(
        builder: (context) => const CitizenWelcomeScreen(),
      ),
    );
  }
}
