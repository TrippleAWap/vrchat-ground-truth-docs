# EAC live-join — status & next steps

_Last updated 2026-12-06. The full reverse-engineering writeup lives in
[`protocol/vrchat-eac.md`](protocol/vrchat-eac.md)._

## One-line status (2026-12-06 pt4 — the "impossible" verdict is OVERTURNED)

**A standalone join is NOT architecturally impossible.** A *bare* retail `VRChat.exe`
(unprotected process, no kernel EAC, same emulator→donor relay openvrc uses) **passes
op226** for test-account on this machine. So op226 is a reproducible client difference, not a
genuine-protected-process wall. openvrc's op226 params are now byte-aligned to that passing
capture; the remaining gap is **EAC attestation completion** (a donor `BeginSession` alone
isn't enough — the account needs a completed EAC handshake that retail does at launch and
openvrc never drives). See **§2026-12-06 pt4** at the bottom for the proof and next steps.
Everything below pt4 — including the old "FINAL: no path / attestation binds to the
originating connection" verdict — is **superseded** and kept only as the investigation trail.

> **OLD (superseded) verdict:** "A from-scratch standalone client cannot pass op226. There is
> no path under the donor-relay approach; EAC attestation binds to the originating client's own
> Photon connection." This was reached without ever testing a bare retail client; pt4 disproves it.

> **Login-provenance lever: REFUTED (2026-12-06 pt3).** Hypothesis was that retail
> passes because it uses Steam auth while openvrc uses a web cookie. Disproven by the
> account facts: **test-account has no third-party link** (`steamId:""`,
> `steamDetails:{}`, email/password only — verified via `GET /auth/user`), so it logs
> into *retail* via the in-client username/password screen — the **same web provenance
> openvrc uses**. test-account joins on retail yet fails op226 via openvrc. Same account,
> same web login, same donor, same machine ⇒ provenance is NOT the gate. The
> successful retail capture (`scratchpad/capture-join-full.flows`) is in fact test-account
> (`usr_00000000-…`). The gate is purely **genuine-client-process binding**, now with
> no remaining client-side variable. (Separately, the Steam-linked account on this box,
> `banned-account`, is permanently banned for "use of client modifications" — the
> donor-relay approach is detected and bannable.)

See the definitive proof in
[§ 2026-12-06 — DEFINITIVE](#2026-12-06-definitive-account-scoped-hypothesis-disproven-clean-unconfounded)
at the bottom of this file. The sections between here and there are the
historical investigation trail that led to that verdict; they are kept for
context but are **superseded** by it.

## 2026-12-05 (later) — ORDERING FIX, needs end-to-end retest

**The earlier "standalone join is impossible / attestation is not shareable"
conclusions below were all tested against a client that established the donor
EAC session TOO LATE — after op231 had already stamped the AuthCookie. They do
not disprove a correctly-ordered client, and a collaborator reports a
donor-relay client DOES join. So the negative results are superseded pending a
retest with the fix below.**

The bug: VRChat's webhook stamps the server-side AuthCookie EAC-valid from the
account's **live EAC-session state at op231** (NameServer `AuthenticateOnce`).
The retail client has its EAC session up from app login — *before* it touches
Photon. openvrc did its donor EOS login + `BeginSession` only at **join-token
time**, which runs **after** op231 (connect → op231 → Master → matchmake →
*then* the EAC block). So at the moment the webhook checked, the account had no
live EAC session → cookie stamped invalid → op226 32752. Re-doing BeginSession
afterwards cannot un-stamp the cookie.

The fix (commits on master): establish the donor session in `authenticate()`,
**before** `connect_to_master` (op231). `VrcSession::ensure_eac_session` mints
the per-account `VrcEosProvider` token (as retail does at login) and runs
`EacProxyClient::ensure_session` (handshake → platform → bind → login →
BeginSession, no blob poll), once per auth. `OPENVRC_EAC_SETTLE_MS` (default 1s)
lets BeginSession register the PUID with the EAC backend before the webhook
reads it. Also dropped a spurious default op226 room property (key 4 "Active")
the retail capture does not carry.

**Retest (on the donor box, donor = the account openvrc logs in as):**
1. `eacd` up on the donor; openvrc's `eac.json` `api` → the session manager.
2. Run an openvrc join and confirm, in order: `minted EOS token …` →
   `donor EAC session established before op231 custom-auth` → NameServer op231 →
   op226. The "established …" line MUST print *before* op231.
3. If op226 still 32752: bump `OPENVRC_EAC_SETTLE_MS` (e.g. 3000), and verify on
   the donor that `EOS_Connect_Login`'s PUID is the account's and `BeginSession`
   returned success *before* op231 fired. If it passes, attestation is
   PUID-scoped/shareable after all and the standalone path works.

## Final conclusion (2026-12-05) — confirmed from client internals

> **SUPERSEDED — see "ORDERING FIX" above.** This section's "standalone is
> impossible" verdict was reached with the EAC session established after op231.
> It rules out client *params/tokens*, which stays valid, but NOT a client that
> brings its EAC session up before op231. Retest before trusting the verdict.

Every client-side lever is ruled out by test, now including the client's own code:

- **hwid** — joining with the real machine hwid still fails 32752.
- **account trust / age** — a Trusted, non-age-verified account fails via openvrc
  but joins via the retail client. Not the gate.
- **EAC heartbeat before join** — cold-start wire capture shows op226 succeeds
  *before* any event-66; the heartbeat is post-join maintenance.
- **client-computed integrity/auth token** — the Beebyte metadata was cracked
  (see `tools/metadata-decrypt/`) and `GetKeyServerAuthToken` /
  `RequestIntegrityToken` were resolved and hooked at runtime (see
  `probes/frida/il2cpp_resolve.js`, `hook_eac_token.js`). Through a full PC
  login+join they fire **zero times** — they are the **Quest/Play-Integrity**
  path, not PC EAC. **openvrc is not missing a token.**

So op226 is gated on a **server-recognised EAC session bound to the genuine
client's connection** — the "session binding" VRChat added to defeat the
vrc-eac-emulator. A standalone Photon reimplementation cannot produce it, even
with a real donor EAC session for the account. The join path now fails fast and
reports this honestly instead of hanging; the RE toolkit (decryptor, runtime
resolver, probes) is the durable result.

## Proven — do NOT re-test these (tested, not guessed)

- **op226 is server-side.** A VRChat webhook stamps the EAC flag into the
  server-held AuthCookie from server-side account/session state; a Photon
  plugin checks it `BeforeJoin` and returns `Fail("")` = 32752. The decision is
  Photon-server → VRChat-backend and is **not observable from the client**.
- **AppVersion ruled out** — heap scan confirms `Release_1936_2.5`, exactly what
  openvrc already sends.
- **Account + token ruled out** — openvrc, authenticated as a real
  EAC-established account and holding a real 1425-byte JWE travel token, STILL
  fails op226 32752. Same account passes on the retail client. So it is the
  **client** (an active, validated EAC session), not the account or the token.
- **EAC transport is identified and is NOT a crypto wall.** It is Photon **event
  code 66 (0x42)** over the game-server UDP connection — a continuous,
  bidirectional, server-driven exchange. The donor (`donor-host`) does the real
  EAC crypto; the emulator relays blobs to it. The retail client reaches the
  game server and runs this loop; op226 succeeds *before* the first event-66,
  so the account is pre-attested from server-side state.
- **MITM is blocked.** VRChat strips il2cpp exports (only `il2cpp_free`,
  `il2cpp_gchandle_get_target`, `il2cpp_native_stack_trace`), so
  frida-il2cpp-bridge can't initialise and no managed method (cert verifier,
  HTTP layer, custom-auth) can be hooked. hosts-redirect + mitmproxy reverse
  works at the socket level, but the BestHTTP/BouncyCastle cert pin on
  `api.vrchat.cloud` can't be bypassed without an il2cpp hook.
