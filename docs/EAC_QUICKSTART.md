# EAC Quick Start Guide

This guide walks you through enabling EasyAntiCheat (EAC) emulation in OpenVRC and joining worlds with full EAC support.

## Quick Start (Testing with Mock Emulator)

The easiest way to test EAC integration is to use the included mock emulator:

### 1. Start the Mock Emulator

```bash
python3 tools/mock-eac-emulator.py
```

This starts an HTTP server on `127.0.0.1:7778` that simulates the EAC emulator.

### 2. Build OpenVRC

```bash
cargo build --release
```

### 3. Join a World with EAC

In another terminal:

```bash
./target/release/openvrc join home
# Or any other world location:
# ./target/release/openvrc join wrld_12345:usr_abcde:~public
```

The EAC emulator will automatically be detected and used for token generation.

## Advanced: Using the Real EAC Emulator

For production use or online play, you need the real vrc-eac-emulator:

### 1. Build vrc-eac-emulator

The vrc-eac-emulator is a C++23 project. Due to build complexity on Windows, we recommend using the pre-built binaries or building in a compatible environment (Linux with Proton recommended).

For now, the mock emulator above works well for local testing.

### 2. Configure the Emulator Path

Set the environment variable before running OpenVRC:

```bash
# Windows
set OPENVRC_EAC_EMULATOR_PATH=C:\path\to\eac-emulator.exe

# Linux/Mac
export OPENVRC_EAC_EMULATOR_PATH=/path/to/eac-emulator
```

Alternatively, add to `config.local.toml`:

```toml
[eac]
emulator_path = "/path/to/eac-emulator"
enabled = true
```

### 3. Join a World

```bash
./target/release/openvrc join home
```

The real emulator will be spawned and used for all EAC interactions.

## How It Works

1. **Connection Handshake**: When joining a world, OpenVRC connects to the EAC emulator
2. **Token Generation**: The emulator generates a session token using Steam ticket + VRChat API token
3. **Custom Auth**: The token is included in Photon's custom authentication parameters
4. **Message Exchange**: During the session, opaque EAC messages are relayed between server and emulator
5. **Graceful Fallback**: If the emulator is unavailable, OpenVRC continues without EAC (server-side enforcement)

## Environment Variables

- `OPENVRC_EAC_EMULATOR_PATH`: Path to the emulator binary (default: `eac-emulator`)
- `OPENVRC_EAC_LISTEN_ADDR`: Emulator listen address (default: `127.0.0.1:7778`)

## Troubleshooting

### "EAC initialization failed"

The emulator binary wasn't found or failed to start. Check:
- The binary path is correct
- The binary has executable permissions
- The binary dependencies are installed (libhv, etc.)

**Fallback**: Use the mock emulator for testing.

### "EAC token generation skipped"

This is normal if you haven't provided a Steam ticket. Currently, OpenVRC generates a deterministic fake ticket for testing. In production, this would come from the Steam API.

### "Cannot join world despite EAC working"

The server might be enforcing EAC more strictly, or there might be other authentication issues. Check:
- You're logged in to VRChat
- The world location is correct
- The EAC session is valid (check logs)

## Related Documentation

- [EAC_INTEGRATION.md](EAC_INTEGRATION.md) - Architecture and design
- [docs/protocol/client-behavior.md](protocol/client-behavior.md) - Photon protocol details

## References

- https://github.com/VRC-Emulator/vrc-eac-emulator - Real EAC emulator project
- https://github.com/dwgx/vrchat-il2cpp-re - VRChat protocol research
