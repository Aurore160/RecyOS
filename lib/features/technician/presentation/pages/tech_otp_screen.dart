import 'package:flutter/material.dart';
import '../../../collector/presentation/pages/collector_dashboard_page.dart';
import 'maintenance_dashboard_page.dart';

class OtpVerificationScreen extends StatefulWidget {
  final String role;
  final String identifiant;

  const OtpVerificationScreen({
    super.key,
    required this.role,
    required this.identifiant,
  });

  @override
  State<OtpVerificationScreen> createState() => _OtpVerificationScreenState();
}

class _OtpVerificationScreenState extends State<OtpVerificationScreen> {
  final List<TextEditingController> _otpControllers =
      List.generate(6, (index) => TextEditingController());
  final List<FocusNode> _focusNodes = List.generate(6, (index) => FocusNode());

  static const Color _greenPrimary = Color(0xFF00C853);

  @override
  void dispose() {
    for (var controller in _otpControllers) controller.dispose();
    for (var node in _focusNodes) node.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final String otpMessage = widget.role == 'collector'
        ? 'Un code OTP a été envoyé à votre compte dans l\'application Recystation'
        : 'Un code OTP a été envoyé à l\'adresse email associée à votre compte ${widget.identifiant}';

    final IconData mainIcon =
        widget.role == 'technician' ? Icons.build : Icons.delete;

    return Scaffold(
      backgroundColor: Colors.white,
      resizeToAvoidBottomInset: true,
      body: LayoutBuilder(
        builder: (context, constraints) {
          // Calcul responsive de la taille des champs
          final double availableWidth = constraints.maxWidth * 0.5;
          final double totalSpacing = 40.0; // 5 espaces de 8px
          final double fieldWidth = (availableWidth - totalSpacing) / 6;
          final double fieldSize = fieldWidth.clamp(35.0, 65.0);
          final double fontSize = fieldSize * 0.4;

          return Row(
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
                            const Icon(Icons.eco,
                                color: Colors.white, size: 24),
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
                      // Icônes décoratives (positions fixes)
                      Positioned(
                          top: 100,
                          left: 80,
                          child: _buildDecorIcon(Icons.accessibility_new, 70)),
                      Positioned(
                          top: 100,
                          right: 200,
                          child: _buildDecorIcon(Icons.tune, 55)),
                      Positioned(
                          top: 300,
                          left: 150,
                          child: _buildDecorIcon(Icons.recycling, 65)),
                      Positioned(
                          top: 280,
                          right: 10,
                          child: _buildDecorIcon(
                              Icons.account_balance_wallet, 55)),
                      Positioned(
                          bottom: 60,
                          left: 10,
                          child: _buildDecorIcon(Icons.delete_forever, 80)),
                      Positioned(
                          bottom: 80,
                          right: 50,
                          child: _buildDecorIcon(Icons.settings, 65)),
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
                      padding: const EdgeInsets.symmetric(horizontal: 20),
                      child: Column(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: [
                          Text(
                            'CODE OTP',
                            style: TextStyle(
                              fontSize:
                                  MediaQuery.of(context).size.width * 0.03,
                              fontWeight: FontWeight.bold,
                              color: _greenPrimary,
                            ),
                          ),
                          const SizedBox(height: 15),
                          Text(
                            otpMessage,
                            style: const TextStyle(
                              fontSize: 13,
                              color: Colors.black54,
                              height: 1.4,
                            ),
                            textAlign: TextAlign.center,
                          ),
                          const SizedBox(height: 40),

                          // Champs OTP - Toujours sur une ligne
                          Row(
                            mainAxisAlignment: MainAxisAlignment.center,
                            children: List.generate(6, (index) {
                              return Container(
                                width: fieldSize,
                                height: fieldSize,
                                margin:
                                    const EdgeInsets.symmetric(horizontal: 4),
                                decoration: BoxDecoration(
                                  border: Border.all(
                                      color: _greenPrimary, width: 2),
                                  borderRadius: BorderRadius.circular(10),
                                ),
                                child: TextField(
                                  controller: _otpControllers[index],
                                  focusNode: _focusNodes[index],
                                  textAlign: TextAlign.center,
                                  keyboardType: TextInputType.number,
                                  maxLength: 1,
                                  style: TextStyle(
                                    fontSize: fontSize,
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

                          SizedBox(
                            width: double.infinity,
                            height: 50,
                            child: ElevatedButton(
                              onPressed: _verifyOtp,
                              style: ElevatedButton.styleFrom(
                                backgroundColor: _greenPrimary,
                                foregroundColor: Colors.white,
                                elevation: 2,
                                shape: RoundedRectangleBorder(
                                  borderRadius: BorderRadius.circular(12),
                                ),
                              ),
                              child: const Text(
                                'SE CONNECTER',
                                style: TextStyle(
                                  fontSize: 16,
                                  fontWeight: FontWeight.bold,
                                ),
                              ),
                            ),
                          ),
                          const SizedBox(height: 15),
                          GestureDetector(
                            onTap: _resendOtp,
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
                          const SizedBox(height: 15),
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
          );
        },
      ),
    );
  }

  Widget _buildDecorIcon(IconData icon, double size) {
    return Icon(icon, size: size, color: Colors.white.withOpacity(0.25));
  }

  void _verifyOtp() {
    final otp = _otpControllers.map((c) => c.text).join();
    if (otp.length == 6) {
      if (widget.role == 'collector') {
        Navigator.pushReplacement(
          context,
          MaterialPageRoute(
            builder: (context) => CollectorDashboardScreen(
              borneId: widget.identifiant,
            ),
          ),
        );
      } else {
        Navigator.pushReplacement(
          context,
          MaterialPageRoute(
            builder: (context) => TechnicianDashboardScreen(
              borneId: widget.identifiant,
              technicianName: widget.identifiant,
            ),
          ),
        );
      }
    } else {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
            content: Text('Veuillez entrer les 6 chiffres du code OTP')),
      );
    }
  }

  void _resendOtp() {
    ScaffoldMessenger.of(context).showSnackBar(
      const SnackBar(content: Text('Code OTP renvoyé !')),
    );
  }
}
