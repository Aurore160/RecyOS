import 'package:flutter/material.dart';
//import 'charging_activation_screen.dart'; // Nouvel écran pour afficher la durée et confirmer

class ChargingPortsScreen extends StatefulWidget {
  const ChargingPortsScreen({super.key});

  @override
  State<ChargingPortsScreen> createState() => _ChargingPortsScreenState();
}

class _ChargingPortsScreenState extends State<ChargingPortsScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _redAlert = Color(0xFFEF5350);
  
  int? _selectedPortId;
  
  // Données simulées des ports (2 ports seulement)
  // Dans la vraie version, ces données viendront du système
  // duration: null si occupé, sinon durée en minutes (5 par défaut ou depuis l'app)
  final List<Map<String, dynamic>> ports = const [
    {'id': 1, 'type': 'USB-C', 'status': 'available', 'remaining': null, 'duration': 5},
    {'id': 2, 'type': 'USB-B', 'status': 'occupied', 'remaining': '8 min', 'duration': null},
  ];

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

          // Contenu principal (SANS SCROLL)
          Expanded(
            child: Padding(
              padding: const EdgeInsets.all(24),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'Recharge Ton Téléphone',
                    style: TextStyle(
                      fontSize: 28,
                      fontWeight: FontWeight.bold,
                      color: Colors.black87,
                    ),
                  ),
                  const SizedBox(height: 8),
                  Container(
                    padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
                    decoration: BoxDecoration(
                      color: _greenPrimary.withOpacity(0.1),
                      borderRadius: BorderRadius.circular(8),
                    ),
                    child: Row(
                      mainAxisSize: MainAxisSize.min,
                      children: [
                        Icon(Icons.toll, color: const Color.fromARGB(255, 200, 197, 0), size: 20),
                        const SizedBox(width: 8),
                        const Text(
                          'Tes RecyCoins',
                          style: TextStyle(
                            fontSize: 14,
                            fontWeight: FontWeight.w600,
                            color: _greenPrimary,
                          ),
                        ),
                      ],
                    ),
                  ),
                  const SizedBox(height: 24),

                  // Grille des ports (2 ports, taille réduite)
                  Expanded(
                    child: GridView.builder(
                      gridDelegate: const SliverGridDelegateWithFixedCrossAxisCount(
                        crossAxisCount: 2,
                        crossAxisSpacing: 20,
                        mainAxisSpacing: 20,
                        childAspectRatio: 1.2, // Plus carré
                      ),
                      itemCount: ports.length,
                      itemBuilder: (context, index) {
                        final port = ports[index];
                        final isOccupied = port['status'] == 'occupied';
                        final isSelected = _selectedPortId == port['id'];

                        return GestureDetector(
                          onTap: isOccupied ? null : () {
                            setState(() {
                              _selectedPortId = port['id'];
                            });
                          },
                          child: Container(
                            decoration: BoxDecoration(
                              color: isOccupied 
                                  ? _redAlert.withOpacity(0.1) 
                                  : (isSelected 
                                      ? _greenPrimary.withOpacity(0.2) 
                                      : _greenPrimary.withOpacity(0.1)),
                              borderRadius: BorderRadius.circular(16),
                              border: Border.all(
                                color: isOccupied 
                                    ? _redAlert 
                                    : (isSelected ? _greenPrimary : Colors.grey[300]!),
                                width: isSelected ? 4 : 2,
                              ),
                            ),
                            child: Column(
                              mainAxisAlignment: MainAxisAlignment.center,
                              children: [
                                Icon(
                                  Icons.usb,
                                  size: 40, // Taille réduite
                                  color: isOccupied ? _redAlert : (isSelected ? _greenPrimary : Colors.grey[600]),
                                ),
                                const SizedBox(height: 8),
                                Text(
                                  'Port ${port['id']}',
                                  style: TextStyle(
                                    fontSize: 16, // Taille réduite
                                    fontWeight: FontWeight.bold,
                                    color: isOccupied ? _redAlert : (isSelected ? _greenPrimary : Colors.black87),
                                  ),
                                ),
                                const SizedBox(height: 4),
                                Text(
                                  port['type'],
                                  style: TextStyle(
                                    fontSize: 12, // Taille réduite
                                    color: isOccupied ? _redAlert : Colors.grey[600],
                                  ),
                                ),
                                if (isOccupied) ...[
                                  const SizedBox(height: 8),
                                  Container(
                                    padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                                    decoration: BoxDecoration(
                                      color: _redAlert,
                                      borderRadius: BorderRadius.circular(8),
                                    ),
                                    child: Text(
                                      'OCCUPÉ',
                                      style: TextStyle(
                                        fontSize: 10,
                                        fontWeight: FontWeight.bold,
                                        color: Colors.white,
                                      ),
                                    ),
                                  ),
                                  const SizedBox(height: 4),
                                  Text(
                                    '${port['remaining']}',
                                    style: const TextStyle(
                                      fontSize: 10,
                                      color: _redAlert,
                                      fontWeight: FontWeight.w600,
                                    ),
                                  ),
                                ] else ...[
                                  const SizedBox(height: 8),
                                  if (isSelected)
                                    Container(
                                      padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                                      decoration: BoxDecoration(
                                        color: _greenPrimary,
                                        borderRadius: BorderRadius.circular(8),
                                      ),
                                      child: const Text(
                                        'SÉLECTIONNÉ',
                                        style: TextStyle(
                                          fontSize: 10,
                                          fontWeight: FontWeight.bold,
                                          color: Colors.white,
                                        ),
                                      ),
                                    )
                                  else
                                    Container(
                                      padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                                      decoration: BoxDecoration(
                                        color: _greenPrimary,
                                        borderRadius: BorderRadius.circular(8),
                                      ),
                                      child: const Text(
                                        'LIBRE',
                                        style: TextStyle(
                                          fontSize: 10,
                                          fontWeight: FontWeight.bold,
                                          color: Colors.white,
                                        ),
                                      ),
                                    ),
                                ],
                              ],
                            ),
                          ),
                        );
                      },
                    ),
                  ),
                  const SizedBox(height: 24),

                  // Message d'information si port sélectionné
                  if (_selectedPortId != null)
                    Container(
                      padding: const EdgeInsets.all(16),
                      decoration: BoxDecoration(
                        color: _greenPrimary.withOpacity(0.1),
                        borderRadius: BorderRadius.circular(12),
                        border: Border.all(color: _greenPrimary, width: 2),
                      ),
                      child: Row(
                        children: [
                          Icon(Icons.info_outline, color: _greenPrimary),
                          const SizedBox(width: 12),
                          Expanded(
                            child: Text(
                              'Durée de charge: ${ports.firstWhere((p) => p['id'] == _selectedPortId)['duration']} min',
                              style: const TextStyle(
                                fontSize: 14,
                                fontWeight: FontWeight.w600,
                                color: Colors.black87,
                              ),
                            ),
                          ),
                        ],
                      ),
                    ),
                  const SizedBox(height: 16),

                  // Boutons d'action
                  Row(
                    children: [
                      Expanded(
                        child: ElevatedButton(
                          onPressed: _selectedPortId != null ? () {
                            final selectedPort = ports.firstWhere((p) => p['id'] == _selectedPortId);
                            
                          } : null,
                          style: ElevatedButton.styleFrom(
                            backgroundColor: _selectedPortId != null ? _greenPrimary : Colors.grey[300],
                            foregroundColor: Colors.white,
                            padding: const EdgeInsets.symmetric(vertical: 20),
                            shape: RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(16),
                            ),
                            elevation: 4,
                          ),
                          child: const Text(
                            'ACTIVER LE PORT',
                            style: TextStyle(
                              fontSize: 18,
                              fontWeight: FontWeight.bold,
                            ),
                          ),
                        ),
                      ),
                      const SizedBox(width: 16),
                      Expanded(
                        child: OutlinedButton(
                          onPressed: () {
                            setState(() {
                              _selectedPortId = null;
                            });
                          },
                          style: OutlinedButton.styleFrom(
                            foregroundColor: _greenPrimary,
                            side: const BorderSide(color: _greenPrimary, width: 2),
                            padding: const EdgeInsets.symmetric(vertical: 20),
                            shape: RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(16),
                            ),
                          ),
                          child: const Text(
                            'RETOUR',
                            style: TextStyle(
                              fontSize: 18,
                              fontWeight: FontWeight.bold,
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
}