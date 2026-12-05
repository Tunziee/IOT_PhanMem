#pragma once
#include "CameraStreamingService.h"

#ifdef SNAPDOOR_LIVE_TEST_PROFILE
// Optional test-only provider, linked from a local untracked source after the
// HW/Security/Cloud contract is approved. It must supply trusted PEM/key,
// issuer key, identities and a static authenticated revocation cache.
// No definition is linked in the repository: absent provider means fail closed.
extern "C" bool snapdoor_live_test_provision(const char* deviceId,
                                               const char* bootId,
                                               snapdoor::LiveProvisioning* output)
    __attribute__((weak));
#endif
