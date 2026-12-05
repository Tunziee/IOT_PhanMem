#include "CameraStreamingService.h"
#include "services/LiveRequestCodec.h"
#include "config.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/pk.h>
#include <mbedtls/ecp.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

namespace snapdoor {

static void wipe(void* memory, size_t size) {
    volatile uint8_t* bytes = static_cast<volatile uint8_t*>(memory);
    while (size--) *bytes++ = 0;
}

static bool copyIdentity(char (&out)[64], const char* value) {
    if (!value) return false;
    const size_t n = strnlen(value, sizeof(out));
    if (!n || n == sizeof(out)) return false;
    memcpy(out, value, n + 1);
    return true;
}

static bool validPublicKey(const uint8_t* key) {
    if (!key || key[0] != 4) return false;
    mbedtls_ecp_group group;
    mbedtls_ecp_point point;
    mbedtls_ecp_group_init(&group);
    mbedtls_ecp_point_init(&point);
    bool ok = mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1) == 0;
    if (ok) ok = mbedtls_ecp_point_read_binary(&group, &point, key, 65) == 0;
    if (ok) ok = mbedtls_ecp_check_pubkey(&group, &point) == 0;
    mbedtls_ecp_point_free(&point);
    mbedtls_ecp_group_free(&group);
    return ok;
}

CameraStreamingService::CameraStreamingService(EventRuntime& events, TimeService& clock,
                                               const char* trustedDeviceId,
                                               const char* trustedBootId)
    : events_(events), clock_(clock) {
    copyIdentity(trusted_device_id_, trustedDeviceId);
    copyIdentity(trusted_boot_id_, trustedBootId);
    mutex_ = xSemaphoreCreateMutex();
}

CameraStreamingService::~CameraStreamingService() {
    // No member may be destroyed while an HTTPD callback still owns `this`.
    // Socket operations have SDK timeouts; the caller must retain static/task
    // lifetime until this drain finishes, never destroy from a HTTPD handler.
    while (!stopServer()) vTaskDelay(pdMS_TO_TICKS(cfg::LIVE_STREAM_POLL_MS));
    releaseCredentials();
    if (mutex_) vSemaphoreDelete(mutex_);
}

bool CameraStreamingService::lock(TickType_t wait) const {
    return mutex_ && xSemaphoreTake(mutex_, wait) == pdTRUE;
}

void CameraStreamingService::releaseCredentials() {
    if (private_key_) {
        wipe(private_key_, private_key_size_);
        free(private_key_);
    }
    if (certificate_) free(certificate_);
    private_key_ = certificate_ = nullptr;
    private_key_size_ = certificate_size_ = 0;
}

