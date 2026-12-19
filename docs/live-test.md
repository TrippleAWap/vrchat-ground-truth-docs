# Live test: running `openvrc selftest` against the real service

This is the procedure for the first runs of OpenVRC against VRChat's real servers. Everything
up to this point was tested only against localhost fakes and spec vectors. Some open questions
(the `SPEC-GAP` comments in the code, listed at the end) can only be settled by a real run.

You do every step yourself, with your own account, on your own machine. OpenVRC never creates
accounts and only ever uses the session you logged in with. The only value it generates is the
random hwid (see below).

## Before you start

- **Use a fresh account that you create yourself** on <https://vrchat.com>. Do not use your main
  account. A third-party client may break VRChat's Terms of Service, and an account used for
  testing can be restricted. Finish the account setup in the browser (e-mail verification,
  2FA if you want it) before you log in with OpenVRC.
- **Join only an instance you control**, for example an *Invite* instance you opened yourself
  in the official client or on the website. Do not test in public instances or in other
  people's instances.

## 1. Fill in the config

Copy `crates/openvrc/openvrc.example.toml` to `openvrc.toml` in the directory you will run
from. Put the real values in `config.local.toml` next to it. That file is merged on top and
gitignored. Never commit it and never send it to anyone.

Version values must match the official client. The User-Agent, platform and Photon library
version default to the official values. Take the others from **your own official client
install**. If you cannot find one, leave it unset: the selftest then reports it as missing and
skips the live part. Do not guess or make up a value.

The hwid is random. OpenVRC generates one on first run and keeps it in `openvrc.hwid` next to
the config, unless `identity.hwid` is set.

| Key | What it is | Where it comes from |
|---|---|---|
| `api.user_agent` | User-Agent for API and pipeline requests | default `VRC.Core.BestHTTP`, the official client's |
| `identity.client_version` | VRChat client version string | your own client's version/build line in its `output_log_*.txt` |
| `identity.platform` | e.g. `standalonewindows` | default `standalonewindows` |
| `identity.unity_version` | Unity version string | the Unity version in your own client's `output_log_*.txt` header |
| `identity.hwid` | the id sent as `hwid` / `X-MacAddress` | default: random, generated once into `openvrc.hwid` |
| `photon.app_id` | Photon AppId | your own client's configuration |
| `photon.app_version` | Photon AppVersion (op 231 param 220) | your own client's configuration |
| `photon.library_version` | Photon client library version, `a.b.c.d` | default `5.1.17.0` (captures of the official client) |

On Windows, the official client's logs are in
`%USERPROFILE%\AppData\LocalLow\VRChat\VRChat\output_log_*.txt`.

Leave these optional settings at their defaults for the first run:

- `photon.region`: unset, so the region comes from the API instance lookup.
- `photon.name_server`: unset.
- `join.lookup_instance`: on.
- `api.send_client_headers`: off.

## 2. Log in

```sh
openvrc login            # prompts for username, password and 2FA code
openvrc me               # shows your user: checks the saved session
```

The session is saved to `openvrc.session.json` next to the config. That file holds your login
cookie. Never send it to anyone. `openvrc logout` ends the session on the server and deletes
the file.

## 3. Offline selftest

```sh
openvrc selftest --log selftest/offline.log
```

This checks two things:

- **CONFIG**: every identity value is set and none is still a `REPLACE_ME` placeholder.
- **SESSION**: the saved session is valid (`GET /auth/user`).

Nothing is sent to Photon. Fix any `FAIL` row before you go on.

## 4. Live selftest

Open an Invite instance of a world yourself. Copy its location, which looks like
`wrld_…:12345~private(usr_…)~region(eu)`. Then run:

```sh
openvrc -v selftest --join 'wrld_…:12345~private(usr_…)~region(eu)' --duration 60s --log selftest/run1.log
```

Quote the location in the shell. The selftest does the following:

1. It runs the offline checks again. If one of them fails, it skips the live part.
2. It runs one join, in the order of client-behavior.md §2.1:
   - the API instance lookup, which gives the Photon region before anything goes to Photon;
   - NameServer AuthenticateOnce;
   - JoinGame #1 on the Master;
   - the join token fetch;
   - JoinGame #2 on the GameServer;
   - the post-join raises (`{244:34}`, 202, the sync request).
3. It stays for `--duration` (60 s by default).
4. It quits: it disconnects with no Leave and no Master reconnect.
5. It evaluates the checklist rows it can see from our side:
   - `F4`, `F5`, `F9`–`F15`, `F20`, `F24`, `F25`, `F29`, `F30`;
   - `ORDER` (the join order and the region source);
   - `QUIT` (the quit path).

   Transport-internal rows (GCM layout, nonces, pings, …) are reported as `n/a`. The loopback
   tests cover those.

Ctrl-C ends the stay early. A second Ctrl-C skips the clean disconnect.

The exit status is non-zero if any row is `FAIL` or if the live join failed.

## 5. Where the output goes

