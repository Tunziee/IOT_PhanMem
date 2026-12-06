const express = require('express');
const cors = require('cors');
const crypto = require('crypto');
const { DualCloudStore } = require('./cloudStore');
const { normalizeEventPayload } = require('./eventSchema');

function createApp(options = {}) {
  const app = express();
  app.use(cors());

  const store = options.store || new DualCloudStore({
    dataDir: options.dataDir,
    allowRealProviders: options.allowRealProviders !== false,
    seedDemoData: options.seedDemoData === true,
  });

  const DEMO_EMAIL = options.demoEmail || process.env.DEMO_USER_EMAIL || '';
  const DEMO_PASSWORD = options.demoPassword || process.env.DEMO_USER_PASSWORD || '';
  const DEFAULT_DEVICE_ID = process.env.DEVICE_ID || 'esp32-door-01';
  // Provisioned credentials resolve to one device identity. The legacy single-token
  // configuration is scoped to DEVICE_ID, never to every URL supplied by a client.
  const provisioned = options.deviceTokens === undefined
    ? options.deviceToken
      ? { [DEFAULT_DEVICE_ID]: options.deviceToken }
      : process.env.DEVICE_ID && process.env.DEVICE_TOKEN
        ? { [DEFAULT_DEVICE_ID]: process.env.DEVICE_TOKEN }
        : {}
    : options.deviceTokens;
  const deviceByToken = new Map();
  const provisionedIds = new Set();
  for (const [deviceId, token] of Object.entries(provisioned)) {
    if (!/^[A-Za-z0-9][A-Za-z0-9_-]*$/.test(deviceId) ||
        typeof token !== 'string' || !token || deviceByToken.has(token)) {
      throw new Error('invalid_device_provisioning');
    }
    deviceByToken.set(token, deviceId);
    provisionedIds.add(deviceId);
  }
  const HEARTBEAT_OFFLINE_SEC = Number(process.env.HEARTBEAT_OFFLINE_SEC || 90);

  // In-memory staging state for auth sessions, configs, heartbeats, commands, FCM tokens
  const userSessions = new Map(); // token -> { email, devices: [deviceId] }
  const fcmTokens = new Map(); // token -> { email, device_id, updated_at }

  const desiredConfigs = new Map([
    [
      DEFAULT_DEVICE_ID,
      {
        config_version: 1,
        armed: true,
        buzzer_enabled: true,
        buzzer_duration_sec: 30,
        capture_on_open: true,
        notify_enabled: true,
        heartbeat_interval_sec: 30,
      },
    ],
  ]);

  const heartbeats = new Map();

  const commands = new Map(); // command_id -> command object

  // --- Auth Middlewares ---
  function requireDeviceAuth(req, res, next) {
    const header = req.headers['x-device-token'] || req.headers.authorization || '';
    const token = header.startsWith('Bearer ') ? header.slice(7).trim() : header.trim();
    const deviceId = deviceByToken.get(token);
    if (!token || !deviceId) {
      return res.status(401).json({ error: 'invalid_device_token' });
    }
    req.deviceId = deviceId;
    return next();
  }

  function assertDevicePrincipal(req, res, deviceId) {
    if (req.deviceId !== deviceId) {
      res.status(403).json({ error: 'forbidden_device' });
      return false;
    }
    return true;
  }

  function assertEventPrincipal(req, res, eventId) {
    if (!/^[A-Za-z0-9][A-Za-z0-9_-]*$/.test(eventId)) {
      res.status(400).json({ error: 'invalid_event_id' });
      return false;
    }
    const matches = [...provisionedIds].filter((id) => eventId.startsWith(`${id}-`));
    if (matches.length !== 1 || matches[0] !== req.deviceId) {
      res.status(403).json({ error: 'forbidden_device' });
      return false;
    }
    return true;
  }

  function requireUserAuth(req, res, next) {
    const header = req.headers.authorization || '';
    const token = header.startsWith('Bearer ') ? header.slice(7).trim() : '';
    const session = userSessions.get(token);
    if (!session) {
      return res.status(401).json({ error: 'unauthorized' });
    }
    req.user = session;
    req.userToken = token;
    return next();
  }

  function assertDeviceAccess(req, res, deviceId) {
    if (!req.user.devices.includes(deviceId)) {
      res.status(403).json({ error: 'forbidden_device' });
      return false;
    }
    return true;
  }

  function isDeviceOnline(hb) {
    if (!hb || !hb.last_seen) return false;
    return Date.now() - hb.last_seen <= HEARTBEAT_OFFLINE_SEC * 1000;
  }

  // Raw JPEG parser for PUT /api/events/:event_id/image
  app.put(
    '/api/events/:event_id/image',
    requireDeviceAuth,
    express.raw({ type: ['image/jpeg', 'application/octet-stream'], limit: '2mb' }),
    async (req, res) => {
      try {
        const eventId = req.params.event_id;
        if (!assertEventPrincipal(req, res, eventId)) return;
        if (!Buffer.isBuffer(req.body) || req.body.length === 0) {
          return res.status(400).json({ error: 'empty_or_invalid_jpeg' });
        }
        // Basic JPEG magic bytes check (0xFF 0xD8)
        if (req.body.length < 2 || req.body[0] !== 0xff || req.body[1] !== 0xd8) {
          return res.status(400).json({ error: 'invalid_jpeg_signature' });
        }
        const ack = await store.putEventImage(eventId, req.body);
        return res.status(200).json(ack);
      } catch (err) {
        return res.status(err.statusCode || 500).json({ error: err.message });
      }
    }
  );

  // JSON parser for all remaining routes
  app.use(express.json({ limit: '512kb' }));

  // --- Health ---
  app.get('/api/health', (req, res) => {
    res.json({
      status: 'ok',
      service: 'snapdoor-backend',
      clouds: store.getCloudHealth(),
      timestamp: Date.now(),
    });
  });

  // =========================================================================
  // 1. ESP32-CAM DEVICE ENDPOINTS (Section 4 of Word Report - 6 endpoints)
  // =========================================================================

  // 1.1 GET /api/devices/:id/config (6 fields + config_version)
  app.get('/api/devices/:id/config', requireDeviceAuth, (req, res) => {
    if (!assertDevicePrincipal(req, res, req.params.id)) return;
    const cfg = desiredConfigs.get(req.params.id);
    if (!cfg) return res.status(404).json({ error: 'device_not_found' });
    // Firmware ConfigManager accepts exactly these six fields. The App keeps
    // the richer desired-config representation on its separate endpoint.
    return res.json({ device_id: req.params.id, armed: cfg.armed,
      buzzer_enabled: cfg.buzzer_enabled, buzzer_duration: cfg.buzzer_duration_sec,
      notification_enabled: cfg.notify_enabled, config_version: cfg.config_version });
  });

  // 1.2 POST /api/devices/:id/heartbeat
  app.post('/api/devices/:id/heartbeat', requireDeviceAuth, (req, res) => {
    const deviceId = req.params.id;
    if (!assertDevicePrincipal(req, res, deviceId)) return;
    const prev = heartbeats.get(deviceId) || {};
    const body = req.body || {};
    if (body.device_id !== undefined && !assertDevicePrincipal(req, res, body.device_id)) return;
    const updated = {
      device_id: deviceId,
      door_open: body.door_status === 'OPEN' || (body.door_status === undefined && body.door_open === true),
      armed_applied: body.armed_applied === true,
      applied_config_version:
        typeof body.config_version_applied === 'number'
          ? body.config_version_applied
          : typeof body.applied_config_version === 'number'
            ? body.applied_config_version
            : prev.applied_config_version || 1,
      buzzer_active: body.buzzer_active === true,
      pending_count: typeof body.pending_count === 'number' ? body.pending_count : 0,
      stream_url: typeof body.stream_url === 'string' ? body.stream_url : prev.stream_url || '',
      health: typeof body.health === 'object' && body.health !== null ? body.health : prev.health || {},
      last_seen: Date.now(),
    };
    heartbeats.set(deviceId, updated);
    return res.json({ ok: true, received_at: new Date(updated.last_seen).toISOString(),
      server_time: updated.last_seen, applied_config_version: updated.applied_config_version });
  });

  // 1.3 PUT /api/events/:event_id (metadata JSON upsert + idempotency + FCM dedup)
  app.put('/api/events/:event_id', requireDeviceAuth, async (req, res) => {
    try {
      const eventId = req.params.event_id;
      const body = req.body || {};
      if (!assertEventPrincipal(req, res, eventId)) return;
      if (body.device_id !== undefined && !assertDevicePrincipal(req, res, body.device_id)) return;
      let normalized;
      try {
        normalized = normalizeEventPayload(eventId, body);
      } catch (error) {
        return res.status(400).json({ error: error.message });
      }
      const result = await store.putEventMetadata(eventId, normalized);

      return res.status(200).json({
        event_id: result.event_id,
        provider: result.provider,
        committed: result.committed,
        image_committed: result.image_committed,
        // No FCM sender is wired in this Backend. Never report delivery from an intent flag.
        fcm_dispatched: false,
      });
    } catch (err) {
      return res.status(err.statusCode || 500).json({ error: err.message });
    }
  });

  // 1.4 GET /api/devices/:id/commands
  app.get('/api/devices/:id/commands', requireDeviceAuth, (req, res) => {
    const deviceId = req.params.id;
    if (!assertDevicePrincipal(req, res, deviceId)) return;
    const now = Date.now();
    const pending = [];
    for (const cmd of commands.values()) {
      if (cmd.device_id !== deviceId) continue;
      if (cmd.status === 'pending' && cmd.expires_at <= now) {
        cmd.status = 'expired';
      }
      if (cmd.status === 'pending') {
        pending.push({
          command_id: cmd.command_id,
          device_id: cmd.device_id,
          type: cmd.type === 'test_buzzer' ? 'TEST_BUZZER' : 'TEST_CAPTURE',
          issued_at: new Date(cmd.created_at).toISOString(),
          expires_at: new Date(cmd.expires_at).toISOString(),
          payload: cmd.payload,
        });
      }
    }
    return res.json({ commands: pending, server_time: new Date(now).toISOString() });
  });

  // 1.5 POST /api/commands/:id/ack (idempotent)
  app.post('/api/commands/:id/ack', requireDeviceAuth, (req, res) => {
    const cmd = commands.get(req.params.id);
    if (!cmd) return res.status(404).json({ error: 'command_not_found' });
    if (!assertDevicePrincipal(req, res, cmd.device_id)) return;
    const body = req.body || {};
    const firmwareAck = ['EXECUTED', 'FAILED', 'REJECTED'].includes(body.status);
    const wireStatus = () => cmd.status === 'succeeded' ? 'EXECUTED' :
      cmd.status === 'locked' ? 'REJECTED' : 'FAILED';

    // Idempotent: if already acked, return recorded result without re-executing
    if (cmd.acked_at) {
      if (firmwareAck) return res.json({ command_id: cmd.command_id,
        status: wireStatus(), ok: true, duplicate: true });
      return res.json({ ok: true, idempotent_replay: true, command: cmd });
    }

    const allowed = ['succeeded', 'failed', 'locked', 'expired'];
    const firmwareStatus = { EXECUTED: 'succeeded', FAILED: 'failed', REJECTED: 'locked' };
    cmd.status = firmwareAck ? firmwareStatus[body.status] :
      allowed.includes(body.status) ? body.status : 'failed';
    cmd.error_code = body.error_code || null;
    cmd.message = body.message || null;
    cmd.result_event_id = body.event_id || null;
    cmd.acked_at = Date.now();
    if (firmwareAck) return res.json({ command_id: cmd.command_id,
      status: wireStatus(), ok: true, duplicate: false });
    return res.json({ ok: true, idempotent_replay: false, command: cmd });
  });

  // =========================================================================
  // 2. MOBILE APP ENDPOINTS (Section 4.2 of Word Report)
  // =========================================================================

  // 2.1 Auth
  app.post('/api/auth/login', (req, res) => {
    const { email, password } = req.body || {};
    if (!DEMO_EMAIL || !DEMO_PASSWORD) {
      return res.status(503).json({ error: 'auth_not_configured' });
    }
    if (email !== DEMO_EMAIL || password !== DEMO_PASSWORD) {
      return res.status(401).json({ error: 'invalid_credentials' });
    }
    const token = crypto.randomBytes(24).toString('hex');
    const session = { email, devices: [DEFAULT_DEVICE_ID] };
    userSessions.set(token, session);
    return res.json({
      token,
      user: { email },
      devices: [{ device_id: DEFAULT_DEVICE_ID, name: 'Cửa chính (ESP32-CAM)' }],
    });
  });

  app.post('/api/auth/logout', requireUserAuth, (req, res) => {
    userSessions.delete(req.userToken);
    return res.json({ ok: true });
  });

  // 2.2 Overview (separated App / Cloud / Device status + desired vs applied config)
  app.get('/api/app/devices/:id/overview', requireUserAuth, async (req, res) => {
    const deviceId = req.params.id;
    if (!assertDeviceAccess(req, res, deviceId)) return;

    const desired = desiredConfigs.get(deviceId);
    const hb = heartbeats.get(deviceId);
    const { items, sourcesStatus } = await store.listMergedEvents(deviceId);

    const online = isDeviceOnline(hb);
    const pendingConfigSync = Boolean(desired && hb && desired.config_version !== hb.applied_config_version);

    return res.json({
      device_id: deviceId,
      device_online: online,
      heartbeat_offline_sec: HEARTBEAT_OFFLINE_SEC,
      heartbeat: hb,
      desired_config: desired,
      pending_config_sync: pendingConfigSync,
      cloud_health: store.getCloudHealth(),
      sources_status: sourcesStatus,
      latest_event: items[0] || null,
    });
  });

  // 2.3 Merged History (Firebase + Supabase, deduped, filtered, paginated)
  app.get('/api/app/devices/:id/events', requireUserAuth, async (req, res) => {
    const deviceId = req.params.id;
    if (!assertDeviceAccess(req, res, deviceId)) return;

    const range = (req.query.range || 'all').toString();
    const page = Math.max(1, Number(req.query.page || 1));
    const limit = Math.min(50, Math.max(1, Number(req.query.limit || 20)));

    const { items, sourcesStatus } = await store.listMergedEvents(deviceId);
    const now = Date.now();
    const startOfToday = new Date();
    startOfToday.setHours(0, 0, 0, 0);

    const filtered = items.filter((ev) => {
      if (range === 'all') return true;
      const t = ev.timestamp ?? ev.created_at;
      if (!t) return false;
      if (range === 'today') return t >= startOfToday.getTime();
      if (range === '7d') return t >= now - 7 * 24 * 60 * 60 * 1000;
      return true;
    });

    const start = (page - 1) * limit;
    const paged = filtered.slice(start, start + limit);

    return res.json({
      items: paged,
      total: filtered.length,
      page,
      limit,
      has_more: start + limit < filtered.length,
      sources_status: sourcesStatus,
    });
  });

  // 2.4 Single Event Detail
  app.get('/api/app/events/:event_id', requireUserAuth, async (req, res) => {
    const { items } = await store.listMergedEvents(null);
    const ev = items.find((e) => e.event_id === req.params.event_id);
    if (!ev) return res.status(404).json({ error: 'event_not_found' });
    if (!assertDeviceAccess(req, res, ev.device_id)) return;
    return res.json(ev);
  });

  // 2.5 Authenticated Event Image
  app.get('/api/app/events/:event_id/image', requireUserAuth, async (req, res) => {
    const { items } = await store.listMergedEvents(null);
    const ev = items.find((e) => e.event_id === req.params.event_id);
    if (!ev) return res.status(404).json({ error: 'event_not_found' });
    if (!assertDeviceAccess(req, res, ev.device_id)) return;

    const img = await store.getEventImage(ev.event_id);
    if (!img) return res.status(404).json({ error: 'image_not_found' });
    res.setHeader('Content-Type', 'image/jpeg');
    res.setHeader('X-Image-Provider', img.provider);
    return res.send(img.buffer);
  });

  // 2.6 Update Desired Config (increments config_version; does NOT fake applied state!)
  app.put('/api/app/devices/:id/config', requireUserAuth, (req, res) => {
    const deviceId = req.params.id;
    if (!assertDeviceAccess(req, res, deviceId)) return;

    const current = desiredConfigs.get(deviceId);
    if (!current) return res.status(404).json({ error: 'device_not_found' });

    const body = req.body || {};
    const duration =
      body.buzzer_duration_sec !== undefined ? Number(body.buzzer_duration_sec) : current.buzzer_duration_sec;
    if (!Number.isInteger(duration) || duration < 1 || duration > 60) {
      return res.status(400).json({ error: 'buzzer_duration_sec_must_be_1_to_60' });
    }

    const next = {
      config_version: current.config_version + 1,
      armed: body.armed !== undefined ? Boolean(body.armed) : current.armed,
      buzzer_enabled: body.buzzer_enabled !== undefined ? Boolean(body.buzzer_enabled) : current.buzzer_enabled,
      buzzer_duration_sec: duration,
      capture_on_open: body.capture_on_open !== undefined ? Boolean(body.capture_on_open) : current.capture_on_open,
      notify_enabled: body.notify_enabled !== undefined ? Boolean(body.notify_enabled) : current.notify_enabled,
      heartbeat_interval_sec: current.heartbeat_interval_sec,
    };
    desiredConfigs.set(deviceId, next);

    return res.json({
      desired_config: next,
      pending_config_sync: true,
    });
  });

  // 2.7 Remote Commands (test_buzzer / test_capture)
  app.post('/api/app/devices/:id/commands', requireUserAuth, (req, res) => {
    const deviceId = req.params.id;
    if (!assertDeviceAccess(req, res, deviceId)) return;

    const { type, payload } = req.body || {};
    if (!['test_buzzer', 'test_capture'].includes(type)) {
      return res.status(400).json({ error: 'unsupported_command_type' });
    }

    const commandId = `cmd-${Date.now()}-${crypto.randomBytes(3).toString('hex')}`;
    const cmd = {
      command_id: commandId,
      device_id: deviceId,
      type,
      payload: payload || {},
      status: 'pending',
      error_code: null,
      message: null,
      result_event_id: null,
      expires_at: Date.now() + 60 * 1000,
      created_at: Date.now(),
      acked_at: null,
    };
    commands.set(commandId, cmd);
    return res.status(201).json(cmd);
  });

  app.get('/api/app/devices/:id/commands/:command_id', requireUserAuth, (req, res) => {
    const deviceId = req.params.id;
    if (!assertDeviceAccess(req, res, deviceId)) return;

    const cmd = commands.get(req.params.command_id);
    if (!cmd || cmd.device_id !== deviceId) {
      return res.status(404).json({ error: 'command_not_found' });
    }
    if (cmd.status === 'pending' && cmd.expires_at <= Date.now()) {
      cmd.status = 'expired';
    }
    return res.json(cmd);
  });

  // 2.8 FCM Token Registration
  app.post('/api/app/fcm/token', requireUserAuth, (req, res) => {
    const { token, device_id } = req.body || {};
    if (!token) return res.status(400).json({ error: 'missing_fcm_token' });
    const deviceId = device_id || DEFAULT_DEVICE_ID;
    if (!assertDeviceAccess(req, res, deviceId)) return;
    fcmTokens.set(token, {
      email: req.user.email,
      device_id: deviceId,
      updated_at: Date.now(),
    });
    return res.json({ ok: true, registered_tokens: fcmTokens.size });
  });

  app.delete('/api/app/fcm/token', requireUserAuth, (req, res) => {
    const { token } = req.body || {};
    if (token) fcmTokens.delete(token);
    return res.json({ ok: true });
  });

  // =========================================================================
  // 3. STAGING / EMULATOR SIMULATION HELPERS (Test Failover & ESP32 ACK)
  // =========================================================================

  app.post('/api/dev/simulate-outage', requireUserAuth, (req, res) => {
    const { firebase, supabase } = req.body || {};
    if (typeof firebase === 'boolean') store.simulatedOutage.firebase = firebase;
    if (typeof supabase === 'boolean') store.simulatedOutage.supabase = supabase;
    return res.json({ clouds: store.getCloudHealth() });
  });

  app.post('/api/dev/simulate-esp32-sync', requireUserAuth, (req, res) => {
    const deviceId = req.body?.device_id || DEFAULT_DEVICE_ID;
    if (!assertDeviceAccess(req, res, deviceId)) return;
    const desired = desiredConfigs.get(deviceId);
    const prev = heartbeats.get(deviceId) || {};
    const updated = {
      ...prev,
      device_id: deviceId,
      armed_applied: desired ? desired.armed : true,
      applied_config_version: desired ? desired.config_version : 1,
      buzzer_active: false,
      last_seen: Date.now(),
    };
    heartbeats.set(deviceId, updated);
    return res.json({ ok: true, heartbeat: updated });
  });

  return app;
}

module.exports = { createApp };
