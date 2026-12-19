# EAC Donor via WSL2 — architecture, pipeline, and findings

This documents the concrete attempt to produce **real, valid EAC/EOS sessions**
for OpenVRC by running the *real* VRChat client + EasyAntiCheat inside WSL2
(Linux + Proton/Wine) as a "donor", and tunnelling the EAC message pipe back to
OpenVRC. It complements the idealized [EAC_PROXY_ARCHITECTURE.md](EAC_PROXY_ARCHITECTURE.md);
this file records what the real mechanism is and where it is actually blocked.

> Status (2026-11-23): **WSL2 is the wrong environment.** The donor VRChat.exe
> cannot launch under WSL2 because EAC's launcher detects the Hyper-V hypervisor
> and aborts with "Cannot run under Virtual Machine." Upstream's real fix is
> **VMware with `hypervisor.cpuid.v0 = "FALSE"`** (VMM-level CPUID hiding), which
> WSL2/Hyper-V cannot provide — so this is an environment problem, not a flaw in
> the approach. Our hand-rolled CPUID patcher defeats 1 of ~25 check-sites and is
> incomplete. See [§5.3](#53-how-upstream-actually-solves-anti-vm-we-were-in-the-wrong-hypervisor)
> and [Options](#6-options).

---

## 1. Why this approach

The Photon `BeforeJoin` plugin (op 226) rejects any join whose AuthCookie is not
stamped as attestation-valid for the platform (retCode 32752). On PC that stamp
comes from **EasyAntiCheat (EAC) over EOS** — a token produced by native code
running locally. Unlike mobile attestation (Play Integrity / App Attest, which
are signed by hardware keys we cannot forge — see
`memory/mobile-attestation-landscape`), the EAC signer **runs on the local
machine**. So if we run the *real* EAC and let it talk to Epic/VRChat normally,
it emits *genuine* tokens. No cryptographic forgery is involved; we are running
the real signer, just headless and on a donor we control.

The donor does **not** need VRChat to render. We only need EAC to initialize and
establish its session, and the host shim to expose that pipe. This is what keeps
the cost (CPU/GPU/mem) low relative to running the full game.

## 2. Components

```
  Windows (host)                         WSL2 Ubuntu (donor)
  ──────────────                         ───────────────────
  OpenVRC                                Proton/Wine prefix (compatdata/438100)
   └─ crates/vrc-net/src/eac_proxy.rs      └─ launch.exe (EAC launcher)
        EacProxyClient                          └─ start_protected_game.exe (EAC bootstrap)
        connects ws://127.0.0.1:7777               └─ VRChat.exe  ← protected process
                   │                                     ├─ EAC image (/memfd:, VMProtect-packed)
                   │  WebSocket (7777)                   └─ version.dll  ← HOST SHIM (donor side)
                   │  HTTP      (7778)                         hooks UnityMain, runs real EOS,
                   └─────────────────────────────────────────  serves 7777/7778 to OpenVRC
```

- **`version.dll` (host shim)** — our build of the vrc-eac-emulator *host*. Wine
  force-loads it into every process via `WINEDLLOVERRIDES=version.dll=n,b`; in
  VRChat.exe it hooks `UnityMain`, drives the real EOS SDK, and serves the EAC
  message pipe on TCP **7777** (WebSocket) + **7778** (HTTP).
- **The guard** (`tools/eac_mprotect_guard.py`, from VRC-Emulator/vrc-eac-emulator)
  — launches the donor and, once EAC is live, patches EAC's in-memory image so
  `version.dll` survives:
  - **mprotect wrapper** → redirected to a code-cave stub that lets the host
    shim's own `mprotect` calls through (EAC otherwise re-locks/wipes the DLL
    header to `!= "MZ"`).
  - **violation report entry** → overwritten with `xor eax,eax; ret`
    (`31 c0 c3`) so EAC's integrity-violation report is a no-op.
  It finds the EAC anchors by unique byte signatures (`MPROTECT_SIGNATURE`,
  `REPORT_HELPER_SIGNATURE`) in the `/memfd:` executable regions.
- **The anti-VM patcher** (`antivm.py`) — continuously scans EAC processes,
  freezes each (`SIGSTOP`), finds the CPUID `0x40000000` (hypervisor-vendor)
  check in the live `/memfd:` image, flips its `ja` (`0x77`) to `jmp` (`0xEB`),
  and resumes (`SIGCONT`). This defeats **one** of EAC's VM checks (see §Findings).

## 3. Host-side (OpenVRC) wiring

`crates/vrc-net/src/eac_proxy.rs` already implements `EacProxyClient`, which
connects to `ws://127.0.0.1:7777`. Packet IDs (shared with the host shim):

| ID | Name | Direction |
|----|------|-----------|
| 0 | Handshake | both |
| 2 | CreatePlatform | host→client |
| 3 | InitializeEos | host→client |
| 4 | BeginSession | client→host |
| 5 | NotifyMessageToServer | host→client |
| 6 | ReceiveMessage | client→host |
| 7 | EndSession | client→host |

`OPENVRC_EAC_DISABLE=1` turns off the junk mock-token path in the client; set it
in production so we never send a bogus `eac_token`.

## 4. Running the donor (WSL2)

Scripts live in the session scratchpad (`scratchpad/`) and are staged into WSL at
`/home/user/eac/`. Donor install is at
`/home/user/.local/share/Steam/steamapps/common/VRChat` with Proton-GE at
`…/common/Proton - GE` and the prefix at `…/compatdata/438100/pfx`.

**Preconditions that bite (hard-won):**

1. **`ptrace_scope` must be 0.** The patcher/guard write another process's
   `/proc/<pid>/mem`; they are *not* ancestors of the game, so with the default
   `ptrace_scope=1` every write is `EPERM`. Set `sysctl -w kernel.yama.ptrace_scope=0`
   (root). **`wsl --shutdown` resets it to 1** — re-apply after any shutdown, or
   the patcher silently fails and the VM popup returns.
2. **`XDG_RUNTIME_DIR` must exist** (e.g. `/tmp/xdg-$(id -u)`) or `wineboot` hangs.
3. **`MSYS_NO_PATHCONV=1`** when invoking `wsl.exe` from Git Bash, or `/mnt/c`
   paths get mangled. Prefer staging scripts into the WSL FS and running them
   there; piping script text through `wsl.exe … 'cat > f'` can inject encoding
   artifacts, so `cp` from `/mnt/c` inside WSL instead.
4. **Display:** WSLg provides a working X server at `:0` (`xdpyinfo` succeeds).
   The `your 131072x1 screen size is bogus` warning is a harmless WSLg quirk.
5. **No stale wine.** Each aborted run leaves a wineserver + a full set of wine
   system processes (services/plugplay/lsass/rpcss/explorer). They accumulate and
   block the next launch (single-instance lock). Kill them (or `wsl --shutdown`,
   then re-apply ptrace_scope) between runs.

**`find_game_pid` (guard) rewrite.** Upstream matches the game by
`argv[0] == "Z:"+winpath` + `WINEPREFIX`; neither translates cleanly under our
Proton setup, so it returned "game process not found". It is replaced to match
the process by **`comm == "VRChat.exe"`** (wine sets `comm` to the exe basename,
≤15 chars) **and** the presence of a large (≥1 MiB) `r-xp` `/memfd:` region
(the EAC image). Note: `version.dll` alone is not a discriminator — it is loaded
into *every* wine process — and small `/memfd:` regions exist in many wine
system processes, so the ≥1 MiB size filter matters. (Beware: `awk` does not
parse `0x…` hex; compute sizes in Python.)

## 5. Findings

### 5.1 The anti-VM wall (current blocker)

EAC's launcher aborts before VRChat.exe ever spawns. A scan of the live EAC
`/memfd:` image in `start_protected_game.exe` (`scratchpad/cpuid_scan.py`) found
**25 `cpuid` sites**, including:

| Leaf | Meaning | Count | Patched? |
|------|---------|-------|----------|
| `0x40000000` | hypervisor vendor id ("Microsoft Hv") | 1 | ✅ `ja`→`jmp` by `antivm.py` |
| `0x1` | feature flags incl. ECX[31] hypervisor-present | 4 | ❌ |
| `0x80000000`–`0x80000008` | extended leaves (brand string etc.) | 5 | ❌ |
| `0x7`, `0x4`, `0xd` | structured/cache leaves | 3 | n/a |
| obfuscated (`leaf=?`, computed/VMProtect) | unknown | 10 | ❌ |

With **only** the `0x40000000` site patched, the "Cannot run under Virtual
Machine" popup **still appears** — so at least one other site (a `leaf 1`
hypervisor-present test and/or one of the 10 VMProtect-obfuscated sites) is the
real gate. The fundamental constraint:

- WSL2 runs under **Hyper-V**, so `CPUID.1:ECX[31]` (hypervisor-present) is set
  and `CPUID 0x40000000` returns a hypervisor vendor.
- The host CPU is **AMD Zen+ (Ryzen 5 2500X)**, which has **no user-mode
  CPUID-faulting** — the guest cannot make CPUID lie at the hardware level. The
  only lever is patching EAC's *code* that reads CPUID, site by site.
- EAC is **VMProtect-obfuscated**: 10 of 25 sites have no plain `mov eax,imm;
  cpuid` preamble, so a static signature patch is fragile and may be incomplete.

Per the Fortnite-AC notes, EAC's VM detection here is **environmental** (CPUID),
not timing-based, so in principle it is all patchable — but doing so reliably
means neutralizing every hypervisor-revealing CPUID site, including obfuscated
ones, which is a non-trivial dynamic-RE effort.

### 5.3 How upstream actually solves anti-VM (we were in the wrong hypervisor)

The upstream `VRC-Emulator/vrc-eac-emulator` **does not patch the CPUID sites at
all.** Its `SETUP_GUIDE.md` (marked outdated but still the only anti-VM guidance)
says the Linux side must run in **VMware**, and:

> "WE DO NOT SUPPORT FOR ANTI-VM DETECTION BYPASS FOR OTHER THAN VMWARE!"