bool CameraStreamingService::configure(const LiveProvisioning& input) {
    if (!mutex_ || provisioned_ || control_ || stream_ || !input.revocation ||
        !trusted_device_id_[0] || !trusted_boot_id_[0] ||
        !input.device_id || strcmp(input.device_id, trusted_device_id_) ||
        !input.boot_id || strcmp(input.boot_id, trusted_boot_id_) ||
        !input.issuer || !input.issuer_public_key ||
        !validPublicKey(input.issuer_public_key) ||
        !input.certificate_pem || !input.private_key_pem ||
        !input.certificate_size || input.certificate_size > cfg::LIVE_MAX_CERT_BYTES ||
        !input.private_key_size || input.private_key_size > cfg::LIVE_MAX_PRIVATE_KEY_BYTES)
        return false;

    const uint16_t controlPort = input.control_https_port ? input.control_https_port :
        cfg::LIVE_CONTROL_HTTPS_PORT;
    const uint16_t streamPort = input.stream_https_port ? input.stream_https_port :
        cfg::LIVE_STREAM_HTTPS_PORT;
    const uint16_t controlHttpd = input.control_httpd_port ? input.control_httpd_port :
        cfg::LIVE_CONTROL_HTTPD_PORT;
    const uint16_t streamHttpd = input.stream_httpd_port ? input.stream_httpd_port :
        cfg::LIVE_STREAM_HTTPD_PORT;
    if (controlPort == streamPort || controlPort == controlHttpd ||
        controlPort == streamHttpd || streamPort == controlHttpd ||
        streamPort == streamHttpd || controlHttpd == streamHttpd) return false;

    uint8_t* cert = static_cast<uint8_t*>(malloc(input.certificate_size + 1));
    uint8_t* key = static_cast<uint8_t*>(malloc(input.private_key_size + 1));
    if (!cert || !key) { free(cert); free(key); return false; }
    memcpy(cert, input.certificate_pem, input.certificate_size);
    memcpy(key, input.private_key_pem, input.private_key_size);
    cert[input.certificate_size] = key[input.private_key_size] = 0;

    mbedtls_x509_crt parsedCert;
    mbedtls_pk_context parsedKey;
    mbedtls_x509_crt_init(&parsedCert);
    mbedtls_pk_init(&parsedKey);
    bool valid = mbedtls_x509_crt_parse(&parsedCert, cert, input.certificate_size + 1) == 0;
    if (valid) valid = mbedtls_pk_parse_key(&parsedKey, key, input.private_key_size + 1,
                                           nullptr, 0) == 0;
    if (valid) valid = mbedtls_pk_check_pair(&parsedCert.pk, &parsedKey) == 0;
    mbedtls_pk_free(&parsedKey);
    mbedtls_x509_crt_free(&parsedCert);
    if (!valid || !core_.configure(input.issuer, input.device_id, input.boot_id,
                                   input.issuer_public_key)) {
        wipe(key, input.private_key_size + 1);
        free(key); free(cert);
        return false;
    }
    certificate_ = cert; certificate_size_ = input.certificate_size + 1;
    private_key_ = key; private_key_size_ = input.private_key_size + 1;
    control_port_ = controlPort; stream_port_ = streamPort;
    control_httpd_port_ = controlHttpd; stream_httpd_port_ = streamHttpd;
    revocation_ = input.revocation;
    provisioned_ = true;
    return true;
}

LiveRuntimeFacts CameraStreamingService::factsLocked(const char* token, size_t tokenLength) const {
    LiveRuntimeFacts facts;
    facts.ms = millis();
    const ClockEstimate estimate = clock_.estimate(facts.ms);
    facts.trusted_time = estimate.valid && estimate.epoch_seconds > 0;
    facts.utc = facts.trusted_time ? static_cast<uint64_t>(estimate.epoch_seconds) : 0;
    facts.wifi_connected = WiFi.status() == WL_CONNECTED;
    facts.armed = armed_.load();
    bool fresh = false, revoked = false;
    const char* jti = core_.jti();
    DecodedStreamCapability decoded;
    if (token && StreamCapabilityCodec::decode(token, tokenLength, decoded)) jti = decoded.jti;
    if (revocation_ && facts.trusted_time &&
        revocation_->readCached(jti, facts.utc, fresh, revoked)) {
        facts.revocation_fresh = fresh;
        facts.revoked = revoked;
    }
    return facts;
}

