#include "StreamAuth.h"
#include "config.h"
#include <stdio.h>
#include <string.h>
#if defined(_WIN32) && !defined(ARDUINO)
#include <windows.h>
#include <bcrypt.h>
#else
#include <mbedtls/ecdsa.h>
#include <mbedtls/sha256.h>
#endif

namespace snapdoor {

static bool clean(const char* value) {
    if (!value) return false;
    const size_t n = strnlen(value, 64);
    if (!n || n >= 64) return false;
    for (size_t i = 0; i < n; ++i) {
        const char c = value[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.' || c == ':'))
            return false;
    }
    return true;
}

bool StreamAuth::canonical(const StreamCapability& c, char* out, size_t cap, size_t& len) {
    len = 0;
    if (!out || !cap || !clean(c.issuer) || !clean(c.audience) ||
        !clean(c.device_id) || !clean(c.boot_id) || !clean(c.scope) ||
        !clean(c.session_id) || !clean(c.jti) || c.exp <= c.nbf) return false;
    const int n = snprintf(out, cap,
        "SNAPDOOR-LIVE-V1\niss=%s\naud=%s\ndevice=%s\nboot=%s\nscope=%s\nsession=%s\njti=%s\nnbf=%llu\nexp=%llu\nview=%u\n",
        c.issuer, c.audience, c.device_id, c.boot_id, c.scope,
        c.session_id, c.jti, static_cast<unsigned long long>(c.nbf),
        static_cast<unsigned long long>(c.exp), c.camera_view ? 1U : 0U);
    if (n <= 0 || static_cast<size_t>(n) >= cap) return false;
    len = static_cast<size_t>(n);
    return true;
}

bool StreamAuth::verifyP256(const uint8_t key[65], const uint8_t* msg, size_t len,
                            const uint8_t sig[64]) {
    if (!key || key[0] != 4 || !sig || !msg) return false;
#if defined(_WIN32) && !defined(ARDUINO)
    BCRYPT_ALG_HANDLE sha = nullptr, ec = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    BCRYPT_KEY_HANDLE publicKey = nullptr;
    uint8_t digest[32]{};
    struct PublicBlob { BCRYPT_ECCKEY_BLOB header; uint8_t xy[64]; } blob{};
    blob.header.dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC;
    blob.header.cbKey = 32;
    memcpy(blob.xy, key + 1, 64);
    bool ok = BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0;
    if (ok) ok = BCryptCreateHash(sha, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    if (ok) ok = BCryptHashData(hash, const_cast<PUCHAR>(msg), static_cast<ULONG>(len), 0) >= 0;
    if (ok) ok = BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0;
    if (ok) ok = BCryptOpenAlgorithmProvider(&ec, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) >= 0;
    if (ok) ok = BCryptImportKeyPair(ec, nullptr, BCRYPT_ECCPUBLIC_BLOB, &publicKey,
                                    reinterpret_cast<PUCHAR>(&blob), sizeof(blob), 0) >= 0;
    if (ok) ok = BCryptVerifySignature(publicKey, nullptr, digest, sizeof(digest),
                                      const_cast<PUCHAR>(sig), 64, 0) >= 0;
    if (publicKey) BCryptDestroyKey(publicKey);
    if (hash) BCryptDestroyHash(hash);
    if (ec) BCryptCloseAlgorithmProvider(ec, 0);
    if (sha) BCryptCloseAlgorithmProvider(sha, 0);
    return ok;
#else
    uint8_t digest[32];
    if (mbedtls_sha256_ret(msg, len, digest, 0) != 0) return false;
    mbedtls_ecp_group group;
    mbedtls_ecp_point point;
    mbedtls_mpi r, s;
    mbedtls_ecp_group_init(&group);
    mbedtls_ecp_point_init(&point);
    mbedtls_mpi_init(&r); mbedtls_mpi_init(&s);
    bool ok = mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1) == 0;
    if (ok) ok = mbedtls_ecp_point_read_binary(&group, &point, key, 65) == 0;
    if (ok) ok = mbedtls_mpi_read_binary(&r, sig, 32) == 0 &&
                 mbedtls_mpi_read_binary(&s, sig + 32, 32) == 0;
    if (ok) ok = mbedtls_ecdsa_verify(&group, digest, sizeof(digest), &point, &r, &s) == 0;
    mbedtls_mpi_free(&s); mbedtls_mpi_free(&r);
    mbedtls_ecp_point_free(&point); mbedtls_ecp_group_free(&group);
    return ok;
#endif
}

StreamAuthResult StreamAuth::verify(const StreamCapability& c, const StreamAuthContext& ctx,
                                    const uint8_t key[65]) {
    char message[512]; size_t length = 0;
    if (!canonical(c, message, sizeof(message), length) || !c.signature ||
        c.signature_size != 64 || !key) return StreamAuthResult::InvalidClaim;
    if (!verifyP256(key, reinterpret_cast<const uint8_t*>(message), length, c.signature))
        return StreamAuthResult::BadSignature;
    if (!ctx.trusted_time) return StreamAuthResult::TimeInvalid;
    if (!ctx.revocation_fresh) return StreamAuthResult::RevocationStale;
    if (ctx.revoked) return StreamAuthResult::Revoked;
    if (!ctx.issuer || strcmp(c.issuer, ctx.issuer) ||
        strcmp(c.audience, cfg::LIVE_CAPABILITY_AUDIENCE))
        return StreamAuthResult::InvalidClaim;
    if (!ctx.device_id || strcmp(c.device_id, ctx.device_id)) return StreamAuthResult::WrongDevice;
    if (!ctx.boot_id || strcmp(c.boot_id, ctx.boot_id)) return StreamAuthResult::WrongBoot;
    if (strcmp(c.scope, cfg::LIVE_CAPABILITY_SCOPE)) return StreamAuthResult::WrongScope;
    if (!c.camera_view) return StreamAuthResult::PermissionDenied;
    if (ctx.now_utc < c.nbf) return StreamAuthResult::NotYetValid;
    if (ctx.now_utc >= c.exp) return StreamAuthResult::Expired;
    if (ctx.jti_used_for_other_session) return StreamAuthResult::Replay;
    return StreamAuthResult::Allowed;
}

} // namespace snapdoor
