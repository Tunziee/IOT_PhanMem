const test = require('node:test');
const assert = require('node:assert/strict');
const http = require('node:http');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { createApp } = require('../src/app');
const { normalizeEventPayload } = require('../src/eventSchema');

const A = 'esp32-door-01';
const B = 'device-B';
const tokenA = 'TEST-ONLY-device-A';
const tokenB = 'TEST-ONLY-device-B';
const auth = (token) => ({ 'X-Device-Token': token });

async function serverForTest(deviceTokens = { [A]: tokenA, [B]: tokenB }) {
  const dataDir = fs.mkdtempSync(path.join(os.tmpdir(), 'snapdoor-auth-'));
  const app = createApp({ dataDir, allowRealProviders: false, deviceTokens,
    demoEmail: 'test@example.test', demoPassword: 'TEST-ONLY-password' });
  const server = http.createServer(app);
  await new Promise((resolve) => server.listen(0, '127.0.0.1', resolve));
  return {
    base: `http://127.0.0.1:${server.address().port}`,
    close: async () => {
      await new Promise((resolve) => server.close(resolve));
      fs.rmSync(dataDir, { recursive: true, force: true });
    },
  };
}

async function send(base, route, method, token, body, extraHeaders = {}) {
  const headers = { ...auth(token), ...extraHeaders };
  if (body !== undefined && !Buffer.isBuffer(body)) headers['Content-Type'] = 'application/json';
  const res = await fetch(`${base}${route}`, {
    method, headers, body: body === undefined ? undefined : Buffer.isBuffer(body) ? body : JSON.stringify(body),
  });
  return res;
}

test('device A and B can update only their own heartbeats', async () => {
  const s = await serverForTest();
  try {
    for (const [id, token] of [[A, tokenA], [B, tokenB]]) {
      const ok = await send(s.base, `/api/devices/${id}/heartbeat`, 'POST', token,
        { device_id: id, door_open: true });
      assert.equal(ok.status, 200);
    }
    const firmwareHeader = await fetch(`${s.base}/api/devices/${A}/config`,
      { headers: { Authorization: `Bearer ${tokenA}` } });
    assert.equal(firmwareHeader.status, 200);
    assert.equal((await send(s.base, `/api/devices/${B}/heartbeat`, 'POST', tokenA,
      { device_id: B })).status, 403);
    assert.equal((await send(s.base, `/api/devices/${A}/heartbeat`, 'POST', tokenB,
      { device_id: A })).status, 403);
  } finally { await s.close(); }
});

test('firmware heartbeat contract preserves door, applied version and UTC receipt', async () => {
  const s = await serverForTest();
  try {
    const response = await fetch(`${s.base}/api/devices/${A}/heartbeat`, {
      method: 'POST',
      headers: { Authorization: `Bearer ${tokenA}`, 'Content-Type': 'application/json' },
      body: JSON.stringify({ device_id: A, boot_id: 'test-boot', uptime_ms: 123,
        door_status: 'OPEN', armed_applied: true, config_version_applied: 7,
        pending_count: 3, time_valid: false, timestamp: null,
        health: { wifi: true, camera: null, sd: true } }),
    });
    assert.equal(response.status, 200);
    const ack = await response.json();
    assert.match(ack.received_at, /^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d{3}Z$/);
    const login = await send(s.base, '/api/auth/login', 'POST', '',
      { email: 'test@example.test', password: 'TEST-ONLY-password' });
    const userToken = (await login.json()).token;
    const overview = await fetch(`${s.base}/api/app/devices/${A}/overview`,
      { headers: { Authorization: `Bearer ${userToken}` } });
    const state = (await overview.json()).heartbeat;
    assert.equal(state.door_open, true);
    assert.equal(state.applied_config_version, 7);
  } finally { await s.close(); }
});

test('firmware config endpoint returns exact six-field device schema', async () => {
  const s = await serverForTest();
  try {
    const res = await send(s.base, `/api/devices/${A}/config`, 'GET', tokenA);
    assert.equal(res.status, 200);
    const cfg = await res.json();
    assert.deepEqual(Object.keys(cfg).sort(), [
      'armed', 'buzzer_duration', 'buzzer_enabled', 'config_version',
      'device_id', 'notification_enabled',
    ].sort());
    assert.equal(cfg.device_id, A);
    assert.equal(cfg.buzzer_duration, 30);
  } finally { await s.close(); }
});

