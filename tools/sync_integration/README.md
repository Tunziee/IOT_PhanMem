# SyncManager ↔ Mock Cloud (Native only)

`test_sync_mock.py` compiles the production SyncManager, PendingCodec/PendingStore, Firebase/Supabase adapters and HttpsTransport with a test-only loopback socket wire and in-memory filesystem. It verifies request/ACK handling through the two independent Mock Cloud servers. Localhost plaintext and mock token exist only in this Native test executable; ESP32 firmware uses TLS and has no Cloud provisioning configured.

From project root on Windows:

```powershell
$env:SNAPDOOR_CXX = 'C:\path\to\mingw64\bin\g++.exe'
python -I tools/sync_integration/test_sync_mock.py
```

If `g++` is on PATH, `SNAPDOOR_CXX` can be omitted. The test compiles in a temporary directory and removes the binary afterward. These are MOCK results, not evidence of Cloud persistence or microSD power-loss durability.
