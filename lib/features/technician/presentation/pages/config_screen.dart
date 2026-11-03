import 'package:flutter/material.dart';

class TechnicianConfigScreen extends StatefulWidget {
  const TechnicianConfigScreen({super.key});

  @override
  State<TechnicianConfigScreen> createState() => _TechnicianConfigScreenState();
}

class _TechnicianConfigScreenState extends State<TechnicianConfigScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _pinkButton = Color(0xFFF4C2C2);

  bool _autoMode = true;
  bool _notifications = true;
  bool _debugMode = false;
  String _selectedLanguage = 'FR';
  double _sensitivityLevel = 75.0;

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.grey[50], // Fond légèrement grisé pour faire ressortir les cartes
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

          // Contenu avec Scroll pour les paramètres
          Expanded(
            child: SingleChildScrollView(
              padding: const EdgeInsets.all(24),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'CONFIGURATION',
                    style: TextStyle(
                      fontSize: 22,
                      fontWeight: FontWeight.bold,
                      color: Colors.black87,
                    ),
                  ),
                  const SizedBox(height: 24),

                  // Section: Paramètres Système
                  _buildSectionCard(
                    title: 'Paramètres Système',
                    children: [
                      _buildSettingRow(
                        icon: Icons.language,
                        title: 'Langue',
                        subtitle: 'Sélectionnez la langue de l\'interface',
                        trailing: DropdownButton<String>(
                          value: _selectedLanguage,
                          underline: const SizedBox(),
                          items: ['FR', 'LN', 'SW'].map((String value) {
                            return DropdownMenuItem<String>(
                              value: value,
                              child: Text(value, style: const TextStyle(fontWeight: FontWeight.w600)),
                            );
                          }).toList(),
                          onChanged: (newValue) {
                            setState(() {
                              _selectedLanguage = newValue!;
                            });
                          },
                        ),
                      ),
                      const Divider(height: 1),
                      _buildSettingRow(
                        icon: Icons.auto_mode,
                        title: 'Mode Automatique',
                        subtitle: 'Activation du mode de tri automatique',
                        trailing: Switch(
                          value: _autoMode,
                          onChanged: (value) => setState(() => _autoMode = value),
                          activeColor: _greenPrimary,
                        ),
                      ),
                      const Divider(height: 1),
                      _buildSettingRow(
                        icon: Icons.bug_report,
                        title: 'Mode Debug',
                        subtitle: 'Affichage des logs détaillés',
                        trailing: Switch(
                          value: _debugMode,
                          onChanged: (value) => setState(() => _debugMode = value),
                          activeColor: _greenPrimary,
                        ),
                      ),
                    ],
                  ),

                  const SizedBox(height: 20),

                  // Section: Capteurs
                  _buildSectionCard(
                    title: 'Capteurs',
                    children: [
                      _buildSettingRow(
                        icon: Icons.sensors,
                        title: 'Niveau de Sensibilité',
                        subtitle: 'Ajuster la sensibilité des capteurs',
                        trailing: SizedBox(
                          width: 120,
                          child: Slider(
                            value: _sensitivityLevel,
                            min: 0,
                            max: 100,
                            divisions: 10,
                            label: '${_sensitivityLevel.round()}%',
                            activeColor: _greenPrimary,
                            onChanged: (value) => setState(() => _sensitivityLevel = value),
                          ),
                        ),
                      ),
                      const Divider(height: 1),
                      _buildSettingRow(
                        icon: Icons.camera_alt,
                        title: 'Calibrage Caméra',
                        subtitle: 'Dernier calibrage: 14.02.2026',
                        trailing: ElevatedButton(
                          onPressed: () {},
                          style: ElevatedButton.styleFrom(
                            backgroundColor: _greenPrimary,
                            foregroundColor: Colors.white,
                            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(20)),
                          ),
                          child: const Text('Calibrer', style: TextStyle(fontSize: 13, fontWeight: FontWeight.bold)),
                        ),
                      ),
                    ],
                  ),

                  const SizedBox(height: 20),

                  // Section: Notifications
                  _buildSectionCard(
                    title: 'Notifications',
                    children: [
                      _buildSettingRow(
                        icon: Icons.notifications,
                        title: 'Alertes Système',
                        subtitle: 'Recevoir les notifications de maintenance',
                        trailing: Switch(
                          value: _notifications,
                          onChanged: (value) => setState(() => _notifications = value),
                          activeColor: _greenPrimary,
                        ),
                      ),
                    ],
                  ),

                  const SizedBox(height: 30),

                  // Boutons d'action
                  Row(
                    mainAxisAlignment: MainAxisAlignment.end,
                    children: [
                      ElevatedButton.icon(
                        onPressed: () {
                          ScaffoldMessenger.of(context).showSnackBar(
                            const SnackBar(
                              content: Text('Configuration sauvegardée avec succès'),
                              backgroundColor: _greenPrimary,
                            ),
                          );
                        },
                        icon: const Icon(Icons.save),
                        label: const Text(
                          'SAUVEGARDER',
                          style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                        ),
                        style: ElevatedButton.styleFrom(
                          backgroundColor: _greenPrimary,
                          foregroundColor: Colors.white,
                          padding: const EdgeInsets.symmetric(horizontal: 30, vertical: 14),
                          shape: RoundedRectangleBorder(
                            borderRadius: BorderRadius.circular(30),
                          ),
                        ),
                      ),
                      const SizedBox(width: 16),
                      ElevatedButton.icon(
                        onPressed: () => Navigator.pop(context),
                        icon: const Icon(Icons.exit_to_app),
                        label: const Text(
                          'EXIT',
                          style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                        ),
                        style: ElevatedButton.styleFrom(
                          backgroundColor: _pinkButton,
                          foregroundColor: Colors.black87,
                          padding: const EdgeInsets.symmetric(horizontal: 30, vertical: 14),
                          shape: RoundedRectangleBorder(
                            borderRadius: BorderRadius.circular(30),
                          ),
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 20),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildSectionCard({required String title, required List<Widget> children}) {
    return Container(
      decoration: BoxDecoration(
        color: Colors.white,
        borderRadius: BorderRadius.circular(16),
        boxShadow: [
          BoxShadow(
            color: Colors.black.withOpacity(0.04),
            blurRadius: 10,
            offset: const Offset(0, 4),
          ),
        ],
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Padding(
            padding: const EdgeInsets.all(20),
            child: Text(
              title,
              style: const TextStyle(
                fontSize: 17,
                fontWeight: FontWeight.bold,
                color: Colors.black87,
              ),
            ),
          ),
          const Divider(height: 1),
          ...children,
        ],
      ),
    );
  }

  Widget _buildSettingRow({
    required IconData icon,
    required String title,
    required String subtitle,
    required Widget trailing,
  }) {
    return Padding(
      padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 16),
      child: Row(
        children: [
          Container(
            padding: const EdgeInsets.all(10),
            decoration: BoxDecoration(
              color: _greenPrimary.withOpacity(0.1),
              borderRadius: BorderRadius.circular(12),
            ),
            child: Icon(icon, size: 24, color: _greenPrimary),
          ),
          const SizedBox(width: 16),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  title,
                  style: const TextStyle(
                    fontSize: 16,
                    fontWeight: FontWeight.w700,
                    color: Colors.black87,
                  ),
                ),
                const SizedBox(height: 4),
                Text(
                  subtitle,
                  style: TextStyle(
                    fontSize: 13,
                    color: Colors.grey[600],
                  ),
                ),
              ],
            ),
          ),
          const SizedBox(width: 16),
          trailing,
        ],
      ),
    );
  }
}