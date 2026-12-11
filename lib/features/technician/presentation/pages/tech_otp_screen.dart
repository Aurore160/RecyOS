import 'dart:async';
import 'package:flutter/material.dart';
import '../../../collector/presentation/pages/collector_dashboard_page.dart';
import 'maintenance_dashboard_page.dart';
import '../../../../recos_service.dart';

class OtpVerificationScreen extends StatefulWidget {
  final String role;
  final String identifiant;

  const OtpVerificationScreen({super.key, required this.role, required this.identifiant});

  @override
  State<OtpVerificationScreen> createState() => _OtpVerificationScreenState();
}

class _OtpVerificationScreenState extends State<OtpVerificationScreen> {
  final List<TextEditingController> _otpControllers = List.generate(6, (index) => TextEditingController());
  final List<FocusNode> _focusNodes = List.generate(6, (index) => FocusNode());
  final RecyOSService _recyService = RecyOSService();

  static const Color _greenPrimary = Color(0xFF00C853);
  bool _isLoading = false;

  @override
  void initState() {
    super.initState();
    _recyService.connect();
  }

  @override
  void dispose() {
    for (var controller in _otpControllers) controller.dispose();
    for (var node in _focusNodes) node.dispose();
    super.dispose();
  }

  // ... (Début du fichier identique, jusqu'à la méthode _verifyOtp)

  void _verifyOtp() {
    final otp = _otpControllers.map((c) => c.text).join();
    if (otp.length != 6) {
      ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Veuillez entrer les 6 chiffres du code OTP')));
      return;
    }

    setState(() => _isLoading = true);

    _recyService.sendAction("VERIFY_OTP", {
      "role": widget.role,
      "identifiant": widget.identifiant,
      "otp": otp,
      "timestamp": DateTime.now().toIso8601String(),
    });

    bool responded = false;
    StreamSubscription? subscription;
    subscription = _recyService.messageStream.listen((data) {
      if (responded) return;

      if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
        final etat = data['data']['etat'].toString().trim();
        
        if (etat == 'OTP_VERIFIED' || etat == 'AUTHENTICATED') {
          responded = true;
          subscription?.cancel();
          setState(() => _isLoading = false);

          // ✅ CORRECTION : Extraire le nom depuis le contexte
          final userData = data['data']['contexte']['utilisateur'] ?? {};
          final userName = userData['user_name'] ?? widget.identifiant;
          final borneId = data['data']['borne_id'] ?? widget.identifiant;

          if (widget.role == 'collector') {
            Navigator.pushReplacement(
              context, 
              MaterialPageRoute(
                builder: (context) => CollectorDashboardScreen(
                  borneId: borneId,
                  userName: userName, // ✅ On passe le nom au dashboard
                )
              )
            );
          } else {
            Navigator.pushReplacement(
              context, 
              MaterialPageRoute(
                builder: (context) => TechnicianDashboardScreen(
                  borneId: borneId, 
                  technicianName: userName,
                )
              )
            );
          }
        } else if (etat == 'ERROR' || etat == 'INVALID_OTP') {
          responded = true;
          subscription?.cancel();
          setState(() => _isLoading = false);
          
          ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Code OTP invalide.'), backgroundColor: Colors.red));
          for (var controller in _otpControllers) controller.clear();
          _focusNodes[0].requestFocus();
        }
      }
    });

    Future.delayed(const Duration(seconds: 10), () {
      if (!responded) {
        responded = true;
        subscription?.cancel();
        setState(() => _isLoading = false);
        ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Délai d\'attente dépassé.'), backgroundColor: Colors.red));
      }
    });
  }

