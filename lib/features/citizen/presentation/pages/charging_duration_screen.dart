import 'package:flutter/material.dart';

class ChargingDurationScreen extends StatefulWidget {
  const ChargingDurationScreen({super.key});

  @override
  State<ChargingDurationScreen> createState() => _ChargingDurationScreenState();
}

class _ChargingDurationScreenState extends State<ChargingDurationScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _yellowAccent = Color(0xFFFFC107);
  
  int? selectedDuration; // 15, 30, or 60 minutes
  final Map<int, int> durationCosts = {
    15: 15, // 15 min = 15 RecyCoins
    30: 25, // 30 min = 25 RecyCoins
    60: 40, // 60 min = 40 RecyCoins
  };

  @override
  Widget build(BuildContext context) {
    final cost = selectedDuration != null ? durationCosts[selectedDuration] : 0;

    return Scaffold(
      backgroundColor: Colors.white.withOpacity(0.9),
      body: Center(
        child: Container(
          margin: const EdgeInsets.all(24),
          padding: const EdgeInsets.all(32),
          decoration: BoxDecoration(
            color: Colors.white,
            borderRadius: BorderRadius.circular(24),
            boxShadow: [
              BoxShadow(
                color: Colors.black.withOpacity(0.2),
                blurRadius: 20,
                offset: const Offset(0, 10),
              ),
            ],
          ),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              // Header avec icône
              Container(
                padding: const EdgeInsets.all(16),
                decoration: BoxDecoration(
                  color: _greenPrimary.withOpacity(0.1),
                  shape: BoxShape.circle,
                ),
                child: Icon(
                  Icons.battery_charging_full,
                  size: 48,
                  color: _greenPrimary,
                ),
              ),
              const SizedBox(height: 24),

              const Text(
                'Choisir la Durée de la Charge',
                style: TextStyle(
                  fontSize: 24,
                  fontWeight: FontWeight.bold,
                  color: Colors.black87,
                ),
                textAlign: TextAlign.center,
              ),
              const SizedBox(height: 32),

              // Options de durée
              _buildDurationOption(15, cost == 15),
              const SizedBox(height: 12),
              _buildDurationOption(30, cost == 25),
              const SizedBox(height: 12),
              _buildDurationOption(60, cost == 40),
              const SizedBox(height: 32),

              // Coût en RecyCoins
              Container(
                padding: const EdgeInsets.all(16),
                decoration: BoxDecoration(
                  color: _yellowAccent.withOpacity(0.1),
                  borderRadius: BorderRadius.circular(12),
                  border: Border.all(color: _yellowAccent, width: 2),
                ),
                child: Row(
                  mainAxisAlignment: MainAxisAlignment.center,
                  children: [
                    Icon(Icons.monetization_on, color: _yellowAccent, size: 24),
                    const SizedBox(width: 8),
                    Text(
                      'Total à déduire: $cost RecyCoins',
                      style: TextStyle(
                        fontSize: 18,
                        fontWeight: FontWeight.bold,
                        color: _yellowAccent,
                      ),
                    ),
                  ],
                ),
              ),
              const SizedBox(height: 32),

              // Boutons d'action
              Row(
                children: [
                  Expanded(
                    child: OutlinedButton(
                      onPressed: () {
                        Navigator.pop(context);
                      },
                      style: OutlinedButton.styleFrom(
                        foregroundColor: Colors.grey,
                        side: const BorderSide(color: Colors.grey, width: 2),
                        padding: const EdgeInsets.symmetric(vertical: 16),
                        shape: RoundedRectangleBorder(
                          borderRadius: BorderRadius.circular(16),
                        ),
                      ),
                      child: const Text(
                        'Annuler',
                        style: TextStyle(
                          fontSize: 16,
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                    ),
                  ),
                  const SizedBox(width: 16),
                  Expanded(
                    child: ElevatedButton(
                      onPressed: selectedDuration != null
                          ? () {
                              // TODO: Activer le port de charge
                              Navigator.popUntil(context, (route) => route.isFirst);
                            }
                          : null,
                      style: ElevatedButton.styleFrom(
                        backgroundColor: _greenPrimary,
                        foregroundColor: Colors.white,
                        padding: const EdgeInsets.symmetric(vertical: 16),
                        shape: RoundedRectangleBorder(
                          borderRadius: BorderRadius.circular(16),
                        ),
                        elevation: 4,
                        disabledBackgroundColor: Colors.grey[300],
                      ),
                      child: const Text(
                        'Confirmer',
                        style: TextStyle(
                          fontSize: 16,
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
    );
  }

  Widget _buildDurationOption(int minutes, bool isSelected) {
    return GestureDetector(
      onTap: () {
        setState(() {
          selectedDuration = minutes;
        });
      },
      child: Container(
        padding: const EdgeInsets.symmetric(vertical: 16, horizontal: 24),
        decoration: BoxDecoration(
          color: isSelected ? _greenPrimary : Colors.grey[100],
          borderRadius: BorderRadius.circular(16),
          border: Border.all(
            color: isSelected ? _greenPrimary : Colors.grey[300]!,
            width: 2,
          ),
        ),
        child: Row(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            Icon(
              Icons.access_time,
              color: isSelected ? Colors.white : Colors.black54,
              size: 24,
            ),
            const SizedBox(width: 12),
            Text(
              '$minutes min',
              style: TextStyle(
                fontSize: 20,
                fontWeight: FontWeight.bold,
                color: isSelected ? Colors.white : Colors.black87,
              ),
            ),
          ],
        ),
      ),
    );
  }
}