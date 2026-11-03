import 'package:flutter/material.dart';

class LanguageSelector extends StatelessWidget {
  final String selectedLanguage;
  final ValueChanged<String> onLanguageChanged;

  const LanguageSelector({
    super.key,
    required this.selectedLanguage,
    required this.onLanguageChanged,
  });

  static const List<String> _languages = ['FR', 'LN', 'SW'];

  @override
  Widget build(BuildContext context) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: List.generate(_languages.length, (index) {
        final lang = _languages[index];
        final isSelected = lang == selectedLanguage;

        return GestureDetector(
          onTap: () => onLanguageChanged(lang),
          child: Padding(
            padding: const EdgeInsets.symmetric(horizontal: 8),
            child: Text(
              lang,
              style: TextStyle(
                fontSize: 14,
                fontWeight: isSelected ? FontWeight.w800 : FontWeight.w400,
                color: isSelected ? Colors.black87 : Colors.black45,
                decoration: isSelected ? TextDecoration.underline : null,
                decorationThickness: 2,
              ),
            ),
          ),
        );
      }),
    );
  }
}