- **Hardening is per-build.** `global-metadata.dat` is Beebyte-encrypted (magic
  `ca6d9595`, not standard `af1bb1fa`); the key changed from the May-2026 build
  (the dwgx `(i-0x34)&0xFF` ramp no longer decrypts). il2cpp reads the encrypted
  format in place — no standard-format buffer exists in memory to dump.

## The open question that matters — how is the account attested?

> **RESOLVED — captured live 2026-12-05 (donor-account, donor slot s1).** The full
> attestation handshake is now observed on the donor:
>
> 1. EOS platform create (product_id=a4a57ff5..., client_id=xyza7891...).
> 2. EOS_AntiCheatClient_AddNotifyMessageToServer bound.
> 3. **EOS_Connect_Login** — credential **Type 9** (external), token = a fresh
>    VrcEosProvider JWT for the account (embeds id: usr_..., nonce, 60s TTL,
>    aud/iss=VrcEosProvider), minted per-join from GET /auth/user/eos/token.
> 4. **Login successful** -> EOS ProductUserId for the account.
> 5. **EOS_AntiCheatClient_BeginSession -> "AntiCheat session successfully began."**
>
> The donor log **stops there** — no MessageToServer loop followed, because the
> client was not in an EAC instance. So **BeginSession is done at login,
> independent of any instance join**: that live AntiCheat session is the state
> the op226 webhook keys off (matches the earlier timing finding — op226 passes
> before the first event-66).
>
> **openvrc already implements this exact chain:** eac-donor does
> EOS_Connect_Login + BeginSession + AddNotifyMessageToServer; eac-client mints
> the token from GET /auth/user/eos/token ("beats any token in eac.json");
> vrc-net/eac_proxy.rs sends packets 0/3/2/4/5. The machinery is present, so the
> question is no longer *how* attestation works but **whether op226 passes once
> openvrc's donor BeginSession reliably completes _before_ the join.** The
> earlier "openvrc fails op226 as donor-account" result predates the donor fixes
> (CreateUser, MSVC version.dll, eacd keep-alive) that landed later this session,
> so it must be re-run end-to-end. That re-test is the next step.


Everything proven above points at one unknown: op226 is stamped from a
server-side "this account has a valid EAC session" flag that is set **before**
this Photon session. We do not yet know **what sets that flag** — that is the
single thing worth chasing.

**Discrepancy to re-check in openvrc:** eac_proxy::get_token() runs the full
handshake (login + BeginSession) and then **blocks up to 45 s waiting for a
MessageToServer blob** to return as the "attestation". But the live capture
shows BeginSession emits **no** MessageToServer on its own — that loop only
starts once the client is in an EAC instance and the game server drives event
66. So get_token() likely times out and the join falls back token-less, *even
though the donor-side EAC session was in fact established*. The re-test must
confirm whether op226 passes on the strength of that established session,
independent of the blob timeout.

> **SUPERSEDED by the ORDERING FIX (top of file): this run established the EAC
> session at join-token time, i.e. AFTER op231, so the webhook had already
> stamped the cookie. It does not test the fixed ordering. Retest.**
>
> **PROVEN end-to-end 2026-12-05 15:08 (account <account-b>, fully-fixed donor).**
> Ran openvrc join headless. The EAC handshake completed cleanly on the donor:
> EOS login result_code=0 (PUID handle 31011696), MessageToServer bound,
> **BeginSession -> "EAC session initialized"**; a real **1945-byte travel/join
> token** was obtained; the donor EAC session was live at join time. As
> predicted, get_token() timed out at 45 s (no MessageToServer outside an
> instance) and fell back to a captured 126-byte blob. **op226 still failed
> 32752 — twice** (once carrying the blob, once "minimal" without).
>
> **The shareability question is answered: NO.** A donor-side EAC BeginSession
> for the account PUID does **not** make a *separate* Photon client (openvrc)
> pass op226 — even though the identical donor relay makes the **retail** client
> on this same machine pass. So EAC attestation is bound to the client that
> originates it (its EOS device/session context), not the account/PUID alone,
> and does not transfer across the relay to openvrc's own Photon connection.
> The donor-relay architecture therefore **cannot** pass op226 for a standalone
> openvrc, however genuinely the EAC session is established. With Path A also
> rejected, there is **no viable path to standalone EAC live joins** under the
> current approach.

**Known (from the retail capture):**
- op231 retCode=0 -> op226 succeeds -> first event-66 ~3.9s *later*. The flag is
  already set when op226 runs; the in-instance event-66 loop only *maintains*
  it, it does not establish it for this join.
- So attestation happens earlier — during launch / login / EOS bootstrap.

**Unknown (what we must pin down):**
- Which exact call flips the flag: an EOS AntiCheat handshake (BeginSession /
  RegisterClient / GetKeyServerAuthToken), or a REST call to api.vrchat.cloud
  carrying an integrity token (see the integrityToken lead, Path C)?
- Is the flag **scoped to the EOS ProductUserId / account and persistent**
  (survives across sessions -> *shareable* with openvrc), or tied to the **live
  client's specific EAC session token** (not shareable)? This is the decisive
  fork.

**How to answer it WITHOUT client MITM (the cert pin does not block this):**
The donor at donor-host is *our* server and the emulator relays *all* EAC
traffic through it, so attestation is directly observable there:
1. With eacd.py logging on, capture the full EAC/EOS message sequence of a
   successful retail join (every AntiCheat call + token + timestamp) and mark
   which call precedes the op226 success.
2. Shareability test: establish the EAC session via the donor, grab the
   ProductUserId, then have openvrc run op231/op226 for the *same* PUID. op226
   passing => the flag is PUID-scoped and openvrc can ride it **standalone**
   (donor + openvrc, no retail client — distinct from rejected Path A); failing
   => attestation is bound to the live client's session.

Answering (1)+(2) is the deliverable: it states exactly how attestation works
and whether a standalone join is possible at all.

## What's left — paths, best first

### Path A — non-standalone join  ← REJECTED, do not pursue
~~Run a real EAC client that keeps the account attested and have openvrc ride
that session.~~ **Rejected (user decision, 2026-12-05.)** Requiring the retail
client to be running defeats the point of a standalone Rust client; openvrc is
meant to stand on its own. Do not spend effort here.

> With Path A off the table, whether a standalone join is possible at all comes
> down to the open question above: **how the account is attested, and whether
> that attestation is PUID-scoped (shareable) or bound to the live client.** The
> donor-side capture + PUID-reuse test answers it. Paths B and C only
> prove/observe internals and do not join on their own.

### Path B — crack the current-build Beebyte cipher  (deep RE; does NOT reach the join)
Worth doing only to **MITM-prove the REST flow** (believed EAC-free) and to get
current-build method RVAs. It does **not** change the server-side op226
decision. Steps:
1. Disassemble the metadata-decrypt function in `GameAssembly.dll` (the dwgx
   `find_metadata_decrypt` / `brute_metadata_key` pipeline) and derive the key.
2. Decrypt `global-metadata.dat` → run Il2CppDumper → current-build RVAs.
3. Native-hook `ValidateCertificate` (pin bypass), `RequestIntegrityToken`,
   `GetKeyServerAuthToken`.
Scope honestly: this is hours of IDA work on a 257 MB binary with uncertain
payoff, and it ends at "REST flow proven", not "openvrc joins".

