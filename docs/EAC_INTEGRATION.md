# EasyAntiCheat (EAC) Integration

This document describes the EAC emulation integration in OpenVRC.

## Overview

OpenVRC now has infrastructure to handle VRChat's EasyAntiCheat system through the vrc-eac-emulator project. The integration consists of:

1. **eac-client crate**: A Rust wrapper around the vrc-eac-emulator subprocess
2. **EacManager** (in vrc-net): Manages the EAC emulator lifecycle and token generation
3. **Authentication flow**: Integrates EAC tokens into Photon custom authentication

## Architecture

```
OpenVRC
  ├─ eac-client crate
  │   ├─ Subprocess management (spawn/kill)
  │   ├─ HTTP client for communicating with emulator
  │   └─ Token/message exchange
  │
  └─ vrc-net crate
      ├─ EacManager (wraps eac-client)
      └─ Integration into join/auth flow
         └─ Passes EAC tokens to Photon via custom-auth param
```

## Setup

### Prerequisites

1. **Windows/Linux with Proton**: The vrc-eac-emulator runs on both platforms
2. **vrc-eac-emulator binary**: Built from https://github.com/VRC-Emulator/vrc-eac-emulator

### Building vrc-eac-emulator

```bash
git clone https://github.com/VRC-Emulator/vrc-eac-emulator.git
cd vrc-eac-emulator
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --config Release
```

This produces an executable (platform-dependent name, e.g., `eac-emulator` or `EOSSDK-Win64-Shipping.dll`).

### Configuration

The EAC emulator is configured via `EacConfig` in Rust:

```rust
use eac_client::EacConfig;
use std::net::SocketAddr;

let config = EacConfig {
    emulator_path: "path/to/eac-emulator".into(),
    listen_addr: "127.0.0.1:7778".parse().unwrap(),
    startup_timeout: std::time::Duration::from_secs(10),
};
```

## Current Status

### Implemented

✅ eac-client subprocess management  
✅ HTTP communication with emulator  
✅ EacManager for session lifecycle  
✅ Integration point in auth flow  
✅ Error handling (graceful fallback if EAC unavailable)

### To-Do

⏳ **Steam ticket integration**: Currently EAC token generation is optional because we need the Steam ticket (from SteamAPI) to generate valid EAC tokens. This requires:
  - Integration with Steam API
  - Passing steam_ticket through the OpenVRC login flow
  - Implementing `try_eac_token()` in session.rs

⏳ **EAC message handling**: Currently we pass the token during auth but don't handle ongoing EAC message exchanges. Full implementation requires:
  - Processing server-side EAC messages (event code 66)
  - Polling emulator for outgoing messages
  - Background task to maintain EAC session validity

⏳ **Testing**: Need to verify against actual VRChat servers

## Usage

### For Developers

If you want to integrate Steam ticket support:

1. **In openvrc crate**: Acquire the Steam ticket during login
2. **Pass to vrc-net**: Modify `InstanceApi` trait or create a new trait for EAC support
3. **Implement `try_eac_token()`**: Call `EacManager::start()` with both steam_ticket and api_token
4. **Handle message exchanges**: Subscribe to event 66 and call `process_server_message()`

### For Users

Currently, OpenVRC will work without EAC if:
- The emulator is not running (logs a debug message)
- The Steam ticket is not available (graceful fallback)

To enable EAC support, follow the setup steps above and ensure the emulator is running before launching OpenVRC.

## References

- https://github.com/VRC-Emulator/vrc-eac-emulator - Main emulator project
- https://github.com/dwgx/vrchat-il2cpp-re/blob/master/output/eac_auth_analysis.md - EAC protocol analysis

## Technical Notes

- **Subprocess model**: The emulator runs as a child process, allowing clean isolation and lifecycle management
- **HTTP communication**: Uses libhv on the emulator side, reqwest on the Rust side
- **Graceful degradation**: If EAC initialization fails, the client can still join (server-side enforcement)
- **Token format**: Currently using `eac_token` parameter in custom-auth query string
