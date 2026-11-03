import 'package:flutter/material.dart';

class TechnicianLogsScreen extends StatefulWidget {
  const TechnicianLogsScreen({super.key});

  @override
  State<TechnicianLogsScreen> createState() => _TechnicianLogsScreenState();
}

class _TechnicianLogsScreenState extends State<TechnicianLogsScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _pinkButton = Color(0xFFF4C2C2);
  static const Color _yellowWarning = Color(0xFFFFA726);
  static const Color _redAlert = Color(0xFFEF5350);

  String _searchQuery = '';
  String _selectedFilter = 'TOUS';
  int _currentPage = 1;
  final int _itemsPerPage = 5;
  DateTime? _selectedDate;

  final List<Map<String, dynamic>> _allLogs = [
    {'date': '14.02.26 - 02:28', 'service': 'plugin-ia-vision', 'message': 'Déchet détecté: bouteille_plastique_pet (34%)', 'level': 'CRITIQUE', 'timestamp': DateTime(2026, 2, 14, 2, 28)},
    {'date': '14.02.26 - 01:15', 'service': 'bin-sensor', 'message': 'Bac Plastique: niveau 85% atteint', 'level': 'WARNING', 'timestamp': DateTime(2026, 2, 14, 1, 15)},
    {'date': '13.02.26 - 22:00', 'service': 'system-monitor', 'message': 'Température CPU: 65°C (normal)', 'level': 'INFO', 'timestamp': DateTime(2026, 2, 13, 22, 0)},
    {'date': '13.02.26 - 18:30', 'service': 'plugin-recycoins', 'message': 'Crédit de +15 RecyCoins appliqué (User: Aurore)', 'level': 'INFO', 'timestamp': DateTime(2026, 2, 13, 18, 30)},
    {'date': '12.02.26 - 14:10', 'service': 'mqttactor-bridge', 'message': 'Latence UART élevée: 120ms (seuil: 50ms)', 'level': 'WARNING', 'timestamp': DateTime(2026, 2, 12, 14, 10)},
    {'date': '12.02.26 - 09:05', 'service': 'camera-module', 'message': 'Perte de flux vidéo caméra 2', 'level': 'CRITIQUE', 'timestamp': DateTime(2026, 2, 12, 9, 5)},
    {'date': '11.02.26 - 23:45', 'service': 'system-monitor', 'message': 'Sauvegarde automatique effectuée', 'level': 'INFO', 'timestamp': DateTime(2026, 2, 11, 23, 45)},
    {'date': '11.02.26 - 15:20', 'service': 'door-actuator', 'message': 'Erreur d\'ouverture trappe: obstruction', 'level': 'CRITIQUE', 'timestamp': DateTime(2026, 2, 11, 15, 20)},
    {'date': '10.02.26 - 11:00', 'service': 'plugin-ia-vision', 'message': 'Modèle IA mis à jour vers v2.4.1', 'level': 'INFO', 'timestamp': DateTime(2026, 2, 10, 11, 0)},
    {'date': '10.02.26 - 08:30', 'service': 'bin-sensor', 'message': 'Calibration capteur ultrason effectuée', 'level': 'INFO', 'timestamp': DateTime(2026, 2, 10, 8, 30)},
    {'date': '09.02.26 - 19:15', 'service': 'network', 'message': 'Reconnexion WiFi établie', 'level': 'WARNING', 'timestamp': DateTime(2026, 2, 9, 19, 15)},
    {'date': '09.02.26 - 12:00', 'service': 'system-monitor', 'message': 'Redémarrage planifié du système', 'level': 'INFO', 'timestamp': DateTime(2026, 2, 9, 12, 0)},
  ];

  Color _getLevelColor(String level) {
    switch (level) {
      case 'INFO': return _greenPrimary;
      case 'WARNING': return _yellowWarning;
      case 'CRITIQUE': return _redAlert;
      default: return Colors.grey;
    }
  }

  List<Map<String, dynamic>> get _filteredLogs {
    return _allLogs.where((log) {
      bool matchesSearch = _searchQuery.isEmpty || 
          log['message'].toLowerCase().contains(_searchQuery.toLowerCase()) ||
          log['service'].toLowerCase().contains(_searchQuery.toLowerCase());
      bool matchesFilter = _selectedFilter == 'TOUS' || log['level'] == _selectedFilter;
      bool matchesDate = _selectedDate == null || 
          (log['timestamp'] as DateTime).year == _selectedDate!.year &&
          (log['timestamp'] as DateTime).month == _selectedDate!.month &&
          (log['timestamp'] as DateTime).day == _selectedDate!.day;
      return matchesSearch && matchesFilter && matchesDate;
    }).toList();
  }

  List<Map<String, dynamic>> get _paginatedLogs {
    int startIndex = (_currentPage - 1) * _itemsPerPage;
    int endIndex = startIndex + _itemsPerPage;
    if (startIndex >= _filteredLogs.length) return [];
    return _filteredLogs.sublist(
      startIndex, 
      endIndex > _filteredLogs.length ? _filteredLogs.length : endIndex
    );
  }

  int get _totalPages => (_filteredLogs.length / _itemsPerPage).ceil();

  void _applyFilter(String filter) {
    setState(() {
      _selectedFilter = filter;
      _currentPage = 1;
    });
  }

  void _openCalendar() {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Sélectionner une date'),
        content: SizedBox(
          width: 350,
          height: 400,
          child: CalendarDatePicker(
            initialDate: _selectedDate ?? DateTime.now(),
            firstDate: DateTime(2024),
            lastDate: DateTime(2030),
            onDateChanged: (date) {
              Navigator.pop(context);
              setState(() {
                _selectedDate = date;
                _currentPage = 1;
              });
            },
          ),
        ),
        actions: [
          TextButton(
            onPressed: () {
              Navigator.pop(context);
              setState(() {
                _selectedDate = null;
                _currentPage = 1;
              });
            },
            child: const Text('Effacer le filtre'),
          ),
          TextButton(
            onPressed: () => Navigator.pop(context),
            child: const Text('Annuler'),
          ),
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final logs = _paginatedLogs;

    return Scaffold(
      backgroundColor: Colors.white,
      body: Column(
        children: [
          // HEADER
          Padding(
            padding: const EdgeInsets.fromLTRB(20, 12, 20, 8),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Row(
                  children: [
                    Icon(Icons.eco, size: 26, color: _greenPrimary),
                    const SizedBox(width: 8),
                    const Text('Recystation', style: TextStyle(fontSize: 19, fontWeight: FontWeight.w700, color: _greenPrimary)),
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

          // Ligne Maintenance + Santé Globale
          Padding(
            padding: const EdgeInsets.fromLTRB(20, 0, 20, 8),
            child: Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                const Text(
                  'MAINTENANCE - RECY-KIN-042',
                  style: TextStyle(fontSize: 14, fontWeight: FontWeight.w600, color: Colors.grey),
                ),
                Row(
                  children: [
                    const Text(
                      'SANTÉ GLOBALE: 92%',
                      style: TextStyle(fontSize: 14, fontWeight: FontWeight.w600, color: _greenPrimary),
                    ),
                    const SizedBox(width: 6),
                    Icon(Icons.check_circle, color: _greenPrimary, size: 18),
                  ],
                ),
              ],
            ),
          ),

          const Divider(height: 1, thickness: 1),

          // CONTENU PRINCIPAL
          Expanded(
            child: Padding(
              padding: const EdgeInsets.all(24),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'LOGS SYSTÈME',
                    style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold, color: Colors.black87),
                  ),
                  const SizedBox(height: 20),

                  // Barre de recherche, filtres et calendrier
                  Row(
                    children: [
                      // Recherche
                      Expanded(
                        flex: 2,
                        child: Container(
                          decoration: BoxDecoration(
                            border: Border.all(color: Colors.grey[300]!),
                            borderRadius: BorderRadius.circular(8),
                          ),
                          child: TextField(
                            onChanged: (value) {
                              setState(() {
                                _searchQuery = value;
                                _currentPage = 1;
                              });
                            },
                            decoration: InputDecoration(
                              hintText: 'Recherche',
                              prefixIcon: const Icon(Icons.search, color: Colors.grey),
                              border: InputBorder.none,
                              contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
                            ),
                          ),
                        ),
                      ),
                      const SizedBox(width: 16),

                      // Filtres
                      Expanded(
                        flex: 3,
                        child: Row(
                          children: [
                            _buildFilterChip('TOUS'),
                            const SizedBox(width: 8),
                            _buildFilterChip('INFO'),
                            const SizedBox(width: 8),
                            _buildFilterChip('WARNING'),
                            const SizedBox(width: 8),
                            _buildFilterChip('CRITIQUE'),
                          ],
                        ),
                      ),
                      const SizedBox(width: 16),

                      // Icône Calendrier
                      GestureDetector(
                        onTap: _openCalendar,
                        child: Container(
                          padding: const EdgeInsets.all(12),
                          decoration: BoxDecoration(
                            color: _selectedDate != null ? _greenPrimary.withOpacity(0.1) : Colors.grey[100],
                            borderRadius: BorderRadius.circular(8),
                            border: Border.all(color: _selectedDate != null ? _greenPrimary : Colors.grey[300]!),
                          ),
                          child: Icon(
                            Icons.calendar_today,
                            color: _selectedDate != null ? _greenPrimary : Colors.grey[700],
                            size: 20,
                          ),
                        ),
                      ),
                    ],
                  ),

                  const SizedBox(height: 24),

                  // Tableau des logs (FIXE, sans scroll)
                  Expanded(
                    child: Container(
                      decoration: BoxDecoration(
                        color: Colors.grey[50],
                        borderRadius: BorderRadius.circular(12),
                        border: Border.all(color: Colors.grey[200]!),
                      ),
                      child: Column(
                        children: [
                          // En-têtes
                          Container(
                            padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
                            decoration: BoxDecoration(
                              color: Colors.white,
                              borderRadius: const BorderRadius.vertical(top: Radius.circular(12)),
                              border: Border(bottom: BorderSide(color: Colors.grey[200]!)),
                            ),
                            child: const Row(
                              children: [
                                Expanded(flex: 2, child: Text('Heure/Date', style: TextStyle(fontWeight: FontWeight.bold, color: Colors.black87, fontSize: 13))),
                                Expanded(flex: 2, child: Text('Service/Composant', style: TextStyle(fontWeight: FontWeight.bold, color: Colors.black87, fontSize: 13))),
                                Expanded(flex: 3, child: Text('Message Technique', style: TextStyle(fontWeight: FontWeight.bold, color: Colors.black87, fontSize: 13))),
                                Expanded(child: Text('Niveau', style: TextStyle(fontWeight: FontWeight.bold, color: Colors.black87, fontSize: 13))),
                              ],
                            ),
                          ),

                          // Liste des logs (FIXE, exactement 5 lignes)
                          Expanded(
                            child: Column(
                              children: List.generate(_itemsPerPage, (index) {
                                if (index >= logs.length) {
                                  return Expanded(
                                    child: Container(
                                      color: index % 2 == 0 ? Colors.white : Colors.grey[100],
                                    ),
                                  );
                                }
                                final log = logs[index];
                                return Expanded(
                                  child: Container(
                                    padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
                                    decoration: BoxDecoration(
                                      color: index % 2 == 0 ? Colors.white : Colors.grey[100],
                                      border: index < _itemsPerPage - 1 ? Border(bottom: BorderSide(color: Colors.grey[200]!)) : null,
                                    ),
                                    child: Row(
                                      children: [
                                        Expanded(flex: 2, child: Text(log['date'], style: const TextStyle(fontSize: 13, color: Colors.black87))),
                                        Expanded(flex: 2, child: Text(log['service'], style: const TextStyle(fontSize: 13, fontWeight: FontWeight.w500, color: Colors.black87))),
                                        Expanded(flex: 3, child: Text(log['message'], style: const TextStyle(fontSize: 13, color: Colors.black87), maxLines: 2, overflow: TextOverflow.ellipsis)),
                                        Expanded(
                                          child: Container(
                                            padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
                                            decoration: BoxDecoration(
                                              color: _getLevelColor(log['level']).withOpacity(0.2),
                                              borderRadius: BorderRadius.circular(12),
                                            ),
                                            child: Text(
                                              log['level'],
                                              style: TextStyle(fontSize: 11, fontWeight: FontWeight.bold, color: _getLevelColor(log['level'])),
                                              textAlign: TextAlign.center,
                                            ),
                                          ),
                                        ),
                                      ],
                                    ),
                                  ),
                                );
                              }),
                            ),
                          ),

                          // Pagination
                          Container(
                            padding: const EdgeInsets.all(12),
                            decoration: BoxDecoration(
                              color: Colors.white,
                              borderRadius: const BorderRadius.vertical(bottom: Radius.circular(12)),
                              border: Border(top: BorderSide(color: Colors.grey[200]!)),
                            ),
                            child: Row(
                              mainAxisAlignment: MainAxisAlignment.center,
                              children: [
                                TextButton(
                                  onPressed: _currentPage > 1 ? () => setState(() => _currentPage--) : null,
                                  child: Text(
                                    '< prev',
                                    style: TextStyle(color: _currentPage > 1 ? Colors.grey[700] : Colors.grey[300], fontSize: 13),
                                  ),
                                ),
                                const SizedBox(width: 20),
                                for (int i = 1; i <= _totalPages; i++)
                                  Padding(
                                    padding: const EdgeInsets.symmetric(horizontal: 4),
                                    child: GestureDetector(
                                      onTap: () => setState(() => _currentPage = i),
                                      child: Container(
                                        padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
                                        decoration: BoxDecoration(
                                          color: _currentPage == i ? _greenPrimary : Colors.grey[200],
                                          borderRadius: BorderRadius.circular(6),
                                        ),
                                        child: Text(
                                          '${i.toString().padLeft(2, '0')}',
                                          style: TextStyle(
                                            color: _currentPage == i ? Colors.white : Colors.grey[700],
                                            fontWeight: _currentPage == i ? FontWeight.bold : FontWeight.normal,
                                            fontSize: 13,
                                          ),
                                        ),
                                      ),
                                    ),
                                  ),
                                const SizedBox(width: 20),
                                TextButton(
                                  onPressed: _currentPage < _totalPages ? () => setState(() => _currentPage++) : null,
                                  child: Text(
                                    'next >',
                                    style: TextStyle(color: _currentPage < _totalPages ? Colors.grey[700] : Colors.grey[300], fontSize: 13),
                                  ),
                                ),
                              ],
                            ),
                          ),
                        ],
                      ),
                    ),
                  ),

                  const SizedBox(height: 20),

                  // Bouton EXIT
                  Row(
                    mainAxisAlignment: MainAxisAlignment.end,
                    children: [
                      ElevatedButton.icon(
                        onPressed: () => Navigator.pop(context),
                        icon: const Icon(Icons.exit_to_app, size: 20),
                        label: const Text(
                          'EXIT',
                          style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                        ),
                        style: ElevatedButton.styleFrom(
                          backgroundColor: const Color.fromARGB(153, 246, 78, 78),
                          foregroundColor: Color.fromARGB(221, 237, 3, 3),
                          padding: const EdgeInsets.symmetric(horizontal: 30, vertical: 14),
                          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(30)),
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

  Widget _buildFilterChip(String label) {
    final isSelected = _selectedFilter == label;
    return GestureDetector(
      onTap: () => _applyFilter(label),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
        decoration: BoxDecoration(
          color: isSelected ? _greenPrimary : Colors.grey[200],
          borderRadius: BorderRadius.circular(20),
        ),
        child: Text(
          label,
          style: TextStyle(
            color: isSelected ? Colors.white : Colors.black87,
            fontWeight: FontWeight.w600,
            fontSize: 12,
          ),
        ),
      ),
    );
  }
}