Its *"Avoid Virtual-Machine detection from EAC"* section tells you to add `.vmx`
lines including:

```
hypervisor.cpuid.v0 = "FALSE"
monitor_control.restrict_backdoor = "TRUE"
```

and to change the VM's MAC address. `hypervisor.cpuid.v0 = "FALSE"` makes
**VMware hide the hypervisor from CPUID at the VMM level** — `CPUID.1:ECX[31]`
reads 0 and leaf `0x40000000` returns no hypervisor vendor — so EAC sees
bare-metal CPUID and **all 25 check-sites pass at once, with no code patching.**

**WSL2 cannot do this.** WSL2 is Hyper-V; there is no per-guest "hide the
hypervisor CPUID bit" knob for it, so the hypervisor-present bit always leaks.
That is the real reason the donor is blocked here — not a flaw in the approach,
but the wrong hypervisor. The `antivm.py` CPUID-patching track is an attempt to
emulate `hypervisor.cpuid.v0=FALSE` by hand on WSL2, and it is incomplete
(leaf-1 and 10 obfuscated sites remain).

**Hyper-V vs VMware conflict:** VMware's own VMM (where `hypervisor.cpuid.v0`
works) requires **Hyper-V disabled**. WSL2 requires **Hyper-V enabled**. When
VMware is forced onto the Windows Hypervisor Platform (so it can coexist with
Hyper-V/WSL2), the L0 Hyper-V hypervisor bit tends to leak and the hide no
longer fully works. So the VMware path effectively means turning Hyper-V (and
thus WSL2) off while the donor runs.

### 5.4 Conclusive diagnosis (2026-11-23): the check is in the signed EAC module

The EAC launcher log (`…/EasyAntiCheat/<product>/<deploy>/anticheatlauncher.log`)
pins down exactly where 208 comes from:

```
Connecting to URL: https://modules-cdn.eac-prod.on.epicgames.com/modules/…/linux64
Connect result: No error (0) Response Code: 200
Starting Wine module mapping, Wine version: 11.0.
Launcher finished with: 208, 'Cannot run under Virtual Machine.'.
```

Key facts established by live testing:

- The VM verdict is produced **inside the downloaded, signed `linux64` EAC
  module**, ~**56–83 ms after** "Wine module mapping" — not in the bootstrapper.