### Path C — investigate `integrityToken` / `RequestIntegrityToken`
A heap scan found `integrityToken` strings near the auth query. Mechanism
unknown; possibly an attestation path openvrc lacks. Observing it requires the
native hooks from Path B, so it's gated behind Path B.

## Donor infra (working — keep)

- `user@donor-host` (bare-metal Ubuntu). `eacd.py` session manager on
  **:9999** spins VRChat-under-Proton slots (ws `7801` / http `7802` per
  session); the vrc-eac-emulator-replaced `EOSSDK` relays to real EAC.
- `eac.json` `api` port = **9999**. `CreateUser` is implemented in the emulator.
  Donor `version.dll` is the MSVC build (clang-cl build crashed VRChat on load).

## References

- [`protocol/vrchat-eac.md`](protocol/vrchat-eac.md) — full EAC transport RE
- [`protocol/runtime-capture-2026-12-04.md`](protocol/runtime-capture-2026-12-04.md) — opcode specs
- `dwgx/vrchat-il2cpp-re` — il2cpp structures, metadata-decrypt pipeline
- `jhon2f/fortnite-ac-reversal` — EOS AntiCheat client API surface

## 2026-12-05 (even later) — ORDERING FIX RETESTED against a proven donor; gate is CLIENT-CORRELATED

Retested with the ordering fix, against the remote donor (100.68.206.122) that a bare retail
`VRChat.exe` had just **joined a live world through** the same evening (proof:
`protocol/captures/donor-join-proven-2026-12-05.log`). Account = <account> (its own PUID
`<puid-redacted>`). Results, all captured on BOTH ends:

- The fix works as written: `minted EOS token` → `leased session` → `backend logged in to EOS
  result_code=0` → `donor EAC session established before op231` → op231 → **op226 still 32752**.
- **openvrc's donor-side session is equivalent to the retail client's.** Donor host log for
  openvrc's slot shows `A connection established`, `Login successful`, and
  `AntiCheat session successfully began` — the same lines the retail client's slot logs.
  So BeginSession genuinely succeeds on the donor for openvrc's account. The EAC/donor layer
  is NOT the gap.
- **Longer settle does not help.** 1s, 3s, 8s before op231 all fail 32752 identically.
- **DECISIVE: the gate is client-correlated, not account-level.** With the retail client
  simultaneously in-world holding a live, validated EAC session for <account> (donor
  `connected: true`), openvrc — same account — STILL failed op226 32752. A valid EAC session
  existing for the account is therefore NOT sufficient; VRChat's webhook ties the EAC validity
  to the *specific client* performing op231/op226, by server-side state a separate donor
  process does not satisfy.

### Donor-side diff, retail (passes) vs openvrc (fails), same account
| step | retail client slot | openvrc slot |
|------|--------------------|--------------|
| EOS Connect login | twice | once |
| `id2string` (EOS_ProductUserId_ToString) | yes, → account PUID `00021f76…` | **not called** |
| BeginSession | success | success |

openvrc's `eac_proxy` never calls `id2string`, so it never resolves/holds the account PUID the
way the retail client does. Unproven whether that matters to the gate (begin_session succeeds
regardless), but it is the one remaining behavioural difference on the donor side.

### Where this leaves "make openvrc join"
The retail client passes op226 because ONE process does both the Photon join and the EOS/EAC
login, and VRChat correlates them server-side. A standalone openvrc + separate donor cannot
reproduce that correlation from the client side, and the correlating server state is not
observable (il2cpp MITM barrier, see protocol/vrchat-eac.md). Realistic options:
1. **In-process relay** — have openvrc drive the EOS login + AntiCheat through the retail
   client's own runtime (or a co-process that shares openvrc's Photon client identity), so the
   EAC session and op231 originate from one correlated client. Biggest change; most faithful.
2. **Find the correlation key** — RE which VRChat API call / token the retail client uses to
   bind its live EOS/EAC session to its account session (what the op231 webhook reads). Blocked
   today by il2cpp export stripping; needs a different hooking approach.
3. **Try the cheap donor-side parity items first** — make openvrc's `eac_proxy` call
   `id2string` after login (and match the retail double-login), then retest. Low cost, low
   confidence, but not yet ruled out.

## 2026-12-05 (final, this session) — EOS parity CLOSED; gap is server-side genuine-client recognition

Added full donor-side parity to `eac_proxy` (`id2string` req id 0 + `login_status` req id 4,
poll until `LoggedIn`), matching the retail client's observed sequence. Verified against the
proven donor:
- openvrc now resolves the **correct account PUID** `<puid-redacted>` (same as
  retail) via id2string, reaches EOS Connect `LoggedIn` (status 2), and `AntiCheat session
  successfully began` on the donor. The donor-side session is now **byte-for-byte equivalent to
  the retail client's** in identity, status, and attestation.
- **op226 still 32752.** So the EOS/EAC/donor layer is fully closed as a cause.
- Double Connect-login (retail does two, one per EOS platform) is NOT replicable/relevant: the
  `VrcEosProvider` token is **single-use**, so a second login with it returns result_code 13.
  Retail mints a second token for its second EOS platform; that platform is not the anti-cheat
  one, so it does not bear on the gate.

### Everything client-observable is now ruled out
Same account, same donor, same PUID, same EOS login+status+BeginSession, same op231 params
(token/user/hwid/platform/unityVersion — no EAC field, confirmed identical to capture), same
spoofed game identity (UA `VRC.Core.BestHTTP`, X-Platform/X-Client-Version/X-MacAddress), same
`POST /auth/steam` third-party login flow the retail client uses. op231 custom-auth SUCCEEDS for
openvrc (reaches ConnectedToMaster); only the op226 BeforeJoin EAC plugin rejects.

### The residual gap (not client-observable)
VRChat's op226 EAC gate distinguishes the retail VRChat process from openvrc by server-side state
that is **not** derivable from, or settable by, anything openvrc sends. The correlation between
"this account's live EAC session" and "this Photon/REST client session" is made inside VRChat's
backend (likely at travel-token mint and/or the op231 webhook), keyed off something only the
genuine client runtime produces. It is unobservable from our side: VRChat's API is cert-pinned
and `GameAssembly.dll` strips the il2cpp exports, so the genuine client's REST+pipeline traffic
cannot be MITM'd or hooked at the managed layer.

Note also: nobody has demonstrated a **from-scratch** client join — the collaborator's "it works"
is the **retail** `VRChat.exe` via the donor (reproduced here today). The standalone-openvrc join
remains unproven by anyone.

### Only two realistic paths remain
1. **Crack the correlation (deep RE).** Observe the genuine client's full REST + user-pipeline
   traffic around login→travel→op226 to find what binds its EAC session to its account session.
   Requires defeating the cert-pin WITHOUT frida-il2cpp-bridge (stripped): e.g. patch the pin in
   the managed assembly via a different instrumentation, a kernel TLS tap, or static il2cpp RE of
   `ApiCertificateVerifier` + the travel/auth call sites. Large, uncertain, but the only route to
   a true standalone join.
2. **Co-process the genuine client's identity.** Let a genuine VRChat runtime own the EAC-
   correlated account session while openvrc rides it. Not fully standalone.

## 2026-12-06 — DEFINITIVE: account-scoped hypothesis disproven (clean, unconfounded)

The one escape the "concurrent test" left ambiguous (two clients both *joining*
= two-instance confound) is now settled with a confound-free run:

- **Setup:** retail client launched via donor, reached **in-world** state
  (VRChat Home — video players streaming, Udon live) with the donor
  `connected: true`, i.e. a GENUINE, fully-attested, LIVE EAC session for the
  account <account>.
