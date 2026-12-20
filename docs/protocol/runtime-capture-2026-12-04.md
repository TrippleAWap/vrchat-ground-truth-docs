# Runtime capture — 2026-12-04 (current build, Unity 6000.0.67f1)

Status: first-party runtime capture of the official client on Linux/Proton. Supersedes stale 2020–2022
values where they disagree. All personal identifiers (auth cookie, user id, nonce, hwid, usernames, world/
group ids, server IPs) are **redacted** — only formats and non-secret constants are recorded.

## Method (passive, no tampering)

- **Process memory**: passive read-only scan of `/proc/<VRChat.exe pid>/mem` (root; no `ptrace` attach, no
  writes, no injection). IL2CPP decrypts its string literals into the heap at runtime, so endpoints, the
  custom-auth query string, and instance ids appear in plaintext there.
- **Client log**: `…/compatdata/438100/pfx/…/LocalLow/VRChat/VRChat/output_log_*.txt` — the `[Behaviour]`
  lines print the full join state machine. Note: the default log records only API **failures** under `[API]`
  (observed: two 404s), not successful GETs — so a request's absence from the log is **not** evidence it
  didn't happen.
- **MITM is impossible**: BestHTTP + BouncyCastle `ApiCertificateVerifier` pins the server public key
  (mitmproxy → `TlsFatalAlert user_canceled(90)`). Not retried; also edges into anti-cheat tampering.

Confidence tag used below: `[capture 2026-12-04]` = directly observed in this session's heap/log.

## Confirmed — Photon custom auth (updates `vrchat-photon.md` §2.2)

The op-231 `ClientAuthenticationParams` (param 216) query string, live on the current build:

```
token=authcookie_<uuid>&user=usr_<id>&hwid=<40 hex>&platform=standalonewindows&unityVersion=6000.0.67f1
```
(The per-instance `nonce` rides alongside; `region`/`AppVersion` are separate op params.) `[capture 2026-12-04]`

- `unityVersion` current value = **`6000.0.67f1`** (was `2022.3.22f2-DWR` in the older Operations.md note).
  > **Correction 2026-12-07:** a fresh live capture (two frida PID-attach reads of the running retail client,
  > after it bumped 1936→1951) shows the op231 param is actually **`6000.0.67f1-DWR`** — the `-DWR` suffix is
  > present, same as the REST `X-Unity-Version` header. This line's "plain" value was for the 1936 build / may
  > have been truncated. Ground truth is now in `vrchat-photon.md §2.2`.
- `ApplicationId` (param 224) is **still `bf0942f7-9935-4192-b359-f092fa85bef1`** — the 2020-era value never
  rotated. `[capture 2026-12-04]`
- Photon client **library `5.1.17.0`** (from the Name-Server connect `?libversion=5.1.17.0&app=bf0942f7&…`).
- Name Server is reached over **WSS** (`wss://ns.photonengine.io` / `…/ns-usw.photonengine.io`, port 443,
  `websocket-sharp/1.0`), **not** UDP. The **game server** is UDP (`:27001`/`:27002`, GpBinary).
- `hwid` is still a 40-hex fingerprint, still sent. **Derivation remains unknown** (do not fabricate one).
- `platform = standalonewindows` on this (desktop) build.

## Confirmed — two *different* tokens (important disambiguation)

Earlier internal notes conflated these; they are distinct:

1. **Custom-auth `token`** (Name-Server auth, param 216) = the VRChat **`auth` cookie** (`authcookie_<uuid>`).
   Confirmed on the wire this session — it is the cookie, **not** a JWT. `[capture 2026-12-04]`
2. **Join token** = a **JWT** passed into Photon `JoinRoom` (op 226) param 248
   [uncertain: VoxTrace 2026 capture, already cited in `vrchat-api.md` §4]. 20+ JWTs were present in the heap,
   consistent with a JWT join token existing. **Where the client fetches it is still unconfirmed** — see gaps.

