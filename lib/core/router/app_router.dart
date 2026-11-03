import 'package:flutter/material.dart';
import 'package:go_router/go_router.dart';
import '../../features/collector/presentation/pages/collector_auth_screen.dart';
//import '../../features/collector/presentation/pages/collector_otp_screen.dart';
import '../../features/screens/home_screen.dart';

class _RoutePlaceholder extends StatelessWidget {
  final String title;

  const _RoutePlaceholder(this.title);

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: Text(title)),
      body: Center(child: Text('$title - écran à implémenter')),
    );
  }
}

abstract final class AppRoutes {
  static const String idle = '/';
  static const String welcome = '/welcome';
  static const String auth = '/auth';
  static const String deposit = '/deposit';
  static const String analysis = '/analysis';
  static const String result = '/result';
  static const String fraud = '/fraud';
  static const String unknownWaste = '/unknown-waste';
  static const String binFull = '/bin-full';
  static const String outOfService = '/out-of-service';
  static const String authFailed = '/auth-failed';
  static const String lowPower = '/low-power';

  static const String roleSelection = '/role';
  static const String techAuth = '/tech/auth';
  static const String techOtp = '/tech/otp';
  static const String maintenance = '/tech/maintenance';
  static const String tests = '/tech/tests';
  static const String logs = '/tech/logs';
  static const String collectorAuth = '/collector/auth';
  static const String collectorOtp = '/collector/otp';

  static const String collector = '/collector';
}

final GoRouter appRouter = GoRouter(
  initialLocation: AppRoutes.idle,
  debugLogDiagnostics: true,
  routes: [
    // --- Flux Citoyen ---
    GoRoute(path: AppRoutes.idle, builder: (_, __) => const HomeScreen()),
    GoRoute(
        path: AppRoutes.welcome,
        builder: (_, __) => const _RoutePlaceholder('Accueil')),
    GoRoute(
        path: AppRoutes.auth,
        builder: (_, __) => const _RoutePlaceholder('Authentification')),
    GoRoute(
        path: AppRoutes.deposit,
        builder: (_, __) => const _RoutePlaceholder('Dépôt')),
    GoRoute(
        path: AppRoutes.analysis,
        builder: (_, __) => const _RoutePlaceholder('Analyse')),
    GoRoute(
        path: AppRoutes.result,
        builder: (_, __) => const _RoutePlaceholder('Résultat')),
    GoRoute(
        path: AppRoutes.fraud,
        builder: (_, __) => const _RoutePlaceholder('Fraude')),
    GoRoute(
        path: AppRoutes.unknownWaste,
        builder: (_, __) => const _RoutePlaceholder('Déchet inconnu')),
    GoRoute(
        path: AppRoutes.binFull,
        builder: (_, __) => const _RoutePlaceholder('Bac plein')),
    GoRoute(
        path: AppRoutes.outOfService,
        builder: (_, __) => const _RoutePlaceholder('Hors service')),
    GoRoute(
        path: AppRoutes.authFailed,
        builder: (_, __) =>
            const _RoutePlaceholder('Échec d’authentification')),

    // --- Flux Technicien ---
    GoRoute(
        path: AppRoutes.roleSelection,
        builder: (_, __) => const _RoutePlaceholder('Choix du rôle')),
    GoRoute(
        path: AppRoutes.techAuth,
        builder: (_, __) =>
            const _RoutePlaceholder('Authentification technicien')),
    GoRoute(
        path: AppRoutes.techOtp,
        builder: (_, __) => const _RoutePlaceholder('OTP technicien')),
    GoRoute(
        path: AppRoutes.maintenance,
        builder: (_, __) => const _RoutePlaceholder('Maintenance')),
    GoRoute(
        path: AppRoutes.tests,
        builder: (_, __) => const _RoutePlaceholder('Tests')),
    GoRoute(
        path: AppRoutes.logs,
        builder: (_, __) => const _RoutePlaceholder('Journaux')),

    // --- Flux Videur ---
    GoRoute(
        path: AppRoutes.collector,
        builder: (_, __) =>
            const _RoutePlaceholder('Tableau de bord collecteur')),
    GoRoute(
        path: AppRoutes.collectorAuth,
        builder: (_, __) => const AuthenticationMethodScreen()),
    //GoRoute(
      //path: AppRoutes.collectorOtp,
      //builder: (_, state) => CollectorOtpScreen(
        //collectorId: (state.extra as Map<String, dynamic>?)?['collector_id']
       //         as String? ??
       //     '',
      //),
    //),
  ],
  errorBuilder: (_, __) =>
      const _RoutePlaceholder('Erreur de navigation interne'),
);
