import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'charging_ports_screen.dart';

class CitizenOtpScreen extends StatefulWidget {
  const CitizenOtpScreen({super.key});

  @override
  State<CitizenOtpScreen> createState() => _CitizenOtpScreenState();
}

class _CitizenOtpScreenState extends State<CitizenOtpScreen> {
  final List<TextEditingController> _otpControllers =
      List.generate(6, (index) => TextEditingController());
  final List<FocusNode> _focusNodes = List.generate(6, (index) => FocusNode());

  static const Color _greenPrimary = Color(0xFF00C853);

  @override
  void dispose() {
    for (var controller in _otpControllers) {
      controller.dispose();
    }
    for (var node in _focusNodes) {
      node.dispose();
    }
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      resizeToAvoidBottomInset: true,
      body: Row(
        children: [
          // PARTIE GAUCHE : Verte
          Expanded(
            flex: 1,
            child: Container(
              color: _greenPrimary,
              child: Stack(
                children: [
                  Positioned(
                    top: 30,
                    left: 30,
                    child: Row(
                      children: [
                        const Icon(Icons.eco, color: Colors.white, size: 24),
                        const SizedBox(width: 8),
                        const Text(
                          'Recystation',
                          style: TextStyle(
                            color: Colors.white,
                            fontSize: 20,
                            fontWeight: FontWeight.bold,
                          ),
                        ),
                      ],
                    ),
                  ),
                  Positioned(
                    top: 30,
                    right: 30,
                    child: const Row(
                      children: [
                        Text('FR',
                            style: TextStyle(
                                color: Colors.white,
                                fontWeight: FontWeight.bold)),
                        Text(' | ', style: TextStyle(color: Colors.white70)),
                        Text('LN', style: TextStyle(color: Colors.white70)),
                        Text(' | ', style: TextStyle(color: Colors.white70)),
                        Text('SW', style: TextStyle(color: Colors.white70)),
                      ],
                    ),
                  ),
                  const Center(
                    child: Icon(Icons.phone_android,
                        size: 200, color: Colors.white),
                  ),
                  Positioned(
                    top: 100,
                    left: 80,
                    child: Column(
                      children: [
                        Icon(Icons.eco,
                            size: 70, color: Colors.white.withOpacity(0.25)),
                        const SizedBox(height: 8),
                        Icon(Icons.delete,
                            size: 55, color: Colors.white.withOpacity(0.25)),
                      ],
                    ),
                  ),
                  Positioned(
                    top: 100,
                    right: 200,
                    child: Icon(Icons.monetization_on,
                        size: 55, color: Colors.white.withOpacity(0.25)),
                  ),
                  Positioned(
                    top: 300,
                    left: 150,
                    child: Icon(Icons.recycling,
                        size: 65, color: Colors.white.withOpacity(0.2)),
                  ),
                  Positioned(
                    top: 280,
                    right: 10,
                    child: Icon(Icons.battery_charging_full,
                        size: 55, color: Colors.white.withOpacity(0.25)),
                  ),
                  Positioned(
                    bottom: 60,
                    left: 10,
                    child: Icon(Icons.delete_forever,
                        size: 80, color: Colors.white.withOpacity(0.2)),
                  ),
                  Positioned(
                    bottom: 80,
                    right: 50,
                    child: Icon(Icons.settings,
                        size: 65, color: Colors.white.withOpacity(0.25)),
                  ),
                ],
              ),
            ),
          ),

          // PARTIE DROITE : Blanche
          Expanded(
            flex: 1,
            child: Container(
              color: Colors.white,
              child: Center(
                child: SingleChildScrollView(
                  physics: const AlwaysScrollableScrollPhysics(),
                  padding: const EdgeInsets.symmetric(horizontal: 40),
                  child: Column(
                    mainAxisAlignment: MainAxisAlignment.center,
                    children: [
                      const Text(
                        'CHARGER MON TÉLÉPHONE',
                        style: TextStyle(
                          fontSize: 28,
                          fontWeight: FontWeight.bold,
                          color: _greenPrimary,
                        ),
                      ),
                      const SizedBox(height: 15),
                      const Text(
                        'Entrez le code OTP de votre session de charge',
                        style: TextStyle(
                          fontSize: 14,
                          color: Colors.black54,
                        ),
                        textAlign: TextAlign.center,
                      ),
                      const SizedBox(height: 40),

                      // Champs OTP
                      Row(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: List.generate(6, (index) {
                          return Container(
                            width: 50,
                            height: 60,
                            margin: const EdgeInsets.symmetric(horizontal: 4),
                            decoration: BoxDecoration(
                              border:
                                  Border.all(color: _greenPrimary, width: 2),
                              borderRadius: BorderRadius.circular(12),
                            ),
                            child: TextField(
                              controller: _otpControllers[index],
                              focusNode: _focusNodes[index],
                              textAlign: TextAlign.center,
                              keyboardType: TextInputType.number,
                              maxLength: 1,
                              inputFormatters: [
                                FilteringTextInputFormatter.digitsOnly,
                              ],
                              style: const TextStyle(
                                fontSize: 28,
                                fontWeight: FontWeight.bold,
                                color: _greenPrimary,
                              ),
                              decoration: const InputDecoration(
                                counterText: '',
                                border: InputBorder.none,
                              ),
                              onChanged: (value) {
                                if (value.isNotEmpty && index < 5) {
                                  _focusNodes[index + 1].requestFocus();
                                } else if (value.isEmpty && index > 0) {
                                  _focusNodes[index - 1].requestFocus();
                                }
                              },
                            ),
                          );
                        }),
                      ),
                      const SizedBox(height: 40),

                      // Bouton Valider
                      SizedBox(
                        width: double.infinity,
                        height: 50,
                        child: ElevatedButton(
                          onPressed: () {
                            final otp =
                                _otpControllers.map((c) => c.text).join();
                            if (otp.length == 6) {
                              _validateOtp(context, otp);
                            } else {
                              ScaffoldMessenger.of(context).showSnackBar(
                                const SnackBar(
                                    content: Text(
                                        'Veuillez entrer les 6 chiffres du code OTP')),
                              );
                            }
                          },
                          style: ElevatedButton.styleFrom(
                            backgroundColor: _greenPrimary,
                            foregroundColor: Colors.white,
                            elevation: 2,
                            shape: RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(12),
                            ),
                          ),
                          child: const Text(
                            'VALIDER',
                            style: TextStyle(
                              fontSize: 18,
                              fontWeight: FontWeight.bold,
                            ),
                          ),
                        ),
                      ),

                      const SizedBox(height: 20),

                      // Renvoyer le code
                      GestureDetector(
                        onTap: () {
                          ScaffoldMessenger.of(context).showSnackBar(
                            const SnackBar(
                              content: Text('Code OTP renvoyé'),
                              backgroundColor: _greenPrimary,
                            ),
                          );
                        },
                        child: const Text(
                          'Renvoyer le code OTP',
                          style: TextStyle(
                            color: _greenPrimary,
                            fontSize: 16,
                            fontWeight: FontWeight.w600,
                            decoration: TextDecoration.underline,
                          ),
                        ),
                      ),
                      const SizedBox(height: 20),

                      // Retour
                      GestureDetector(
                        onTap: () => Navigator.pop(context),
                        child: const Text(
                          'Retour',
                          style: TextStyle(
                            color: Colors.grey,
                            fontSize: 16,
                            decoration: TextDecoration.underline,
                          ),
                        ),
                      ),
                      const SizedBox(height: 20),
                    ],
                  ),
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  Future<void> _validateOtp(BuildContext context, String otp) async {
    print('📤 Envoi au serveur: POST /api/citizen/charge/validate');
    print('   OTP: $otp');

    await Future.delayed(const Duration(milliseconds: 800));

    if (!context.mounted) return;

    showDialog(
      context: context,
      barrierDismissible: false,
      builder: (dialogContext) => AlertDialog(
        title: const Row(
          children: [
            Icon(Icons.check_circle, color: _greenPrimary),
            SizedBox(width: 8),
            Text('Code valide'),
          ],
        ),
        content: Column(
          mainAxisSize: MainAxisSize.min,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text('Votre session de charge est activée.'),
            const SizedBox(height: 12),
            const Row(
              children: [
                Icon(Icons.timer, color: _greenPrimary, size: 24),
                SizedBox(width: 8),
                Text('Durée de chargement : 30 minutes',
                    style:
                        TextStyle(fontWeight: FontWeight.bold, fontSize: 16)),
              ],
            ),
          ],
        ),
        actions: [
          TextButton(
            onPressed: () {
              Navigator.pop(dialogContext);
              Navigator.push(
                context,
                MaterialPageRoute(
                  builder: (context) => const ChargingPortsScreen(),
                ),
              );
            },
            child: const Text('COMMENCER LA CHARGE'),
          ),
        ],
      ),
    );
  }
}
