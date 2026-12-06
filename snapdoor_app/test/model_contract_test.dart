import 'dart:convert';
import 'package:flutter_test/flutter_test.dart';
import 'package:snapdoor_app/models/doorguard_models.dart';
import 'fixtures/backend_event_fixture.dart';

void main() {
  test('No heartbeat remains offline and unknown in App model', () {
    final overview = DeviceOverview.fromJson({
      'device_id': 'esp32-door-01',
      'device_online': false,
      'heartbeat': null,
      'desired_config': {'config_version': 2, 'armed': true},
      'pending_config_sync': false,
      'latest_event': null,
    });
    expect(overview.deviceOnline, false);
    expect(overview.heartbeat.lastSeen, 0);
    expect(overview.latestEvent, isNull);
    expect(overview.desiredConfig.configVersion, 2);
  });

  test('Desired config does not change applied state without heartbeat', () {
    final overview = DeviceOverview.fromJson({
      'device_id': 'esp32-door-01',
      'device_online': false,
      'heartbeat': {'armed_applied': false, 'applied_config_version': 1, 'last_seen': 1},
      'desired_config': {'config_version': 2, 'armed': true},
      'pending_config_sync': true,
    });
    expect(overview.desiredConfig.armed, true);
    expect(overview.heartbeat.armedApplied, false);
    expect(overview.pendingConfigSync, true);
  });

  test('Metadata-only event has no available image', () {
    final event = DoorEvent.fromJson({
      'event_id': 'evt1', 'device_id': 'esp32-door-01',
      'time_valid': false, 'timestamp': null,
      'image_status': 'metadata_only', 'image_committed': false,
    });
    expect(event.timeValid, false);
    expect(event.timestamp, isNull);
    expect(event.imageCommitted, false);
  });

  test('Flutter parses Backend-generated firmware event fixture', () {
    final event = DoorEvent.fromJson(Map<String, dynamic>.from(jsonDecode(backendEventFixture) as Map));
    expect(event.eventId, 'esp32-door-01-fixture-1');
    expect(event.bootId, 'boot-fixture');
    expect(event.doorOpen, false);
    expect(event.buzzerTriggered, true);
    expect(event.timestamp, DateTime.parse('2026-12-05T12:34:56Z').millisecondsSinceEpoch);
    expect(event.timeValid, true);
    expect(event.imageCommitted, false);
    expect(event.provider, 'firebase');
  });
}