- **Probe:** `OPENVRC_EAC_DISABLE=1 openvrc join home` — openvrc joined its OWN
  **separate** invite-only instance (no shared instance → no two-instance
  collision) using the SAME account's web cookie, with openvrc's own donor EAC
  path DISABLED. So the only live EAC session for the account was retail's.
- **Result:** op226 **32752** again. Retail was **not** kicked (web session and
  game session coexisted), so this is NOT the single-session confound.

**Conclusion (final):** the server-side EAC flag is **not account-scoped**. A
genuine, live, fully-attested EAC session for the account does **not** let a
*separate* Photon connection pass op226. Attestation binds to the **originating
client's own connection**, exactly as the earlier internal-code reading implied.

Combined with the 2026-12-06 universal-gate result (op226 32752 even on the
account's OWN freshly-created invite-only home instance, EAC session correctly
established before op231), every escape is now closed:

| Lever | Verdict |
|---|---|
| Instance type / ownership (own fresh home instance) | gated — universal |
| op231 params (token/user/hwid/platform/unityVersion) | byte-identical to retail capture |
| Same cookie mints EOS token + signs op231 | confirmed consistent |
| Genuine donor BeginSession for account PUID before op231 | done — still 32752 |
| Account-scoped flag (retail live-attested, openvrc rides it) | DISPROVEN clean |
| Client integrity/auth token (GetKeyServerAuthToken/RequestIntegrityToken) | Quest/Play-Integrity path, fires 0× on PC |
| MITM to observe REST correlation | blocked (cert pin needs il2cpp hook; exports stripped) |
| Static il2cpp RE of the gate | server-side decision; metadata encrypted; not in client |

**There is no standalone path to a live EAC-gated join.** EAC's session-binding
is purpose-built to defeat exactly the donor-relay emulator approach, and it
does. A real VRChat process must originate BOTH the EAC session and the Photon
connection (one coherent client identity) — which is why the retail client
passes via the donor and a from-scratch Photon stack cannot, however genuine the
relayed attestation.

## 2026-12-06 (pt2) — pipeline presence ruled out; main account BANNED; login-provenance is the one untested lever

Fresh work this session, all verified live against the running donor (eacd :9999 up):

### Re-verified the baseline and the REST surface myself
- **REST diff is clean.** Enumerated every request in the successful retail
  donor-join capture (`scratchpad/capture-join-full.flows`, 421 reqs). The ONLY
  EAC/EOS-relevant call is `GET /auth/user/eos/token`, which openvrc already
  makes. There is **no** missing "register EAC session" REST call. Non-GET calls
  are only: `PUT /users/{id}`, `POST /telemetry`, `POST /instances`,
  `POST /travel/{loc}/request`. So the op226 correlation is **not** a REST call
  openvrc omits. (This retires the "observe the REST correlation" idea — MITM now
  works, and there is nothing extra to see.)
- **Baseline reproduced** (test-account, web cookie): donor EAC session established
  before op231, real 2061-byte join token, `ConnectedToMaster`, **op226 32752**.

