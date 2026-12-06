const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { DualCloudStore } = require('../src/cloudStore');
const { normalizeEventPayload } = require('../src/eventSchema');

test('firmware schema maps ISO UTC, door and buzzer without losing identity', () => {
  const id = 'esp32-door-01-boot-7-42';
  const event = normalizeEventPayload(id, {
    event_id: id, device_id: 'esp32-door-01', boot_id: 'boot-7',
    door_status: 'CLOSED', buzzer: true, notify_requested: true,
    time_valid: true, timestamp: '2026-12-05T12:34:56Z',
    uptime_ms: 86400, config_version: 3,
  });
  assert.equal(event.event_id, id);
  assert.equal(event.boot_id, 'boot-7');
  assert.equal(event.door_open, false);
  assert.equal(event.buzzer_triggered, true);
  assert.equal(event.notify_intent, true);
  assert.equal(event.timestamp, Date.parse('2026-12-05T12:34:56Z'));
  assert.equal(event.uptime_ms, 86400);
  assert.equal(event.config_version, 3);
});

test('invalid timestamp, door state and event ID fail closed', () => {
  const base = { device_id: 'dev', door_status: 'OPEN', time_valid: true,
    timestamp: '2026-12-05T12:34:56Z' };
  assert.throws(() => normalizeEventPayload('id', { ...base, timestamp: 'invalid' }), /invalid_timestamp/);
  assert.throws(() => normalizeEventPayload('id', { ...base, timestamp: '2026-12-05T12:34:56' }), /invalid_timestamp/);
  assert.throws(() => normalizeEventPayload('id', { ...base, door_status: 'UNKNOWN' }), /invalid_door_status/);
  assert.throws(() => normalizeEventPayload('id', { ...base, event_id: 'other' }), /event_id_mismatch/);
  assert.throws(() => normalizeEventPayload('other-1', { ...base, event_id: 'other-1' }), /event_device_mismatch/);
});

test('Metadata uses image-owning provider and never claims cross-provider image', async () => {
  const dataDir = fs.mkdtempSync(path.join(os.tmpdir(), 'snapdoor-contract-'));
  try {
    const store = new DualCloudStore({ dataDir, allowRealProviders: false });
    const id = 'esp32-door-01-boot-7-43';
    store.simulatedOutage.firebase = true;
    const jpeg = Buffer.from([0xff, 0xd8, 0xff, 0xd9]);
    const imageAck = await store.putEventImage(id, jpeg);
    assert.equal(imageAck.provider, 'supabase');
    store.simulatedOutage.firebase = false;
    const meta = normalizeEventPayload(id, {
      event_id: id, device_id: 'esp32-door-01', door_status: 'OPEN',
      time_valid: false, timestamp: null, image_status: 'OK',
    });
    const ack = await store.putEventMetadata(id, meta);
    assert.equal(ack.provider, 'supabase');
    assert.equal(ack.image_committed, true);
    const replay = await store.putEventMetadata(id, meta);
    assert.equal(replay.event_id, id);
    assert.equal(replay.provider, 'supabase');
    assert.equal(replay.image_committed, true);
    const absent = normalizeEventPayload('esp32-door-01-missing', {
      device_id: 'esp32-door-01', door_status: 'OPEN', time_valid: false,
      image_status: 'OK',
    });
    await assert.rejects(store.putEventMetadata('esp32-door-01-missing', absent),
      (err) => err.statusCode === 409 && err.message === 'image_missing');
  } finally {
    fs.rmSync(dataDir, { recursive: true, force: true });
  }
});
