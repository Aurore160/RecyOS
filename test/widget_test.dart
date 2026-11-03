// This is a basic Flutter widget test.
//
// To perform an interaction with a widget in your test, use the WidgetTester
// utility in the flutter_test package. For example, you can send tap and scroll
// gestures. You can also use WidgetTester to find child widgets in the widget
// tree, read text, and verify that the values of widget properties are correct.

import 'package:flutter_test/flutter_test.dart';

import 'package:interface_borne/main.dart';

void main() {
  testWidgets('Recystation app starts on the home screen',
      (WidgetTester tester) async {
    await tester.pumpWidget(const RecystationApp());
    await tester.pumpAndSettle();

    expect(find.text('ESPACE TECHNIQUE'), findsOneWidget);
    expect(find.text('GAGNER DES RECYCOINS'), findsOneWidget);
  });
}