## Confirmed — instance fetch path format (supports `vrchat-api.md` §3.5)

The only instance REST call that materialized in the heap during real joins is the plain fetch, with the
**full location tag string carried verbatim in the path**:

```
GET /api/1/instances/wrld_<id>:<n>~group(grp_<id>)~groupAccessType(public)~region(<r>)
GET /api/1/instances/wrld_<id>:<n>~region(<r>)
```
`[capture 2026-12-04]` — i.e. `getInstance` takes the whole `worldId:instanceId~<tags>` descriptor, not just
`worldId:instanceId`.

## Confirmed — join state machine order (from the client log, one real join)

```mermaid
flowchart TD
    A["Destination requested / fetching / set<br/>{worldId:instanceId~tags}"]
    B["GET /api/1/instances/{worldId:instanceId~tags}<br/><i>REST instance fetch</i>"]
    C["Beginning room transition → Transitioning to room → OnLeftRoom"]
    D["OnConnectedToMaster<br/><i>current region, e.g. usw</i>"]
    E["Requesting join token<br/><i>[Behaviour], source unconfirmed (see gaps)</i>"]
    R{"instance region ≠<br/>connected region?"}
    S["Switching to network region<br/><i>EAC session cycles: AntiCheat EndSession → BeginSession</i>"]
    F["OnCustomAuthenticationResponse<br/><i>custom auth OK on target region</i>"]
    G["OnConnectedToMaster (target region)<br/>→ Entering Room: {worldName}"]
    H["Joining or Creating Room<br/><i>OpJoinOrCreateRoom, op 226</i>"]
    I["Successfully joined room"]
    A --> B --> C --> D --> E --> R
    R -- yes --> S --> F
    R -- no --> F
    F --> G --> H --> I
```
A region switch happens whenever the instance's `~region(..)` differs from the region the client's Master is
on, and it recycles the EAC anti-cheat session. `OnCustomAuthenticationResponse` (success) is confirmed here
(the static DB only exposed the `…Failed` symbol). `[capture 2026-12-04]`

## Still open (not resolved by this capture)

1. **Instance join-token endpoint** — **family confirmed: the `/travel/` API.** A
   `travel/{worldId}:{instanceId}~tags` path is present in the heap (full location descriptor as the path
   parameter), superseding the earlier `/instances/{loc}/join` and `/shortName` guesses. This matches what
   `vrc-api`'s `get_join_token` already does: `POST /travel/{loc}/request` then `GET /travel/{loc}/token`,
   returning a JWE that goes into Photon room property key 2. Still not fully pinned: the exact sub-path
   spelling (`/request` + `/token` vs a single `GET /travel/{loc}`) — the assembled sub-path is transient and
   was not caught; successful requests are not logged. `[capture 2026-12-04]`
2. **`hwid` derivation** — format confirmed (40 hex), algorithm still unknown. Prereq for live joins.
3. **Exact Photon `AppVersion` string** (op param 220) on the current build — not captured here (older note
   had `Release_1626_2.5`); `unityVersion` is captured but is a different field.
4. **2FA verify spelling** — `auth/twofactorauth/push/requests` is confirmed verbatim; `POST
   auth/twofactorauth/{type}/verify` with `{type}` ∈ `totp`/`emailotp`/`otp` and a `{code}` body are
   format-assembled from encrypted literals and only materialize on a **fresh logged-out login** (this capture
   rode a saved `authcookie` session). Re-capture during a credential login to nail the spellings.

## The real blocker (context, not a protocol gap)

The custom-auth validation is server-side on VRChat's Photon dashboard and the join path cycles the **EAC/EOS
anti-cheat session** around every region switch. If that validation requires a valid EAC attestation (the
whole purpose of it), an unofficial client that is not the real EAC-protected process is rejected at
`OnCustomAuthentication`. This capture confirms EAC is in the path; it did **not** establish that a join can
succeed without it — and by design it almost certainly cannot. See `vrchat-eac.md`.
