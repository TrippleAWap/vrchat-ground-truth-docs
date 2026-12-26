# VRChat EasyAntiCheat — client internals (module, crypto, driver)

**Status: reverse-engineered from the shipped Epic/EAC binaries** (static disassembly plus
behavioural notes), late 2026. This is the "below the wire" half of EAC: where
[Anti-cheat on the wire](vrchat-eac.md) documents the Photon **event-66** relay, this note
documents the native client the relay carries — the encrypted module, its obfuscation VM, the
message cipher, the EOS SDK API, and the kernel driver's process protection. The structured
facts live in `docs/formats/vrchat-eac-module.hpp` (`vrc_eac_module`); this note is the narrative and
the provenance.

> **Scope.** This is defensive/architectural documentation: what EAC is and how its formats and
> protections are built. It deliberately contains **no bypass, injection, or patch tooling** —
> no injection recipe, no handler patch bytes, no driver-evasion steps. The upstream research
> ([THEBOSS9345/vrchat-eac-research](https://github.com/THEBOSS9345/vrchat-eac-research)) also
> records attack attempts; those are out of scope here. The parts folded in are the ones that
> describe the system — and, notably, the ones that explain *why* the easy attacks don't work.

**Sources.** `THEBOSS9345/vrchat-eac-research` `docs/formats/eac_{module,launcher,kernel,vm,crypto,protocol}.hpp`
and `injector/EAC_RESEARCH_NOTES.md` (ADA disassembly, 2026-12-25/26); an ADA analysis database over
the retail install (42 PE binaries, Unity `6000.0.67.8721519`). Binary identities:

| Binary | Identity |
| --- | --- |
| `easyanticheat_x64.eac` (encrypted module) | sha1 `7fece7302bb22df8240b77f7a5d71a6facafa7be` |
| `eac_module_decrypted.dll` (`a.dll`, mapped) | sha256 `16759e94c2014b69699a918f77a0b5c442a7627c225f0016a1774c2f24eec104`, base `0x180000000` |
| `EOSSDK-Win64-Shipping.dll` | 19,548,600 bytes, Epic Games, signed, base `0x180000000` |
| `start_protected_game.exe` | 3,993,896 bytes, Epic Games, signed, base `0x140000000` |

Two modules share image base `0x180000000`, so an address only means something with its module:
`0x180666xxx` = EOSSDK; `0x1800Fxxxx` / `0x1822xxxxx` = the decrypted module; `0x140xxxxxx` = the
launcher. The EAC Settings product id is `a4a57ff548934dbeba0cc7c62cdf9f34` (the same EOS product id
the client uses at `create_platform`, see [the wire note](vrchat-eac.md)); deployment id
`76151011566a4757ae955b380b05c378`.

The decrypted-module/crypto/VM facts are labelled **"build 1596"** in the upstream research, while the
ADA install and the Photon AppVersion are the 1936 era. It is **[uncertain]** whether 1596 is a client
build, an EAC module version, or a typo; the addresses are pinned to the SHA-listed dumps regardless.

## Components and launch chain

EAC-on-EOS ships as four binaries plus the EOS SDK:

- `launch.exe` (Steam) → `start_protected_game.exe` (the EAC launcher) → `VRChat.exe` (the game).
- `start_protected_game.exe` validates and decrypts the `.eac` module, maps it, and loads the kernel
  driver `EasyAntiCheat_EOS.sys` via the Service Control Manager before creating `VRChat.exe`.
- `EasyAntiCheat_EOS.exe` is the usermode service; `EasyAntiCheat_EOS_Setup.exe` is the installer
  (it imports TPM Base Services — `Tbsi_GetDeviceInfo` — so hardware attestation is plausible).

Usermode ↔ kernel communication uses one `DeviceIoControl` call site in the launcher
(`start_protected_game.exe` VA `0x1400E3B23`) and four named global objects:
`Global\EasyAntiCheat_EOSBin`, `…EOSEventDriver`, `…EOSEventGame`, `…EOSEventModule`. Service names are
`EasyAntiCheat_EOS` / `EasyAntiCheat_EOSSys` ("Easy Anti-Cheat Service (EOS)"); state lives under
`Software\EasyAntiCheat_EOS`.

The launcher branches on Wine (it probes the `wine_get_version` export of `ntdll`) and takes a `dlopen`
path there instead of native PE mapping. The EOS SDK honours `EOS_USE_ANTICHEATCLIENTNULL=1` to run the
AntiCheat **null client** (local EAC off); online, the instance server rejects a null client (observed
~30 s to kick), because the continuous attestation never completes.

## The `.eac` container and decrypted module

The on-disk container begins with magic `0xA7D57E0A` (stored little-endian `0A 7E D5 A7`) and a 64-byte
header whose leading 60 bytes are lower-entropy (5.97 bits/byte) than the encrypted payload that follows
(7.96 bits/byte). The launcher decrypts it and hands its PE loader (`sub_140016280`) a buffer descriptor
`{uint8_t* data, uint64_t size}`; the loader checks `MZ`/`PE` and maps the image.

The mapped module exports as `a.dll` with five VM-protected thunks (`a`–`e`) and imports only
`KERNEL32.dll` and `ADVAPI32.dll`. It is ~35.5 MB because its `.data` section (RVA `0x108000`) is ~33 MB
of VM bytecode/data. Its `.rdata` holds the crypto constant pool (below). The operator-facing strings in
`.rdata` name the checks that can fail — debugger present, forbidden kernel modification, patched boot
loader, "cannot run under Virtual Machine", DSE disabled, kernel debugging enabled, DotLocal redirection —
and the code-signing-chain errors ("Unknown driver certificate publisher: '%s'", …) that back its refusal
to load a driver or DLL it cannot verify.

## The dispatch VM

EAC hides the module's control flow in a dispatch VM: **no handler address is stored**. An entry stub
saves the GPRs, loads a per-site magic constant, computes the first handler address, and jumps; each
handler computes the next and jumps. A disassembler therefore sees disconnected blocks with empty
xrefs/callees.

A handler address is a linear function of a *mixed* key, mod 2⁶⁴:

```
mixed = finalise(arg)                 # golden-ratio/murmur finaliser (multiplier 0x61C8864680B583EB)
addr  = const1 - const2 * mixed       # const1/const2 are per-call-site
```

The exact finaliser is not fully recovered (it is more than one multiply; `arg * golden_ratio` alone does
not reproduce the observed `mixed`), but the **linear step is verified end-to-end** against one recovered
chain — `const1 = 0x67B75FB8818F800A`, `const2 = 0x0A16A6E7C5940049`, `mixed = 0x6BF6B4422677BF78` →
`0x18009E6D2` (`sub_18009E6D2`, a real function); the header asserts this at compile time. Feeding the
recovered key through the dispatcher yielded 16 valid handlers.

**Anti-tamper is load-bearing.** `sub_18003023C` does not merely check integrity and branch — it runs an
RSA modular exponentiation (`sub_18000DC82`, `base^exp mod mod`) and feeds the *result* into the next
computed jump. Faking a "success" return derails the VM into an invalid address and crashes it; the RSA
modulus global (`0x1822A38F8`) is zero on disk and filled by the module's genuine init. Integrity checks
here cannot simply be stubbed out.

## Message crypto: AES-256-GCM (software)

Message protection is **standard, software, table-based AES-256-GCM**. Both the forward and inverse AES
tables are present (so encrypt and decrypt) plus the GHASH reduction constant (`…00 e1`), i.e. an AEAD.
The tables were located byte-for-byte in the module's `.rdata`; because the VM computes their pointers
arithmetically, none of them has a static xref. There is **no hardware crypto** anywhere in the 35 MB
image (`AESENC`/`AESDEC`/`AESIMC`/`AESKEYGENASSIST`, `PCLMULQDQ`, `SHA256RNDS2` all count zero), so AES
and GHASH are pure software. SHA-256/SHA-512/MD5 init constants are in the same pool (SHA-256 is the
likely per-session-key KDF). Ruled out: **not** ChaCha20-Poly1305 (no "expand 32-byte k" constant); the
readable `…AES-…-GCM…` strings near `0x180104A63` are TLS ciphersuite names from an embedded TLS stack
(the backend HTTPS), not the blob cipher.

## EOS SDK AntiCheat API and the `ProtectMessage` envelope

VRChat protects messages through the EOS SDK AntiCheat Client API. The exported C functions
(`BeginSession` `0x180666990`, `ProtectMessage` `0x180666E00`, `UnprotectMessage` `0x180666E80`, …) are
thin wrappers over `Epic::OnlineServices::FAntiCheatClient`: each validates its arguments and makes one
indirect vtable call into the EAC module (which runs the AES-256-GCM above), returning `10`
(`EOS_InvalidParameters`) on a bad argument.

The API has **two distinct message paths**. The anti-cheat protocol's own messages travel the
**AntiCheat message channel** — `AddNotifyMessageToServer` registers the outbound-blob callback,
`ReceiveMessageFromServer` takes the inbound one — and that is what the Photon **event-66** blob carries
(`vrc_eac::EacBlob`). `ProtectMessage`/`UnprotectMessage` are a *separate* pair that seal arbitrary **game**
payloads; their output is an AEAD envelope — ciphertext the length of the plaintext, then a **16-byte GCM
tag** (`GetProtectMessageOutputLength` returns `plaintext_len + 16`).

How the two relate is **[uncertain]**: the upstream research saw the same `0x14`-byte prefix
(`vrc_eac::EacBlobPrefix` — `02 00`, a `kind` byte, a per-session tag) on event-66 blobs, so they likely
share the module's AES-256-GCM machinery and the server-negotiated session key. But the smallest event-66
blobs are 24 bytes — only 4 bytes past that prefix — so they cannot hold a 16-byte GCM tag and are not full
AEAD envelopes (the larger blobs carry a length field at `0x18`; see the [wire note](vrchat-eac.md)). So the
AES-256-GCM AEAD shape describes `ProtectMessage` output and the larger protected messages, not necessarily
every event-66 blob.

**The hard limit (a defensive property).** `.rdata` error strings — `…ProtectMessageSessionKeyRequired`,
`…ProtectMessageInitializationFailed`, `…ClientProtectionNotAvailable` — show that `ProtectMessage` needs
a **per-session key established during an authenticated `RegisterClient`/`BeginSession` handshake** with
the EAC backend. The key is not a static client secret and not purely client-derivable, so even a correct
AES-256-GCM implementation cannot forge a blob a VRChat server will accept without a live session. This is
the same boundary the [wire note](vrchat-eac.md) reaches from the Photon side (the op-226 join gate and
the continuous event-66 attestation): understanding the cipher does not remove the need for a genuine,
attested session.

## Kernel driver process protection

Once `EasyAntiCheat_EOS.sys` protects `VRChat.exe`, external tampering with the game process is refused:
`WriteProcessMemory` returns `ERROR_NOACCESS` (998) and `NtMapViewOfSection` returns `STATUS_ACCESS_DENIED`
(`0xC0000022`); remote-thread, thread-context and APC paths are likewise blocked. Protection follows the
launch chain: the driver protects the launcher's **child**, so the game process is protected from creation
(a `CREATE_SUSPENDED` start opens no window), while the launcher itself is not.

Two behavioural facts are worth recording because they bound what is possible:

- **Signature enforcement.** The module validates code-signing chains and refuses modules it cannot
  verify; an unsigned or untrusted DLL does not load into the game process.
- **Clean respawn.** If `start_protected_game.exe` sees an unauthorised module in the first game process,
  it re-launches `VRChat.exe` clean (observed even with the EAC service stopped, so the respawn logic is
  in the launcher itself). The launcher starts the game with creation flags `0x04000400` and a
  `--startup-begin-ts=<n>` command line. A `VRChat.exe` started directly (not through the launcher) runs
  **offline only** ("Can't Travel").

Together these are why local module patching does not survive into an online session, and why the only
paths the wire-side evidence leaves open are co-process / ride-along ones (see
[the wire note](vrchat-eac.md)).
