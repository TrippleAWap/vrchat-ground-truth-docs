# EAC relay-host on bare Linux/Proton — findings (2026-12-04)

Goal: run the `vrc-eac-emulator` relay **host** (genuine EAC session) directly on
Linux under Proton — **no VM** — so OpenVRC (the relay *client*) can tunnel a real
EAC/EOS AntiCheat attestation and pass VRChat's Photon `JoinGame` (op 226), which
otherwise fails with `PLUGIN_REPORTED_ERROR` (retCode **32752**) on an unofficial
client.

## TL;DR

On this machine the gutted-VRChat relay host **does not stay alive**. The host
process becomes a **zombie ~2 s after** the relay server starts, every time, so
the WebSocket/HTTP ports **never bind** and no client can connect. This blocks the
two-process relay regardless of OpenVRC's (working) client side.

The machine itself is fine for EAC: the **official** VRChat client runs and joins
worlds here normally (real `output_log_*.txt` sessions present in the prefix). So
this is **not** environment rejection — it is EAC's **tamper response to the
injected/gutted host** firing on *this* build, via a path the guard's
(older-build) signatures do not neutralize.

## Setup under test

- `vrc-eac-emulator` host pieces: `version.dll` proxy + `eac_mprotect_guard.py`
  (`guard.py`) + `eacd.py` session manager.
- Proton Experimental, VRChat compat prefix (appid 438100), headless `Xvfb`.
- Build under test: VRChat buildid ~26715337, **Unity 6000.0.67f1**, EAC Wine
  module bootstrapper **v1.9.4** (`linux64`, loaded from
  `modules-cdn.eac-prod.on.epicgames.com`).

## What happens (observed, reproducible)

1. `guard.py` runs `proton run launch.exe`; EAC bootstraps and reports
   *"Easy Anti-Cheat successfully loaded in-game … waiting for game window to
   become visible … Terminating with: 0."*
2. `version.dll` loads, `LoadLibrary`s the genuine `EOSSDK-Win64-Shipping.dll`,
   MinHooks `UnityPlayer.dll!UnityMain` → `Dummy_WinMain`, and logs:
   `Starting server on <port>` / `Waiting for a connection...`.
3. `guard.py` finds the single `VRChat.exe` pid, locates EAC anchors **by
   signature**, patches, and prints **"patches installed and verified"**:
   - mprotect wrapper: `EAC+0x7a948`
   - report helper: `EAC+0x35446`
   - violation entry: `EAC+0x355e0` (VM-bridged)
   - code cave: `EAC+0x162739`
4. **~2 s after the server logs "Waiting for a connection", `VRChat.exe` exits
   (state `Z`, never reaped) and the port never opens.** `eacd.py` then fails the
   session: *"did not open ws <port> within 150 s."*

## Ruled out (diagnostics)

- **Prefix contention** — a clean per-session cloned prefix (`eacd.py`, golden
  template copy) behaves identically. Not it.
- **`-batchmode` / no game window** — removing `-batchmode` (author's USAGE_GUIDE
  passes no game args) changes nothing; dies the same ~2 s.
- **Network namespace** — the host shares the host net namespace; scanning every
  process's per-netns TCP table shows **nothing** binds the port in any namespace.
  So it is not a reachability/namespace problem — the server truly never binds.
- **guard exiting early** — the game dies while `guard.py` is still alive as the
  subreaper (`--wait-after` large). guard is not the killer.
- **Wrong pid** — only one `VRChat.exe` exists; guard tracks it correctly.
- **Display depth** — 16bpp and 24bpp Xvfb identical.

The repeating `0xc0000005` seen under `WINEDEBUG=+seh` is EAC's **anti-debug**
(each preceded by `NtQueryInformationProcess(..., 0x22, ...)`), i.e. normal EAC
obfuscation, not the fatal fault.

## Assessment

EAC on this build terminates the **injected + UnityMain-hooked** host shortly
after startup. `guard.py` neutralizes the two behaviours it targets (DLL-header
wipe + violation registration) and its signatures still match here, but this
build evidently has an additional/changed termination path the guard does not
cover. The emulator's own docs flag exactly this class of risk (environment /
tamper acceptance is server/He-side policy, "validate empirically").

## Options to unblock the host

1. **Update the guard for this EAC build** — re-derive the terminate/anti-tamper
   patch point(s) by RE of the EAC Wine module. *Blocked right now:* the VRChat
   IDA database server (`ida-named`) is offline; do not disturb the unrelated
   in-use IDA work.
2. **Non-gutted real-VRChat host** — run a real VRChat (the exact env EAC already
   accepts here) with a relay DLL that does **not** hook `UnityMain`; needs a
   recompiled `version.dll` and a display/login, heavier but most likely to pass.
3. **Emulator's supported VMWare VM** with anti-VM `.vmx` tweaks (the setup the
   project actually supports). The project owner wants to avoid VMs; listed for
   completeness.

## Independent live-join prereqs (not host-related)

From `docs/protocol/runtime-capture-2026-12-04.md`:

- **`hwid`** — 40-hex fingerprint, still sent in Photon custom-auth; **derivation
  unknown**. Prereq for live joins. Do **not** fabricate one.
- **`/travel/` join-token sub-path** — family confirmed (`vrc-api`'s
  `get_join_token`: `POST /travel/{loc}/request` then `GET /travel/{loc}/token` →
  JWE into Photon room property key 2); exact spelling still unpinned.
- Photon `AppVersion` (op param 220) on the current build — not captured.

## What is confirmed working

- OpenVRC client pipeline: VRChat API auth, instance fetch, travel token
  (`vrc-api`), Photon transport/serialization/ops (`photon-*`), and the
  `eac-client` ↔ `eacd` wiring (ws/http/api port model).
- `eacd.py` session manager: REST (`/v1/sessions`, `/v1/health`), prefix cloning,
  Xvfb management, port readiness polling — all function; only the hosted game
  dies.
- End-to-end join state machine against local fakes: see
  `openvrc-testkit/tests/e2e_join.rs`.