bool CameraStreamingService::begin() {
#ifdef SNAPDOOR_LIVE_TEST_PROFILE
    constexpr bool liveTestProfile = true;
#else
    constexpr bool liveTestProfile = false;
#endif
    if ((!cfg::LIVE_CAMERA_ENABLED && !liveTestProfile) || stop_requested_.load() || !provisioned_ ||
        !mutex_ || control_ || stream_ || !revocation_) return false;
    if (!lock(0)) return false;
    const LiveRuntimeFacts facts = factsLocked();
    unlock();
    if (!facts.wifi_connected || !facts.trusted_time || !facts.revocation_fresh ||
        !psramFound() || ESP.getPsramSize() < cfg::LIVE_MAX_JPEG_BYTES) return false;

    httpd_ssl_config_t controlConfig = HTTPD_SSL_CONFIG_DEFAULT();
    controlConfig.cacert_pem = certificate_;
    controlConfig.cacert_len = certificate_size_;
    controlConfig.prvtkey_pem = private_key_;
    controlConfig.prvtkey_len = private_key_size_;
    controlConfig.port_secure = control_port_;
    controlConfig.httpd.ctrl_port = control_httpd_port_;
    controlConfig.httpd.max_open_sockets = cfg::LIVE_MAX_OPEN_SOCKETS_PER_LISTENER;
    controlConfig.httpd.max_uri_handlers = cfg::LIVE_MAX_URI_HANDLERS;
    controlConfig.httpd.stack_size = cfg::LIVE_HTTPD_STACK_BYTES;
    controlConfig.httpd.send_wait_timeout = cfg::LIVE_SOCKET_SEND_TIMEOUT_SEC;
    controlConfig.httpd.recv_wait_timeout = cfg::LIVE_SOCKET_RECV_TIMEOUT_SEC;
    controlConfig.httpd.lru_purge_enable = false;
    controlConfig.httpd.uri_match_fn = httpd_uri_match_wildcard;
    if (httpd_ssl_start(&control_, &controlConfig) != ESP_OK) return false;

    httpd_uri_t cap{"/v1/live/capabilities", HTTP_GET, capabilitiesHandler, this};
    httpd_uri_t startUri{"/v1/live/sessions", HTTP_POST, startHandler, this};
    httpd_uri_t statusUri{"/v1/live/sessions/*", HTTP_GET, statusHandler, this};
    httpd_uri_t stopUri{"/v1/live/sessions/*", HTTP_DELETE, stopHandler, this};
    if (httpd_register_uri_handler(control_, &cap) != ESP_OK ||
        httpd_register_uri_handler(control_, &startUri) != ESP_OK ||
        httpd_register_uri_handler(control_, &statusUri) != ESP_OK ||
        httpd_register_uri_handler(control_, &stopUri) != ESP_OK) {
        httpd_ssl_stop(control_); control_ = nullptr;
        return false;
    }

    httpd_ssl_config_t streamConfig = HTTPD_SSL_CONFIG_DEFAULT();
    streamConfig.cacert_pem = certificate_;
    streamConfig.cacert_len = certificate_size_;
    streamConfig.prvtkey_pem = private_key_;
    streamConfig.prvtkey_len = private_key_size_;
    streamConfig.port_secure = stream_port_;
    streamConfig.httpd.ctrl_port = stream_httpd_port_;
    streamConfig.httpd.max_open_sockets = cfg::LIVE_MAX_OPEN_SOCKETS_PER_LISTENER;
    streamConfig.httpd.max_uri_handlers = 1;
    streamConfig.httpd.stack_size = cfg::LIVE_HTTPD_STACK_BYTES;
    streamConfig.httpd.send_wait_timeout = cfg::LIVE_SOCKET_SEND_TIMEOUT_SEC;
    streamConfig.httpd.recv_wait_timeout = cfg::LIVE_SOCKET_RECV_TIMEOUT_SEC;
    streamConfig.httpd.lru_purge_enable = false;
    streamConfig.httpd.uri_match_fn = httpd_uri_match_wildcard;
    if (httpd_ssl_start(&stream_, &streamConfig) != ESP_OK) {
        httpd_ssl_stop(control_); control_ = nullptr;
        return false;
    }
    httpd_uri_t streamUri{"/v1/live/sessions/*", HTTP_GET, streamHandler, this};
    if (httpd_register_uri_handler(stream_, &streamUri) != ESP_OK) {
        httpd_ssl_stop(stream_); stream_ = nullptr;
        httpd_ssl_stop(control_); control_ = nullptr;
        return false;
    }
    return true;
}

bool CameraStreamingService::stopServer() {
    stop_requested_.store(true);
    if (!mutex_) return true;
    if (!lock(0)) return false;
    // The sender may have exited after failing to reacquire this mutex.
    // Shutdown cannot rely on the control-loop poll() to finish that cleanup.
    if (sender_exited_.exchange(false)) core_.closeViewer();
    const bool viewer = core_.viewerOpen();
    const bool requests = active_requests_.load() != 0;
    if (viewer) core_.abort(StreamReason::Stopped);
    unlock();
    if (viewer || requests) return false; // never block stop on an active handler
    if (stream_) { httpd_ssl_stop(stream_); stream_ = nullptr; }
    if (control_) { httpd_ssl_stop(control_); control_ = nullptr; }
    return true;
}

