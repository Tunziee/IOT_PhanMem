import 'package:flutter_test/flutter_test.dart';
import 'package:snapdoor_app/main.dart';
import 'package:flutter/material.dart';
import 'package:snapdoor_app/screens/live_camera_screen.dart';
import 'package:snapdoor_app/screens/monitor_tab.dart';
import 'package:snapdoor_app/services/api_service.dart';
import 'package:snapdoor_app/models/doorguard_models.dart';

class _LocalOverviewApi extends DoorGuardApiService {
  @override
  Future<DeviceOverview> getOverview(String deviceId) async => DeviceOverview.fromJson({
    'device_id': deviceId,
    'device_online': false,
    'heartbeat': null,
    'desired_config': {'config_version': 1, 'armed': true},
    'cloud_health': {
      'firebase': {'healthy': true, 'mode': 'local-staging'},
      'supabase': {'healthy': true, 'mode': 'local-staging'},
    },
    'latest_event': null,
  });
}

void main() {
  testWidgets('DoorGuard renders LoginScreen on launch', (WidgetTester tester) async {
    await tester.pumpWidget(const DoorGuardApp());
    expect(find.text('DoorGuard'), findsOneWidget);
    expect(find.text('Đăng nhập'), findsOneWidget);
  });

  testWidgets('Live Camera remains closed without capability and certificate pin', (tester) async {
    await tester.pumpWidget(const MaterialApp(
      home: LiveCameraScreen(initialStreamUrl: 'https://device.example/v1/live/sessions/s1/mjpeg'),
    ));
    await tester.ensureVisible(find.text('Xem trực tiếp'));
    await tester.tap(find.text('Xem trực tiếp'));
    await tester.pump();
    expect(find.textContaining('ghim chứng chỉ'), findsWidgets);
    expect(find.textContaining('● LIVE'), findsNothing);
  });

  testWidgets('Monitor labels local stores and offline device honestly', (tester) async {
    await tester.pumpWidget(MaterialApp(home: Scaffold(
      body: MonitorTab(api: _LocalOverviewApi(), deviceId: 'esp32-door-01'),
    )));
    await tester.pumpAndSettle();
    expect(find.text('ESP32 Offline'), findsOneWidget);
    expect(find.text('Firebase local'), findsOneWidget);
    expect(find.text('Supabase local'), findsOneWidget);
  });
}