test('firmware command poll and ACK use device contract fields', async () => {
  const s = await serverForTest();
  try {
    const login = await send(s.base, '/api/auth/login', 'POST', '',
      { email: 'test@example.test', password: 'TEST-ONLY-password' });
    const userToken = (await login.json()).token;
    const created = await fetch(`${s.base}/api/app/devices/${A}/commands`, { method: 'POST',
      headers: { Authorization: `Bearer ${userToken}`, 'Content-Type': 'application/json' },
      body: JSON.stringify({ type: 'test_capture' }) });
    assert.equal(created.status, 201);
    const commandId = (await created.json()).command_id;
    const poll = await send(s.base, `/api/devices/${A}/commands`, 'GET', tokenA);
    assert.equal(poll.status, 200);
    const body = await poll.json();
    assert.match(body.server_time, /^\d{4}-\d\d-\d\dT/);
    assert.equal(body.commands.length, 1);
    const cmd = body.commands[0];
    assert.deepEqual(Object.keys(cmd).sort(), [
      'command_id', 'device_id', 'type', 'issued_at', 'expires_at', 'payload',
    ].sort());
    assert.equal(cmd.command_id, commandId);
    assert.equal(cmd.device_id, A);
    assert.equal(cmd.type, 'TEST_CAPTURE');
    assert.match(cmd.issued_at, /^\d{4}-\d\d-\d\dT/);
    assert.match(cmd.expires_at, /^\d{4}-\d\d-\d\dT/);
    const ack = await send(s.base, `/api/commands/${commandId}/ack`, 'POST', tokenA,
      { status: 'REJECTED', error_code: 'TEST_ONLY_BLOCKED' });
    assert.equal(ack.status, 200);
    const ackBody = await ack.json();
    assert.equal(ackBody.command_id, commandId);
    assert.equal(ackBody.status, 'REJECTED');
    const replay = await send(s.base, `/api/commands/${commandId}/ack`, 'POST', tokenA,
      { status: 'REJECTED', error_code: 'TEST_ONLY_BLOCKED' });
    assert.equal(replay.status, 200);
    assert.equal((await replay.json()).status, 'REJECTED');
  } finally { await s.close(); }
});

test('missing, invalid, and unprovisioned credentials return 401', async () => {
  const s = await serverForTest();
  try {
    for (const token of ['', 'TEST-ONLY-unknown']) {
      const res = await send(s.base, `/api/devices/${A}/heartbeat`, 'POST', token, {});
      assert.equal(res.status, 401);
      assert.deepEqual(await res.json(), { error: 'invalid_device_token' });
    }
  } finally { await s.close(); }
  const empty = await serverForTest({});
  try {
    assert.equal((await send(empty.base, `/api/devices/${A}/heartbeat`, 'POST', tokenA, {})).status, 401);
  } finally { await empty.close(); }
});

test('URL/body identity mismatch is forbidden and does not change existing heartbeat', async () => {
  const s = await serverForTest();
  try {
    const login = await send(s.base, '/api/auth/login', 'POST', '',
      { email: 'test@example.test', password: 'TEST-ONLY-password' });
    const userToken = (await login.json()).token;
    const overview = () => fetch(`${s.base}/api/app/devices/${A}/overview`,
      { headers: { Authorization: `Bearer ${userToken}` } });
    assert.equal((await overview().then((r) => r.json())).heartbeat, undefined);
    assert.equal((await send(s.base, `/api/devices/${A}/heartbeat`, 'POST', tokenA,
      { device_id: B, door_open: true })).status, 403);
    assert.equal((await overview().then((r) => r.json())).heartbeat, undefined);
    assert.equal((await send(s.base, `/api/devices/${A}/heartbeat`, 'POST', tokenA,
      { door_open: false })).status, 200);
    const before = (await overview().then((r) => r.json())).heartbeat;
    assert.equal((await send(s.base, `/api/devices/${A}/heartbeat`, 'POST', tokenB,
      { door_open: true })).status, 403);
    const after = (await overview().then((r) => r.json())).heartbeat;
    assert.deepEqual(after, before);
  } finally { await s.close(); }
});

test('config, command polling and ACK enforce device principal', async () => {
  const s = await serverForTest();
  try {
    assert.equal((await send(s.base, `/api/devices/${A}/config`, 'GET', tokenA)).status, 200);
    assert.equal((await send(s.base, `/api/devices/${A}/config`, 'GET', tokenB)).status, 403);
    assert.equal((await send(s.base, `/api/devices/${A}/commands`, 'GET', tokenB)).status, 403);
    const login = await send(s.base, '/api/auth/login', 'POST', '',
      { email: 'test@example.test', password: 'TEST-ONLY-password' });
    const userToken = (await login.json()).token;
    const cmd = await fetch(`${s.base}/api/app/devices/${A}/commands`, {
      method: 'POST', headers: { Authorization: `Bearer ${userToken}`, 'Content-Type': 'application/json' },
      body: JSON.stringify({ type: 'test_capture' }),
    });
    assert.equal(cmd.status, 201);
    const commandId = (await cmd.json()).command_id;
    assert.equal((await send(s.base, `/api/commands/${commandId}/ack`, 'POST', tokenB,
      { status: 'succeeded' })).status, 403);
    const pending = await send(s.base, `/api/devices/${A}/commands`, 'GET', tokenA);
    assert.equal((await pending.json()).commands[0].command_id, commandId);
    assert.equal((await send(s.base, `/api/commands/${commandId}/ack`, 'POST', tokenA,
      { status: 'locked' })).status, 200);
  } finally { await s.close(); }
});