void CameraStreamingService::poll(bool armed) {
    armed_.store(armed);
    if (!lock(0)) return; // control loop never waits on an HTTP/PSRAM operation
    if (sender_exited_.exchange(false)) core_.closeViewer();
    const LiveRuntimeFacts facts = factsLocked();
    core_.tick(facts);
    if (events_.priorityCaptureActive()) core_.pauseForPriority();
    else core_.resumeAfterPriority(facts);
    unlock();
}

bool CameraStreamingService::allowed(uint32_t generation) const {
    if (!lock(0)) return false;
    const bool allowed = core_.frameAllowed(generation);
    unlock();
    return allowed;
}

void CameraStreamingService::accept(CameraFrame& frame, uint32_t generation) {
    if (!lock(0)) { frame.reset(); return; }
    core_.offer(frame, generation);
    unlock();
}

void CameraStreamingService::captureFailed(uint32_t generation) {
    if (!lock(0)) return;
    if (core_.snapshot().generation == generation)
        core_.abort(StreamReason::CameraFailed);
    unlock();
}

bool CameraStreamingService::authorizedHeader(httpd_req_t* req, char* out,
                                              size_t capacity, size_t& length) const {
    length = 0;
    const size_t n = httpd_req_get_hdr_value_len(req, "Authorization");
    return n && n < capacity &&
        httpd_req_get_hdr_value_str(req, "Authorization", out, capacity) == ESP_OK &&
        LiveRequestCodec::bearer(out, n, capacity, length);
}

bool CameraStreamingService::pathSession(const char* uri, bool stream,
                                         char (&sessionId)[48]) {
    return LiveRequestCodec::pathSession(uri, stream, sessionId);
}

esp_err_t CameraStreamingService::json(httpd_req_t* req, const char* status,
                                       const char* body) {
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
}

esp_err_t CameraStreamingService::response(httpd_req_t* req, LiveResult result) {
    switch (result) {
        case LiveResult::BadRequest: return json(req, "400 Bad Request", "{\"error\":\"BAD_REQUEST\"}");
        case LiveResult::Unauthorized: return json(req, "401 Unauthorized", "{\"error\":\"UNAUTHORIZED\"}");
        case LiveResult::Forbidden: return json(req, "403 Forbidden", "{\"error\":\"FORBIDDEN\"}");
        case LiveResult::NotFound: return json(req, "404 Not Found", "{\"error\":\"NOT_FOUND\"}");
        case LiveResult::Expired: return json(req, "410 Gone", "{\"error\":\"EXPIRED_OR_REPLAY\"}");
        case LiveResult::Busy: return json(req, "409 Conflict", "{\"error\":\"CAMERA_BUSY\"}");
        case LiveResult::Stopping: return json(req, "202 Accepted", "{\"state\":\"STOPPING\"}");
        default: return json(req, "503 Service Unavailable", "{\"error\":\"LIVE_UNAVAILABLE\"}");
    }
}

const char* CameraStreamingService::stateName(StreamState s) {
    switch (s) {
        case StreamState::Disabled: return "DISABLED";
        case StreamState::Idle: return "IDLE";
        case StreamState::Authenticating: return "AUTHENTICATING";
        case StreamState::Starting: return "STARTING";
        case StreamState::Streaming: return "STREAMING";
        case StreamState::PausedForEvent: return "PAUSED_FOR_EVENT";
        case StreamState::Stopping: return "STOPPING";
        case StreamState::Error: return "ERROR";
    }
    return "ERROR";
}

