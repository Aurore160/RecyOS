import 'package:flutter/material.dart';
import 'app_colors.dart';

abstract final class AppTheme {
  static const String _fontPrimary = 'Bahnschrift';
  static const String _fontSecondary = 'Helvetica';

  static ThemeData get light {
    return ThemeData(
      useMaterial3: true,
      brightness: Brightness.light,
      fontFamily: _fontPrimary,
      colorScheme: ColorScheme.light(
        primary: AppColors.primaryGreen,
        secondary: AppColors.darkGreen,
        surface: AppColors.surface,
        background: AppColors.background,
        error: AppColors.danger,
        onPrimary: AppColors.white,
        onSecondary: AppColors.white,
        onSurface: AppColors.textPrimary,
        onError: AppColors.white,
      ),
      textTheme: _textTheme(),
      appBarTheme: const AppBarTheme(
        backgroundColor: AppColors.primaryGreen,
        foregroundColor: AppColors.white,
        elevation: 0,
        centerTitle: true,
      ),
      elevatedButtonTheme: ElevatedButtonThemeData(
        style: ElevatedButton.styleFrom(
          backgroundColor: AppColors.primaryGreen,
          foregroundColor: AppColors.white,
          minimumSize: const Size(160, 56),
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(12),
          ),
          textStyle: const TextStyle(
            fontSize: 18,
            fontWeight: FontWeight.w700,
            fontFamily: _fontPrimary,
          ),
        ),
      ),
      cardTheme: CardThemeData(
        elevation: 4,
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(16),
        ),
        color: AppColors.surface,
      ),
    );
  }

  /// Thème dégradé pour mode Low Power (batterie solaire faible)
  static ThemeData get lowPower {
    return light.copyWith(
      colorScheme: light.colorScheme.copyWith(
        primary: AppColors.lowPower,
        surface: const Color(0xFFECEFF1),
      ),
      brightness: Brightness.light,
    );
  }

  static TextTheme _textTheme() {
    return const TextTheme(
      displayLarge:
          TextStyle(fontFamily: _fontPrimary, fontWeight: FontWeight.w700),
      headlineLarge:
          TextStyle(fontFamily: _fontPrimary, fontWeight: FontWeight.w700),
      titleLarge:
          TextStyle(fontFamily: _fontPrimary, fontWeight: FontWeight.w600),
      bodyLarge:
          TextStyle(fontFamily: _fontSecondary, fontWeight: FontWeight.w400),
      bodyMedium:
          TextStyle(fontFamily: _fontSecondary, fontWeight: FontWeight.w400),
      labelLarge:
          TextStyle(fontFamily: _fontPrimary, fontWeight: FontWeight.w600),
    );
  }
}