test('image and metadata cross-device writes are rejected before storage', async () => {
  const s = await serverForTest();
  try {
    const id = `${A}-security-1`;
    const jpeg = Buffer.from([0xff, 0xd8, 0xff, 0xd9]);
    assert.equal((await send(s.base, `/api/events/${id}/image`, 'PUT', tokenB, jpeg,
      { 'Content-Type': 'image/jpeg' })).status, 403);
    const metadata = { event_id: id, device_id: A, door_status: 'OPEN',
      image_status: 'OK', time_valid: false, timestamp: null };
    assert.equal((await send(s.base, `/api/events/${id}`, 'PUT', tokenA, metadata)).status, 409);
    assert.equal((await send(s.base, `/api/events/${id}`, 'PUT', tokenB, metadata)).status, 403);
    assert.equal((await send(s.base, `/api/events/${id}/image`, 'PUT', tokenA, jpeg,
      { 'Content-Type': 'image/jpeg' })).status, 200);
    assert.equal((await send(s.base, `/api/events/${id}`, 'PUT', tokenA, metadata)).status, 200);
    assert.equal((await send(s.base, `/api/events/${id}`, 'PUT', tokenA,
      { ...metadata, device_id: B })).status, 403);
  } finally { await s.close(); }
});

test('user-scoped FCM registration and staging sync reject other device IDs', async () => {
  const s = await serverForTest();
  try {
    const login = await send(s.base, '/api/auth/login', 'POST', '',
      { email: 'test@example.test', password: 'TEST-ONLY-password' });
    const token = (await login.json()).token;
    const headers = { Authorization: `Bearer ${token}`, 'Content-Type': 'application/json' };
    const fcm = await fetch(`${s.base}/api/app/fcm/token`, { method: 'POST', headers,
      body: JSON.stringify({ token: 'TEST-ONLY-fcm', device_id: B }) });
    assert.equal(fcm.status, 403);
    const sync = await fetch(`${s.base}/api/dev/simulate-esp32-sync`, { method: 'POST', headers,
      body: JSON.stringify({ device_id: B }) });
    assert.equal(sync.status, 403);
  } finally { await s.close(); }
});

test('duplicate device token provisioning fails closed', () => {
  assert.throws(() => createApp({ deviceTokens: { [A]: tokenA, [B]: tokenA } }),
    /invalid_device_provisioning/);
});

function eventWithTimestamp(timestamp, timeValid = true) {
  return normalizeEventPayload(`${A}-timestamp-test`, {
    device_id: A, door_status: 'OPEN', image_status: 'ERROR',
    time_valid: timeValid, timestamp,
  });
}

test('ISO calendar validation rejects impossible dates and out-of-range fields', () => {
  for (const value of [
    '2026-02-30T00:00:00Z', '2026-04-31T00:00:00Z', '2026-02-29T00:00:00Z',
    '2026-00-01T00:00:00Z', '2026-13-01T00:00:00Z', '2026-01-00T00:00:00Z',
    '2026-01-01T24:00:00Z', '2026-01-01T00:60:00Z', '2026-01-01T00:00:60Z',
    '2026-01-01T00:00:00+24:00', '2026-01-01T00:00:00+01:60',
    '2026-01-01T00:00:00', '', null, {}, true,
  ]) {
    assert.throws(() => eventWithTimestamp(value), /invalid_timestamp/, String(value));
  }
});

test('valid leap day, UTC offset and fractional seconds preserve event time', () => {
  for (const value of [
    '2024-02-29T12:34:56Z', '2000-02-29T00:00:00+07:00',
    '2026-12-05T12:34:56.123Z', '2026-12-05T12:34:56.123456-03:30',
  ]) {
    assert.equal(eventWithTimestamp(value).timestamp, Date.parse(value), value);
  }
});

test('invalid clock is ignored only when time_valid is false', () => {
  assert.equal(eventWithTimestamp('2026-02-30T00:00:00Z', false).timestamp, null);
  assert.equal(eventWithTimestamp(null, false).timestamp, null);
});