- Our `antivm.py` `0x40000000` patch **does land** (`patched=1`, confirmed in
  the live memfd) while `start_protected_game.exe` is alive, yet **208 still
  fires.** So the one hypervisor CPUID site we patch is *not* the sole gate.
- Disassembly (`disasm_vm.py`, capstone) of the module's exec memfd shows the
  only hypervisor-specific CPUID site is that `0x40000000` one; the leaf-1 sites
  are RDRAND/RDSEED selection and HTT/family detection, **not** hypervisor-bit
  tests. So the extra signal is **not another obvious cleartext CPUID site** —
  it is either one of the 10 VMProtect-obfuscated sites or a **non-CPUID** signal.
- **MAC test:** WSL2's `eth0` uses the Hyper-V OUI `00:15:5d`. Switching WSL to
  `networkingMode=mirrored` exposed the host's real NIC MAC (`98:ee:cb:…`) on
  `eth0`, but two internal adapters kept `00:15:5d` OUIs and **208 still fired**;
  downing the VM-OUI adapters broke connectivity. Manual `ip link set … address`
  on NAT is blocked by the vSwitch's MAC-spoofing protection (L2 dies).

**Why this matters:** the module is **signed**, so it cannot be patched on disk
(the bootstrapper verifies it before mapping — that is the whole reason the guard
patches memory at runtime). Defeating the check means winning an ~80 ms race to
patch a *multi-signal, partly-obfuscated* detector in the freshly-mapped module,
on every launch retry. That is why upstream does **not** attempt it and instead
hides the hypervisor at the VMM level with VMware.

### 5.5 Architecture per upstream's own docs (`vrc-eac-emulator-docs`)

The project builds **one DLL from two `src/` trees**:

- **Client half (`src/win`)** → a **fake** `EOSSDK-Win64-Shipping.dll` (696
  exports; 670 are stubs) placed in the VRChat you actually play. It owns no
  anti-cheat; every EOS/AntiCheat call is serialized and forwarded over TCP
  (7777) / HTTP (7778) to the server. OpenVRC's `eac_proxy.rs` fills this role.
- **Server half (`src/linux`)** → a `version.dll` proxy injected into a VRChat
  process that **hooks `UnityPlayer!UnityMain` to a no-op** (so the game never
  runs) and instead `LoadLibrary`s the **genuine** `EOSSDK-Win64-Shipping.dll`,
  runs a real EAC `BeginSession`, and relays the opaque `MessageToServer` /
  `ReceiveMessageFromServer` blobs. This half must run **where EAC accepts the
  environment** — historically a **disguised VMware VM** (`SETUP_GUIDE.md`); the
  WSL guide is explicitly *"outdated and unsupported"* and has **no** anti-VM
  section.

Why Proton/Linux at all: on Linux, EAC **cannot load its kernel driver**
(`EasyAntiCheat_EOS.sys`) — it runs **user-mode only**, which is what makes the
header-wipe / violation-report patchable by `eac_mprotect_guard.py`. On
bare-metal Windows the kernel driver (handle protection, VAD scans, ETW TI) makes
the same injection far harder. So the recipe is deliberately **Proton/Wine (no
kernel driver) inside a hypervisor that hides itself (VMware)** — WSL2 provides
the first half but not the second.

`LIGHTWEIGHT_DESIGN.md` also proposes collapsing the two halves into a **single
in-process shim** (one `EOSSDK` that loads the genuine SDK and forwards
in-process + the mprotect guard), which removes the second VRChat/Unity instance.
Its stated open risk: EAC then attests the environment the game *actually* plays
in, so acceptance must be validated empirically.

### 5.6 `minimal_eac_host` + bare-metal Windows test (2026-11-23)

`minimal_eac_host` (a tiny standalone host that loads the real EOS SDK, calls
`EOS_AntiCheatClient_BeginSession`, relays blobs over TCP:7777) was tested as a
way to avoid running VRChat at all:

- **Crash fixed:** its hand-rolled `EOS_Platform_Options` was truncated (missing
  `RTCOptions`, `IntegratedPlatformOptionsContainerHandle`, `SystemSpecificOptions`,
  `TaskNetworkTimeoutSeconds`); SDK 1.19.2.1 read past it → access violation.
  Adding the 4 fields + `ApiVersion=14` fixed it; it now inits EOS and creates
  the platform.
