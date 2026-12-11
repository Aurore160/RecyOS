import 'package:flutter/material.dart';
import 'charging_active_screen.dart';
import '../../../../recos_service.dart';
import 'dart:async';

class ChargingPortsScreen extends StatefulWidget {
  final int? preSelectedDuration;

  const ChargingPortsScreen({super.key, this.preSelectedDuration});

  @override
  State<ChargingPortsScreen> createState() => _ChargingPortsScreenState();
}

class _ChargingPortsScreenState extends State<ChargingPortsScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _redAlert = Color(0xFFEF5350);

  final RecyOSService _recyService = RecyOSService();
  StreamSubscription<Map<String, dynamic>>? _messageSubscription;
  
  int? _selectedPortId;
  List<Map<String, dynamic>> _ports = [];
  bool _isActivating = false;

  @override
  void initState() {
    super.initState();
    _recyService.sendAction("REQUEST_CHARGING_PORTS", {});

    _messageSubscription = _recyService.messageStream.listen((data) {
      if (data['type'] == 'PORTS_UPDATE' && data['data'] != null) {
        if (mounted) {
          setState(() {
            _ports = List<Map<String, dynamic>>.from(data['data']);
            
            if (_selectedPortId != null) {
              final port = _ports.firstWhere(
                (p) => p['port_id'] == _selectedPortId,
                orElse: () => {},
              );
              if (port.isEmpty || port['status'] != 'available') {
                _selectedPortId = null;
              }
            }
          });
        }
      } else if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
        final etat = data['data']['etat'].toString();
        
        if (etat == 'CHARGING_STARTED') {
          if (mounted) {
            setState(() => _isActivating = false);
            final contexte = data['data']['contexte'] ?? {};
            final charge = contexte['charge'] ?? {};
            
            Navigator.pushReplacement(
              context,
              MaterialPageRoute(
                builder: (context) => ChargingActiveScreen(
                  portId: charge['port_id'] ?? _selectedPortId ?? 1,
                  portType: charge['port_type'] ?? 'USB-C',
                  durationMinutes: widget.preSelectedDuration ?? 5,
                ),
              ),
            );
          }
        } else if (etat == 'ERROR') {
          if (mounted) {
            setState(() => _isActivating = false);
            final message = data['data']['message'] ?? 'Une erreur est survenue lors de l\'activation.';
            ScaffoldMessenger.of(context).showSnackBar(
              SnackBar(content: Text(message), backgroundColor: _redAlert),
            );
          }
        }
      }
    });
  }

  @override
  void dispose() {
    _messageSubscription?.cancel();
    super.dispose();
  }

  void _activatePort() {
    if (_selectedPortId == null) return;
    
    setState(() => _isActivating = true);
    
    _recyService.sendAction("ACTIVATE_CHARGING_PORT", {
      "port_id": _selectedPortId,
      "duree_min": widget.preSelectedDuration ?? 5,
    });
  }

  Widget _buildPortCard(Map<String, dynamic> port) {
    final portId = port['port_id'];
    final status = port['status'] as String;
    final isSelected = _selectedPortId == portId;

    final isAvailable = status == 'available';
    final isOccupied = status == 'occupied';
    final isDisabled = status == 'disabled' || status == 'broken';

    Color borderColor;
    Color bgColor;
    Color textColor;

    if (isDisabled) {
      borderColor = Colors.grey[400]!;
      bgColor = Colors.grey[100]!;
      textColor = Colors.grey[600]!;
    } else if (isOccupied) {
      borderColor = _redAlert;
      bgColor = _redAlert.withOpacity(0.1);
      textColor = _redAlert;
    } else if (isSelected) {
      borderColor = _greenPrimary;
      bgColor = _greenPrimary.withOpacity(0.25); // Nuance de vert plus sombre pour la sélection
      textColor = _greenPrimary;
    } else {
      borderColor = _greenPrimary;
      bgColor = _greenPrimary.withOpacity(0.1);
      textColor = _greenPrimary;
    }

    return GestureDetector(
      onTap: isAvailable ? () => setState(() => _selectedPortId = portId) : null,
      child: AnimatedContainer(
        duration: const Duration(milliseconds: 200),
        width: 160, // Taille petite et fixe
        height: 140,
        decoration: BoxDecoration(
          color: bgColor,
          borderRadius: BorderRadius.circular(12),
          border: Border.all(color: borderColor, width: isSelected ? 3 : 2),
          boxShadow: isSelected 
              ? [BoxShadow(color: _greenPrimary.withOpacity(0.3), blurRadius: 8, offset: const Offset(0, 4))]
              : [],
        ),
        child: Padding(
          padding: const EdgeInsets.all(12),
          child: Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              Icon(
                isDisabled ? Icons.do_not_disturb_on : Icons.usb,
                size: 32,
                color: textColor,
              ),
              const SizedBox(height: 8),
              Text(
                'Port $portId',
                style: TextStyle(
                  fontSize: 16,
                  fontWeight: FontWeight.bold,
                  color: textColor,
                ),
              ),
              Text(
                port['type'] ?? 'USB-C',
                style: TextStyle(
                  fontSize: 12,
                  color: textColor.withOpacity(0.8),
                ),
              ),
              const SizedBox(height: 8),
              Container(
                padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                decoration: BoxDecoration(
                  color: textColor.withOpacity(0.15),
                  borderRadius: BorderRadius.circular(4),
                ),
                child: Text(
                  isDisabled ? 'HORS SERVICE' : (isOccupied ? 'OCCUPÉ' : 'LIBRE'),
                  style: TextStyle(
                    fontSize: 11,
                    fontWeight: FontWeight.bold,
                    color: textColor,
                  ),
                ),
              ),
              if (isOccupied && port['remaining_minutes'] != null) ...[
                const SizedBox(height: 4),
                Text(
                  '${port['remaining_minutes']} min',
                  style: const TextStyle(fontSize: 10, color: _redAlert),
                ),
              ],
            ],
          ),
        ),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final duration = widget.preSelectedDuration ?? 5;

    return Scaffold(
      backgroundColor: Colors.white,
      body: Stack(
        children: [
          // ✅ Motifs décoratifs en arrière-plan (comme les autres interfaces)
          Positioned(top: 80, left: 40, child: Icon(Icons.eco, size: 100, color: _greenPrimary.withOpacity(0.08))),
          Positioned(top: 150, right: 60, child: Icon(Icons.battery_charging_full, size: 80, color: _greenPrimary.withOpacity(0.08))),
          Positioned(bottom: 100, left: 80, child: Icon(Icons.usb, size: 90, color: _greenPrimary.withOpacity(0.08))),
          Positioned(bottom: 150, right: 40, child: Icon(Icons.eco, size: 110, color: _greenPrimary.withOpacity(0.06))),

          Column(
            children: [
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

              Expanded(
                child: Center(
                  // ✅ FittedBox garantit que l'interface ne scrolle JAMAIS, même sur petit écran
                  child: FittedBox(
                    fit: BoxFit.scaleDown,
                    child: Column(
                      mainAxisSize: MainAxisSize.min,
                      children: [
                        const SizedBox(height: 20),
                        const Text(
                          'Récharge Ton Téléphone',
                          style: TextStyle(
                            fontSize: 24,
                            fontWeight: FontWeight.bold,
                            color: Colors.black87,
                          ),
                        ),
                        const SizedBox(height: 16),
                        Container(
                          padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
                          decoration: BoxDecoration(
                            color: Colors.amber.withOpacity(0.2),
                            borderRadius: BorderRadius.circular(8),
                          ),
                          child: Row(
                            mainAxisSize: MainAxisSize.min,
                            children: [
                              Icon(Icons.toll, color: Colors.amber, size: 18),
                              const SizedBox(width: 6),
                              Text(
                                'Durée: $duration min',
                                style: const TextStyle(
                                  fontSize: 14,
                                  fontWeight: FontWeight.w600,
                                  color: Colors.black87,
                                ),
                              ),
                            ],
                          ),
                        ),
                        const SizedBox(height: 32),

                        // ✅ Wrap permet d'afficher 1, 2 ou 3 ports de manière compacte et centrée
                        Wrap(
                          alignment: WrapAlignment.center,
                          spacing: 16,
                          runSpacing: 16,
                          children: _ports.isEmpty
                              ? [const SizedBox(width: 160, height: 140, child: Center(child: CircularProgressIndicator(color: _greenPrimary)))]
                              : _ports.map((port) => _buildPortCard(port)).toList(),
                        ),

                        const SizedBox(height: 40),

                        // Boutons d'action
                        Row(
                          mainAxisSize: MainAxisSize.min,
                          children: [
                            SizedBox(
                              width: 280,
                              height: 50,
                              child: ElevatedButton(
                                onPressed: (_selectedPortId != null && !_isActivating) ? _activatePort : null,
                                style: ElevatedButton.styleFrom(
                                  backgroundColor: _selectedPortId != null ? _greenPrimary : Colors.grey[300],
                                  foregroundColor: Colors.white,
                                  shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(25)),
                                ),
                                child: _isActivating
                                    ? const SizedBox(
                                        width: 20,
                                        height: 20,
                                        child: CircularProgressIndicator(color: Colors.white, strokeWidth: 3),
                                      )
                                    : const Text(
                                        'ACTIVER',
                                        style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                                      ),
                              ),
                            ),
                            const SizedBox(width: 16),
                            SizedBox(
                              width: 280,
                              height: 50,
                              child: OutlinedButton(
                                onPressed: _isActivating ? null : () => Navigator.popUntil(context, (route) => route.isFirst),
                                style: OutlinedButton.styleFrom(
                                  foregroundColor: _greenPrimary,
                                  side: const BorderSide(color: _greenPrimary, width: 2),
                                  shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(25)),
                                ),
                                child: const Text(
                                  'RETOUR',
                                  style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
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
              ),
            ],
          ),
        ],
      ),
    );
  }
}