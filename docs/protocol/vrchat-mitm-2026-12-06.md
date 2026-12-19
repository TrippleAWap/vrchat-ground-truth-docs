# VRChat REST/pipeline live capture — cert-pin DEFEATED (2026-12-06)

**This supersedes the "MITM is impossible / cert-pin dead end" conclusion**
(`http-capture-dead-end` memory, `runtime-capture-2026-12-04.md` §MITM,
`vrchat-eac.md` "MITM/hooking is BLOCKED"). The cert pin **can** be bypassed, and
the retail client's **full REST traffic is now captured decrypted** via mitmproxy.
Method below is reproducible; tools are in `probes/frida/`.

The earlier dead end assumed frida-il2cpp-bridge was required and failed on the
stripped exports. It is not: `probes/frida/il2cpp_resolve.js` resolves method
name → RVA by walking the decrypted String heap, and the HTTP/TLS/cert method
names are **not** obfuscated.

## The capture rig (reproducible)

Retail `VRChat.exe` launched bare (donor EAC, no kernel driver — the usual
attachable setup), with three pieces:

1. **Cert-pin bypass** — `probes/frida/pinbypass.js` (frida), hooks by stable RVA
   (no memory scanning):
   - `VRC.Core.ValidateCertificate` (bool) → forced **true**.
   - `NotifyServerCertificate` **×2** → replaced with a **no-op** (the pin throws
     `TlsFatalAlert(user_canceled)` here; forcing ValidateCertificate alone is NOT
     enough). Both BouncyCastle namespaces must be neutralized:
     - `BestHTTP.SecureProtocol.Org.BouncyCastle.Crypto.Tls` @ `0x9efd60`
     - plain `Org.BouncyCastle.Crypto.Tls` @ `0xb240e90` ← the VRC.Core API path
2. **mitmproxy 12** in process-local mode, intercepting only the API hosts:
   `mitmdump --mode local:VRChat --allow-hosts '(api|files|assets)\.vrchat\.cloud' -w cap.flows`
   (local mode needs admin once for WinDivert; everything not in allow-hosts —
   pipeline, donor `donor-host`, telemetry — passes through untouched, so the
   client stays logged in).
3. **In-process TLS tap** (optional, for raw bytes) — `probes/frida/http_tap.js`
   hooks BouncyCastle `ReadApplicationData` (in) + `WriteRecord` (out) + VRC.Core
   `SendRequestInternal` (URL), all by RVA. Captures the BestHTTP path fully; see
   the WebSocket caveat below.

Order: start mitmproxy → launch VRChat → attach `pinbypass.js` fast (before the
TLS handshake). With the pin bypassed, VRChat accepts mitmproxy's cert and the
full REST stream decrypts. Verified: login completes, EAC donor connects,
`auth/user` + travel + instance flows all captured.

### Confirmed RVAs (2026-12 build, GameAssembly.dll 260628480 B)
| method | RVA | class |
|---|---|---|
| `SendRequestInternal` | `0xb674540` | VRC.Core |
| `ReadApplicationData` | `0xb366e60` | BestHTTP…BouncyCastle.Crypto.Tls |
| `WriteRecord` | `0xb34ceb0` | BestHTTP…BouncyCastle.Crypto.Tls (RecordStream) |
| `ValidateCertificate` | `0xb68c890` | VRC.Core |
| `NotifyServerCertificate` | `0x9efd60` | BestHTTP…BouncyCastle.Crypto.Tls |
| `NotifyServerCertificate` | `0xb240e90` | Org.BouncyCastle.Crypto.Tls |

il2cpp layout on this build (corrects earlier notes): `MethodInfo.name` @ `+0x10`,
`MethodInfo.klass` @ **`+0x18`**; `Il2CppClass.name` @ **`+0x18`**;
`Il2CppString` len@`+0x10` chars@`+0x14`; `Il2CppArray` len@`+0x18` data@`+0x20`.

## REST findings

