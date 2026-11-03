import 'package:flutter/material.dart';

/// Charte graphique officielle Recystation
/// Source: charte graphique Bilenge_Tech v2.0
abstract final class AppColors {
  // --- Couleurs primaires (charte) ---
  static const Color primaryGreen = Color(0xFF3AAA35); // Vert vif
  static const Color darkGreen = Color(0xFF006633); // Vert foncé
  static const Color white = Color(0xFFFFFFFF);

  // --- Couleurs sémantiques ---
  static const Color success = Color(0xFF3AAA35);
  static const Color warning = Color(0xFFFFA726); // Orange alerte 60%
  static const Color danger = Color(0xFFE53935); // Rouge alerte 80%
  static const Color info = Color(0xFF1E88E5);

  // --- Neutres (adaptés plein soleil / écran IP65 1000 nits) ---
  static const Color background = Color(0xFFF5F7F5);
  static const Color surface = Color(0xFFFFFFFF);
  static const Color textPrimary = Color(0xFF1A1A1A);
  static const Color textSecondary = Color(0xFF5A5A5A);
  static const Color textMuted = Color(0xFF9E9E9E);
  static const Color divider = Color(0xFFE0E0E0);

  // --- États spéciaux borne ---
  static const Color offline = Color(0xFFFFA726);
  static const Color lowPower = Color(0xFF78909C); // Mode dégradé
  static const Color fraud = Color(0xFFC62828);
  static const Color maintenance = Color(0xFF5E35B1);
}
