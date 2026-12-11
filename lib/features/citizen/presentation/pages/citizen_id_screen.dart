import 'dart:async';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'user_dashboard_screen.dart';
import '../../../../recos_service.dart';

class CitizenIdScreen extends StatefulWidget {
  const CitizenIdScreen({super.key});

  @override
  State<CitizenIdScreen> createState() => _CitizenIdScreenState();
}

class _CitizenIdScreenState extends State<CitizenIdScreen> {
  static const Color _greenPrimary = Color(0xFF00C853);
  final TextEditingController _identifiantController = TextEditingController();
  final _formKey = GlobalKey<FormState>();
  
  final RecyOSService _recyService = RecyOSService();
  bool _isLoading = false;

  @override
  void initState() {
    super.initState();
    print("🟢 CitizenIdScreen : Initialisation et connexion au service...");
    _recyService.connect();
  }

  @override
  void dispose() {
    _identifiantController.dispose();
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
                  const Center(child: Icon(Icons.person, size: 200, color: Colors.white)),
                  Positioned(top: 100, left: 80, child: Column(children: [Icon(Icons.eco, size: 70, color: Colors.white.withOpacity(0.25)), const SizedBox(height: 8), Icon(Icons.delete, size: 55, color: Colors.white.withOpacity(0.25))])),
                  Positioned(top: 100, right: 200, child: Icon(Icons.monetization_on, size: 55, color: Colors.white.withOpacity(0.25))),
                  Positioned(top: 300, left: 150, child: Icon(Icons.recycling, size: 65, color: Colors.white.withOpacity(0.2))),
                  Positioned(top: 280, right: 10, child: Icon(Icons.phone_android, size: 55, color: Colors.white.withOpacity(0.25))),
                  Positioned(bottom: 60, left: 10, child: Icon(Icons.delete_forever, size: 80, color: Colors.white.withOpacity(0.2))),
                  Positioned(bottom: 80, right: 50, child: Icon(Icons.settings, size: 65, color: Colors.white.withOpacity(0.25))),
                ],
              ),
            ),
          ),

          // PARTIE DROITE : Blanche
          Expanded(
            flex: 1,
            child: Container(
              color: Colors.white,
              child: Padding(
                padding: const EdgeInsets.symmetric(horizontal: 40, vertical: 40),
                child: SingleChildScrollView(
                  physics: const AlwaysScrollableScrollPhysics(),
                  child: Form(
                    key: _formKey,
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        const Center(child: Text('ENTRER MON IDENTIFIANT', style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: _greenPrimary))),
                        const SizedBox(height: 15),
                        const Center(child: Text('Saisissez votre identifiant citoyen', style: TextStyle(fontSize: 14, color: Colors.black54), textAlign: TextAlign.center)),
                        const SizedBox(height: 50),
                        const Text('Identifiant', style: TextStyle(fontSize: 14, fontWeight: FontWeight.w600, color: Colors.black87)),
                        const SizedBox(height: 8),
                        TextFormField(
                          controller: _identifiantController,
                          keyboardType: TextInputType.number,
                          textInputAction: TextInputAction.done,
                          inputFormatters: [FilteringTextInputFormatter.digitsOnly, LengthLimitingTextInputFormatter(9)],
                          decoration: InputDecoration(
                            hintText: 'Ex: 123456789',
                            hintStyle: TextStyle(color: Colors.grey[400]),
                            border: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)),
                            enabledBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: Colors.grey[300]!)),
                            focusedBorder: OutlineInputBorder(borderRadius: BorderRadius.circular(8), borderSide: BorderSide(color: _greenPrimary, width: 2)),
                            contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14),
                          ),
                          validator: (value) {
                            if (value == null || value.isEmpty) return 'Veuillez entrer votre identifiant';
                            if (value.length != 9) return 'L\'identifiant doit contenir exactement 9 chiffres';
                            return null;
                          },
                        ),
                        const SizedBox(height: 32),
                        SizedBox(
                          width: double.infinity,
                          height: 50,
                          child: ElevatedButton(
                            onPressed: _isLoading ? null : () {
                              if (_formKey.currentState!.validate()) {
                                _validateId(context, _identifiantController.text);
                              }
                            },
                            style: ElevatedButton.styleFrom(
                              backgroundColor: _isLoading ? Colors.grey : _greenPrimary,
                              foregroundColor: Colors.white,
                              elevation: 2,
                              shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12)),
                            ),
                            child: _isLoading
                                ? const SizedBox(width: 20, height: 20, child: CircularProgressIndicator(color: Colors.white, strokeWidth: 2))
                                : const Text('VALIDER', style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold)),
                          ),
                        ),
                        const SizedBox(height: 24),
                        Center(
                          child: GestureDetector(
                            onTap: _isLoading ? null : () => Navigator.pop(context),
                            child: const Text('Retour à l\'accueil', style: TextStyle(color: Colors.grey, fontSize: 14, decoration: TextDecoration.underline)),
                          ),
                        ),
                      ],
                    ),
                  ),
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  Future<void> _validateId(BuildContext context, String id) async {
    print("🟢 [CitizenIdScreen] Début de _validateId pour l'ID: $id");
    setState(() => _isLoading = true);

    _recyService.sendAction("CITIZEN_IDENTIFY", {
      "id": id,
      "timestamp": DateTime.now().toIso8601String(),
    });

    bool responded = false;
    StreamSubscription? subscription;
    
    subscription = _recyService.messageStream.listen((data) {
      if (responded) return;

      if (data['type'] == 'STATE_UPDATE' && data['data'] != null) {
        final etat = data['data']['etat'].toString().trim();
        final userData = data['data']['contexte']?['utilisateur'];
        
        print("🎯 [CitizenIdScreen] État reçu : '$etat' | Données utilisateur présentes : ${userData != null}");

        // ✅ CORRECTION : On accepte 'AUTHENTICATED' OU 'IDLE' s'il contient des données utilisateur
        // (car le serveur passe par ANALYZING -> REWARDING -> IDLE après l'identification)
        if (etat == 'AUTHENTICATED' || (etat == 'IDLE' && userData != null)) {
          print("✅ [CitizenIdScreen] SUCCÈS : Authentification validée via l'état '$etat' !");
          responded = true;
          subscription?.cancel();
          if (mounted) setState(() => _isLoading = false);

          final userName = userData['user_name'] ?? 'Citoyen $id';
          final recyCoins = userData['recycoins_balance'] ?? 0;
          final isOnline = data['data']['en_ligne'] ?? true;

          if (!context.mounted) return;

          if (isOnline) {
            showDialog(
              context: context,
              barrierDismissible: false,
              builder: (dialogContext) => AlertDialog(
                title: const Row(children: [Icon(Icons.check_circle, color: _greenPrimary), SizedBox(width: 8), Text('Identification réussie')]),
                content: Column(
                  mainAxisSize: MainAxisSize.min,
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text('Bienvenue,\n\nPseudo: $userName'),
                    const SizedBox(height: 12),
                    Row(
                      children: [
                        const Icon(Icons.monetization_on, color: Color(0xFFFFC107), size: 24),
                        const SizedBox(width: 8),
                        Text('Solde: $recyCoins RecyCoins', style: const TextStyle(fontWeight: FontWeight.bold, fontSize: 16)),
                      ],
                    ),
                  ],
                ),
                actions: [
                  TextButton(
                    onPressed: () {
                      Navigator.pop(dialogContext);
                      Navigator.push(context, MaterialPageRoute(builder: (context) => UserDashboardScreen(userName: userName, recyCoins: recyCoins)));
                    },
                    child: const Text('CONTINUER'),
                  ),
                ],
              ),
            );
          } else {
            showDialog(
              context: context,
              barrierDismissible: false,
              builder: (dialogContext) => AlertDialog(
                title: const Row(children: [Icon(Icons.wifi_off, color: Colors.orange), SizedBox(width: 8), Text('Borne hors connexion')]),
                content: Column(
                  mainAxisSize: MainAxisSize.min,
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    const Text('Impossible de contacter le serveur.'),
                    const SizedBox(height: 12),
                    Text('Identifiant reconnu en local: $id'),
                    const SizedBox(height: 4),
                    const Text('Nom: Utilisateur Local (données en cache)', style: TextStyle(color: Colors.grey)),
                  ],
                ),
                actions: [
                  TextButton(
                    onPressed: () {
                      Navigator.pop(dialogContext);
                      Navigator.push(context, MaterialPageRoute(builder: (context) => const UserDashboardScreen(userName: 'Utilisateur Local', recyCoins: 0)));
                    },
                    child: const Text('CONTINUER'),
                  ),
                ],
              ),
            );
          }
        } else if (etat == 'ERROR') {
          print("❌ [CitizenIdScreen] ÉCHEC : État ERROR détecté.");
          responded = true;
          subscription?.cancel();
          if (mounted) setState(() => _isLoading = false);
          if (context.mounted) {
            ScaffoldMessenger.of(context).showSnackBar(
              const SnackBar(content: Text('Identifiant introuvable ou invalide.'), backgroundColor: Colors.red)
            );
          }
        }
      }
    });

    // Timeout de sécurité à 10 secondes
    Future.delayed(const Duration(seconds: 10), () {
      if (!responded) {
        print("⏰ [CitizenIdScreen] TIMEOUT DÉCLENCHÉ après 10 secondes.");
        responded = true;
        subscription?.cancel();
        if (mounted) setState(() => _isLoading = false);
        if (context.mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('Délai d\'attente dépassé. Vérifiez la connexion.'), backgroundColor: Colors.red),
          );
        }
      }
    });
  }
}