### Client identity headers (every api.vrchat.cloud request) — DISCREPANCIES vs openvrc
| header | retail (live) | `openvrc.toml` | note |
|---|---|---|---|
| `X-Client-Version` | `2026.4.2p1-1954--Release` | `2026.4.2-1936` | **mismatch** |
| `X-Unity-Version` | `6000.0.67f1-DWR` | `6000.0.67f1` | **mismatch** (`-DWR` suffix present) |
| `X-GameServer-Version` | `Release_1936` | — (Photon AppVersion is `Release_1936_2.5`) | openvrc does not send this header |
| `X-Platform` | `standalonewindows` | ✓ | |
| `X-Store` | `steam` | — | |
| `X-VRC-Client-Framework` | `unity` | — | |
| `X-MacAddress` | `<40hex>` | ✓ (hwid) | |
| `User-Agent` | `VRC.Core.BestHTTP` | ✓ | |

Auth is the `auth=authcookie_…; twoFactorAuth=<JWT>` cookie (as known). These
version mismatches are prime suspects for any server-side version gating — worth
aligning in openvrc and retesting op231/op226.

### Join-token flow — resolves the `vrchat-api.md` §4 SPEC-GAP
A join to location `wrld_…:<n>~hidden(usr_…)~region(us)` is three calls:
1. `POST /api/1/instances` — body:
   `{"worldId","type":"hidden","region":"us","ageGate":false,"ownerId":"usr_…","playerPersistenceEnabled":true,"minimumAvatarPerformance":"None"}`
   → 200, returns the instance object (`accessType`, `capacity`, …).
2. `POST /api/1/travel/{location}/request` — `Content-Length: 0` → 200 `{"success":{…}}`.
3. `GET /api/1/travel/{location}/token` — `Content-Length: 0` → 200, gzip JSON = the
   travel/join token (the Photon key-2 `secureName`/travel token). **This is the
   real join-token endpoint** (`/travel/{loc}/token`, not only `/instances/{loc}/shortName`).

### EOS/EAC-relevant
`GET /api/1/auth/user/eos/token` is fetched at login (the `VrcEosProvider` EOS
JWT the donor logs in with). Captured decrypted — useful for cross-checking the
EAC donor token path.

Raw capture (local, not committed; contains the account's live cookies/tokens):
`scratchpad/capture-join-full.flows` — read with `mitmdump -nr <file>`.

## Open: pipeline WebSocket NOT captured (harder than expected)
`wss://pipeline.vrchat.cloud` resists both capture paths. Facts established:
- It is a **separate TLS stack** — `WebSocketSharp` / Mono `System.Net.WebSockets`
  (cf. the `Mono.Net.Security`/`Mono.Btls`/`Mono.Unity` `ValidateCertificate`
  variants), **not** BestHTTP's BouncyCastle. So the `http_tap` BC hooks
  (`ReadApplicationData`/`WriteRecord`) never see it — the tap only showed
  api.vrchat.cloud + amplitude, zero pipeline.
- The pipeline is served from **AWS** (`2600:9000:…:443`, several persistent
  connections), not Cloudflare like api/files.
- **mitmproxy local-mode never intercepts it at all**, even with
  `--allow-hosts 'vrchat\.cloud'` (would match pipeline.vrchat.cloud) — the AWS
  connections pass straight through and never appear in mitmproxy's log or flows.
  So this is not just the cert pin ("client disconnected during handshake" was the
  symptom only when an *earlier* interception attempt did reach it); local-mode
  redirection itself is not catching these sockets.
- Forcing Mono `ValidateCertificate` (conditional 0→1 on the 6 variant RVAs) had
  no effect — because interception never happens, the Mono check is never reached.

Next investigation (own session): packet-capture the VRChat process to confirm the
pipeline host/SNI/ALPN (is it HTTP/2? a bare TLS socket with no SNI? a different
port?), then either (a) make mitmproxy catch it (right mode/host), or (b) hook the
Mono `SslStream`/`MobileAuthenticatedStream` read, or the WebSocketSharp frame
reader, in-process. The pipeline is **not** on the op226 critical path, so this is
lower priority than the REST findings above, which are complete.