- **Standalone → NULL AntiCheat interface.** `EOS_Platform_GetAntiCheatClient­Interface`
  returns NULL unless the process is launched by the EAC bootstrapper
  (`start_protected_game.exe`). Confirmed by Epic forums and by how the full
  emulator works (its host is VRChat launched by the bootstrapper).
- **Launched via the bootstrapper on bare-metal Windows:** the **anti-VM check
  passed** (`System name: 'win64'`, no 208 — bare metal has no hypervisor to
  detect), but EAC then returned **error 210, "Unrecognized game client. Cannot
  continue."** EAC verifies the launched executable's *identity* against the
  product's registered client. A stub is rejected at 210; even past it, the
  session would attest a non-VRChat module set and VRChat's Photon backend would
  reject it.

**Conclusion:** the EAC-protected host **must be real `VRChat.exe`** (gutted via
the `UnityMain` no-op hook), not a stub. Combined with §5.1–5.5, every path
converges on the same requirement:

> **real `VRChat.exe` as the EAC host, in an environment EAC accepts.**
> On **bare-metal Windows** that environment loads EAC's **kernel driver**
> (`EasyAntiCheat_EOS.sys`, already installed on this machine), whose handle
> protection / VAD scans make injecting and surviving the `version.dll` shim far
> harder than the Linux guard handles — the Linux guard only works because
> Proton has **no** kernel driver. On **Linux/Proton** there is no kernel driver,
> but the hypervisor must be hidden (VMware `hypervisor.cpuid.v0="FALSE"`), which
> **WSL2/Hyper-V cannot do**. VMware + Proton is the only combination that
> satisfies both.

### 5.2 What works

- The `0x40000000` live-patch is correct and applies (`ja`→`jmp` verified).
- The guard's `find_game_pid` now locates VRChat.exe under Proton (comm + memfd).
- The host shim `version.dll` is present and is a valid PE32+ x86-64 DLL.
- When VRChat.exe *did* run (earlier, before a clean WSL that reset ptrace_scope),
  it stayed up ~70 s — i.e. past the point the popup would have killed it — which
  is what first suggested the `0x40000000` patch was landing but was insufficient.

## 6. Options

1. **VMware Linux VM with `hypervisor.cpuid.v0 = "FALSE"` (upstream-supported).**
   Install VMware Workstation (free for personal use), build a Linux guest with
   Steam + Proton + VRChat, add the `.vmx` anti-VM lines (§5.3), and run the
   guard there exactly as upstream documents. Defeats all 25 CPUID sites at the
   VMM level — no fragile patching. Cost: a full Linux VM, and **Hyper-V must be
   off** while it runs, which disables WSL2 during that time.
2. **Finish the WSL anti-VM defeat by hand (hard, not upstream-supported).**
   Emulate `hypervisor.cpuid.v0=FALSE` by patching every hypervisor-revealing
   CPUID site in EAC's live image (shared code-cave stub: real `cpuid` then mask
   `ECX[31]` for leaf 1, zero the `0x4000000x` vendor leaves). Risk: 10
   VMProtect-obfuscated sites; may not terminate cleanly. Keeps WSL2/Hyper-V.
3. **Run the donor on bare-metal Windows (host).** No hypervisor ⇒ no anti-VM at
   all. But the guard is Linux/Proton-specific (it patches EAC's `/memfd:` image
   via `/proc/pid/mem`), so this needs a Windows port of the DLL-survival patch
   (`WriteProcessMemory`, Windows EAC signatures) — a separate build effort.
4. **Scope to private/loopback Photon** (no EAC gate) for development, and keep
   the donor as a separate track.

## 7. File map

- Host shim / guard / launcher sources: vrc-eac-emulator (built from source;
  the prebuilt `bin-zip` is stale — do not use it).
- `tools/eac_mprotect_guard.py` — guard (with the `find_game_pid` rewrite).
- `scratchpad/antivm.py` — continuous anti-VM CPUID patcher.
- `scratchpad/cpuid_scan.py` — enumerates CPUID sites in a live EAC image.
- `crates/vrc-net/src/eac_proxy.rs` — OpenVRC's client side (`ws://127.0.0.1:7777`).