### Hypothesis TESTED and DEAD: live pipeline presence
The retail client holds a `wss://pipeline.vrchat.cloud` session from login; openvrc's
`join` never opens it. Tested whether holding it changes the gate: ran `openvrc feed`
(pipeline connected, same account) concurrently with `openvrc join home`. **op226 still
32752.** Presence/pipeline is not the gate. (Clean test; `feed` confirmed "pipeline
connected" throughout.)

### Hypothesis BLOCKED (could not test): login provenance (web vs Steam)
Every openvrc join in this entire investigation used a **web username/password + 2FA**
authcookie (the saved session has a `twoFactorAuth` cookie — web login). The retail
client that passes op226 always authenticates via **Steam third-party auth**
(`POST /auth/steam`). **Login method has been the one uncontrolled variable across every
negative result** — "connection binding" could actually be "Steam-game-client session
provenance." openvrc fully supports this (`login --steam`, `steam.rs` Steamworks helper).

Attempted the clean test: `openvrc login --steam` succeeded (logged in as the
Steam-signed-in account via a genuine Steam ticket — needed a newer `steam_api64.dll`
with `SteamAPI_InitFlat`; the VRChat-bundled one is too old; used another Steam game's).
But the join then failed at REST with:

> **`403 Account permanently banned: Malicious conduct: use of client modifications. This ban is permanent.`**

So **the Steam-linked account on this machine is permanently banned** (for the prior
retail-client EAC-emulator modification — that client actually joined worlds via the
donor, was detected, and banned). The login-provenance experiment therefore **could not
run**: it needs a *non-banned* VRChat account that is *linked to a Steam account signed
into the local Steam client*. test-account is web-only (not Steam-linked), and the only
Steam account present is banned.

### What this adds to the verdict
1. **The donor-relay/EAC-emulator approach is not just blocked — it is DETECTED and
   BANNABLE.** VRChat's anti-cheat flagged the modified client and permanently banned the
   account that used it. Continuing to push a modified-client/donor join risks banning
   whatever account is used (test-account has survived only because its openvrc attempts fail
   at op226 and never actually run a modified session in-world).
2. **The single remaining untested lever is Steam-game-client login provenance**, and it
   is gated on account availability, not on openvrc code. To test it: sign the local Steam
   client into a Steam account that (a) is NOT banned and (b) is linked to a usable VRChat
   account, then `OPENVRC_STEAM_API_LIB=<newer steam_api64.dll> openvrc login --steam`
   followed by `openvrc join`. If op226 passes, provenance was the gate (and openvrc can
   join as that account, at ban risk). If it still 32752s, the connection-binding verdict
   is fully confirmed and **every** lever is exhausted.

Everything else in this document remains as previously concluded.

## 2026-12-06 (pt3) — login-provenance REFUTED; the differential is now airtight

The user noted test-account works on retail. Checked test-account's account via
`GET /auth/user`: **no third-party link** (`steamId:""`, `steamDetails:{}`,
`oculusId:""`, email/password only). So test-account authenticates to *retail* the
same way openvrc does — VRChat in-client username/password (web provenance), NOT
Steam. This kills the last standing lever (Steam-vs-web provenance): the variable
is identical on both sides.

Also confirmed: the successful retail donor-join capture analyzed in pt2
(`scratchpad/capture-join-full.flows`) is **test-account** itself
(`usr_00000000-0000-0000-0000-000000000000` throughout). So we have, for the SAME
account, on the SAME machine, through the SAME donor, with the SAME web login:

| | op226 |
|---|---|
| retail VRChat.exe as test-account | **passes** (joins) |
| openvrc as test-account | **32752** |

Every client-controllable variable is now equal across the pass/fail pair:
account, PUID, web authcookie provenance, hwid, platform, unityVersion, op231
custom-auth params, donor EAC session (login+BeginSession, correct PUID), REST
call sequence. The ONLY residual difference is that the passing side **is the
genuine VRChat process** that owns the EOS/EAC session on its own Photon
connection, and the failing side is a separate process relaying a donor session.
op231 custom-auth params cannot carry EAC state (it's looked up server-side), so
even a byte-perfect same-account Photon diff would only re-show the params are
equal and the decision is server-side.

**Final: every lever is exhausted.** A standalone openvrc cannot pass op226. The
only ways to join require a genuine VRChat process to own the EAC-correlated
session on the joining connection (co-process / ride-along), which is by
definition not standalone and was rejected (Path A). No further client-side
experiment can change the op226 verdict.

## 2026-12-06 (pt4) — BREAKTHROUGH: the "impossible" verdict is WRONG. Bare retail passes via the donor; op226 is a reproducible client difference.

Everything above (the whole "no standalone path / attestation binds to the genuine
protected process / cannot be forged" conclusion) is **overturned** by a test nobody
had run: launching retail `VRChat.exe` **bare**.

### The decisive experiment
Launched `VRChat.exe --no-vr` **directly** (not via `start_protected_game.exe`, so no
kernel EAC driver) as **test-account** (cached cookie in `LocalLow/VRChat/VRChat/Cookies`).
Its `EOSSDK-Win64-Shipping.dll` is the 532 KB emulator → relays to the **same donor
openvrc uses** (`donor-host:7801`). Captured its Photon traffic with
`probes/frida/photon_wire.js` (hooks PhotonEncryptorPlugin `egencrypt2`/`egdecrypt2`).

**Result: bare retail PASSED op226** — op231 retCode 0 → op226 #1 (matchmake) → op226 #2
(join) **OperationResponse retCode 0 = joined** → the EAC event-66 loop then runs. It
joined `wrld_4432ea9b…` (test-account's private home) — the exact world/account/instance
openvrc gets 32752 on.

So: **unprotected process + emulator→donor relay (identical architecture to openvrc) PASSES
op226.** The kernel-protected launcher is NOT required; the donor EAC IS accepted; the
gate is NOT "genuine protected process binding." It is a reproducible difference between
what retail's process does and what openvrc does.

### Wire diffs found by decoding retail's PASSING op226 vs openvrc's (now fixed)
Decoded retail's winning op226 #2 with the repo's own codec
(`crates/photon-proto/examples/decodehex.rs`; the 2060-byte token fragments the datagram,
so keys 3–7 were reassembled from the continuation `egencrypt2` buffer via
`probes/frida/photon_raw.js`). openvrc was missing:
- **player props (249):** `faceTrackingVersion`=Int(1), `modTag`=Bool(false) (both omitted);
  `groupOnNameplate`="" (omitted when no group; retail sends empty string);
  `useImpostorAsFallback`=false (openvrc defaulted true).
- **game props (248):** key **4 = Int(225)** (the obfuscated "Active" enum — openvrc dropped
  it based on an older *partial* capture that missed the fragment).

All applied in `crates/vrc-net/src/config.rs` and unit tests updated. openvrc's op226 now
byte-aligns with the passing retail capture (params/values).

### But op226 still 32752 after matching every param — so the gate is NOT op226 properties
With op226 params matched, op231 params already identical, and the donor-side EAC session
equivalent (same account PUID resolved via `id2string`, `BeginSession` OK), openvrc still
gets 32752. The `GET /auth/user/eos/token` JWT is purely **account-scoped**
(`{id:usr_…, displayName, nonce, iat, exp+60s, aud/iss:VrcEosProvider}` — no session/client
claim), identical for retail and openvrc.

**Conclusion: the gate is EAC *attestation completion*, not any wire value.** A donor
`BeginSession` alone does not make VRChat's backend mark the account/session attested.
Retail completes an EAC attestation handshake (the EOS AntiCheat message loop) **at launch**
— before joining any user instance — which marks it attested; op226 then passes (the
in-instance event-66 is maintenance). openvrc never completes that handshake: it fails op226
before ever getting in-world to run event-66, and its `eac_proxy` has the
`receive_message`/MessageToServer plumbing but **never drives the loop**.

### The real next step (concrete, no longer a wall)
Make openvrc complete EAC attestation the way retail does at launch. Options to pin down:
1. Determine where retail's launch-time attestation handshake runs (a VRChat EAC backend
   service? a non-gated bootstrap instance?) by capturing retail's traffic from process
   start (attach `photon_wire.js`/`http_tap.js` at spawn, not mid-session).
2. Drive the donor's event-66 loop from openvrc: feed `ReceiveMessageFromServer` → donor →
   relay `MessageToServer` back, in whatever channel retail uses at launch, until the donor
   reports attestation complete, THEN do op231/op226.
3. If attestation requires being in-instance first, find/join a non-EAC-gated instance to
   bootstrap it, then join the target.

This is tractable and specific. The toolkit to pursue it is in place: `photon_wire.js`,
`photon_raw.js`, `decodehex.rs`, and the proven bare-retail capture rig.

## 2026-12-06 (pt5) — donor relay made BYTE-IDENTICAL to retail; op226 still 32752 → relay fully eliminated as the gate

Pulled the **real emulator source** off the donor
(`/home/user/eac-relay/vrc-eac-emulator-docs/src`, from
`github.com/VRC-Emulator/vrc-eac-emulator`) and diffed its packet + HTTP `/task`
protocol against openvrc's `eac_proxy.rs`. Then captured the donor-side
**per-slot emulator log** (`/srv/eac/slots/sN/game/eac-emulator-linux.log`, plog
verbose — it decodes every relayed call with values) for a **passing bare-retail
join** and for an **openvrc join**, and compared them line by line.

### The one real client difference found: retail does a DOUBLE Connect_Login
Retail's captured donor sequence (slot s2, test-account, in-world):
```
handshake → create_platform(product a4a57ff5…, client xyza7891…) →
AddNotifyMessageToServer → Processing Login (token1, Type 9) → Login successful 31179184 →
Processing Login (token2, Type 9) → Login successful 31179184 → begin_session
```
- **Two** `Connect_Login` calls, back-to-back (~0.76 s apart), **two independently
  minted `VrcEosProvider` tokens** (different nonce/iat), both Type 9, both
  returning the **same** PUID handle.
- **No `id2string`, no `login_status`** — retail makes neither. (openvrc had added
  both "for parity"; they were never part of retail's real sequence.)

openvrc previously did a **single** login + id2string + login_status.

### Fix applied (commit): match retail's donor sequence exactly
- `eac_proxy.rs`: added `id_token2` + `set_id_token2`; `init_session` now does
  `login(token1) → login(token2) → begin_session`, dropping id2string/login_status
  (kept behind `#[allow(dead_code)]`).
- `session.rs::ensure_eac_session`: mints a **second** `eos/token` and sets it
  (A/B toggle `OPENVRC_EAC_SINGLE_LOGIN=1` restores the old single login).

Verified on the donor: openvrc's slot log is now **structurally identical** to
retail's — handshake → create_platform (same ids) → bind → **Login ×2 (same
handle both)** → begin_session, nothing else.

### Result: op226 STILL 32752
With openvrc's leg-1 relay now **byte-for-byte equivalent to the passing retail
client's**, op226 is unchanged (32752). This is decisive:

> **The donor/EAC-relay layer is fully eliminated as the op226 gate.** Everything
> openvrc sends to the donor now matches the passing retail client exactly, yet
> op226 fails. So the gate is **not** anything openvrc sends through the donor
> (not the single-vs-double login, not id2string/login_status, not any
> create_platform/begin_session field).

### What's left (the correlation must be Photon/REST-side, not relay-side)
The remaining pass/fail difference between bare-retail and openvrc is on the
client's OWN connections, not the donor relay:
1. **op231 (AuthenticateOnce) full decode** — fully decode a *passing* retail
   op231's custom-auth params and diff against openvrc's actual op231 bytes. If
   retail carries an EOS-PUID / integrity / nonce field that correlates the Photon
   session to the EAC session, openvrc may be omitting it. (Prior "op231 matches"
   rested on a partial capture; redo it byte-exact.)
2. **op226 travel token (key 2, ~2060-byte JWE)** — confirm whether the token is
   session/EOS-bound; both fetch it from the same API+cookie, but decode/compare.
3. **Donor→Epic leg (TLS, uncaptured)** — the real `Connect_Login`/integrity
   handshake terminates at the relay chain's end (`hybridx/EOSSDKClient.dll`) over
   TLS to `*.epicgames.dev`; content-opaque, but endpoint/timing could differ.

Capture rig for the donor-side diff: emulator source at `.analysis/emu-src/`,
per-slot logs via `ssh user@donor-host 'cat /srv/eac/slots/sN/game/eac-emulator-linux.log'`.

## 2026-12-06 (pt6) — op231 custom-auth fully matched (incl. real hwid); every client-observable variable now exhausted

Captured the retail client's **exact op231 custom-auth query** (the param-216
`authGetParameters` the VRChat auth webhook reads) via a deterministic native
hook (`probes/frida/photon_sock.js`):
```
token=authcookie_…&user=usr_00000000-…&hwid=REDACTED_HWID&platform=standalonewindows&unityVersion=6000.0.67f1-DWR
```
**Same five params, same order, NO EAC/EOS/PUID/nonce field.** openvrc sends the
identical set. The only value that differed was `hwid` (openvrc generates its own
`9809…`, retail uses the real machine `bb5d6ebc…`). Set openvrc to retail's real
hwid and re-joined → **op226 still 32752**. hwid re-confirmed ruled out, now with
the real value and everything else matched.

### Why op231 can't be captured with a pure native crypto hook (confirmed)
- `PhotonEncryptorPlugin.dll` (`egencrypt2`/`egdecrypt2`) only loads on the
  **game-server** connection (world join); it does not exist at the
  NameServer/Master connect where op231 fires.
- So op231 is encrypted by Photon's **managed** AES (C#); plaintext lives only in
  managed heap. With il2cpp exports stripped, no managed method is hookable.
- `probes/frida/photon_sock.js` therefore drives a heap scan off deterministic
  native hooks (`ws2_32 recvfrom`/`WSARecvFrom`, re-scan per incoming datagram
  until found) — robust to attach timing, unlike the one-shot `auth_query.js`.
  It also taps `egencrypt2`/`egdecrypt2` for datagram ops (op226, event 66).

### Client-observable variables — ALL now matched, op226 still 32752
| variable | status |
|---|---|
| donor relay (handshake/platform/bind/**double login**/begin_session) | byte-identical (pt5) |
| op231 custom-auth (token/user/hwid/platform/unityVersion) | identical incl. real hwid (pt6) |
| op226 params (player/game props, token) | matched (pt4) |
| REST call sequence (only GET /auth/user/eos/token) | clean (pt2) |
| op231 response AuthCookie (client-received) | `{Token: authcookie_…}`, no eac field — minimal |

**Conclusion (converges with an independent analysis and all prior work):** the
op226 gate is **server-side** state. VRChat's auth webhook sets an AuthCookie at
op231 encoding the account's EAC validity *as the backend sees it*; the Photon
plugin reads it in `BeforeJoin` and returns `Fail("")` = 32752. That validity is
bound to the genuine client's session in a way a reimplemented Photon client does
not inherit, even with every observable (relay, op231, op226, REST) byte-matched.
Retail-via-donor passes because it is the genuine signed binary. The documented
paths past it are (a) a real EAC session feeding genuine integrity messages — the
retail-via-donor path, not a standalone openvrc — or (b) an unconfirmed
Photon-plugin bypass. **No further client-side matching can move op226.**

## 2026-12-06 (pt7) — WebSocket + continuous-opaque-message angles empirically closed

Two remaining "uncaptured channel" leads (pipeline WebSocket; the continuous
opaque EAC messages) run down, with new deterministic tooling:
- `probes/frida/tls_tap.js` — hooks secur32 `EncryptMessage`/`DecryptMessage`
  (native SChannel TLS plaintext, bypasses cert pinning by reading pre-encrypt /
  post-decrypt).
- `probes/frida/run.py --spawn-arg=` — pass extra argv (e.g. `--no-vr`) to a spawn.

### WebSocket / TLS — not natively capturable (confirmed)
Ran the TLS tap across a full retail session (login → in-world): **secur32
captured ZERO messages.** VRChat's HTTPS/WebSocket does not use Windows SChannel —
the pipeline/REST are managed BouncyCastle (BestHTTP) and EOS uses its own
libcurl/OpenSSL. So `wss://pipeline.vrchat.cloud` cannot be read by any native
hook; it needs a managed (il2cpp) hook, which is blocked by export stripping.
This is exactly why the pipeline evaded the local MITM (separate pinned stack).
The one feasible pipeline test (holding it live during a join, pt2) changed
nothing. NOTE: retail connects to the EAC donor **directly at its configured IP**,
bypassing any localhost tee — capture donor-side (per-slot log) instead.

### Continuous opaque EAC messages — post-op226, not the gate (confirmed)
EAC's opaque integrity messages are Photon **event 66** over the game-server
datagram connection. Captured via the egencrypt2/egdecrypt2 taps: event 66 only
flows **in-world, after op226 succeeds** (pt4 timed the first at ~3.9 s after the
op226 OK). So they are the post-join integrity heartbeat (EAC kicks you if you
stop answering), not the op226 admission gate — op226 is already decided before
the first opaque message is exchanged.

### Net
Every transport in/out of the client is now accounted for: Photon datagrams
(egencrypt2, matched), op231 custom-auth (heap/socket, matched incl. real hwid),
donor relay (byte-identical), REST (mitmproxy, clean), and now TLS/WebSocket
(managed — uncapturable natively, pipeline tested inert) and the opaque EAC loop
(event 66, post-op226). None is the op226 differentiator. The gate remains the
server-side AuthCookie EAC flag set at op231, bound to the genuine client, not
reproducible by a standalone reimplementation. Converges with two independent
analyses.

## 2026-12-06 (pt8) — signature/MethodInfo il2cpp resolution VALIDATED on the stripped build

Per the "generate known signatures so renamed/stripped exports don't matter" idea:
`probes/frida/il2cpp_dump.js` resolves managed methods by walking in-memory
`MethodInfo` structs (name-string -> MethodInfo(+0x10 name) -> +0x00 code ptr),
with **zero** reliance on il2cpp exports or decrypted `global-metadata.dat`. It
worked live on the current build (GameAssembly.dll base 0x7fff1c4a0000):
- `ProcessPipe` (WebsocketPipeline) -> RVA 0xb974d90  [1 match]
- `OnCustomAuthenticationResponse` -> 0x204bd00 / 0x9efd60 / 0x2846b60
- `OnConnectedToMaster` -> 0x2046310 / 0x216ae10 / 0x1ffc990 / 0x9efcd0 / 0x28458f0

All hooked successfully. So export stripping is NOT a wall for *instrumenting* the
genuine client — the structure-based resolver defeats it (resilient to rename/strip
forever; breaks only on a build/compiler change to the function bodies, then regen).

**Capture caveat (why 0 hits this run):** these methods fire only when VRChat
connects to master (login). The resolve scan is slow (~60 s), so the one-shot
`OnConnectedToMaster` can fire before the hook lands; `ProcessPipe` fires only on
*incoming* pipeline events (idle when the account is quiet). To actually capture:
cache the RVAs above for INSTANT hook placement (no scan), attach at/just-after a
known-good login, or spawn-attach (note: frida --spawn currently hangs VRChat at a
black screen; direct-launch `VRChat.exe --no-vr` + `--name` attach is reliable).

**Bottom line unchanged:** this is an *observability* win (we can now read the
managed auth + pipeline on the genuine client), not a *join* lever — op226 is
gated server-side. But it is the tool to finally watch op231's full AuthValues and
the pipeline plaintext directly, to rule in/out any last client-side input.

## 2026-12-07 (pt7) — EAC-session liveness & timing eliminated (keepalive + settle tests)

Pulled the **live retail donor slot log** (`/srv/eac/slots/s1/game/eac-emulator-linux.log`)
and found retail cycles the EAC session on a steady **~33 s period** for its whole
lifetime: `end_session → AddNotifyMessageToServer (re-bind) → begin_session`, with
**no re-login and no MessageToServer/attestation loop** in the log. So pt4's
"retail completes a MessageToServer attestation loop that openvrc never drives"
theory is wrong — retail drives no such loop at the donor either. What retail does
differently is keep a **continuously-renewed, always-live** EAC session; openvrc
did a single one-shot `begin_session` and never renewed.

### Change: donor EAC-session keepalive (commit 1052c4d)
- `EacProxyClient::renew_session` (end → re-bind → begin, reusing the stored PUID).
- `VrcSession` keepalive task drives it on retail's cadence
  (`OPENVRC_EAC_RENEW_SECS`, default 33), spawned once, aborted on drop.
- Verified live: the renewal cycle fires on the donor exactly like retail's
  (`Ending EAC session → Binding → Beginning → renewed`).

### Two live join tests, both still op226 32752
1. **Keepalive, normal join** (`OPENVRC_EAC_RENEW_SECS=33`): op226 fired ~4 s after
   `begin_session` (long before any renewal), fresh session → **32752**. So
   *liveness/freshness at join time is not the gate.*
2. **Pre-join settle 75 s** (`OPENVRC_EAC_PREJOIN_WAIT_SECS=75`, renew 25 s): EAC
   session established, renewed mid-wait (confirmed in the log), settled 75 s, THEN
   op231/op226 → **32752**. So *backend propagation latency is not the gate* — a
   long-lived, repeatedly-renewed session before op231 changes nothing.

### Conclusion
The donor EAC-session **liveness, renewal cadence, and settle time are eliminated**,
on top of pt5's byte-identical relay sequence and pt6's identical op231/op226. The
op226 gate is not in the EAC-relay layer at all. The remaining candidate is the
server-side correlation between the *genuine* client's EOS Connect/EAC session and
its Photon session — something a standalone relay client does not inherit. The one
still-untested client-side capture: bare-retail's **full launch→join REST sequence**
via MITM (pinbypass + mitmproxy), diffed against openvrc's, to find any
EOS/EAC-registration call openvrc omits. (Caveat: the current bare-retail PID has a
0-byte output log and could not be confirmed in-world this session, so re-verifying
bare-retail still passes op226 on the current donor is a prerequisite control.)

New env toggles: `OPENVRC_EAC_RENEW_SECS` (keepalive cadence, 0=off),
`OPENVRC_EAC_PREJOIN_WAIT_SECS` (diagnostic pre-op231 settle, 0=off).

## 2026-12-07 (pt8) — DECISIVE: the op226 gate is PER-CONNECTION, not per-account

Confirmed bare-retail **currently passes op226** on this donor: launched
`VRChat.exe --no-vr`, and `PhotonEncryptorPlugin.dll` loaded in its process —
that plugin only loads on the **game-server/world connection**, i.e. *after*
op226 succeeds. So the gate is reproducible and retail clears it right now.
(Note: retail's `output_log_*.txt` is 0 bytes yet it runs fine in-world — the
empty log is a red herring, not a stuck launch. Retail also keeps BOTH
`EOSSDK-Win64-Shipping.dll` (emulator) and `EOSSDK-Win64-Shipping.real.dll`
(real Epic SDK) mapped — a wrapper emulator.)

### The decisive concurrent test
With retail **confirmed in-world** (PhotonEncryptorPlugin loaded, same account
test-account, same donor), ran `openvrc join home` concurrently → **still op226
32752**. So the account having a live, backend-recognised, op226-passing EAC
session (via retail) does **nothing** for openvrc's separate Photon connection.

> **The EAC validity is bound to the specific client connection/session, NOT to
> the account.** This eliminates every account-level and donor-level theory: the
> op231 webhook stamps the AuthCookie EAC-valid from something **connection-
> specific** that the genuine client produces per session and openvrc never does.

### Full elimination table (what the gate is NOT)
| candidate | status |
|---|---|
| op231 custom-auth params (incl. hwid, -DWR) | matched (pt6) |
| op226 params (player/game props, token) | matched (pt4) |
| donor relay sequence (double login, begin_session) | byte-identical (pt5) |
| EAC session liveness / renewal cadence | eliminated (pt7) |
| EAC session settle / propagation time | eliminated (pt7) |
| REST client-version/unity/gameserver headers | aligned in vrc-api (matched) |
| REST endpoints (EOS token etc.) | only GET /auth/user/eos/token, matched (mitm) |
| **account-level EAC recognition** | **eliminated (pt8 concurrent test)** |

### Prime remaining suspect: the pipeline WebSocket
openvrc's `join` path (`vrc-net`) **never connects** `wss://pipeline.vrchat.cloud`
— the pipeline client exists in `vrc-api` but is only used by `feed`/`gui`, not
`join`. Retail holds an `authToken`-authenticated pipeline connection for its
whole session. If VRChat's backend treats "has a live pipeline connection for
this session" as part of marking the session an active, EAC-eligible client,
openvrc's pipeline-less join session would be stamped invalid → op226 32752.
This is the next test: give openvrc's join session a live pipeline connection
and retest op226. (The pipeline was never captured — mitm doc "Open" section —
so its role in the EAC/session handshake is genuinely unverified.)

### Pipeline hypothesis ELIMINATED (pt8 follow-up)
Held a confirmed-connected pipeline for openvrc's session (`openvrc feed`, logged
`pipeline connected host=pipeline.vrchat.cloud`) and ran `openvrc join home`
concurrently (same authcookie, same IP) → **still op226 32752**. So a live
`authToken` pipeline connection for the session does not satisfy the gate.
(Caveat: feed's pipeline is a separate process from the join; if the backend
requires same-process/same-connection correlation, two openvrc processes can't
provide it — which only reinforces the per-connection/same-process conclusion.)

### Where this leaves it (honest)
Every client-reproducible channel is now matched or eliminated: op231, op226,
donor relay, EAC liveness/timing, REST headers/endpoints, account-level EAC, and
the pipeline. The op226 gate binds EAC validity to the **genuine client's own
in-process EOS/EAC session, correlated to its Photon/login session** by a
mechanism not present on any captured wire (REST, op231, op226, pipeline all
matched). Retail satisfies it because the real `VRChat.exe` runs the EOSSDK
(emulator + `.real.dll`) in-process AND makes the Photon connection from that
same process; openvrc is a separate Rust process relaying EAC to the donor over a
WebSocket, so it cannot inherit that same-process binding. pt4's "identical
architecture" was imprecise — both use the donor, but only retail is the genuine
process that owns both the EOS session and the Photon connection.

**Viable path = co-process / ride-along:** let a genuine VRChat process own the
joining Photon connection (and thus the EOS/EAC binding), with openvrc driving or
riding alongside. A fully standalone openvrc passing op226 via the donor relay is
not supported by any evidence gathered across pt1–pt8.

### Event-66 / EAC message loop tested directly (pt8 follow-up #2)
Challenge: openvrc ignores the EAC message loop — it **does** (events.rs:393 maps
event 66 to `Ignored, payload discarded`; eac_proxy has `receive_message`/
`poll_message_to_server` but never pumps them). Tested whether that is the op226
gate by logging every incoming Photon event during a live join:
- openvrc connects to the game server (AuthenticatingOnGameServer → JoiningRoom),
  sends op226 #2, and is bounced back to master ~176 ms later → 32752.
- **Incoming events during the whole join: exactly one (code 226, 3 params). ZERO
  event 66.** The game server rejects op226 **before sending any EAC challenge.**
So the event-66 EAC message loop is **post-join** (only flows once in-world) and
is NOT the op226 gate — op226 rejects on the AuthCookie EAC bit (set at op231 by
the webhook) before any EAC message is exchanged. Driving the event-66 loop can't
help because the server never opens it for a client it rejects at BeforeJoin.
This confirms pt4's ordering empirically and rules the EAC message loop out as the
op226 gate. (Caveat unchanged: whatever validates the op231 AuthCookie bit is
server-side/per-connection and not on any captured client wire.)

### pt9 — Pipeline integrity-token challenge (NEW lead, from the il2cpp dump)

Source: full il2cpp artifacts already on this machine — a Nov-23-2026 **desktop**
dump (`~/Downloads/dump.cs`, `il2cpp.h`, `script.json`, `stringliteral.json`, a
4.8 GB `GameAssembly.dll.i64`) and a **readable, de-obfuscated mobile** Cpp2IL
decompile (`~/Development/VRChat-decomps/com.vrchat.mobile_v2026.4.10100-decrypted/
decompiled/src/Assembly-CSharp/`). VRChat name-obfuscates its own desktop assembly,
so `dump.cs` gives structure + RVAs but mangled proprietary names; the string
literals and the mobile decompile fill in the names.

**What the dump reveals — a pre-join attestation handshake over the pipeline:**

1. `NativeAppAPI` (MonoBehaviour, mobile `src/Assembly-CSharp/NativeAPI/
   NativeAppAPI.cs`; desktop `dump.cs` TypeDefIndex 1941) is the bridge the
   EAC-protected native launcher (`start_protected_game.exe`) calls into by name.
   Its names survive obfuscation because they're invoked over native IPC. Key
   members (desktop RVAs):
   - `static void RequestIntegrityToken(string requestHash,
     UniTaskCompletionSource<(bool,string)>)` — RVA `0x25BF9C0` / VA `0x1825BF9C0`.
     Game asks the launcher to mint an attestation token for a server-issued
     `requestHash` challenge.
   - `void ReceiveIntegrityToken(string integrityToken)` — RVA `0x25BF110` /
     VA `0x1825BF110`. Launcher pushes the minted token back into il2cpp.
   - siblings: `GetAuthCookieFromNativeApp()`, `PassLoginInfo()`,
     `LaunchClientToLocation()`, `ReceiveAnalyticsSessionId()`.
   => the attestation blob is minted **outside il2cpp by the EAC launcher**, bound
   to the genuine protected process. A standalone client cannot produce it.

2. The pipeline WebSocket (`wss://pipeline.vrchat.cloud`, `VRCWebSocketsManager`)
   carries a challenge event family: string literals `challenge`, `challenge-update`,
   `challenges-complete`, and `"Unknown challenge event received! Type: "`, next to
   `requestHash` and `integrityToken`. So the server pushes `challenge{requestHash}`
   over the pipeline; the client mints an `integrityToken` via `NativeAppAPI` and
   submits it; server replies `challenge-update`/`challenges-complete` and sets the
   EAC/integrity bit on the session AuthCookie that op226 BeforeJoin reads.

3. **openvrc gap (confirmed in code):** `crates/vrc-api/src/pipeline/message.rs`
   parses friend-/user-/notification-/group-/instance-queue-/content- events but has
   **no `challenge`/`challenge-update`/`challenges-complete`** variant — it drops the
   attestation challenge, never mints a token, never completes the handshake.

**Why this reconciles every prior elimination:**
- The pt8 "pipeline ELIMINATED" test was **connect-only** (`openvrc feed` held a
  socket); it never *answered* a challenge. So the pipeline was never actually
  eliminated as the attestation transport — only as a passive presence.
- Per-connection (pt8): the challenge/requestHash binds to the specific pipeline
  session, so an account being live elsewhere doesn't help openvrc's connection.
- Event 66 not the gate (pt8#2): the attestation is pre-join over the pipeline, not
  the in-world game-server EAC loop.
- EAC relay liveness/timing irrelevant (pt7): the donor relay never participates in
  the integrity-token challenge at all.

**STRONG HYPOTHESIS, not yet proven on the wire.** Still to verify: that this
challenge actually fires during a normal instance join and gates op226 (the strings
`challengeComputeTime`/`challengeIterations`/`"Challenge took {0}ms … iterations"`
hint at a possible proof-of-work variant that may be a *separate* anti-abuse
challenge — disambiguate on capture).

**Decisive next experiment (needs a live donor run — get user go-ahead first):**
frida-hook retail on the donor at `RequestIntegrityToken` (`0x25BF9C0`) and
`ReceiveIntegrityToken` (`0x25BF110`); log `requestHash` + `integrityToken` and
their timing against op226 success, and capture the pipeline frames (`challenge*`)
that bracket them. If the integrity token is minted + submitted before op226
succeeds, this is the op226 gate and the ride-along must relay the integrity-token
challenge through the donor's `NativeAppAPI`, not just the EAC session.

### pt9 CORRECTION (same day, from the de-obfuscated mobile decompile)

The readable mobile Cpp2IL decompile **falsifies the pipeline-transport half of
pt9.** `ChallengesManager : WebSocketListener<ChallengeEvent>` and its models
(`VRC.DataModel.Challenges.{ChallengeEvent,ChallengeUpdateEvent,ChallengeCompleteEvent}`)
have fields `Icon`, `ID`, `ProgressCriteria`, and `Challenge` carries `Leaderboard`,
`Participants`, `InvitedUsers`, `StartDate`/`EndDate`, `Visibility` — this is VRChat's
**social "Challenges" gameplay feature** (events/leaderboards), NOT an attestation
handshake. So the pipeline `challenge`/`challenge-update`/`challenges-complete` events
are a **red herring** for op226, and openvrc not parsing them is irrelevant to EAC.

What survives pt9:
- `NativeAppAPI.RequestIntegrityToken(string requestHash, …→(bool,string))` and
  `ReceiveIntegrityToken(string integrityToken)` are real: an attestation token minted
  by the EAC-protected native launcher, process-bound, unforgeable standalone. `requestHash`
  is just a generic nonce the caller passes in — NOT a pipeline ChallengeEvent.
- In mobile, `requestHash`/`integrityToken` appear ONLY in `NativeAppAPI.cs`; there is no
  data-model/websocket type carrying them. So the **transport of requestHash (where the
  server issues it) and the destination of integrityToken (where it's submitted) remain
  unpinned.** Candidates, unranked: the EOS AntiCheat protect-message path (`EOS_AntiCheatClient_*`),
  a REST submit, or telemetry (`platform-integrity` sits near `/analytics` in the string
  table — it may even be an analytics category, not an auth endpoint).
- Method BODIES are empty in both dumps (Cpp2IL structural only), so neither dump reveals
  the attestation algorithm or where RequestIntegrityToken is called from.

Net: the op226 gate is still the server-side EAC bit in the AuthCookie set per-connection;
the integrity-token bridge is the most concrete *client-observable* attestation primitive,
but its wiring to the join flow is not yet proven. The decisive experiment is unchanged
(hook `RequestIntegrityToken` @0x25BF9C0 / `ReceiveIntegrityToken` @0x25BF110 on the donor,
observe whether/when they fire and where the token goes vs op226) — but do NOT chase the
pipeline `challenge*` events; they're the social feature.