const char* CameraStreamingService::reasonName(StreamReason r) {
    switch (r) {
        case StreamReason::None: return "NONE";
        case StreamReason::GateClosed: return "GATE_CLOSED";
        case StreamReason::InvalidRequest: return "INVALID_REQUEST";
        case StreamReason::AuthFailed: return "AUTH_FAILED";
        case StreamReason::Forbidden: return "FORBIDDEN";
        case StreamReason::Busy: return "BUSY";
        case StreamReason::Expired: return "EXPIRED";
        case StreamReason::TimeInvalid: return "TIME_INVALID";
        case StreamReason::Disconnected: return "CLIENT_DISCONNECTED";
        case StreamReason::WifiLost: return "WIFI_LOST";
        case StreamReason::Revoked: return "REVOKED";
        case StreamReason::Disarmed: return "DISARMED";
        case StreamReason::CameraFailed: return "CAMERA_FAILED";
        case StreamReason::MemoryFailed: return "MEMORY_FAILED";
        case StreamReason::Rebooted: return "REBOOTED";
        case StreamReason::Stopped: return "STOPPED";
        case StreamReason::Replay: return "REPLAY";
        case StreamReason::LedgerFull: return "LEDGER_FULL";
        case StreamReason::SendTimeout: return "SEND_TIMEOUT";
        case StreamReason::SocketError: return "SOCKET_ERROR";
    }
    return "UNKNOWN";
}

esp_err_t CameraStreamingService::dispatch(
        httpd_req_t* req, esp_err_t (CameraStreamingService::*handler)(httpd_req_t*)) {
    auto* self = static_cast<CameraStreamingService*>(req->user_ctx);
    self->active_requests_.fetch_add(1);
    const esp_err_t result = self->stop_requested_.load() ?
        response(req, LiveResult::Unavailable) : (self->*handler)(req);
    self->active_requests_.fetch_sub(1);
    return result;
}
esp_err_t CameraStreamingService::capabilitiesHandler(httpd_req_t* req) {
    return dispatch(req, &CameraStreamingService::capabilities);
}
esp_err_t CameraStreamingService::startHandler(httpd_req_t* req) {
    return dispatch(req, &CameraStreamingService::start);
}
esp_err_t CameraStreamingService::statusHandler(httpd_req_t* req) {
    return dispatch(req, &CameraStreamingService::status);
}
esp_err_t CameraStreamingService::stopHandler(httpd_req_t* req) {
    return dispatch(req, &CameraStreamingService::stop);
}
esp_err_t CameraStreamingService::streamHandler(httpd_req_t* req) {
    return dispatch(req, &CameraStreamingService::stream);
}

esp_err_t CameraStreamingService::capabilities(httpd_req_t* req) {
    if (strchr(req->uri, '?')) return response(req, LiveResult::BadRequest);
    char token[cfg::LIVE_MAX_CAPABILITY_BYTES + 8]{}; size_t tokenLength = 0;
    if (!authorizedHeader(req, token, sizeof(token), tokenLength))
        return response(req, LiveResult::Unauthorized);
    if (!lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) return response(req, LiveResult::Unavailable);
    core_.tick(factsLocked());
    const LiveResult result = core_.capabilities(token, tokenLength, factsLocked(token, tokenLength));
    unlock();
    if (result != LiveResult::Ok) return response(req, result);
    return json(req, "200 OK",
                "{\"supported\":true,\"enabled\":true,\"profile_limit\":\"vga-jpeg\",\"max_viewers\":1,\"reason\":\"NONE\"}");
}

