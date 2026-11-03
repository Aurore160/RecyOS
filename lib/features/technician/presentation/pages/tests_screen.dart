import 'package:flutter/material.dart';
import 'dart:async';

class TechnicianTestsScreen extends StatefulWidget {
  const TechnicianTestsScreen({super.key});

  @override
  State<TechnicianTestsScreen> createState() => _TechnicianTestsScreenState();
}

class _TechnicianTestsScreenState extends State<TechnicianTestsScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _pinkButton = Color(0xFFF4C2C2);
  static const Color _redAlert = Color(0xFFEF5350);

  // État des tests
  bool _isScanningAll = false;
  String? _currentlyScanningComponent;
  String? _currentlyTestingComponent;
  Map<String, bool> _componentTestStatus = {};
  Map<String, String> _componentTestLogs = {};

  @override
  Widget build(BuildContext context) {
    // Si un scan est en cours
    if (_currentlyScanningComponent != null) {
      return _buildScanningScreen();
    }

    // Si un test est en cours
    if (_currentlyTestingComponent != null) {
      return _buildRealTimeTestScreen();
    }

    // Écran principal (ton design actuel)
    return _buildMainScreen();
  }

  // ÉCRAN PRINCIPAL - Ton design actuel préservé
  Widget _buildMainScreen() {
    return Scaffold(
      backgroundColor: Colors.grey[50],
      body: Column(
        children: [
          // Header
          Container(
            color: Colors.white,
            padding: const EdgeInsets.fromLTRB(20, 12, 20, 8),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    Icon(Icons.eco, size: 26, color: _greenPrimary),
                    const SizedBox(width: 8),
                    const Text(
                      'Recystation',
                      style: TextStyle(
                        fontSize: 19,
                        fontWeight: FontWeight.w700,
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
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'TESTS DIAGNOSTICS',
                    style: TextStyle(
                      fontSize: 22,
                      fontWeight: FontWeight.bold,
                      color: Colors.black87,
                    ),
                  ),
                  const SizedBox(height: 24),

                  // Bouton Lancer tous les tests
                  Center(
                    child: ElevatedButton.icon(
                      onPressed: _isScanningAll ? null : _launchAllTests,
                      icon: _isScanningAll
                          ? const SizedBox(
                              width: 20,
                              height: 20,
                              child: CircularProgressIndicator(
                                strokeWidth: 2,
                                valueColor:
                                    AlwaysStoppedAnimation<Color>(Colors.white),
                              ),
                            )
                          : const Icon(Icons.play_arrow, size: 28),
                      label: Text(
                        _isScanningAll
                            ? 'SCAN EN COURS...'
                            : 'LANCER TOUS LES TESTS',
                        style: const TextStyle(
                          fontSize: 16,
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                      style: ElevatedButton.styleFrom(
                        backgroundColor: _greenPrimary,
                        foregroundColor: Colors.white,
                        padding: const EdgeInsets.symmetric(
                          horizontal: 40,
                          vertical: 16,
                        ),
                        shape: RoundedRectangleBorder(
                          borderRadius: BorderRadius.circular(30),
                        ),
                        elevation: 2,
                      ),
                    ),
                  ),
                  const SizedBox(height: 30),

                  // Grille des tests
                  Expanded(
                    child: GridView.count(
                      crossAxisCount: 4,
                      mainAxisSpacing: 16,
                      crossAxisSpacing: 16,
                      children: [
                        _buildTestCard(
                            icon: Icons.camera_alt,
                            title: 'Caméras',
                            componentId: 'camera'),
                        _buildTestCard(
                            icon: Icons.sensors,
                            title: 'Capteurs',
                            componentId: 'sensors'),
                        _buildTestCard(
                            icon: Icons.settings,
                            title: 'Servomoteurs',
                            componentId: 'servomotors'),
                        _buildTestCard(
                            icon: Icons.hardware,
                            title: 'Vérins',
                            componentId: 'cylinders'),
                        _buildTestCard(
                            icon: Icons.touch_app,
                            title: 'Écran Tactile',
                            componentId: 'screen'),
                        _buildTestCard(
                            icon: Icons.usb,
                            title: 'Ports USB',
                            componentId: 'usb'),
                        _buildTestCard(
                            icon: Icons.wifi,
                            title: 'Connexion',
                            componentId: 'connection'),
                        _buildTestCard(
                            icon: Icons.solar_power,
                            title: 'Panneaux Solaires',
                            componentId: 'solar'),
                      ],
                    ),
                  ),

                  const SizedBox(height: 24),

                  // Bouton EXIT
                  Row(
                    mainAxisAlignment: MainAxisAlignment.end,
                    children: [
                      ElevatedButton.icon(
                        onPressed: () => Navigator.pop(context),
                        icon: const Icon(Icons.exit_to_app),
                        label: const Text(
                          'EXIT',
                          style: TextStyle(
                              fontSize: 16, fontWeight: FontWeight.bold),
                        ),
                        style: ElevatedButton.styleFrom(
                          backgroundColor: const Color.fromARGB(153, 246, 78, 78),
                          foregroundColor: Color.fromARGB(221, 237, 3, 3),
                          padding: const EdgeInsets.symmetric(
                              horizontal: 30, vertical: 14),
                          shape: RoundedRectangleBorder(
                            borderRadius: BorderRadius.circular(30),
                          ),
                        ),
                      ),
                    ],
                  ),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }

  // ÉCRAN DE SCAN - Interface comme sur ton image
  Widget _buildScanningScreen() {
    return Scaffold(
      backgroundColor: Colors.white,
      body: Stack(
        children: [
          // Feuilles décoratives en arrière-plan
          Positioned(
            top: 100,
            left: 50,
            child: Icon(Icons.eco,
                size: 80, color: _greenPrimary.withOpacity(0.1)),
          ),
          Positioned(
            top: 200,
            right: 80,
            child: Icon(Icons.eco,
                size: 60, color: _greenPrimary.withOpacity(0.1)),
          ),
          Positioned(
            bottom: 150,
            left: 100,
            child: Icon(Icons.eco,
                size: 70, color: _greenPrimary.withOpacity(0.1)),
          ),
          Positioned(
            bottom: 100,
            right: 50,
            child: Icon(Icons.eco,
                size: 90, color: _greenPrimary.withOpacity(0.1)),
          ),

          // Contenu principal centré
          Center(
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                // QR Code / Icône de scan animée
                Container(
                  padding: const EdgeInsets.all(40),
                  decoration: BoxDecoration(
                    color: _greenPrimary.withOpacity(0.1),
                    borderRadius: BorderRadius.circular(20),
                  ),
                  child: AnimatedContainer(
                    duration: const Duration(milliseconds: 500),
                    child: Icon(
                      _getComponentIcon(_currentlyScanningComponent ?? ''),
                      size: 120,
                      color: _greenPrimary,
                    ),
                  ),
                ),
                const SizedBox(height: 40),

                // Texte de scan
                Text(
                  'Scan en cours',
                  style: const TextStyle(
                    fontSize: 28,
                    fontWeight: FontWeight.bold,
                    color: Colors.black87,
                  ),
                ),
                const SizedBox(height: 16),

                Text(
                  _getComponentName(_currentlyScanningComponent ?? ''),
                  style: const TextStyle(
                    fontSize: 20,
                    color: Colors.black54,
                  ),
                ),
                const SizedBox(height: 40),

                // Indicateur de chargement animé
                const CircularProgressIndicator(
                  valueColor: AlwaysStoppedAnimation<Color>(_greenPrimary),
                  strokeWidth: 4,
                ),
              ],
            ),
          ),

          // Bouton Annuler en bas
          Positioned(
            bottom: 40,
            left: 0,
            right: 0,
            child: Center(
              child: ElevatedButton(
                onPressed: () {
                  setState(() {
                    _currentlyScanningComponent = null;
                    _isScanningAll = false;
                  });
                },
                style: ElevatedButton.styleFrom(
                  backgroundColor: const Color.fromARGB(153, 246, 78, 78),
                  foregroundColor: Color.fromARGB(221, 237, 3, 3),
                  padding:
                      const EdgeInsets.symmetric(horizontal: 40, vertical: 14),
                  shape: RoundedRectangleBorder(
                      borderRadius: BorderRadius.circular(30)),
                ),
                child: const Text(
                  'ANNULER',
                  style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  // ÉCRAN DE TEST EN TEMPS RÉEL
  Widget _buildRealTimeTestScreen() {
    return Scaffold(
      backgroundColor: Colors.white,
      body: Column(
        children: [
          // Header
          Container(
            color: Colors.white,
            padding: const EdgeInsets.fromLTRB(20, 12, 20, 8),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    Icon(Icons.eco, size: 26, color: _greenPrimary),
                    const SizedBox(width: 8),
                    const Text(
                      'Recystation',
                      style: TextStyle(
                        fontSize: 19,
                        fontWeight: FontWeight.w700,
                        color: _greenPrimary,
                      ),
                    ),
                  ],
                ),
                const Text(
                  'TEST EN COURS',
                  style: TextStyle(
                    fontSize: 16,
                    fontWeight: FontWeight.bold,
                    color: _greenPrimary,
                  ),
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
                  // Titre du composant testé
                  Text(
                    'Test: ${_getComponentName(_currentlyTestingComponent ?? '')}',
                    style: const TextStyle(
                      fontSize: 24,
                      fontWeight: FontWeight.bold,
                      color: Colors.black87,
                    ),
                  ),
                  const SizedBox(height: 30),

                  // Zone de visualisation en temps réel
                  Expanded(
                    child: Container(
                      width: double.infinity,
                      decoration: BoxDecoration(
                        color: Colors.black,
                        borderRadius: BorderRadius.circular(16),
                        border: Border.all(color: _greenPrimary, width: 3),
                      ),
                      child: Stack(
                        children: [
                          // Simulation du flux caméra ou données
                          Center(
                            child: Column(
                              mainAxisAlignment: MainAxisAlignment.center,
                              children: [
                                Icon(
                                  _getComponentIcon(
                                      _currentlyTestingComponent ?? ''),
                                  size: 100,
                                  color: _greenPrimary.withOpacity(0.5),
                                ),
                                const SizedBox(height: 20),
                                const Text(
                                  'Flux en direct...',
                                  style: TextStyle(
                                    fontSize: 18,
                                    color: Colors.white70,
                                  ),
                                ),
                                const SizedBox(height: 10),
                                // Indicateur d'activité
                                Row(
                                  mainAxisAlignment: MainAxisAlignment.center,
                                  children: List.generate(3, (index) {
                                    return Padding(
                                      padding: const EdgeInsets.symmetric(
                                          horizontal: 4),
                                      child: AnimatedContainer(
                                        duration: Duration(
                                            milliseconds: 300 + (index * 100)),
                                        width: 8,
                                        height: 8,
                                        decoration: BoxDecoration(
                                          color: _greenPrimary,
                                          shape: BoxShape.circle,
                                        ),
                                      ),
                                    );
                                  }),
                                ),
                              ],
                            ),
                          ),

                          // Overlay d'informations
                          Positioned(
                            top: 16,
                            left: 16,
                            child: Container(
                              padding: const EdgeInsets.symmetric(
                                  horizontal: 12, vertical: 6),
                              decoration: BoxDecoration(
                                color: _redAlert,
                                borderRadius: BorderRadius.circular(4),
                              ),
                              child: const Row(
                                children: [
                                  Icon(Icons.fiber_manual_record,
                                      size: 8, color: Colors.white),
                                  SizedBox(width: 6),
                                  Text(
                                    'REC',
                                    style: TextStyle(
                                      color: Colors.white,
                                      fontWeight: FontWeight.bold,
                                      fontSize: 12,
                                    ),
                                  ),
                                ],
                              ),
                            ),
                          ),

                          // Statut en temps réel
                          Positioned(
                            bottom: 16,
                            left: 16,
                            right: 16,
                            child: Container(
                              padding: const EdgeInsets.all(12),
                              decoration: BoxDecoration(
                                color: Colors.black54,
                                borderRadius: BorderRadius.circular(8),
                              ),
                              child: Column(
                                crossAxisAlignment: CrossAxisAlignment.start,
                                children: [
                                  const Text(
                                    'Statut du test:',
                                    style: TextStyle(
                                      color: Colors.white70,
                                      fontSize: 12,
                                    ),
                                  ),
                                  const SizedBox(height: 4),
                                  Row(
                                    children: [
                                      Icon(
                                        Icons.check_circle,
                                        size: 16,
                                        color: _greenPrimary,
                                      ),
                                      const SizedBox(width: 8),
                                      const Text(
                                        'Composant détecté et fonctionnel',
                                        style: TextStyle(
                                          color: Colors.white,
                                          fontWeight: FontWeight.w600,
                                          fontSize: 14,
                                        ),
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

                  const SizedBox(height: 24),

                  // Logs en temps réel
                  Container(
                    width: double.infinity,
                    padding: const EdgeInsets.all(16),
                    decoration: BoxDecoration(
                      color: Colors.grey[100],
                      borderRadius: BorderRadius.circular(12),
                      border: Border.all(color: Colors.grey[300]!),
                    ),
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        const Text(
                          'Logs du test:',
                          style: TextStyle(
                            fontSize: 14,
                            fontWeight: FontWeight.bold,
                            color: Colors.black87,
                          ),
                        ),
                        const SizedBox(height: 8),
                        Text(
                          _componentTestLogs[_currentlyTestingComponent] ??
                              'Initialisation du test...',
                          style: const TextStyle(
                            fontSize: 12,
                            color: Colors.black54,
                            fontFamily: 'monospace',
                          ),
                          maxLines: 3,
                        ),
                      ],
                    ),
                  ),

                  const SizedBox(height: 24),

                  // Boutons d'action
                  Row(
                    children: [
                      // Bouton Enregistrer et Quitter
                      Expanded(
                        child: ElevatedButton.icon(
                          onPressed: _saveAndQuit,
                          icon: const Icon(Icons.save),
                          label: const Text(
                            'ENREGISTRER & QUITTER',
                            style: TextStyle(
                                fontSize: 16, fontWeight: FontWeight.bold),
                          ),
                          style: ElevatedButton.styleFrom(
                            backgroundColor: _greenPrimary,
                            foregroundColor: Colors.white,
                            padding: const EdgeInsets.symmetric(vertical: 16),
                            shape: RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(30),
                            ),
                          ),
                        ),
                      ),
                      const SizedBox(width: 16),
                      // Bouton Annuler
                      Expanded(
                        child: ElevatedButton.icon(
                          onPressed: _cancelTest,
                          icon: const Icon(Icons.close),
                          label: const Text(
                            'ANNULER',
                            style: TextStyle(
                                fontSize: 16, fontWeight: FontWeight.bold),
                          ),
                          style: ElevatedButton.styleFrom(
                            backgroundColor: const Color.fromARGB(153, 246, 78, 78),
                            foregroundColor: Color.fromARGB(221, 237, 3, 3),
                            padding: const EdgeInsets.symmetric(vertical: 16),
                            shape: RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(30),
                            ),
                          ),
                        ),
                      ),
                    ],
                  ),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildTestCard({
    required IconData icon,
    required String title,
    required String componentId,
  }) {
    final isTested = _componentTestStatus[componentId] ?? false;

    return Container(
      decoration: BoxDecoration(
        color: Colors.white,
        borderRadius: BorderRadius.circular(16),
        border: Border.all(
          color: isTested ? _greenPrimary : Colors.grey[200]!,
          width: isTested ? 2 : 1,
        ),
        boxShadow: [
          BoxShadow(
            color: Colors.black.withOpacity(0.04),
            blurRadius: 10,
            offset: const Offset(0, 4),
          ),
        ],
      ),
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(icon, size: 40, color: isTested ? _greenPrimary : _greenPrimary),
          const SizedBox(height: 12),
          Text(
            title,
            style: const TextStyle(
              fontSize: 14,
              fontWeight: FontWeight.w700,
              color: Colors.black87,
            ),
            textAlign: TextAlign.center,
          ),
          if (isTested) ...[
            const SizedBox(height: 8),
            const Icon(
              Icons.check_circle,
              size: 20,
              color: _greenPrimary,
            ),
          ],
          const SizedBox(height: 12),
          GestureDetector(
            onTap: () => _startComponentTest(componentId),
            child: Container(
              padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 6),
              decoration: BoxDecoration(
                color: _greenPrimary.withOpacity(0.1),
                borderRadius: BorderRadius.circular(20),
              ),
              child: Row(
                mainAxisSize: MainAxisSize.min,
                children: [
                  Text(
                    'Tester',
                    style: TextStyle(
                      fontSize: 12,
                      color: _greenPrimary,
                      fontWeight: FontWeight.bold,
                    ),
                  ),
                  const SizedBox(width: 4),
                  Icon(Icons.arrow_forward, size: 12, color: _greenPrimary),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }

  // MÉTHODES DE FONCTIONNALITÉ

  // Lancer tous les tests
  Future<void> _launchAllTests() async {
    setState(() {
      _isScanningAll = true;
    });

    final components = [
      'camera',
      'sensors',
      'servomotors',
      'cylinders',
      'screen',
      'usb',
      'connection',
      'solar'
    ];

    for (var componentId in components) {
      // Scan
      setState(() {
        _currentlyScanningComponent = componentId;
      });

      await Future.delayed(const Duration(seconds: 2));

      // Test
      setState(() {
        _currentlyScanningComponent = null;
        _currentlyTestingComponent = componentId;
      });

      await Future.delayed(const Duration(seconds: 3));

      // Sauvegarder le résultat
      setState(() {
        _componentTestStatus[componentId] = true;
        _componentTestLogs[componentId] =
            'Test terminé avec succès - ${DateTime.now().toIso8601String()}';
        _currentlyTestingComponent = null;
      });

      // Créer le log (simulation)
      _createLog(componentId, true);
    }

    setState(() {
      _isScanningAll = false;
    });

    if (mounted) {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text('Tous les tests ont été effectués avec succès'),
          backgroundColor: _greenPrimary,
        ),
      );
    }
  }

  // Démarrer le test d'un composant
  Future<void> _startComponentTest(String componentId) async {
    // Étape 1: Scan
    setState(() {
      _currentlyScanningComponent = componentId;
    });

    // Simulation du scan (2 secondes)
    await Future.delayed(const Duration(seconds: 2));

    // Simulation: 90% de réussite
    final scanSuccess = true;

    if (!mounted) return;

    if (scanSuccess) {
      // Étape 2: Test en temps réel
      setState(() {
        _currentlyScanningComponent = null;
        _currentlyTestingComponent = componentId;
        _componentTestLogs[componentId] =
            'Initialisation...\nConnexion au composant...\nComposant détecté OK';
      });

      // Simulation du test en temps réel (3 secondes)
      await Future.delayed(const Duration(seconds: 3));

      if (mounted) {
        setState(() {
          _componentTestLogs[componentId] =
              'Test en cours...\nVérification des paramètres...\nTous les tests sont concluants';
        });
      }
    } else {
      // Échec du scan
      setState(() {
        _currentlyScanningComponent = null;
      });

      if (mounted) {
        _showScanFailedDialog(componentId);
      }
    }
  }

  // Afficher le dialog d'échec de scan
  void _showScanFailedDialog(String componentId) {
    showDialog(
      context: context,
      barrierDismissible: false,
      builder: (context) => AlertDialog(
        title: Row(
          children: [
            Icon(Icons.error, color: _redAlert),
            const SizedBox(width: 8),
            const Text('Échec du Scan'),
          ],
        ),
        content: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            const Text(
              'Le composant n\'a pas pu être détecté.',
              style: TextStyle(fontSize: 16),
            ),
            const SizedBox(height: 16),
            Text(
              _getComponentName(componentId),
              style: const TextStyle(
                fontWeight: FontWeight.bold,
                color: _redAlert,
              ),
            ),
          ],
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context),
            child: const Text('QUITTER'),
          ),
          ElevatedButton(
            onPressed: () {
              Navigator.pop(context);
              _startComponentTest(componentId); // Réessayer
            },
            style: ElevatedButton.styleFrom(
              backgroundColor: _greenPrimary,
            ),
            child: const Text('RÉESSAYER'),
          ),
        ],
      ),
    );
  }

  // Enregistrer et quitter
  void _saveAndQuit() {
    final componentId = _currentlyTestingComponent;
    if (componentId == null) {
      return;
    }

    // Créer le log
    _createLog(componentId, true);

    setState(() {
      _componentTestStatus[componentId] = true;
      _currentlyTestingComponent = null;
    });

    if (mounted) {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text('Test enregistré avec succès'),
          backgroundColor: _greenPrimary,
        ),
      );
    }
  }

  // Annuler le test
  void _cancelTest() {
    setState(() {
      _currentlyTestingComponent = null;
    });
  }

  // Créer un log (simulation d'envoi au serveur)
  Future<void> _createLog(String componentId, bool success) async {
    print('📝 CRÉATION DE LOG');
    print('   Composant: ${_getComponentName(componentId)}');
    print('   Résultat: ${success ? "Succès" : "Échec"}');
    print('   Timestamp: ${DateTime.now().toIso8601String()}');
    print('   Borne ID: RECY-KIN-042');

    // Simulation d'envoi au serveur
    await Future.delayed(const Duration(milliseconds: 200));

    print('   ✅ Log envoyé au serveur');
  }

  // Helpers
  IconData _getComponentIcon(String componentId) {
    switch (componentId) {
      case 'camera':
        return Icons.camera_alt;
      case 'sensors':
        return Icons.sensors;
      case 'servomotors':
        return Icons.settings;
      case 'cylinders':
        return Icons.hardware;
      case 'screen':
        return Icons.touch_app;
      case 'usb':
        return Icons.usb;
      case 'connection':
        return Icons.wifi;
      case 'solar':
        return Icons.solar_power;
      default:
        return Icons.devices;
    }
  }

  String _getComponentName(String componentId) {
    switch (componentId) {
      case 'camera':
        return 'Caméras';
      case 'sensors':
        return 'Capteurs';
      case 'servomotors':
        return 'Servomoteurs';
      case 'cylinders':
        return 'Vérins';
      case 'screen':
        return 'Écran Tactile';
      case 'usb':
        return 'Ports USB';
      case 'connection':
        return 'Connexion';
      case 'solar':
        return 'Panneaux Solaires';
      default:
        return componentId;
    }
  }
}
