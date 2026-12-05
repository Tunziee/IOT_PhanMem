# Cloud Adapter ↔ Mock Cloud (Native only)

This test compiles the production `CloudAdapter`, Firebase/Supabase services and `HttpsTransport` with a loopback socket wire, then sends real HTTP request/response bytes to `tools/mock_cloud/server.py` on ephemeral `127.0.0.1` ports. The wire is plaintext **only in this host test binary**; ESP32 firmware uses `TlsWire` and port 443.

Run from the project root on Windows with ArduinoJson already installed by PlatformIO:

```powershell
$env:SNAPDOOR_CXX = 'C:\path\to\mingw64\bin\g++.exe'
python -I tools/cloud_adapter_integration/test_adapter_mock.py
```

If `g++` is already on PATH, `SNAPDOOR_CXX` may be omitted. The test builds in a temporary directory, prepends the compiler DLL directory to PATH for the child executable, and removes the binary when finished. It needs no Cloud credentials. Results are MOCK evidence, not TLS or Cloud acceptance evidence.
