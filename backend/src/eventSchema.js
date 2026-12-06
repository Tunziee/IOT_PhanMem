// Convert the firmware V1.1 event contract to the Backend/App representation.
// Keep the original boot_id as a string; it is not safely convertible to bigint.
function parseIsoTimestamp(value) {
  const match = /^(\d{4})-(\d{2})-(\d{2})T(\d{2}):(\d{2}):(\d{2})(?:\.(\d+))?(Z|([+-])(\d{2}):(\d{2}))$/.exec(value);
  if (!match) return NaN;
  const [, yearText, monthText, dayText, hourText, minuteText, secondText,
    fraction, zone, sign, offsetHourText, offsetMinuteText] = match;
  const year = Number(yearText);
  const month = Number(monthText);
  const day = Number(dayText);
  const hour = Number(hourText);
  const minute = Number(minuteText);
  const second = Number(secondText);
  const offsetHour = zone === 'Z' ? 0 : Number(offsetHourText);
  const offsetMinute = zone === 'Z' ? 0 : Number(offsetMinuteText);
  const leap = year % 4 === 0 && (year % 100 !== 0 || year % 400 === 0);
  const monthDays = [31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
  if (month < 1 || month > 12 || day < 1 || day > monthDays[month - 1] ||
      hour > 23 || minute > 59 || second > 59 || offsetHour > 23 || offsetMinute > 59) {
    return NaN;
  }
  const date = new Date(0);
  date.setUTCFullYear(year, month - 1, day);
  date.setUTCHours(hour, minute, second, Number((fraction || '').padEnd(3, '0').slice(0, 3)));
  const offset = (sign === '-' ? -1 : 1) * (offsetHour * 60 + offsetMinute) * 60000;
  return date.getTime() - offset;
}

function normalizeEventPayload(eventId, payload) {
  if (!payload || typeof payload !== 'object' || Array.isArray(payload)) {
    throw new TypeError('invalid_event_payload');
  }
  if (payload.event_id !== undefined && payload.event_id !== eventId) {
    throw new TypeError('event_id_mismatch');
  }
  if (typeof payload.device_id !== 'string' || !payload.device_id) {
    throw new TypeError('missing_device_id');
  }
  if (payload.event_id !== undefined && !eventId.startsWith(`${payload.device_id}-`)) {
    throw new TypeError('event_device_mismatch');
  }
  let doorOpen;
  if (payload.door_status !== undefined) {
    if (payload.door_status !== 'OPEN' && payload.door_status !== 'CLOSED') {
      throw new TypeError('invalid_door_status');
    }
    doorOpen = payload.door_status === 'OPEN';
  } else if (typeof payload.door_open === 'boolean') {
    doorOpen = payload.door_open;
  } else {
    throw new TypeError('missing_door_status');
  }
  const timeValid = payload.time_valid === true;
  let timestamp = null;
  if (timeValid) {
    if (typeof payload.timestamp === 'number' && Number.isFinite(payload.timestamp)) {
      timestamp = payload.timestamp;
    } else if (typeof payload.timestamp === 'string') {
      timestamp = parseIsoTimestamp(payload.timestamp);
    }
    if (!Number.isFinite(timestamp)) throw new TypeError('invalid_timestamp');
  }
  return {
    ...payload,
    door_open: doorOpen,
    buzzer_triggered: payload.buzzer_triggered === true || payload.buzzer === true,
    notify_intent: payload.notify_intent === true || payload.notify_requested === true,
    timestamp,
    time_valid: timeValid,
    object_path: payload.object_path || payload.image_path || null,
  };
}

module.exports = { normalizeEventPayload };