esp_err_t CameraStreamingService::start(httpd_req_t* req) {
    if (strchr(req->uri, '?') || req->content_len == 0 ||
        req->content_len > cfg::LIVE_MAX_CONTROL_BODY_BYTES)
        return response(req, LiveResult::BadRequest);
    char token[cfg::LIVE_MAX_CAPABILITY_BYTES + 8]{}; size_t tokenLength = 0;
    if (!authorizedHeader(req, token, sizeof(token), tokenLength))
        return response(req, LiveResult::Unauthorized);
    char body[cfg::LIVE_MAX_CONTROL_BODY_BYTES + 1]{};
    size_t received = 0;
    while (received < req->content_len) {
        const int n = httpd_req_recv(req, body + received, req->content_len - received);
        if (n <= 0) return response(req, LiveResult::BadRequest);
        received += static_cast<size_t>(n);
    }
    char sessionId[48]{}, profile[16]{};
    if (!LiveRequestCodec::startBody(body, received, sessionId, profile))
        return response(req, LiveResult::BadRequest);
    if (!lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) return response(req, LiveResult::Unavailable);
    core_.tick(factsLocked());
    const LiveRuntimeFacts facts = factsLocked(token, tokenLength);
    const LiveResult result = core_.start(token, tokenLength, sessionId, profile, facts);
    const LiveStatus snapshot = core_.snapshot();
    unlock();
    if (result != LiveResult::Created && result != LiveResult::Duplicate)
        return response(req, result);
    const uint64_t untilExpiry = snapshot.expires_utc > facts.utc ?
        snapshot.expires_utc - facts.utc : 0;
    const uint32_t remaining = untilExpiry >= cfg::LIVE_MAX_SESSION_MS / 1000 ?
        cfg::LIVE_MAX_SESSION_MS : static_cast<uint32_t>(untilExpiry * 1000);
    char reply[256];
    const int replySize = snprintf(reply, sizeof(reply),
             "{\"session_id\":\"%s\",\"state\":\"%s\",\"expires_at\":%llu,\"remaining_ms\":%lu,\"stream_port\":%u,\"stream_path\":\"/v1/live/sessions/%s/mjpeg\"}",
             sessionId, stateName(snapshot.state),
             static_cast<unsigned long long>(snapshot.expires_utc),
             static_cast<unsigned long>(remaining), static_cast<unsigned>(stream_port_), sessionId);
    if (replySize < 0 || static_cast<size_t>(replySize) >= sizeof(reply))
        return response(req, LiveResult::Unavailable);
    return json(req, result == LiveResult::Created ? "201 Created" : "200 OK", reply);
}

esp_err_t CameraStreamingService::status(httpd_req_t* req) {
    char sessionId[48]{};
    if (!pathSession(req->uri, false, sessionId)) return response(req, LiveResult::NotFound);
    char token[cfg::LIVE_MAX_CAPABILITY_BYTES + 8]{}; size_t tokenLength = 0;
    if (!authorizedHeader(req, token, sizeof(token), tokenLength))
        return response(req, LiveResult::Unauthorized);
    if (!lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) return response(req, LiveResult::Unavailable);
    LiveStatus snapshot;
    core_.tick(factsLocked());
    const LiveResult result = core_.status(token, tokenLength, sessionId,
                                           factsLocked(token, tokenLength), snapshot);
    unlock();
    if (result != LiveResult::Ok) return response(req, result);
    char reply[192];
    snprintf(reply, sizeof(reply),
             "{\"state\":\"%s\",\"reason\":\"%s\",\"expires_at\":%llu,\"frames_sent\":%lu,\"frames_dropped\":%lu}",
             stateName(snapshot.state), reasonName(snapshot.reason),
             static_cast<unsigned long long>(snapshot.expires_utc),
             static_cast<unsigned long>(snapshot.frames_sent),
             static_cast<unsigned long>(snapshot.frames_dropped));
    return json(req, "200 OK", reply);
}

esp_err_t CameraStreamingService::stop(httpd_req_t* req) {
    char sessionId[48]{};
    if (!pathSession(req->uri, false, sessionId)) return response(req, LiveResult::NotFound);
    char token[cfg::LIVE_MAX_CAPABILITY_BYTES + 8]{}; size_t tokenLength = 0;
    if (!authorizedHeader(req, token, sizeof(token), tokenLength))
        return response(req, LiveResult::Unauthorized);
    if (!lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) return response(req, LiveResult::Unavailable);
    core_.tick(factsLocked());
    const LiveResult result = core_.stop(token, tokenLength, sessionId,
                                         factsLocked(token, tokenLength));
    unlock();
    if (result == LiveResult::Stopping) return response(req, result);
    if (result != LiveResult::Ok && result != LiveResult::Duplicate) return response(req, result);
    httpd_resp_set_status(req, "204 No Content");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, "", 0);
}

LiveSendResult CameraStreamingService::sendBounded(httpd_req_t* req, const char* data,
                                                    size_t size, uint32_t startedMs,
                                                    uint32_t generation) {
    return LiveSendPolicy::send(data, size, startedMs, [] { return millis(); }, [&] {
        if (!lock(0)) return false;
        const LiveStatus state = core_.snapshot();
        unlock();
        return state.generation == generation &&
            (state.state == StreamState::Streaming ||
             state.state == StreamState::PausedForEvent);
    }, [&](const char* bytes, size_t count) {
        return httpd_resp_send_chunk(req, bytes, count) == ESP_OK;
    });
}

