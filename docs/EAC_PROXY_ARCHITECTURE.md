# EAC Proxy Architecture

## Overview

OpenVRC needs valid EAC attestation to pass VRChat's Photon BeforeJoin plugin validation.
Without it, joins fail with retCode 32752.

## Approaches Investigated

### 1. In-Process EOS Shim (Failed)

**Concept**: Replace EOSSDK-Win64-Shipping.dll with our own that logs and forwards calls.

**Result**: Works when launching VRChat.exe directly, but EAC's launch.exe verifies
DLL integrity and loads the original SDK bypassing our shim.

**Crates**: `crates/eac-shim/` - functional but unused due to EAC launcher bypass.

### 2. Standalone Lightweight Donor (Failed)

**Concept**: Build our own process that loads the EOS SDK and creates a platform
for EAC attestation, then relay to OpenVRC.

**Result**: `EOS_Initialize` succeeds with VRChat's credentials from
`EasyAntiCheat/Settings.json`:
- productid: `a4a57ff548934dbeba0cc7c62cdf9f34`
- sandboxid: `198988a88fe34e3e91ed15f7c91a15b1`
- deploymentid: `76151011566a4757ae955b380b05c378`

However, `EOS_Platform_Create` returns null because it also requires
ClientId/ClientSecret credentials that are:
- Separate from the EAC settings
- Not in Settings.json
- Likely obfuscated in VRChat's binary or fetched from their API at runtime

**Crates**: `crates/eac-donor/` - partial implementation, blocked on credentials.

### 3. vrc-eac-emulator Relay (Viable)

**Concept**: Hook into real VRChat process (which has the credentials and creates
the EOS platform) and relay EAC messages to OpenVRC.

**Why it works**: VRChat itself handles all EOS initialization with its own
credentials. The emulator just intercepts the OnMessageToServer callback and
relays the attestation blobs.

**Reference**: https://github.com/TrippleAWap/vrc-eac-emulator-docs

**Requirements**:
1. Run real VRChat somewhere (bare metal Windows, VMware without Hyper-V)
2. Install vrc-eac-emulator hooks into that VRChat
3. Connect OpenVRC to emulator's WebSocket (port 7777)
4. Relay EAC messages bidirectionally

## Binary Protocol (vrc-eac-emulator)

WebSocket on port 7777. Binary packets: `[1-byte ID][payload...]`

| ID | Name | Direction | Description |
|---|---|---|---|
| 0 | Handshake | C→S | Initial handshake |
| 2 | CreatePlatform | C→S | Request EOS platform creation |
| 3 | InitializeEos | C→S | Request EOS SDK init |
| 4 | BeginSession | C→S | Start EAC session for user |
| 5 | NotifyMessageToServer | S→C | EAC blob to send to VRChat servers |
| 6 | ReceiveMessage | C→S | EAC blob received from VRChat servers |
| 7 | EndSession | C→S | End EAC session |

**String encoding**: `[1-byte valid][4-byte LE len][data...]`

**Crates**: `crates/vrc-net/src/eac_proxy.rs` - client implementation ready.

## Current Status

- **eac-shim**: Works standalone, blocked by EAC launcher integrity check
- **eac-donor**: Blocked on missing ClientId/ClientSecret credentials
- **eac_proxy.rs**: Client protocol implemented, needs working backend

## Next Steps

1. Set up vrc-eac-emulator on a donor machine (VMware/bare metal)
2. Test connection from OpenVRC to emulator
3. Integrate EAC blob relay into Photon join flow

## WSL Limitation

WSL2 cannot run VRChat due to EAC's anti-VM detection (Hyper-V hypervisor present).
See `docs/EAC_DONOR_WSL.md` for details.