// ... (Le reste du build reste identique)

  Widget _buildDecorIcon(IconData icon, double size) {
    return Icon(icon, size: size, color: Colors.white.withOpacity(0.25));
  }

  @override
  Widget build(BuildContext context) {
    final String otpMessage = widget.role == 'collector'
        ? 'Un code OTP a été envoyé à votre compte dans l\'application Recystation'
        : 'Un code OTP a été envoyé à l\'adresse associée à votre compte ${widget.identifiant}';

    final IconData mainIcon = widget.role == 'technician' ? Icons.build : Icons.delete;

    return Scaffold(
      backgroundColor: Colors.white,
      resizeToAvoidBottomInset: true,
      body: Row(
        children: [
          // PARTIE GAUCHE : Verte (DESIGN ORIGINAL RESTAURÉ)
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
                  Center(
                    child: Icon(
                      mainIcon,
                      size: MediaQuery.of(context).size.height * 0.2,
                      color: Colors.white,
                    ),
                  ),
                  Positioned(top: 100, left: 80, child: _buildDecorIcon(Icons.accessibility_new, 70)),
                  Positioned(top: 100, right: 200, child: _buildDecorIcon(Icons.tune, 55)),
                  Positioned(top: 300, left: 150, child: _buildDecorIcon(Icons.recycling, 65)),
                  Positioned(top: 280, right: 10, child: _buildDecorIcon(Icons.account_balance_wallet, 55)),
                  Positioned(bottom: 60, left: 10, child: _buildDecorIcon(Icons.delete_forever, 80)),
                  Positioned(bottom: 80, right: 50, child: _buildDecorIcon(Icons.settings, 65)),
                ],
              ),
            ),
          ),

          // PARTIE DROITE : Blanche
          Expanded(
            flex: 1,
            child: Center(
              child: Padding(
                padding: const EdgeInsets.symmetric(horizontal: 40),
                child: Column(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    const Text('CODE OTP', style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: _greenPrimary)),
                    const SizedBox(height: 15),
                    SizedBox(
                      width: 400,
                      child: Text(otpMessage, style: const TextStyle(fontSize: 14, color: Colors.black54, height: 1.4), textAlign: TextAlign.center),
                    ),
                    const SizedBox(height: 40),
                    Row(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: List.generate(6, (index) {
                        return Container(
                          width: 50, height: 60, margin: const EdgeInsets.symmetric(horizontal: 4),
                          decoration: BoxDecoration(border: Border.all(color: _greenPrimary, width: 2), borderRadius: BorderRadius.circular(10)),
                          child: TextField(
                            controller: _otpControllers[index],
                            focusNode: _focusNodes[index],
                            textAlign: TextAlign.center,
                            keyboardType: TextInputType.number,
                            maxLength: 1,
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
                        onPressed: _isLoading ? null : _verifyOtp,
                        style: ElevatedButton.styleFrom(backgroundColor: _isLoading ? Colors.grey : _greenPrimary, foregroundColor: Colors.white, elevation: 2, shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12))),
                        child: _isLoading ? const SizedBox(width: 20, height: 20, child: CircularProgressIndicator(color: Colors.white, strokeWidth: 2)) : const Text('SE CONNECTER', style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold)),
                      ),
                    ),
                    const SizedBox(height: 15),
                    GestureDetector(
                      onTap: _isLoading ? null : () {
                        _recyService.sendAction("RESEND_OTP", {"role": widget.role, "identifiant": widget.identifiant});
                        ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Code OTP renvoyé !')));
                      },
                      child: const Text('Renvoyer le code OTP', style: TextStyle(color: _greenPrimary, fontSize: 16, fontWeight: FontWeight.w600, decoration: TextDecoration.underline)),
                    ),
                    const SizedBox(height: 15),
                    GestureDetector(
                      // ✅ CORRECTION : Retour direct à l'écran d'accueil principal
                      onTap: _isLoading ? null : () => Navigator.popUntil(context, (route) => route.isFirst),
                      child: const Text('Retour', style: TextStyle(color: Colors.grey, fontSize: 16, decoration: TextDecoration.underline)),
                    ),
                    const SizedBox(height: 20),
                  ],
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }
}