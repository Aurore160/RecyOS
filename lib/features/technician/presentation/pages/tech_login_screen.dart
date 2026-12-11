import 'dart:async';
import 'package:flutter/material.dart';
import 'tech_otp_screen.dart';
import '../../../technician/presentation/pages/maintenance_dashboard_page.dart'; // Assure-toi que ce chemin est bon
import '../../../../recos_service.dart';

class TechnicianLoginScreen extends StatefulWidget {
  const TechnicianLoginScreen({super.key});

  @override
  State<TechnicianLoginScreen> createState() => _TechnicianLoginScreenState();
}

class _TechnicianLoginScreenState extends State<TechnicianLoginScreen> {
  final _identifiantController = TextEditingController();
  final _codeInterventionController = TextEditingController();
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
    _codeInterventionController.dispose();
    super.dispose();
  }

  void _validateCredentials() {
    if (_formKey.currentState!.validate()) {
      setState(() => _isLoading = true);
      final id = _identifiantController.text;
      final code = _codeInterventionController.text;

      _recyService.sendAction("TECHNICIAN_LOGIN_REQUEST", {
        "identifiant": id,
        "code_intervention": code,
        "timestamp": DateTime.now().toIso8601String(),
      });

      bool responded = false;
      StreamSubscription? subscription;
      subscription = _recyService.messageStream.listen((data) {
        if (responded) return;

        if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
          final etat = data['data']['etat'].toString().trim();
          
          // ✅ CORRECTION 1 : Accepter 'MAINTENANCE' comme état de succès pour le technicien
          if (etat == 'MAINTENANCE' || etat == 'TECHNICIAN_AUTHENTICATED') {
            responded = true;
            subscription?.cancel();
            setState(() => _isLoading = false);
            
            // ✅ CORRECTION 2 : Extraire le nom du technicien depuis le contexte
            final techData = data['data']['contexte']['technicien'] ?? {};
            final techName = techData['user_name'] ?? id;
            final borneId = data['data']['borne_id'] ?? id;

            if (context.mounted) {
              Navigator.pushReplacement(
                context,
                MaterialPageRoute(
                  builder: (context) => TechnicianDashboardScreen(
                    borneId: borneId,
                    technicianName: techName, // On passe le nom au dashboard
                  ),
                ),
              );
            }
          } else if (etat == 'OTP_SENT_TO_APP') {
            // Fallback si le système demande un OTP
            responded = true;
            subscription?.cancel();
            setState(() => _isLoading = false);
            if (context.mounted) {
              Navigator.push(context, MaterialPageRoute(builder: (context) => OtpVerificationScreen(role: 'technician', identifiant: id)));
            }
          } else if (etat == 'ERROR') {
            responded = true;
            subscription?.cancel();
            setState(() => _isLoading = false);
            if (context.mounted) {
              ScaffoldMessenger.of(context).showSnackBar(
                SnackBar(content: Text(data['data']['message'] ?? 'Échec de l\'authentification.'), backgroundColor: Colors.red),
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
    // ... (Ton code de build reste exactement le même, il est déjà correct) ...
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
                  Center(child: Column(mainAxisAlignment: MainAxisAlignment.center, children: [Icon(Icons.settings, size: 80, color: Colors.white.withOpacity(0.3)), const SizedBox(height: 40), Container(padding: const EdgeInsets.all(30), decoration: BoxDecoration(color: Colors.white.withOpacity(0.2), shape: BoxShape.circle), child: const Icon(Icons.build, size: 200, color: Colors.white)), const SizedBox(height: 40), Icon(Icons.settings, size: 60, color: Colors.white.withOpacity(0.3))])),
                  Positioned(top: 200, left: 20, child: Icon(Icons.settings, size: 50, color: Colors.white.withOpacity(0.2))),
                  Positioned(bottom: 150, right: 30, child: Icon(Icons.settings, size: 70, color: Colors.white.withOpacity(0.2))),
                ],
              ),
            ),
          ),
          Expanded(
            flex: 1,
            child: Padding(
              padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
              child: Form(
                key: _formKey,
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    const Center(child: Text('LOGIN - TECHNICIEN', style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: _greenPrimary))),
                    const SizedBox(height: 20),
                    const Text('Cet espace est réservé aux techniciens de la borne. Veuillez renseigner votre identifiant et votre code d\'intervention.', style: TextStyle(fontSize: 14, color: Colors.black54, height: 1.5), textAlign: TextAlign.center),
                    const SizedBox(height: 50),
                    const Text('Identifiant ID', style: TextStyle(fontSize: 14, fontWeight: FontWeight.w600, color: Colors.black87)),
                    const SizedBox(height: 8),
                    TextFormField(
                      controller: _identifiantController,
                      keyboardType: TextInputType.text,
                      textInputAction: TextInputAction.next,
                      decoration: InputDecoration(hintText: 'Insérez votre identifiant ID', hintStyle: TextStyle(color: Colors.grey[400]), border: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)), enabledBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)), focusedBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: const BorderSide(color: _greenPrimary, width: 2)), contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14)),
                      validator: (value) => (value == null || value.isEmpty) ? 'Veuillez entrer votre identifiant' : null,
                    ),
                    const SizedBox(height: 24),
                    const Text('Code d\'intervention', style: TextStyle(fontSize: 14, fontWeight: FontWeight.w600, color: Colors.black87)),
                    const SizedBox(height: 8),
                    TextFormField(
                      controller: _codeInterventionController,
                      keyboardType: TextInputType.visiblePassword,
                      textInputAction: TextInputAction.done,
                      obscureText: true,
                      decoration: InputDecoration(hintText: '••••••••••••', hintStyle: TextStyle(color: Colors.grey[400]), border: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)), enabledBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)), focusedBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: const BorderSide(color: _greenPrimary, width: 2)), contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14)),
                      validator: (value) => (value == null || value.isEmpty) ? 'Veuillez entrer votre code d\'intervention' : null,
                    ),
                    const SizedBox(height: 32),
                    SizedBox(
                      width: double.infinity,
                      height: 50,
                      child: ElevatedButton(
                        onPressed: _isLoading ? null : _validateCredentials,
                        style: ElevatedButton.styleFrom(backgroundColor: _isLoading ? Colors.grey : _greenLight, foregroundColor: _greenPrimary, elevation: 0, shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8))),
                        child: _isLoading ? const SizedBox(width: 20, height: 20, child: CircularProgressIndicator(color: _greenPrimary, strokeWidth: 2)) : const Text('SE CONNECTER', style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold)),
                      ),
                    ),
                    const SizedBox(height: 24),
                    Center(
                      child: GestureDetector(
                        onTap: _isLoading ? null : () => Navigator.popUntil(context, (route) => route.isFirst),
                        child: const Text('Cliquez ici pour retourner au mode client', style: TextStyle(color: Colors.grey, fontSize: 20, decoration: TextDecoration.underline)),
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