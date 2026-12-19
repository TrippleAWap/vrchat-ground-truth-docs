# Client- vs web-derived `auth` token — live capability probe (2026-12-18)

Point-in-time empirical capture. Settles the open question in `vrchat-api.md` §2.5/§7:
how the two `auth`-token classes differ in **authentication gating**, **endpoint
capability**, and **rate limits**. Supersedes the inferred claims in the first cut of
§2.5 (which over-stated the gate — see §1 below).

## Method & provenance

- **Same account, both classes.** A **web/login** `auth` cookie (from a browser/API login)
  and the **client-derived** `auth` cookie read from the running retail client's jar
  (`%LOCALAPPDATA%Low\VRChat\VRChat\Cookies\Library`) — both for the same `usr_…`
  (confirmed by matching `userId` in each session's `twoFactorAuth` JWT).
- **The hwid binding is real and visible in the tokens:** the web session's 2FA JWT has
  `macAddress: ""` (empty); the client session's 2FA JWT has `macAddress` = a 40-char sha1
  hex (the install's hwid; redacted here). This matched the §2.5 prediction — but the hwid
  turns out **not** to be enforced on the REST layer (see §1).
- Probes were read-only `GET`s via Python `urllib` (no SDK), one request per cell except the
  rate ramps. Scripts live in the session scratchpad and are **not** committed; **no token
  value, EOS JWT, hwid, or userId is stored in the repo.**
- API reachable at probe time (`GET /api/1/time` → 200), even though github.com was down.

## 1. The auth gate is the `User-Agent`, nothing else

`GET /auth/user`, varying token class, `User-Agent`, the `X-*` build headers, and
`X-MacAddress`:

| Token | User-Agent | `X-*` build headers | `X-MacAddress` | Result |
|---|---|---|---|---|
| web | generic | none | — | **200** |
| client | generic | none | — | **400** `Using a client-derived token outside of client` |
| client | generic | framework only | — | **400** (same) |
| client | generic | all | correct | **400** (same) |
| client | `VRC.Core.BestHTTP` | none | — | **200** |
| client | `VRC.Core.BestHTTP` | all but framework | correct | **200** |
| client | `VRC.Core.BestHTTP` | all | correct | **200** |
| client | `VRC.Core.BestHTTP` | all | **wrong (`0`×40)** | **200** |
| client | `VRC.Core.BestHTTP` | all | **empty** | **200** |
| web | `VRC.Core.BestHTTP` | none | — | **400** `Using a web-derived token in client` |
| web | `VRC.Core.BestHTTP` | all but framework | — | **400** (same) |
| web | generic | framework only | — | **200** |
| web | generic | all | — | **200** |

**Conclusion.** The server derives a request *mode* **purely from the `User-Agent`**:
`User-Agent: VRC.Core.BestHTTP` ⟹ **client mode**, any other UA ⟹ **web mode**. The token
class must match the mode, or the request is rejected 400:

- client token in web mode → `Using a client-derived token outside of client`
- web token in client mode → `Using a web-derived token in client`

The gate is **bidirectional** (a web token is just as rejected in client mode as the reverse).
The `X-Platform` / `X-Client-Version` / `X-GameServer-Version` / `X-Unity-Version` / `X-Store`
/ `X-VRC-Client-Framework` headers and **`X-MacAddress` play no part in this gate** — a client
token works in client mode with *no* `X-*` headers at all, and with a wrong or empty
`X-MacAddress`. (The build headers are still required by *specific version-gated endpoints*
such as the `/travel` join family — see `vrchat-api.md` §4 — just not for the token gate.)

This corrects the first draft of §2.5, which claimed the full build-header set plus a
`X-MacAddress` matching the JWT were required to use a client token. Only the UA is.

## 2. Endpoint capability matrix

One `GET` each, web (generic UA) vs client (`BestHTTP` UA), each with its matching token:

| Endpoint | web | client |
|---|---|---|
| `/time`, `/config`, `/auth/user`, `/auth` | 200 | 200 |
| `/users/{me}` | 200 | 200 |
| `/worlds?n=1&featured=true`, `/worlds/favorites?n=1` | 200 | 200 |
| `/avatars?n=1&user=me&releaseStatus=all`, `/avatars/favorites?n=1` | 200 | 200 |
| `/auth/user/friends`, `/auth/user/notifications`, `/favorites?type=friend` | 200 | 200 |
| **`/auth/user/eos/token`** | **400** `This is not a web-accessible endpoint.` | **200** (mints the EOS JWT) |

**The one capability difference is `/auth/user/eos/token`: it is client-only.** A web-mode
request is refused outright (`This is not a web-accessible endpoint`; note the trailing char
is U+2024 ONE DOT LEADER, not an ASCII `.`). In client mode it returns the 60-s EOS ID token
(`vrchat-api.md` §2.3) — and it needs **only** the `BestHTTP` UA + a client token: it returns
200 with no `X-*` headers, and with a wrong `X-MacAddress`.

Everything else tested is identical across the two classes.

> **Why this matters for live-join.** The EOS token is the entry point to the EOS / EAC
> stack. A pure web/login session — the kind a headless bot mints from username+password or
> Steam — **cannot obtain one**; only a session minted inside the game client, presented in
> client mode, can. This lines up with the op226 / EAC analysis (`vrchat-join-sequence.md`,
> `../EAC_NEXT_STEPS.md`): the client-only EOS path is another expression of the same
> client-attestation gate, not a way around it.

## 3. Rate limits — a single shared bucket, not per-class

Gentle ramp of `GET /worlds?n=1&featured=true&offset={i}` (varied offset to defeat caching),
≤60 requests at ~6/s target (~2.7/s effective incl. latency), stop at first 429. Both runs
use the **same account**:

| Run | Order | Result |
|---|---|---|
| 1 | web first | web: 60 reqs, **no 429**. Then 3 s gap → client: **429 on request #1** (`Retry-After: 0`) |
| 2 | after 45 s cooldown, client first | client: 50 reqs, **no 429**. Then 3 s gap → web: **429 at #11** (`Retry-After: 0`) |

**Conclusion.** The limiter is a **single bucket shared across both token classes**, keyed on
the account and/or source IP — *not* per token class. Whichever class ramps first drains it,
and the other 429s almost immediately (the more the first drained, the sooner: 60 prior →
follower 429s at #1; 50 prior → #11). Given a fresh bucket, **either** class sails through
50–60 reads with no 429, so neither class is individually throttled harder. The bucket refills
quickly (a 45-s cooldown fully restored it; `Retry-After: 0` on the 429s).

Caveats: with one machine the per-**account** and per-**IP** hypotheses can't be separated
(same IP throughout). Only benign read endpoints were probed; write/social endpoints have
their own documented dedicated 429 shapes (`vrchat-api.md` §1.5) and weren't tested.

## 4. Exact server strings (verbatim)

- `Using a client-derived token outside of client` — 400, client token in web mode.
- `Using a web-derived token in client` — 400, web token in client mode.
- `This is not a web-accessible endpoint․` — 400, `/auth/user/eos/token` in web mode
  (trailing char U+2024).

## 5. Derivation — the class is assigned at mint time by the login `User-Agent`

Controlled A/B login test on a throwaway account: a fresh Basic-auth `GET /auth/user` per arm
(one reusable `twoFactorAuth` cookie to skip 2FA), then each minted `auth` cookie classified by
the §1 method.

| Arm | login `User-Agent` | login `X-MacAddress` | resulting token |
|---|---|---|---|
| A | `VRC.Core.BestHTTP` | *none* | **CLIENT-stamped** — client-mode 200, web-mode 400, eos 200 |
| B | generic | *none* | **WEB-stamped** — web-mode 200, client-mode 400, eos 400 |
| C | generic | random 40-hex | fresh emailOtp 2FA re-challenge (see note); not classified |
| D | `VRC.Core.BestHTTP` | random 40-hex | CLIENT-stamped (the login itself hit a 429 from this test's own volume) |

**A vs B is the clean controlled comparison** — identical but for the `User-Agent`, with
`X-MacAddress` absent in both — and it is decisive: **the `User-Agent` alone at mint time
determines the class.** `VRC.Core.BestHTTP` ⟹ client-derived, any other UA ⟹ web-derived. The
hwid is **not** the trigger: arm A earned a full client-stamped token (and minted an EOS token)
having sent *no* `X-MacAddress` at all. So "client-derived" is not a distinct key or crypto
path — it is the same login endpoint, tagged by the UA it was born under. This matches the
request-time gate (§1), which also keys on the UA only.

Note on arm C: adding a non-empty `X-MacAddress` to a *generic*-UA login whose remembered
`twoFactorAuth` cookie carries an empty `macAddress` provoked a fresh emailOtp 2FA challenge —
a hint that the login / device-recognition path *does* compare `X-MacAddress` against the 2FA
cookie's `macAddress` claim, even though the per-request REST gate (§1) ignores it. One data
point, not pursued further.

## Sources

- Live probe, this machine, 2026-12-18, against `https://api.vrchat.cloud/api/1`.
- Token-handling reference: a reference client `src/api/{mod,jar,auth}.rs`; OpenVRC
  `crates/vrc-api/src/client.rs`; `vrchat-api.md` §1.2, §2.3, §2.5, §4.
