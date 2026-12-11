import 'dart:async';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'charging_ports_screen.dart';
import '../../../../recos_service.dart';

class CitizenOtpScreen extends StatefulWidget {
  const CitizenOtpScreen({super.key});

  @override
  State<CitizenOtpScreen> createState() => _CitizenOtpScreenState();
}

class _CitizenOtpScreenState extends State<CitizenOtpScreen> {
  final List<TextEditingController> _otpControllers = List.generate(6, (index) => TextEditingController());
  final List<FocusNode> _focusNodes = List.generate(6, (index) => FocusNode());

  static const Color _greenPrimary = Color(0xFF00C853);
  final RecyOSService _recyService = RecyOSService();
  StreamSubscription? _otpSubscription;
  bool _isLoading = false;

  @override
  void initState() {
    super.initState();
    _recyService.connect(); // ✅ Connexion garantie
  }

  @override
  void dispose() {
    for (var controller in _otpControllers) controller.dispose();
    for (var node in _focusNodes) node.dispose();
    _otpSubscription?.cancel();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      resizeToAvoidBottomInset: true,
      body: Row(
        children: [
          Expanded(
            flex: 1,
            child: Container(
              color: _greenPrimary,
              child: Stack(
                children: [
                  Positioned(top: 30, left: 30, child: Row(children: [const Icon(Icons.eco, color: Colors.white, size: 24), const SizedBox(width: 8), const Text('Recystation', style: TextStyle(color: Colors.white, fontSize: 20, fontWeight: FontWeight.bold))])),
                  Positioned(top: 30, right: 30, child: const Row(children: [Text('FR', style: TextStyle(color: Colors.white, fontWeight: FontWeight.bold)), Text(' | ', style: TextStyle(color: Colors.white70)), Text('LN', style: TextStyle(color: Colors.white70)), Text(' | ', style: TextStyle(color: Colors.white70)), Text('SW', style: TextStyle(color: Colors.white70))])),
                  const Center(child: Icon(Icons.phone_android, size: 200, color: Colors.white)),
                  Positioned(top: 100, left: 80, child: Column(children: [Icon(Icons.eco, size: 70, color: Colors.white.withOpacity(0.25)), const SizedBox(height: 8), Icon(Icons.delete, size: 55, color: Colors.white.withOpacity(0.25))])),
                  Positioned(top: 100, right: 200, child: Icon(Icons.monetization_on, size: 55, color: Colors.white.withOpacity(0.25))),
                  Positioned(top: 300, left: 150, child: Icon(Icons.recycling, size: 65, color: Colors.white.withOpacity(0.2))),
                  Positioned(top: 280, right: 10, child: Icon(Icons.battery_charging_full, size: 55, color: Colors.white.withOpacity(0.25))),
                  Positioned(bottom: 60, left: 10, child: Icon(Icons.delete_forever, size: 80, color: Colors.white.withOpacity(0.2))),
                  Positioned(bottom: 80, right: 50, child: Icon(Icons.settings, size: 65, color: Colors.white.withOpacity(0.25))),
                ],
              ),
            ),
          ),
          Expanded(
            flex: 1,
            child: Container(
              color: Colors.white,
              child: Center(
                child: Padding(
                  padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
                  child: Column(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      const Text('CHARGER MON TÉLÉPHONE', style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: _greenPrimary)),
                      const SizedBox(height: 15),
                      const SizedBox(width: 400, child: Text('Entrez le code OTP de votre session de charge', style: TextStyle(fontSize: 14, color: Colors.black54), textAlign: TextAlign.center)),
                      const SizedBox(height: 40),
                      Row(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: List.generate(6, (index) {
                          return Container(
                            width: 50, height: 60, margin: const EdgeInsets.symmetric(horizontal: 4),
                            decoration: BoxDecoration(border: Border.all(color: _greenPrimary, width: 2), borderRadius: BorderRadius.circular(12)),
                            child: TextField(
                              controller: _otpControllers[index],
                              focusNode: _focusNodes[index],
                              textAlign: TextAlign.center,
                              keyboardType: TextInputType.number,
                              maxLength: 1,
                              inputFormatters: [FilteringTextInputFormatter.digitsOnly],
                              style: const TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: _greenPrimary),
                              decoration: const InputDecoration(counterText: '', border: InputBorder.none),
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
                      SizedBox(
                        width: 300, height: 50,
                        child: ElevatedButton(
                          onPressed: _isLoading ? null : () => _validateOtp(context),
                          style: ElevatedButton.styleFrom(backgroundColor: _isLoading ? Colors.grey : _greenPrimary, foregroundColor: Colors.white, shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12))),
                          child: _isLoading ? const SizedBox(width: 20, height: 20, child: CircularProgressIndicator(color: Colors.white, strokeWidth: 2)) : const Text('VALIDER', style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold)),
                        ),
                      ),
                      const SizedBox(height: 30),
                      GestureDetector(
                        onTap: _isLoading ? null : () => Navigator.pop(context),
                        child: const Text('Retour', style: TextStyle(color: Colors.grey, fontSize: 16, decoration: TextDecoration.underline)),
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

  Future<void> _validateOtp(BuildContext context) async {
    final otp = _otpControllers.map((c) => c.text).join();
    if (otp.length != 6) {
      ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Veuillez entrer les 6 chiffres du code OTP')));
      return;
    }

    setState(() => _isLoading = true);
    _recyService.sendAction("VALIDATE_CHARGE_OTP", {"otp": otp, "timestamp": DateTime.now().toIso8601String()});

    Timer? timeout = Timer(const Duration(seconds: 10), () {
      if (_isLoading) {
        setState(() => _isLoading = false);
        ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Délai d\'attente dépassé. Vérifiez votre connexion.'), backgroundColor: Colors.red));
        _otpSubscription?.cancel();
      }
    });

    _otpSubscription = _recyService.messageStream.listen((data) {
      if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
        final etat = data['data']['etat'].toString().trim();
        
        if (etat == 'CHARGE_OTP_VALIDATED' || etat == 'AUTHENTICATED') {
          timeout?.cancel();
          _otpSubscription?.cancel();
          setState(() => _isLoading = false);
          Navigator.push(context, MaterialPageRoute(builder: (context) => const ChargingPortsScreen()));
        } else if (etat == 'ERROR' || etat == 'INVALID_OTP') {
          timeout?.cancel();
          _otpSubscription?.cancel();
          setState(() => _isLoading = false);
          ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Code OTP invalide ou expiré.'), backgroundColor: Colors.red));
          for (var controller in _otpControllers) controller.clear();
          _focusNodes[0].requestFocus();
        }
      }
    });
  }
}