esp_err_t CameraStreamingService::stream(httpd_req_t* req) {
    char sessionId[48]{};
    if (!pathSession(req->uri, true, sessionId)) return response(req, LiveResult::NotFound);
    char token[cfg::LIVE_MAX_CAPABILITY_BYTES + 8]{}; size_t tokenLength = 0;
    if (!authorizedHeader(req, token, sizeof(token), tokenLength))
        return response(req, LiveResult::Unauthorized);
    if (!lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) return response(req, LiveResult::Unavailable);
    core_.tick(factsLocked());
    const LiveRuntimeFacts initial = factsLocked(token, tokenLength);
    uint32_t generation = 0;
    const LiveResult opened = core_.openViewer(token, tokenLength, sessionId, initial, generation);
    unlock();
    if (opened != LiveResult::Ok) return response(req, opened);

    httpd_resp_set_type(req, "multipart/x-mixed-replace; boundary=frame");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    uint32_t lastRequestMs = millis() - cfg::LIVE_FRAME_INTERVAL_MS;
    uint32_t sequence = 0;
    bool socketOk = true;
    for (;;) {
        if (!lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) { socketOk = false; break; }
        const LiveRuntimeFacts facts = factsLocked();
        core_.tick(facts);
        if (events_.priorityCaptureActive()) core_.pauseForPriority();
        else core_.resumeAfterPriority(facts);
        const LiveStatus state = core_.snapshot();
        const uint32_t now = facts.ms;
        const bool requestFrame = state.state == StreamState::Streaming &&
            state.generation == generation && core_.frameAllowed(generation) &&
            uint32_t(now - lastRequestMs) >= cfg::LIVE_FRAME_INTERVAL_MS;
        LiveFrameView view;
        const bool hasFrame = core_.take(generation, view);
        unlock();
        if (state.generation != generation ||
            (state.state != StreamState::Streaming &&
             state.state != StreamState::PausedForEvent)) break;
        if (requestFrame && events_.requestLiveCapture(generation)) lastRequestMs = now;
        if (hasFrame) {
            const uint32_t frameStart = millis();
            char part[128];
            const int partSize = snprintf(part, sizeof(part),
                "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %lu\r\nX-Frame-Sequence: %lu\r\n\r\n",
                static_cast<unsigned long>(view.size),
                static_cast<unsigned long>(++sequence));
            LiveSendResult sendResult = partSize > 0 &&
                static_cast<size_t>(partSize) < sizeof(part) ? LiveSendResult::Ok :
                LiveSendResult::SocketError;
            if (sendResult == LiveSendResult::Ok)
                sendResult = sendBounded(req, part, static_cast<size_t>(partSize), frameStart, generation);
            if (sendResult == LiveSendResult::Ok)
                sendResult = sendBounded(req, reinterpret_cast<const char*>(view.data),
                                         view.size, frameStart, generation);
            if (sendResult == LiveSendResult::Ok)
                sendResult = sendBounded(req, "\r\n", 2, frameStart, generation);
            const bool sent = sendResult == LiveSendResult::Ok;
            if (!lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) { socketOk = false; break; }
            core_.releaseFrame(sent);
            if (!sent) core_.abort(sendResult == LiveSendResult::Deadline ?
                StreamReason::SendTimeout : StreamReason::SocketError);
            unlock();
            if (!sent) { socketOk = false; break; }
        } else vTaskDelay(pdMS_TO_TICKS(cfg::LIVE_STREAM_POLL_MS));
    }
    if (lock(pdMS_TO_TICKS(cfg::LIVE_MUTEX_WAIT_MS))) {
        core_.closeViewer();
        unlock();
    } else {
        sender_exited_.store(true); // poll() retries cleanup after this handler exits
        socketOk = false;
    }
    if (socketOk) httpd_resp_send_chunk(req, nullptr, 0);
    return socketOk ? ESP_OK : ESP_FAIL;
}

} // namespace snapdoor
