import 'package:flutter/material.dart';
import 'tech_otp_screen.dart';

class TechnicianLoginScreen extends StatefulWidget {
  const TechnicianLoginScreen({super.key});

  @override
  State<TechnicianLoginScreen> createState() => _TechnicianLoginScreenState();
}

class _TechnicianLoginScreenState extends State<TechnicianLoginScreen> {
  final _identifiantController = TextEditingController();
  final _codeInterventionController = TextEditingController();
  final _formKey = GlobalKey<FormState>();

  static const Color _greenPrimary = Color(0xFF00C853);
  static const Color _greenLight = Color(0xFFE8F5E9);

  @override
  void dispose() {
    _identifiantController.dispose();
    _codeInterventionController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white, // Fond blanc global du Scaffold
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
                  Center(
                    child: Column(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        Icon(Icons.settings,
                            size: 80, color: Colors.white.withOpacity(0.3)),
                        const SizedBox(height: 40),
                        Container(
                          padding: const EdgeInsets.all(30),
                          decoration: BoxDecoration(
                            color: Colors.white.withOpacity(0.2),
                            shape: BoxShape.circle,
                          ),
                          child: const Icon(Icons.build,
                              size: 200, color: Colors.white),
                        ),
                        const SizedBox(height: 40),
                        Icon(Icons.settings,
                            size: 60, color: Colors.white.withOpacity(0.3)),
                      ],
                    ),
                  ),
                  Positioned(
                      top: 200,
                      left: 20,
                      child: Icon(Icons.settings,
                          size: 50, color: Colors.white.withOpacity(0.2))),
                  Positioned(
                      bottom: 150,
                      right: 30,
                      child: Icon(Icons.settings,
                          size: 70, color: Colors.white.withOpacity(0.2))),
                ],
              ),
            ),
          ),

          // PARTIE DROITE : Blanche (plus de Container, juste le Padding)
          Expanded(
            flex: 1,
            child: Padding(
              padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
              child: SingleChildScrollView(
                physics: const AlwaysScrollableScrollPhysics(),
                child: Form(
                  key: _formKey,
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      const Center(
                        child: Text(
                          'LOGIN',
                          style: TextStyle(
                              fontSize: 28,
                              fontWeight: FontWeight.bold,
                              color: _greenPrimary),
                        ),
                      ),
                      const SizedBox(height: 20),
                      const Text(
                        'Cet espace est réservé aux techniciens de la borne. Veuillez renseigner votre identifiant de technicien, votre mot de passe et le code OTP pour vous connecter.',
                        style: TextStyle(
                            fontSize: 14, color: Colors.black54, height: 1.5),
                        textAlign: TextAlign.center,
                      ),
                      const SizedBox(height: 50),
                      const Text('Identifiant ID',
                          style: TextStyle(
                              fontSize: 14,
                              fontWeight: FontWeight.w600,
                              color: Colors.black87)),
                      const SizedBox(height: 8),
                      TextFormField(
                        controller: _identifiantController,
                        keyboardType: TextInputType.text,
                        textInputAction: TextInputAction.next,
                        decoration: InputDecoration(
                          hintText: 'Insérez votre identifiant ID',
                          hintStyle: TextStyle(color: Colors.grey[400]),
                          border: OutlineInputBorder(
                              borderRadius: BorderRadius.circular(8),
                              borderSide: BorderSide(color: Colors.grey[300]!)),
                          enabledBorder: OutlineInputBorder(
                              borderRadius: BorderRadius.circular(8),
                              borderSide: BorderSide(color: Colors.grey[300]!)),
                          focusedBorder: OutlineInputBorder(
                              borderRadius: BorderRadius.circular(8),
                              borderSide: const BorderSide(
                                  color: _greenPrimary, width: 2)),
                          contentPadding: const EdgeInsets.symmetric(
                              horizontal: 16, vertical: 14),
                        ),
                        validator: (value) {
                          if (value == null || value.isEmpty)
                            return 'Veuillez entrer votre identifiant';
                          return null;
                        },
                      ),
                      const SizedBox(height: 24),
                      const Text('Mot de Passe',
                          style: TextStyle(
                              fontSize: 14,
                              fontWeight: FontWeight.w600,
                              color: Colors.black87)),
                      const SizedBox(height: 8),
                      TextFormField(
                        controller: _codeInterventionController,
                        keyboardType: TextInputType.visiblePassword,
                        textInputAction: TextInputAction.done,
                        obscureText: true,
                        decoration: InputDecoration(
                          hintText: '••••••••••••',
                          hintStyle: TextStyle(color: Colors.grey[400]),
                          border: OutlineInputBorder(
                              borderRadius: BorderRadius.circular(8),
                              borderSide: BorderSide(color: Colors.grey[300]!)),
                          enabledBorder: OutlineInputBorder(
                              borderRadius: BorderRadius.circular(8),
                              borderSide: BorderSide(color: Colors.grey[300]!)),
                          focusedBorder: OutlineInputBorder(
                              borderRadius: BorderRadius.circular(8),
                              borderSide: const BorderSide(
                                  color: _greenPrimary, width: 2)),
                          contentPadding: const EdgeInsets.symmetric(
                              horizontal: 16, vertical: 14),
                        ),
                        validator: (value) {
                          if (value == null || value.isEmpty)
                            return 'Veuillez entrer votre code d\'intervention';
                          return null;
                        },
                      ),
                      const SizedBox(height: 32),
                      SizedBox(
                        width: double.infinity,
                        height: 50,
                        child: ElevatedButton(
                          onPressed: _validateCredentials,
                          style: ElevatedButton.styleFrom(
                            backgroundColor: _greenLight,
                            foregroundColor: _greenPrimary,
                            elevation: 0,
                            shape: RoundedRectangleBorder(
                                borderRadius: BorderRadius.circular(8)),
                          ),
                          child: const Text('VALIDER LE CODE OTP',
                              style: TextStyle(
                                  fontSize: 16, fontWeight: FontWeight.bold)),
                        ),
                      ),
                      const SizedBox(height: 24),
                      Center(
                        child: GestureDetector(
                          onTap: () => Navigator.pop(context),
                          child: const Text(
                              'Cliquez ici pour retourner au mode client',
                              style: TextStyle(
                                  color: Colors.grey,
                                  fontSize: 20,
                                  decoration: TextDecoration.underline)),
                        ),
                      ),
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

  void _validateCredentials() {
    if (_formKey.currentState!.validate()) {
      Navigator.push(
        context,
        MaterialPageRoute(
          builder: (context) => OtpVerificationScreen(
            role: 'technician',
            identifiant: _identifiantController.text,
          ),
        ),
      );
    }
  }
}
