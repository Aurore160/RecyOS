import 'dart:async';
import 'package:flutter/material.dart';
import '../../../technician/presentation/pages/tech_otp_screen.dart';
import '../../../../recos_service.dart';

class CollectorLoginScreen extends StatefulWidget {
  const CollectorLoginScreen({super.key});

  @override
  State<CollectorLoginScreen> createState() => _CollectorLoginScreenState();
}

class _CollectorLoginScreenState extends State<CollectorLoginScreen> {
  final _identifiantController = TextEditingController();
  final _formKey = GlobalKey<FormState>();
  final RecyOSService _recyService = RecyOSService();

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _greenLight = Color(0xFFE8F5E9);
  bool _isLoading = false;

  @override
  void initState() {
    super.initState();
    _recyService.connect();
  }

  @override
  void dispose() {
    _identifiantController.dispose();
    super.dispose();
  }

  void _requestOtp() {
    if (_formKey.currentState!.validate()) {
      setState(() => _isLoading = true);
      final id = _identifiantController.text;

      _recyService.sendAction("COLLECTOR_REQUEST_OTP", {
        "identifiant": id,
        "timestamp": DateTime.now().toIso8601String(),
      });

      bool responded = false;
      StreamSubscription? subscription;
      subscription = _recyService.messageStream.listen((data) {
        if (responded) return;

        if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
          final etat = data['data']['etat'].toString().trim();
          
          if (etat == 'OTP_SENT_TO_APP' || etat == 'AUTHENTICATED') {
            responded = true;
            subscription?.cancel();
            setState(() => _isLoading = false);
            
            if (context.mounted) {
              Navigator.push(
                context,
                MaterialPageRoute(
                  builder: (context) => OtpVerificationScreen(role: 'collector', identifiant: id),
                ),
              );
            }
          } else if (etat == 'ERROR') {
            responded = true;
            subscription?.cancel();
            setState(() => _isLoading = false);
            if (context.mounted) {
              ScaffoldMessenger.of(context).showSnackBar(
                SnackBar(content: Text(data['data']['message'] ?? 'Identifiant introuvable.'), backgroundColor: Colors.red),
              );
            }
          }
        }
      });

      Future.delayed(const Duration(seconds: 10), () {
        if (!_isLoading) return;
        responded = true;
        subscription?.cancel();
        setState(() => _isLoading = false);
        if (context.mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('Délai d\'attente dépassé. Vérifiez la connexion.'), backgroundColor: Colors.red),
          );
        }
      });
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      resizeToAvoidBottomInset: true,
      body: Row(
        children: [
          // PARTIE GAUCHE : Verte (DESIGN ORIGINAL)
          Expanded(
            flex: 1,
            child: Container(
              color: _greenPrimary,
              child: Stack(
                children: [
                  Positioned(
                    top: 30, left: 30,
                    child: Row(
                      children: [
                        const Icon(Icons.eco, color: Colors.white, size: 24),
                        const SizedBox(width: 8),
                        const Text('Recystation', style: TextStyle(color: Colors.white, fontSize: 20, fontWeight: FontWeight.bold)),
                      ],
                    ),
                  ),
                  Positioned(
                    top: 30, right: 30,
                    child: const Row(
                      children: [
                        Text('FR', style: TextStyle(color: Colors.white, fontWeight: FontWeight.bold)),
                        Text(' | ', style: TextStyle(color: Colors.white70)),
                        Text('LN', style: TextStyle(color: Colors.white70)),
                        Text(' | ', style: TextStyle(color: Colors.white70)),
                        Text('SW', style: TextStyle(color: Colors.white70)),
                      ],
                    ),
                  ),
                  Center(
                    child: Column(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        Icon(Icons.delete_outlined, size: 80, color: Colors.white.withOpacity(0.3)),
                        const SizedBox(height: 40),
                        Container(
                          padding: const EdgeInsets.all(30),
                          decoration: BoxDecoration(color: Colors.white.withOpacity(0.2), shape: BoxShape.circle),
                          child: const Icon(Icons.auto_delete_outlined, size: 200, color: Colors.white),
                        ),
                        const SizedBox(height: 40),
                        Icon(Icons.delete_rounded, size: 60, color: Colors.white.withOpacity(0.3)),
                      ],
                    ),
                  ),
                  Positioned(top: 350, left: 20, child: Icon(Icons.delete_outline_outlined, size: 50, color: Colors.white.withOpacity(0.2))),
                  Positioned(bottom: 150, right: 30, child: Icon(Icons.delete_sharp, size: 70, color: Colors.white.withOpacity(0.2))),
                  Positioned(top: 100, left: 20, child: Icon(Icons.delete_outline_outlined, size: 50, color: Colors.white.withOpacity(0.2))),
                  Positioned(top: 600, left: 10, child: Icon(Icons.delete_outline_outlined, size: 50, color: Colors.white.withOpacity(0.2))),
                ],
              ),
            ),
          ),

          // PARTIE DROITE : Blanche (ALIGNEMENT ORIGINAL RESTAURÉ)
          Expanded(
            flex: 1,
            child: Padding(
              padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
              child: Form(
                key: _formKey,
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    const Center(
                      child: Text(
                        'LOGIN - VIDEUR',
                        style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: _greenPrimary),
                      ),
                    ),
                    const SizedBox(height: 20),
                    const Text(
                      'Cet espace est réservé aux videurs. Veuillez renseigner votre identifiant. Le système enverra un code OTP sur votre application pour validation.',
                      style: TextStyle(fontSize: 14, color: Colors.black54, height: 1.5),
                      textAlign: TextAlign.center,
                    ),
                    const SizedBox(height: 80),
                    const Text(
                      'Identifiant ID',
                      style: TextStyle(fontSize: 14, fontWeight: FontWeight.w600, color: Colors.black87),
                    ),
                    const SizedBox(height: 8),
                    TextFormField(
                      controller: _identifiantController,
                      keyboardType: TextInputType.text,
                      textInputAction: TextInputAction.done,
                      decoration: InputDecoration(
                        hintText: 'Insérez votre identifiant ID',
                        hintStyle: TextStyle(color: Colors.grey[400]),
                        border: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)),
                        enabledBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)),
                        focusedBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: const BorderSide(color: _greenPrimary, width: 2)),
                        contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14),
                      ),
                      validator: (value) => (value == null || value.isEmpty) ? 'Veuillez entrer votre identifiant' : null,
                    ),
                    const SizedBox(height: 32),
                    SizedBox(
                      width: double.infinity, // ✅ S'aligne parfaitement avec le padding
                      height: 50,
                      child: ElevatedButton(
                        onPressed: _isLoading ? null : _requestOtp,
                        style: ElevatedButton.styleFrom(
                          backgroundColor: _isLoading ? Colors.grey : _greenLight,
                          foregroundColor: _greenPrimary,
                          elevation: 0,
                          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
                        ),
                        child: _isLoading 
                            ? const SizedBox(width: 20, height: 20, child: CircularProgressIndicator(color: _greenPrimary, strokeWidth: 2)) 
                            : const Text('ENVOYER LE CODE OTP', style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold)),
                      ),
                    ),
                    const SizedBox(height: 24),
                    Center(
                      child: GestureDetector(
                        onTap: _isLoading ? null : () => Navigator.popUntil(context, (route) => route.isFirst),
                        child: const Text(
                          'Cliquez ici pour retourner au mode client',
                          style: TextStyle(color: Colors.grey, fontSize: 20, decoration: TextDecoration.underline),
                        ),
                      ),
                    ),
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