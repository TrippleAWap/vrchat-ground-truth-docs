# MelonLoader on VRChat (offline) — il2cpp export recovery

Goal: run MelonLoader (managed C#/Harmony surface) inside **offline** `VRChat.exe`
(EAC off, launched directly). This documents how far that got and the tooling
built for it. Build analysed: **Unity `6000.0.67f1-DWR`**, `GameAssembly.dll`
metadata magic `ca6d9595` (Beebyte-encrypted).

## Status

1. **Boot — SOLVED.** MelonLoader 0.7.3 (net6) is installed in the VRChat folder.
   Its `version.dll` proxy never loads because Windows resolves `version.dll`
   from System32 (KnownDLL preemption). Instead we inject it:
   `CreateProcess(CREATE_SUSPENDED)` → remote `LoadLibraryW` of a uniquely-named
   copy of the proxy (`MLHost.dll`, so it doesn't collide with System32
   `version.dll`) → resume. Point ML at the system .NET 6 host with
   `--melonloader.hostfxr="C:\Program Files\dotnet\host\fxr\6.0.36\hostfxr.dll"`.
   With `--melonloader.debug`, ML's bootstrap logs:
   ```
   [BS DEBUG] Attaching Symbol Redirect...
   [BS DEBUG] Plt hooked GetProcAddress successfully
   [BS DEBUG] Symbol Redirect Attached!
   ```
   …then stalls.

2. **Stall cause — the renamed il2cpp exports.** Right after the GetProcAddress
   hook, ML resolves `il2cpp_init` to hook it. VRChat renamed/obfuscated all
   ~250 `il2cpp_*` exports (only `il2cpp_free`, `il2cpp_gchandle_get_target`,
   `il2cpp_native_stack_trace` keep real names), so `GetProcAddress(GA,
   "il2cpp_init")` returns null, ML never detects the runtime, never hosts
   CoreCLR, and hangs. The export table is sorted alphabetically by the
   *obfuscated* names, so ordinals carry no original-order information; Unity
   itself reaches il2cpp through a custom resolver (no IAT import, no
   `GetProcAddress`), so the game doesn't reveal the mapping either.

3. **Export recovery — PARTIAL (method proven).** We build a *clean*
   same-version `GameAssembly.dll` and signature-match. 33 functions recovered
   uniquely incl. the one that unblocks ML's stall:
   **`il2cpp_init` → export `XnJVugATRkc`, rva `0xc53500`.**

## Building the clean reference (no Unity license)

The editor needs a license for batchmode builds, but `il2cpp.exe` (the AOT
compiler) does not. Installed Unity `6000.0.67f1` (changeset `78a1c2bbeb6a`) +
Windows IL2CPP module to `C:\UnityRE\6000.0.67f1`. Then, under `vcvars64`:

```
il2cpp.exe --convert-to-cpp --compile-cpp \
  --dotnetprofile=unityaot-win32 --platform=WindowsDesktop --architecture=x64 \
  --assembly="<Editor>\Data\MonoBleedingEdge\lib\mono\unityaot-win32\mscorlib.dll" \
  --generatedcppdir=OUT\cpp --outputpath=OUT\GameAssembly.dll \
  --cachedirectory=OUT\cache --data-folder=OUT\data --configuration=Release
```

Gotchas: the platform is encoded in `--dotnetprofile` (plain `--platform` is
ignored); the profile needs the **mono** unityaot mscorlib (not the CoreCLR
`deploy\mscorlib.dll`); `--compile-cpp` needs `--architecture` (else
`BeeArchitectures.For(null)` NRE); and the linker needs a prebuilt baselib
copied to `Editor\Data\il2cpp\build\baselib\release_win64\baselib.dll.lib`
(taken from the Windows player Variation). Result: a 13 MB `GameAssembly.dll`
exporting 241 real-named `il2cpp_*`.

## Signature matcher — `probes/match_exports.py`

Disassembles each export with capstone and hashes a normalised body (operands
that depend on absolute layout — call/jmp rel targets, RIP-relative disps, large
immediates — are masked), then matches clean `il2cpp_*` thunks to VRChat's
renamed exports by equal signature.

Results (`reference/notes/il2cpp_export_map_6000.0.67f1-DWR.json`):
**unique = 33, ambiguous = 186, unmatched ~17.**

**Why not all:** most il2cpp API functions compile to a bare `jmp <internal>`
(pure forwarders). After masking the jump target they are byte-identical, so
they collapse into large ambiguous clusters. Two disambiguators were tried and
rejected:
- *RVA-rank alignment within a cluster* — invalid: the `-DWR` build **shuffles
  function layout** (anchor check: ~25% RVA-order inversions among
  unique matches), so source order isn't preserved.
- *Following the forwarder's internal target / its string refs* — brittle: the
  internal functions differ between our MSVC build and VRChat's `-DWR`
  toolchain, so their signatures/string-sets don't match.

The 33 uniquely-matched functions are the ones with distinctive (non-forwarder)
bodies. Disambiguating the forwarders needs a metadata-driven approach
(Il2CppCodeRegistration tables), not export signature matching.

## Why ML's trigger is structurally defeated (not just a missing address)

ML 0.7.3's il2cpp bootstrap (`MelonLoader.Bootstrap/RuntimeHandlers/Il2Cpp/
Il2CppHandler.cs`) registers:

```csharp
SymbolRedirects = {
  { "il2cpp_init",           (Initialize, <InitDetour ptr>) },
  { "il2cpp_runtime_invoke", (Initialize, <InvokeDetour ptr>) },
};
```

The native bootstrap hooks `GetProcAddress`; when **the game** resolves
`"il2cpp_init"`/`"il2cpp_runtime_invoke"` *by name*, the hook returns ML's
**detour** instead of the real function. The game then calls the detour:
`InitDetour` runs the real init then `DotnetHandler.Initialize()` (this is where
CoreCLR is hosted); `InvokeDetour` runs each invoke and, on the first method
named `Internal_ActiveSceneChanged`, calls `DotnetHandler.Start()` to start
MelonLoader. So ML's trigger is a **return-value swap on the game's
`GetProcAddress` call**.

VRChat `-DWR` resolves il2cpp through a custom resolver that never calls
`GetProcAddress` for these symbols (apimap probe: 0 lookups against GA). So the
hook never fires, `.NET` is never hosted, and ML hangs after
`Symbol Redirect Attached!`. Feeding ML the address is NOT sufficient — the game
bypasses the hook point entirely.

## RESOLVED (2026-12-07): MelonLoader now boots in offline VRChat

The trigger is fixed by **rebuilding ML's own (NativeAOT) bootstrap** with a direct
inline-hook, not an external shim. See `melonloader/` (patch + prebuilt `MLHost.dll`
+ README). Key realisations this session, all runtime-verified:

- Stock ML 0.7.3 Bootstrap is **NativeAOT** native code inside `version.dll`. Its
  trigger is a **plthook of `GetProcAddress` in UnityPlayer** waiting for UnityPlayer
  to look up `il2cpp_init` **by name**. VRChat calls il2cpp **by address** (ptr table
  `[UnityPlayer+0x1F87FE0]`, `mov rax,[rip+…]; call rax` at `UnityPlayer+0x73ff4f`),
  and the exports are renamed, so the redirect never fires. plthook also leaves
  UnityPlayer's `GetProcAddress` IAT untouched here; a direct `GetProcAddress(GA,
  "il2cpp_init")` returns null even with ML loaded. ML's managed detours live in
  CLR/NativeAOT space and aren't drivable from an external shim.
- Three functions ML's loader resolves (all confirmed at runtime):
  `il2cpp_init`=`0xc53500`, `il2cpp_runtime_invoke` **body**=`0xbee450`
  (export thunk `0xc55400` is `jmp 0xbee450`), `il2cpp_method_get_name`=`0x2aed0`.
- **Fix** (`melonloader/bootstrap-direct-hook.patch`): `Core.Init` →
  `Il2CppHandler.StartObfuscatedIl2CppWaiter()` spawns a *native* CreateThread'd
  waiter (a managed `Thread` deadlocks on the loader lock during the injected
  DllMain). On `GameAssembly.dll` load it Dobby-inline-hooks the real init/invoke
  bodies onto ML's `InitDetour`/`InvokeDetour`, builds the `Il2CppLib` with Dobby's
  trampolines as originals + method_get_name. RVAs overridable via env
  `MLVRC_RVA_INIT/INVOKE/GETNAME`.
- Build: NativeAOT net9 win-x64 inside a VS dev env (vcvars64 so ILC finds link.exe).
  Deploy: copy the native dll over `VRChat/MLHost.dll`, inject via `probes/inject_ml.py`.
- **Verified boot log:** `[OpenVRC] Direct il2cpp hooks installed…` → `In init detour`
  → hostfxr → `MelonLoader v0.7.3 Open-Beta` / `Game Name: VRChat` / `Unity 6000.0.67f1`
  → Harmony + Il2CppInterop patches → `Invoke hijacked` (scene-change detour fired).

### Still blocked: the second wall (metadata) — NOT solved by the trigger fix

After booting, ML runs `Il2CppAssemblyGenerator` → **Cpp2IL**, which rejects the
**Beebyte-encrypted `global-metadata.dat`**: `Invalid or corrupt metadata (magic
number check failed)` (magic `ca6d9595`, expected `AF1BB1FA`). Cpp2IL then pauses on
an interactive prompt and ML's startup blocks there, so **typed `Il2Cpp*` interop
assemblies cannot be generated** on this build. ML core + Harmony are up (raw
instrumentation via native method addresses + direct il2cpp exports works), but
typed Il2Cpp mods need the metadata decryption first (`tools/metadata-decrypt`).

### Export-map coverage note
The ~179 pure-forwarder exports stay ambiguous (identical `jmp` bodies; targets
differ across clean-MSVC vs `-DWR`). ML's bootstrap only needs the three above,
which are all resolved.

## Probes

- `probes/frida/il2cpp_apimap.js` — hooks GetProcAddress + all GA exports; logs
  startup il2cpp calls and arg0 strings. Confirmed Unity uses no IAT/GetProcAddress
  for il2cpp (custom resolver).
- `probes/frida/find_il2cpp_init.js` — static scan for the `"IL2CPP Root Domain"`
  string ref (finds the *internal* init, not the export).
- `probes/frida/pin_init_export.js` — walk callers of the internal init.
- `probes/match_exports.py` — the signature matcher (clean vs VRChat).
