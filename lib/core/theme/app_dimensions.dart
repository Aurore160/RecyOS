import 'package:flutter/material.dart';

/// Système de scaling adaptatif pour bornes 7" à 20"
/// Basé sur la largeur logique de l'écran (pas la diagonale physique)
abstract final class AppBreakpoints {
  static const double small = 600; // 7" - 10" portrait
  static const double medium = 1024; // 10" landscape - 12"
  static const double large = 1440; // 15" - 20"
}

class AppDimensions {
  final double screenWidth;
  final double screenHeight;
  final double _scaleFactor;

  AppDimensions({
    required this.screenWidth,
    required this.screenHeight,
  }) : _scaleFactor = _computeScale(screenWidth);

  static double _computeScale(double width) {
    if (width < AppBreakpoints.small) return 0.85;
    if (width < AppBreakpoints.medium) return 1.0;
    if (width < AppBreakpoints.large) return 1.25;
    return 1.5; // 20"+
  }

  double get scale => _scaleFactor;

  // --- Espacements ---
  double get xs => 4 * _scaleFactor;
  double get sm => 8 * _scaleFactor;
  double get md => 16 * _scaleFactor;
  double get lg => 24 * _scaleFactor;
  double get xl => 32 * _scaleFactor;
  double get xxl => 48 * _scaleFactor;

  // --- Border radius ---
  double get radiusSm => 8 * _scaleFactor;
  double get radiusMd => 12 * _scaleFactor;
  double get radiusLg => 20 * _scaleFactor;
  double get radiusXl => 28 * _scaleFactor;

  // --- Tailles de police (lisibilité à 50-80 cm) ---
  double get caption => 14 * _scaleFactor; // minimum lisible
  double get body => 18 * _scaleFactor; // texte courant
  double get title => 24 * _scaleFactor; // titres secondaires
  double get headline => 32 * _scaleFactor; // titres principaux
  double get display => 48 * _scaleFactor; // chiffres RecyCoins
  double get hero => 72 * _scaleFactor; // écran de veille

  // --- Icones ---
  double get iconSm => 24 * _scaleFactor;
  double get iconMd => 32 * _scaleFactor;
  double get iconLg => 48 * _scaleFactor;
  double get iconXl => 64 * _scaleFactor;

  // --- Boutons (zone tactile minimum 48x48dp) ---
  double get buttonHeight => 56 * _scaleFactor;
  double get buttonMinWidth => 160 * _scaleFactor;
  double get iconButtonSize => 64 * _scaleFactor; // > 48dp pour gants/doigts

  // --- Cartes & conteneurs ---
  double get cardPadding => 20 * _scaleFactor;
  double get cardElevation => 4;
  double screenWidthPct(double pct) => screenWidth * pct;
  double screenHeightPct(double pct) => screenHeight * pct;
}

/// Widget helper pour accéder aux dimensions depuis n'importe où
class AppResponsive {
  static AppDimensions of(BuildContext context) {
    final size = MediaQuery.sizeOf(context);
    return AppDimensions(
      screenWidth: size.width,
      screenHeight: size.height,
    );
  }
}
