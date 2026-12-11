import 'package:flutter/material.dart';
import '../widgets/language_selector.dart';
import '../../recos_service.dart';

// ⚠️ IMPORTS CONSERVÉS EXACTEMENT COMME TU LES AS FOURNIS
import '../citizen/presentation/pages/analysis_page.dart'; 
import 'choice_screen.dart'; 

class HomeScreen extends StatefulWidget {
  const HomeScreen({super.key});

  @override
  State<HomeScreen> createState() => _HomeScreenState();
}

class _HomeScreenState extends State<HomeScreen> {
  String _selectedLanguage = 'FR';
  final RecyOSService _recyService = RecyOSService();

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _greenDark = Color(0xFF00A844);
  static const Color _yellowAccent = Color(0xFFFFC107);
  static const Color _yellowDark = Color(0xFFFFA000);

  @override
  void initState() {
    super.initState();
    _recyService.connect();
  }

  @override
  void dispose() {
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      body: Row(
        children: [
          // ============================================================
          // PANNEAU GAUCHE - VERT (1/3 de l'écran) - ZÉRO SCROLL & ZÉRO OVERFLOW
          // ============================================================
          Expanded(
            flex: 1,
            child: Container(
              color: _greenPrimary,
              child: Center(
                child: FittedBox(
                  fit: BoxFit.scaleDown,
                  child: Stack(
                    clipBehavior: Clip.none, // Permet aux décorations de dépasser légèrement sans casser le layout
                    children: [
                      // Contenu principal (détermine la taille de base du Stack)
                      Padding(
                        padding: const EdgeInsets.all(40.0),
                        child: Column(
                          mainAxisSize: MainAxisSize.min, // 🔑 CLÉ POUR ÉVITER L'OVERFLOW
                          crossAxisAlignment: CrossAxisAlignment.start,
                          children: [
                            Icon(Icons.eco, size: 80, color: _greenDark.withOpacity(0.6)),
                            const SizedBox(height: 20),
                            Text(
                              'Bienvenue(s) sur',
                              style: TextStyle(
                                fontSize: 28,
                                fontStyle: FontStyle.italic,
                                color: Colors.white,
                                fontFamily: 'DancingScript',
                                fontWeight: FontWeight.w400,
                              ),
                            ),
                            const SizedBox(height: 20),
                            SizedBox(
                              height: 60,
                              child: Image.asset(
                                'assets/images/logo.png',
                                fit: BoxFit.contain,
                                alignment: Alignment.centerLeft,
                                errorBuilder: (context, error, stackTrace) {
                                  return const Text(
                                    'RECYSTATION',
                                    style: TextStyle(
                                      fontSize: 44,
                                      fontWeight: FontWeight.w900,
                                      color: Colors.white,
                                      letterSpacing: 2,
                                    ),
                                  );
                                },
                              ),
                            ),
                            const SizedBox(height: 30),
                            const Text(
                              'Recystation est une infrastructure\n'
                              'environnementale intelligente déployée à\n'
                              'Kinshasa (RDC) pour :\n'
                              'Gérer la collecte, la valorisation et le tri\n'
                              'des déchets solides recyclables.',
                              style: TextStyle(
                                fontSize: 14,
                                color: Colors.white,
                                height: 1.4,
                              ),
                            ),
                          ],
                        ),
                      ),
                      
                      // Décorations d'arrière-plan (Positionnées par rapport au contenu principal)
                      Positioned(
                        top: 40,
                        right: 0,
                        child: Icon(Icons.eco, size: 120, color: _greenDark.withOpacity(0.3)),
                      ),
                      Positioned(
                        bottom: 80,
                        right: 20,
                        child: Icon(Icons.eco, size: 100, color: _greenDark.withOpacity(0.25)),
                      ),
                      Positioned(
                        bottom: 20,
                        right: 0,
                        child: Icon(Icons.eco, size: 80, color: _greenDark.withOpacity(0.2)),
                      ),
                    ],
                  ),
                ),
              ),
            ),
          ),

          // ============================================================
          // PANNEAU DROIT - BLANC (2/3 de l'écran) - ZÉRO SCROLL & ZÉRO OVERFLOW
          // ============================================================
          Expanded(
            flex: 2,
            child: Container(
              color: Colors.white,
              child: Column(
                children: [
                  // --- BARRE SUPÉRIEURE ---
                  Container(
                    padding: const EdgeInsets.symmetric(horizontal: 30, vertical: 15),
                    child: Row(
                      mainAxisAlignment: MainAxisAlignment.end,
                      children: [
                        OutlinedButton.icon(
                          onPressed: _showTechnicalSpaceDialog,
                          icon: const Icon(Icons.settings, size: 25, color: Colors.redAccent),
                          label: const Text(
                            'ESPACE TECHNIQUE',
                            style: TextStyle(fontSize: 12, fontWeight: FontWeight.w700, letterSpacing: 1),
                          ),
                          style: OutlinedButton.styleFrom(
                            foregroundColor: Colors.redAccent,
                            side: const BorderSide(color: Color(0xFFFFEBEE)),
                            backgroundColor: const Color(0xFFFFEBEE),
                            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(20)),
                            padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 12),
                          ),
                        ),
                        const SizedBox(width: 20),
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
                    child: Center(
                      child: FittedBox(
                        fit: BoxFit.scaleDown,
                        child: Padding(
                          padding: const EdgeInsets.all(24.0),
                          child: Column(
                            mainAxisSize: MainAxisSize.min, // 🔑 CLÉ POUR ÉVITER L'OVERFLOW
                            mainAxisAlignment: MainAxisAlignment.center,
                            children: [
                              Text(
                                'JETTEZ VOTRE DÉCHET\nMAINTENANT !!',
                                style: TextStyle(
                                  fontSize: 36,
                                  fontWeight: FontWeight.w900,
                                  color: Colors.black87,
                                  letterSpacing: 1,
                                  height: 1.2,
                                ),
                                textAlign: TextAlign.center,
                              ),
                              const SizedBox(height: 30),
                              Container(
                                width: 250,
                                height: 250,
                                decoration: const BoxDecoration(
                                  color: _greenPrimary,
                                  shape: BoxShape.circle,
                                ),
                                child: const Stack(
                                  alignment: Alignment.center,
                                  children: [
                                    Positioned(
                                      top: 15,
                                      child: Row(
                                        mainAxisSize: MainAxisSize.min,
                                        children: [
                                          Icon(Icons.arrow_downward, size: 30, color: Colors.white),
                                          SizedBox(width: 20),
                                          Icon(Icons.arrow_downward, size: 30, color: Colors.white),
                                          SizedBox(width: 20),
                                          Icon(Icons.arrow_downward, size: 30, color: Colors.white),
                                        ],
                                      ),
                                    ),
                                    Icon(Icons.delete_outline, size: 120, color: Colors.white),
                                  ],
                                ),
                              ),
                              const SizedBox(height: 40),
                              const Text(
                                'VOUS pouvez aussi',
                                style: TextStyle(fontSize: 18, color: Colors.black54),
                              ),
                              const SizedBox(height: 10),
                              const Text(
                                'GAGNER DES RECYCOINS',
                                style: TextStyle(fontSize: 24, fontWeight: FontWeight.w800, color: Colors.black87, letterSpacing: 1),
                              ),
                              const SizedBox(height: 30),
                              ElevatedButton.icon(
                                onPressed: _navigateToRecycoinsScreen,
                                icon: const Icon(Icons.toll_rounded, size: 28, color: Colors.white),
                                label: const Text(
                                  'CLIQUE ICI POUR GAGNER DES RECYCOINS',
                                  style: TextStyle(fontSize: 18, fontWeight: FontWeight.w800, color: Colors.white, letterSpacing: 1),
                                ),
                                style: ElevatedButton.styleFrom(
                                  backgroundColor: _yellowAccent,
                                  foregroundColor: Colors.white,
                                  padding: const EdgeInsets.symmetric(horizontal: 50, vertical: 20),
                                  shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(30)),
                                  elevation: 4,
                                  shadowColor: _yellowDark.withOpacity(0.5),
                                ),
                              ),
                            ],
                          ),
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
    );
  }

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

  void _navigateToRecycoinsScreen() {
    Navigator.push(
      context,
      MaterialPageRoute(
        builder: (context) => const CitizenWelcomeScreen(),
      ),
    );
  }
}