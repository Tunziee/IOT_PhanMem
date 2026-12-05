# Prompt 08 Remote Control Mock Integration

Run from the project root:

```powershell
python -I tools/remote_control_integration/test_remote_mock.py
```

The test compiles the production RemoteControlClient, CommandManager,
ConfigManager and HttpsTransport with the host loopback wire from
`tools/cloud_adapter_integration`. It starts Mock Cloud on localhost and
checks config, heartbeat, commands, duplicate/lost ACK, authentication and
unsupported type. The host client uses an in-memory ledger and a simulated
control-loop outcome; it does not operate ESP32 GPIO, camera, NVS or TLS.
The Python runner adds the compiler's `bin` directory to PATH for the child
executable only. Production firmware never uses this plaintext wire or mock
token.
