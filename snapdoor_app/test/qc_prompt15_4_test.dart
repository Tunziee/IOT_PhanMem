import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:snapdoor_app/screens/live_camera_screen.dart';

void main() {
  testWidgets('QC Live rejects plaintext stream URL', (tester) async {
    await tester.pumpWidget(const MaterialApp(home: LiveCameraScreen(
      initialStreamUrl: 'http://device.example/v1/live/sessions/s1/mjpeg',
    )));
    await tester.ensureVisible(find.text('Xem trực tiếp'));
    await tester.tap(find.text('Xem trực tiếp'));
    await tester.pump();
    expect(find.textContaining('HTTPS không chứa token'), findsWidgets);
    expect(find.textContaining('● LIVE'), findsNothing);
  });

  testWidgets('QC Live rejects capability in URL query', (tester) async {
    await tester.pumpWidget(const MaterialApp(home: LiveCameraScreen(
      initialStreamUrl: 'https://device.example/v1/live/sessions/s1/mjpeg?token=QC-ONLY',
    )));
    await tester.ensureVisible(find.text('Xem trực tiếp'));
    await tester.tap(find.text('Xem trực tiếp'));
    await tester.pump();
    expect(find.textContaining('HTTPS không chứa token'), findsWidgets);
    expect(find.textContaining('● LIVE'), findsNothing);
  });

  testWidgets('QC Live disposal after denied start has no widget exception', (tester) async {
    await tester.pumpWidget(const MaterialApp(home: LiveCameraScreen(
      initialStreamUrl: 'https://device.example/v1/live/sessions/s1/mjpeg',
    )));
    await tester.ensureVisible(find.text('Xem trực tiếp'));
    await tester.tap(find.text('Xem trực tiếp'));
    await tester.pump();
    await tester.pumpWidget(const MaterialApp(home: SizedBox.shrink()));
    await tester.pump();
    expect(tester.takeException(), isNull);
  });
}