The selftest writes three files:

| File | Content |
|---|---|
| `selftest/run1.log` | the trace: one JSON object per line, for every API call, region choice, op 231, JoinGame, raise, leave and disconnect our client made, with timestamps. It also includes the Photon/vrc-net debug log lines (e.g. `first encrypted datagram received`, `datagram encryption active`) |
| `selftest/run1.report.json` | the offline rows, the live outcome and every checklist row, with status and detail |
| `selftest/run1.report.txt` | the same report as text (also printed to stdout) |

With `-v`, the console shows debug output too. `-vv` shows trace output, which includes
transport details and is much louder. `RUST_LOG` overrides both.

Some values are redacted before anything is written:

- the `auth` cookie, the hwid and your user id (`usr_…`);
- the join token (JWE): only its length and a fingerprint are kept;
- `authcookie_…` and `eyJ…` strings in log lines.

The custom-auth query keeps its keys and order (`token=<redacted>&user=<redacted>&hwid=<redacted>&platform=…&unityVersion=…`).

## 6. What to send back

Send these files:

- the three files from step 5, for each run;
- the console output of the run, if anything looked odd (copy it from the terminal);
- a note saying whether the official client could see the OpenVRC user in the instance, and
  for how long.

Read the files before you send them. They are redacted, but they still contain the world id,
the instance name and the region. **Never send** `config.local.toml`, `openvrc.session.json`,
your password, 2FA codes, or files from the official client's install. Memory dumps and key
material are not wanted either.

If a run fails, send the files anyway. Then do not run it again until the failure has been
looked at.

## Open SPEC-GAPs that only a live test or capture can resolve

These gaps cannot be closed from public sources or with localhost fakes. For each one, the list
gives what OpenVRC does now and what in a selftest run shows the answer.

1. **GCM key source** (client-behavior.md §5.1, §8 gap 2).
   - *Now:* `EncryptionData[1]` from the NameServer auth response is used unchanged as the
     AES-256-GCM key. VoxTrace instead claims the client generates the key.
   - *Live answer:* `F20` passes, and the trace has `first encrypted datagram received` without
     later decrypt or tag-failure warnings. Then the key source is right. If the Master
     connection times out right after the first encrypted datagram, the key source is wrong.
     Related, also only verifiable live:
     - whether randomized initial sequence numbers apply in mode 13 (§5.3);
     - the encrypted fragment length (photon-transport.md §9.3; A1's remaining gap on resends
       of commands already sent plain).
2. **Join token path** (client-behavior.md §2.4, §8 gap 1; vrchat-api.md §4).
   - *Now:* `GET /instances/{location}/join`, with `version` copied into room key 3.
   - *Live answer:* the `join_token` trace entry is `ok: true` and `F10` passes. An API error
     there (404/403) means the path or method differs.
   - Whether the GameServer accepts the token shows as JoinGame #2 succeeding. "Invalid join
     token." in the error means it does not.
3. **Region mapping** (vrchat-photon.md §1 "Region"; client-behavior.md §2.2).
   - *Now:* the region comes from `Instance.photonRegion`, then `region`, then the location
     tag. It is sent verbatim as op 231 param 210.
   - *Live answer:* the `instance_lookup` entry shows the `photonRegion` the API returned, and
     the `authenticate` entry shows what was sent. If AuthenticateOnce fails with
     `InvalidRegion`, or the Master address is in an unexpected region, the API and Photon
     tokens differ (e.g. `us` vs `usw`). Then rerun with `photon.region` set to the right
     token, and report both values.
   - Untested: what the official client sends when the region changes between joins. OpenVRC
     disconnects without a Leave and re-authenticates.
4. **Init details** (client-behavior.md §2.3, §8 gap 6; photon-transport.md §6.1).
   - *Now:* the Master/Game init is `POST /?init=&app=…&clientversion=<library_version>&protocol=GpBinaryV18&sid=…&`
     with the token as a Protocol18 string body, queued as reliable sequence 1.
   - *Live answer:* the Master answers the init with an Authenticate response. In the trace,
     the `authenticate` entry has no error and is followed by `join_game` on the Master. If
     the Master connection is dropped right after the init, the init form is wrong.
   - Still open: the meaning of `sid` bit 0 (31 vs 30), and room keys 3–7.
5. **Quit sequence** (client-behavior.md §2.7; `VrcSession::shutdown`).
   - *Now:* quitting disconnects with no Leave (op 254), the way LoadBalancingClient's
     `Disconnect()` does.
   - *Live answer:* `QUIT` passes, and the official client sees the player leave promptly. A
     capture of the official client quitting would settle whether it sends op 254 first.
6. **Other gaps the selftest only touches:**
   - the 2026 game client's full API header set (`send_client_headers`, §8 gap 4);
   - event 12 and voice cadence (§8 gap 5);
   - the mapping of `clientDisconnectTimeout` onto the transport;
   - transport `highestReceivedAck` with randomized sequences (photon-transport.md §9.3).
