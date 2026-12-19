# VRChat REST API reference

A clean, resource-grouped reference for the VRChat REST API — **336 operations
across 262 paths, plus 791 object schemas** — with every endpoint rendered to a
uniform template (auth, parameters, request body, responses).

Base URL: **`https://api.vrchat.cloud/api/1`**

!!! tip "Prefer an interactive view?"
    Browse the whole spec with request code samples (cURL / JavaScript / Python /
    …), example responses and a built-in **Try** button in the
    **[interactive reference](interactive.md)**. The per-resource pages below are
    the static, searchable version with our capture-confirmed annotations.

## Sourcing & status

This reference is generated from the community **[`vrchatapi/specification`](https://github.com/vrchatapi/specification)**
OpenAPI spec (the [VRChat.community](https://vrchat.community) project),
**v1.24.0, MIT-licensed**. That spec is itself reverse-engineered and
unofficial — **VRChat staff do not support the API** — so it can disagree with
the live server, and values it hasn't pinned down are marked `Unknown` (its own
gap marker, preserved here).

Two tiers of confidence appear in these pages:

| Marker | Meaning |
| --- | --- |
| ✅ **capture-confirmed** | We independently observed this endpoint on the wire (MITM / live capture) — it agrees with the spec. |
| *(unmarked)* | Straight from the community spec v1.24.0. Reliable, but not independently re-verified here. |
| `Unknown` | The spec's marker for a field/value it has not pinned down. A genuine, labelled gap. |

No endpoint is half-documented: every operation lists its auth, parameters,
body and responses, and every field has a type. Where the underlying data is
unknown, it is **labelled**, never silently omitted.

## Transport essentials (capture-confirmed)

- **User-Agent is mandatory** and gates behaviour. The game client sends
  `VRC.Core.BestHTTP`; any other UA is treated as a web client. See
  [client-derived vs web-derived tokens](../protocol/vrchat-api.md#25-client-derived-vs-web-derived-auth-tokens).
- **Auth** is a cookie (`auth=authcookie_…`), or `Authorization: Basic` for the
  initial login, plus a `twoFactorAuth` cookie after 2FA. Schemes in the spec:
  `authCookie`, `authHeader`, `twoFactorAuthCookie`.
- **Errors** come back as `{ "error": { "message": "...", "status_code": N } }`.
- **Rate limits** are a shared per-account/IP bucket; back off on `429`.

Full transport/auth detail and our capture provenance live in the
[VRChat REST API research notes](../protocol/vrchat-api.md).

## Resources

| Resource | Ops | |
| --- | --: | --- |
| [Authentication](authentication.md) | 33 | login, 2FA, device flow, sessions |
| [Users](users.md) | 37 | profiles, search, tags, groups, persistence |
| [Friends](friends.md) | 6 | friend list, status, boop |
| [Worlds](worlds.md) | 22 | worlds, instances-of-world, publish, ratings |
| [Avatars](avatars.md) | 14 | avatars, select, impostors |
| [Instances](instances.md) | 14 | instances, short names, announcements |
| [Groups](groups.md) | 55 | groups, members, roles, bans, posts |
| [Favorites](favorites.md) | 10 | favorite groups and items |
| [Invite](invite.md) | 11 | invites, requests, responses |
| [Notifications](notifications.md) | 13 | the notification feed |
| [Player moderation](playermoderation.md) | 5 | block/mute/etc. |
| [Files](files.md) | 21 | asset/file upload & download |
| [Economy](economy.md) | 39 | subscriptions, licenses, balances |
| [Inventory](inventory.md) | 18 | owned items |
| [Prints](prints.md) | 5 | photo prints |
| [Props](props.md) | 5 | props |
| [Calendar](calendar.md) | 13 | group calendar events |
| [Jams](jams.md) | 5 | world jams |
| [Miscellaneous](miscellaneous.md) | 13 | `/config`, `/time`, permissions, badges |
| [Schemas](schemas/a-c.md) | 791 | all object definitions (A–Z) |

## Capture-confirmed additions missing from the community spec

Our own captures document two endpoints the community spec (v1.24.0) does **not**
contain — both central to the game client's join flow:

- **`GET /auth/user/eos/token`** — mints the short-lived EOS ID token (client
  mode only). See [research notes §2.3](../protocol/vrchat-api.md).
- **The `/travel/…` join-token flow** — `POST /travel/{location}/request` then
  `GET /travel/{location}/token`, yielding the Photon join JWE. See
  [join sequence](../protocol/vrchat-join-sequence.md) and
  [research notes §4](../protocol/vrchat-api.md).

If you contribute these upstream, follow the spec repo's
[contribution rules](https://vrchat.community/contributing) (secrets and
personal data removed).

## Attribution

Endpoint and schema data © the VRChat.community contributors, used under the
MIT License from [`vrchatapi/specification`](https://github.com/vrchatapi/specification)
v1.24.0. "VRChat" is a trademark of VRChat Inc.; this is unofficial
interoperability documentation.
