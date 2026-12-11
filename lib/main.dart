import 'package:flutter/material.dart';
import 'core/router/app_router.dart';
import 'recos_service.dart';

void main() async {
  WidgetsFlutterBinding.ensureInitialized();
  print("🚀 Démarrage de l'application Recystation Borne...");
  RecyOSService().connect();

  // Force le mode paysage pour l'écran 12" de la borne
  // (à ajuster selon l'orientation réelle de ton écran)
  runApp(const RecystationApp());
}

class RecystationApp extends StatelessWidget {
  const RecystationApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp.router(
      title: 'Recystation Borne',
      debugShowCheckedModeBanner: false,
      routerConfig: appRouter,
      theme: ThemeData(
        useMaterial3: true,
        fontFamily: 'Bahnschrift',
        colorScheme: ColorScheme.fromSeed(
          seedColor: const Color(0xFF00C853), // Vert Recystation
        ),
      ),
      // home: const HomeScreen(), // Commented out instead of removing
    );
  }
}
