// Format:  VRChat's EasyAntiCheat (EOS AntiCheat) client as it sits on a desktop install: the
//          launch chain and components, the encrypted `.eac` module container and the PE it
//          decrypts to, the dispatch VM that hides the module's control flow, the cryptographic
//          primitives behind message protection (AES-256-GCM), the EOS SDK AntiCheat API surface
//          and `ProtectMessage` envelope, and the kernel driver's process-protection model. This
//          is the "below the wire" half of EAC: the Photon event-66 relay that carries the output
//          of these primitives is in vrchat-eac.hpp (vrc_eac). This header is the native/EOS-SDK
//          internals that vrchat-eac.hpp deliberately leaves out of scope.
// Magic:   `.eac` container: 0xA7D57E0A at 0x00 (stored LE: 0A 7E D5 A7). Decrypted module: MZ/PE.
// Files:   %APPDATA%\EasyAntiCheat\<game-id>\<version>\easyanticheat_x64.eac (encrypted container);
//          <install>\start_protected_game.exe (launcher, image base 0x140000000);
//          <install>\VRChat_Data\Plugins\x86_64\EOSSDK-Win64-Shipping.dll (EOS SDK, base 0x180000000);
//          eac_module_decrypted.dll ("a.dll", the in-memory module, base 0x180000000);
//          EasyAntiCheat_EOS.sys (kernel driver), EasyAntiCheat_EOS.exe (service).
// Covers:  VRChat retail desktop, late 2026. The ADA disassembly install is Unity 6000.0.67.8721519,
//          Photon AppVersion "Release_1936_2.5" (see vrchat-join.hpp), EAC Settings product id
//          a4a57ff548934dbeba0cc7c62cdf9f34 (matches vrc_eac). The decrypted-module/crypto/VM facts
//          are labelled "VRChat build 1596" in the source research; [uncertain] whether 1596 is a
//          client build, an EAC module version or a typo for 1936.
//          Out of scope: the meaning of the protected plaintext (what EAC actually measures about
//          the host), Epic's backend validation, the server (EOS_AntiCheatServer_*) role internals,
//          the per-session key derivation, and the exact ciphertext/tag split of a protected message
//          (the cipher is identified but the envelope body layout is inferred). No bypass, injection
//          or patch tooling: this records how the protection is built, not how to defeat it.
// Order:   Little-endian. Addresses are virtual addresses in the named module unless a file offset
//          is given. RVAs are relative to that module's image base.
// Sources: THEBOSS9345/vrchat-eac-research docs/formats/eac_{module,launcher,kernel,vm,crypto,protocol}.hpp
//          and injector/EAC_RESEARCH_NOTES.md (ADA disassembly, 2026-12-25/26); docs/protocol/vrchat-eac-module.md;
//          eac_module_decrypted.dll sha256 16759e94c2014b69699a918f77a0b5c442a7627c225f0016a1774c2f24eec104;
//          easyanticheat_x64.eac sha1 7fece7302bb22df8240b77f7a5d71a6facafa7be;
//          EOSSDK-Win64-Shipping.dll (19,548,600 bytes, Epic Games, signed); start_protected_game.exe
//          (3,993,896 bytes, Epic Games, signed). All RE is of Epic/EAC binaries, not of VRChat code.
// Notes:   Two modules both base at 0x180000000, so an address only means something with its module:
//          0x180666xxx is in EOSSDK-Win64-Shipping.dll; 0x1800Fxxxx and 0x1822xxxxx are in
//          eac_module_decrypted.dll; 0x140xxxxxx is in start_protected_game.exe. The source research
//          records RVAs but not byte signatures, so these addresses are pinned to the named dumps and
//          will move between builds (TODO add signatures). EOS SDK call semantics are Epic's public
//          contract, not RE'd here; this header records which calls and addresses VRChat's bundle uses.
// TODO:    The 60 container header bytes after the magic; the full detection-error code table; the
//          IPC shared-section name derivation; byte signatures for the listed functions.
// History: 2026-12-26 created from THEBOSS9345/vrchat-eac-research; folds the EAC internals that
//          vrchat-eac.hpp lists as out of scope (crypto, kernel driver, module) into a header.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace vrc_eac_module {

// ---------------------------------------------------------------------------------------
// Encrypted module container (easyanticheat_x64.eac)
// ---------------------------------------------------------------------------------------

inline constexpr std::uint32_t kEacContainerMagic = 0xA7D57E0A; // stored LE: 0A 7E D5 A7

#pragma pack(push, 1)

// The on-disk EAC module container. start_protected_game.exe reads it, decrypts the payload and
// maps the result (see EacModuleImage) before creating VRChat.exe. Only the magic and the size of
// the low-entropy leading region are known; the payload cipher is not documented here.
// eac_module.hpp EacContainerHeader; [xref start_protected_game.exe+0x16280 reads it] [seen:1]
struct EacContainerHeader {            // 0x40 bytes of header; encrypted payload follows
    std::uint32_t magic;               // 0x00 0xA7D57E0A [seen:1]
    std::uint8_t  unk_04[60];          // 0x04 TODO: header fields; lower entropy (5.97 bits/byte) than
                                       //      the payload that follows (7.96 bits/byte), so this run is
                                       //      header, not ciphertext. Individual fields not recovered.
};
static_assert(sizeof(EacContainerHeader) == 0x40);
static_assert(offsetof(EacContainerHeader, unk_04) == 0x04);

// The PE loader's buffer descriptor: start_protected_game.exe passes this (by pointer) to its
// loader after decrypting the container, so buffer_ptr addresses a complete PE image (MZ/PE) in the
// launcher's own address space. In-memory layout, x64: pointers are held as std::uint64_t.
// eac_launcher.hpp BufferDescriptor; [xref sub_140016280(ctx, BufferDescriptor*, flags)] [seen:1]
struct EacBufferDescriptor {           // 0x10 bytes (in-memory)
    std::uint64_t buffer_ptr;          // 0x00 uint8_t* to decrypted PE data (starts with MZ 0x5A4D)
    std::uint64_t buffer_size;         // 0x08 size in bytes of that buffer
};
static_assert(sizeof(EacBufferDescriptor) == 0x10);
static_assert(offsetof(EacBufferDescriptor, buffer_size) == 0x08);

#pragma pack(pop)

// ---------------------------------------------------------------------------------------
// Components, services and launch chain
// ---------------------------------------------------------------------------------------

// The files EAC-on-EOS ships as, on a VRChat install. Values index this list; they are not a wire
// or registry value. EAC_RESEARCH_NOTES.md "Overview"; REPORT.md "Anti-cheat".
enum class EacComponent : std::uint8_t {
    Launcher,   // start_protected_game.exe   (image base 0x140000000, size 0x3D4000, Epic, signed)
    Service,    // EasyAntiCheat_EOS.exe       (usermode service)
    Driver,     // EasyAntiCheat_EOS.sys       (kernel driver, loaded via SCM)
    Setup,      // EasyAntiCheat_EOS_Setup.exe (installer/updater; imports TPM base services)
    EosSdk,     // EOSSDK-Win64-Shipping.dll   (base 0x180000000; the P/Invoke target of vrc_eac)
    Module,     // the decrypted a.dll mapped from easyanticheat_x64.eac (base 0x180000000)
};

// The desktop launch chain. Each value is a stage in order; see EacProtectionStage for when the
// kernel driver's process protection turns on. eac_launcher.hpp "Launch Chain"; EAC_RESEARCH_NOTES.md
enum class EacLaunchStage : std::uint8_t {
    SteamLaunch,       // launch.exe (Steam) starts the chain
    ProtectedGame,     // launch.exe -> start_protected_game.exe: validates/decrypts the .eac module,
                       //   maps it, loads EasyAntiCheat_EOS.sys via SCM
    GameProcess,       // start_protected_game.exe -> VRChat.exe, already under the kernel driver
};

// Identifiers the toolchain uses to find EAC's objects. std::string_view, not a layout.
// EAC_RESEARCH_NOTES.md "Service Names"/"Registry Keys"; REPORT.md (product/deployment ids).
inline constexpr std::string_view kEacDriverFile       = "EasyAntiCheat_EOS.sys";
inline constexpr std::string_view kEacServiceExe       = "EasyAntiCheat_EOS.exe";
inline constexpr std::string_view kEacLauncherExe      = "start_protected_game.exe";
inline constexpr std::string_view kEacSetupExe         = "EasyAntiCheat_EOS_Setup.exe";
inline constexpr std::string_view kEacServiceName      = "EasyAntiCheat_EOS";          // OpenServiceW name
inline constexpr std::string_view kEacServiceSysName   = "EasyAntiCheat_EOSSys";        // driver service
inline constexpr std::string_view kEacServiceDisplay   = "Easy Anti-Cheat Service (EOS)";
inline constexpr std::string_view kEacRegistryKey      = "Software\\EasyAntiCheat_EOS"; // under HKLM/HKCU
inline constexpr std::string_view kEacProductId        = "a4a57ff548934dbeba0cc7c62cdf9f34"; // EAC Settings productid; = vrc_eac EOS product_id
inline constexpr std::string_view kEacDeploymentId     = "76151011566a4757ae955b380b05c378"; // EAC Settings deploymentid
inline constexpr std::string_view kEacClientId         = "xyza78910ITit2HAPSDOzpe9gf8y9lAY";  // from vrc_eac create_platform

// Named global objects used for usermode <-> kernel-mode synchronisation. The launcher has exactly
// one DeviceIoControl call site to the driver (kEacDeviceIoControlCallSite). The IPC shared-section
// name derivation is obfuscated (TODO). EAC_RESEARCH_NOTES.md "Kernel Driver Communication" [seen:1]
inline constexpr const char* kEacSyncObjects[] = {
    "Global\\EasyAntiCheat_EOSBin",
    "Global\\EasyAntiCheat_EOSEventDriver",
    "Global\\EasyAntiCheat_EOSEventGame",
    "Global\\EasyAntiCheat_EOSEventModule",
};
inline constexpr std::uint64_t kEacDeviceIoControlCallSite = 0x1400E3B23; // start_protected_game.exe, only DeviceIoControl call [seen:1]

// Environment variable from the EOS SDK: set to "1" to run the AntiCheat *null* client (local EAC
// disabled). Online, the instance server rejects a null client (~30 s to kick observed), because the
// continuous attestation (vrc_eac tier 2) then never completes. eac_launcher.hpp env [seen:1]
inline constexpr std::string_view kEacNullClientEnv = "EOS_USE_ANTICHEATCLIENTNULL";
// ntdll export the launcher probes to take its Wine path (dlopen) instead of native PE mapping.
inline constexpr std::string_view kEacWineDetectExport = "wine_get_version"; // [xref sub_140035300] [seen:1]

// ---------------------------------------------------------------------------------------
// Launcher (start_protected_game.exe) function map
// ---------------------------------------------------------------------------------------

// Key RVAs in the launcher (image base 0x140000000). The PE loader (pe_loader_rva) receives the
// decrypted module as an EacBufferDescriptor and checks MZ (0x5A4D) / PE (0x4550) before mapping.
// Not a byte layout: a table of constants. eac_launcher.hpp LauncherInfo [xref IDA] [seen:1]
struct EacLauncherRva {
    std::uint32_t pe_loader;    // 0x00016280 sub_140016280(ctx, EacBufferDescriptor*, flags) -> char
    std::uint32_t module_load;  // 0x00035300 Wine vs native load path
    std::uint32_t cert_valid;   // 0x000355F0 certificate validation
    std::uint32_t file_read;    // 0x0000CF30 CreateFileW/ReadFile
};
inline constexpr EacLauncherRva kEacLauncherRva{0x00016280, 0x00035300, 0x000355F0, 0x0000CF30};
inline constexpr std::uint32_t kEacLauncherSize = 0x003D4000; // image size, image base 0x140000000

// ---------------------------------------------------------------------------------------
// Decrypted module (a.dll) image layout
// ---------------------------------------------------------------------------------------

// The PE the launcher maps from the container: export name "a.dll", exports a/b/c/d/e (VM-protected
// thunks, see EacVmDispatch), imports only KERNEL32.dll + ADVAPI32.dll. The .data section is ~33 MB
// of VM bytecode/data, which is why the file is ~35 MB. Not a byte layout: a table of constants.
// eac_module.hpp EacModuleInfo; [xref sub_140016280 receives the MZ buffer] [seen:1]
struct EacModuleImage {
    std::uint64_t image_base;      // 0x180000000
    std::uint32_t entry_point_rva; // 0x00008D89
    std::uint32_t size_of_image;   // 0x02389000 (~35.5 MB)
    std::uint32_t file_size;       // 36991416 bytes
    std::uint32_t text_rva;        // 0x00001000
    std::uint32_t text_size;       // 0x000ECCF0
    std::uint32_t rdata_rva;       // 0x000EE000 (crypto constant pool lives here; see EacCryptoTables)
    std::uint32_t rdata_size;      // 0x00019E38
    std::uint32_t data_rva;        // 0x00108000 (~33 MB VM bytecode/data; VA 0x180108000)
    std::uint32_t data_size;       // 0x0219B9B8
    std::uint32_t vm_section_rva;  // 0x022AA000 unnamed self-modifying section (VA 0x1822AA000)
    std::uint32_t vm_section_size; // 0x000DF000
};
inline constexpr EacModuleImage kEacModuleImage{
    0x180000000, 0x00008D89, 0x02389000, 36991416,
    0x00001000, 0x000ECCF0, 0x000EE000, 0x00019E38,
    0x00108000, 0x0219B9B8, 0x022AA000, 0x000DF000};

// The module's five exports: VM-protected thunks (@ ~0x1800CBBxx) that jump into the dispatch VM.
// eac_module.hpp "Exports: a, b, c, d, e". Values are identifiers, not addresses. [seen:1]
enum class EacModuleExport : std::uint8_t { A, B, C, D, E };

// Interesting RVAs inside the decrypted module (image base 0x180000000). Not a byte layout.
// eac_module.hpp rva::*; eac_vm.hpp. [xref IDA of eac_module_decrypted.dll] [seen:1]
struct EacModuleRva {
    std::uint32_t detection_handler_1; // 0x000181C2 main detection switch (sub_1800181C2)
    std::uint32_t detection_handler_2; // 0x0003023C secondary, RSA-gated VM dispatch (sub_18003023C)
    std::uint32_t service_control;     // 0x0002F9EE OpenSCManager/ControlService (driver control)
    std::uint32_t file_mapping_ipc;    // 0x0003D230 OpenFileMappingW (kernel IPC shared section)
    std::uint32_t vm_dispatcher;       // 0x0001E8C8 key -> handler (sub_18001E8C8)
    std::uint32_t rsa_modexp;          // 0x0000DC82 base^exp mod mod (square-and-multiply)
};
inline constexpr EacModuleRva kEacModuleRva{0x000181C2, 0x0003023C, 0x0002F9EE, 0x0003D230, 0x0001E8C8, 0x0000DC82};

// Detection-handler error codes (sub_1800181C2 switch). Only one value is recovered; the rest is a
// TODO. eac_module.hpp EacErrorCode. Stored as the raw i32 the handler returns.
enum class EacDetectionError : std::int32_t {
    Success          = 0,
    DebuggerDetected  = static_cast<std::int32_t>(0xBFFFFE01), // [xref 0x180018b19] [uncertain] the source's
                       // decimal (-1073610751 = 0xC0020001) disagrees with its hex 0xBFFFFE01; the hex is
                       // kept because it carries the xref, the decimal is unverified. TODO remaining codes.
};

// Operator-facing messages in the module's .rdata (RVAs in the decrypted module). Seeing one in the
// EAC error dialog tells you which check tripped. eac_module.hpp strings; [xref .rdata] [seen:1]
inline constexpr std::string_view kEacMsgLoadedSuccess    = "Easy Anti-Cheat successfully loaded in-game";                       // RVA 0xF8790
inline constexpr std::string_view kEacMsgFailedStart      = "Failed to start the game";                                         // RVA 0xF87C0
inline constexpr std::string_view kEacMsgDebuggerDetected = "Debugger has been detected. Please unload it and try again";       // RVA 0xF87E0
inline constexpr std::string_view kEacMsgKernelModified   = "Forbidden Windows kernel modification detected";                   // RVA 0xF88E0
inline constexpr std::string_view kEacMsgBootLoaderPatched= "Patched Windows boot loader detected";                            // RVA 0xF88B0
inline constexpr std::string_view kEacMsgVmDetected       = "Cannot run under Virtual Machine.";                                // RVA 0xF8F00
inline constexpr std::string_view kEacMsgDseDisabled      = "Easy Anti-Cheat cannot run if Driver Signature Enforcement has been disabled"; // RVA 0xF8D00
inline constexpr std::string_view kEacMsgKernelDebug      = "Easy Anti-Cheat cannot run if Kernel Debugging is enabled";        // RVA 0xF8E90
inline constexpr std::string_view kEacMsgDotLocalRedir    = "DotLocal DLL redirection detected.";                               // RVA 0xF8930

// Code-signing validation messages (launcher/driver certificate chain, via CertGetCertificateChain
// et al.): the module refuses to load a driver or DLL it cannot verify. EAC_RESEARCH_NOTES.md [seen:1]
inline constexpr std::string_view kEacMsgCertValidateError   = "Error validating the driver code signing certificate";
inline constexpr std::string_view kEacMsgUnknownCertPublisher= "Unknown driver certificate publisher: '%s'";
inline constexpr std::string_view kEacMsgCertValidateTimeout = "Code signing certificate validation timed out";

// ---------------------------------------------------------------------------------------
// Dispatch VM (control-flow obfuscation + anti-tamper)
// ---------------------------------------------------------------------------------------

// EAC wraps its sensitive code in a dispatch VM: no handler address is stored, each is COMPUTED from
// a key at run time, so a disassembler sees disconnected blocks and get_xrefs/get_callees come back
// empty across the VM body. An entry stub saves the GPRs (context saver), loads a per-site magic (the
// VM "opcode"), computes the first handler address, and jmps; each handler computes the next and jmps.
// Not a byte layout: a table of constants. eac_vm.hpp entry/vm_math; [xref module exports a..e ->
// thunks @0x1800CBBxx; sub_18001E8C8] [seen:1]
struct EacVmDispatch {
    std::uint64_t golden_ratio_mix; // 0x61C8864680B583EB  2^64/phi, the Fibonacci/murmur finaliser multiplier
    std::uint64_t context_saver_va; // 0x1822AA000  sub_1822AA000, pushes every GPR into a frame
    std::uint64_t dispatcher_va;    // 0x18001E8C8  sub_18001E8C8, maps a mixed key to a handler
    std::uint64_t data_blob_va;     // 0x180108000  .data, ~33 MB of VM bytecode/data
    std::uint64_t vm_section_va;    // 0x1822AA000  unnamed self-modifying code section
    std::uint32_t vm_section_flags; // 0x68000000  CODE | EXECUTE | READ
};
inline constexpr EacVmDispatch kEacVmDispatch{0x61C8864680B583EB, 0x1822AA000, 0x18001E8C8, 0x180108000, 0x1822AA000, 0x68000000};

// A handler address is a linear function of the MIXED key (all math mod 2^64):
//     mixed = finalise(arg)                         // golden-ratio/murmur mix of the raw dispatcher arg
//     addr  = const1 - const2 * mixed               // const1/const2 are per-call-site
// The exact finaliser is not fully recovered (it is more than one multiply: arg*golden_ratio alone
// does NOT give `mixed`), so `mixed` below is a recovered intermediate, not re-derivable here. The
// linear step IS verified against a real resolved handler (the static_assert below).
constexpr std::uint64_t eac_vm_resolve(std::uint64_t const1, std::uint64_t const2, std::uint64_t mixed) {
    return const1 - const2 * mixed; // uint64 wraparound
}

// One recovered chain, verified end-to-end against the disassembly DB. Feeding the recovered key
// through the dispatcher yielded 16 valid handler addresses. Not a byte layout: a table of constants.
// eac_vm.hpp vm_math (SAMPLE_*); [xref sub_18001E8C8, caller sub_18003023C] [seen:1 resolved end-to-end]
struct EacVmSample {
    std::uint64_t arg;    // 0x1C423A8B96451FF6  raw dispatcher argument (PRE-mix)
    std::uint64_t mixed;  // 0x6BF6B4422677BF78  finalise(arg); this is what feeds the formula
    std::uint64_t const1; // 0x67B75FB8818F800A  per-site HANDLER_CONST1
    std::uint64_t const2; // 0x0A16A6E7C5940049  per-site HANDLER_CONST2
    std::uint64_t handler;// 0x18009E6D2         resolved handler (sub_18009E6D2, a real function)
};
inline constexpr EacVmSample kEacVmSample{
    0x1C423A8B96451FF6, 0x6BF6B4422677BF78, 0x67B75FB8818F800A, 0x0A16A6E7C5940049, 0x18009E6D2};
static_assert(eac_vm_resolve(kEacVmSample.const1, kEacVmSample.const2, kEacVmSample.mixed) == kEacVmSample.handler);

// Anti-tamper: sub_18003023C does not merely CHECK integrity and branch. It runs an RSA modular
// exponentiation (sub_18000DC82, base^exp mod mod) and feeds the RESULT straight into the next
// computed jump target. A faked "return success" therefore derails the VM into an invalid address
// and crashes: the integrity check is load-bearing for control flow, not a removable gate. The RSA
// modulus global is zero on disk and populated by the module's genuine init, so an emulator must run
// that init far enough to fill it. Not a byte layout: a table of constants.
// eac_vm.hpp anti_tamper [xref sub_18003023C, sub_18000DC82] [seen:1]
struct EacVmAntiTamper {
    std::uint64_t detection_handler_2_va; // 0x18003023C RSA-gated dispatch
    std::uint64_t rsa_modexp_va;          // 0x18000DC82 base^exp mod mod (square-and-multiply)
    std::uint64_t rsa_modulus_global_va;  // 0x1822A38F8 runtime-init, zero on disk, BSS tail of .data
};
inline constexpr EacVmAntiTamper kEacVmAntiTamper{0x18003023C, 0x18000DC82, 0x1822A38F8};

// ---------------------------------------------------------------------------------------
// Cryptographic primitives (message protection)
// ---------------------------------------------------------------------------------------

// Message protection is standard, software, table-based crypto: AES-256-GCM. Both the forward and
// inverse AES tables are present (encrypt and decrypt) plus the GHASH reduction constant, i.e. an
// AEAD. There is NO hardware crypto in the 35 MB image (AESENC/AESDEC/AESIMC/AESKEYGENASSIST = 0,
// PCLMULQDQ = 0, SHA256RNDS2 = 0), so AES and GHASH are pure software (T-tables + software carryless
// multiply). The VM computes the table pointers arithmetically, so none of these addresses appears as
// a literal and get_xrefs on them is empty. VAs in the decrypted module; file offsets where known.
// Not a byte layout: a table of constants. eac_crypto.hpp table/hash [seen:1 verified byte-for-byte]
struct EacCryptoTables {
    std::uint64_t aes_sbox_va;      // 0x1800F9B40 (file 0x0F8D40) forward S-box, starts 63 7c 77 7b...
    std::uint64_t aes_inv_sbox_va;  // 0x1800FBC40 (file 0x0FAE40) inverse S-box, starts 52 09 6a d5...
    std::uint64_t aes_te0_va;       // 0x1800FAC40 Te0 encrypt round table (big-endian variant)
    std::uint64_t aes_td0_va;       // 0x1800F9C40 Td0 decrypt round table (big-endian variant)
    std::uint64_t ghash_poly_va;    // 0x1800FD1CA GF(2^128) reduction constant (…00 e1) => GCM
    std::uint64_t sha256_init_va;   // 0x1800F7F70 (file 0x0F7170) SHA-256 H0.. [uncertain] likely the session-key KDF
    std::uint64_t sha512_init_va;   // 0x1800F8030 (file 0x0F7230) SHA-512 init
    std::uint64_t md5_init_va;      // 0x1800F7FE8 (file 0x0F71E8) MD5 init [uncertain] likely legacy file-hash, not message blobs
};
inline constexpr EacCryptoTables kEacCryptoTables{
    0x1800F9B40, 0x1800FBC40, 0x1800FAC40, 0x1800F9C40, 0x1800FD1CA, 0x1800F7F70, 0x1800F8030, 0x1800F7FE8};

// First bytes of each table, to re-locate it if the module is re-dumped or rebased (the tables have
// no code xrefs). These are the standard AES/GHASH constants. eac_crypto.hpp signature [seen:1]
inline constexpr std::uint8_t kEacAesSboxSig[8]    = {0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5};
inline constexpr std::uint8_t kEacAesInvSboxSig[8] = {0x52, 0x09, 0x6a, 0xd5, 0x30, 0x36, 0xa5, 0x38};
inline constexpr std::uint8_t kEacAesTe0Sig[4]     = {0xc6, 0x63, 0x63, 0xa5}; // big-endian Te0[0]
inline constexpr std::uint8_t kEacAesTd0Sig[4]     = {0x51, 0xf4, 0xa7, 0x50}; // big-endian Td0[0]
inline constexpr std::uint8_t kEacGhashPolySig[8]  = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe1};
// NOT ChaCha20-Poly1305: no "expand 32-byte k" / "expand 16-byte k" constant; the ~306 "Poly1305
// clamp" byte hits are coincidental. NOT the blob cipher: the 8 readable "...AES-...-GCM..." strings
// near 0x180104A63 are TLS ciphersuite names from an embedded TLS stack (backend HTTPS), not this.

// ---------------------------------------------------------------------------------------
// EOS SDK AntiCheat API + ProtectMessage envelope
// ---------------------------------------------------------------------------------------

// VRChat drives EAC through the EOS SDK AntiCheat Client API. The exported C functions are thin vtable
// wrappers over Epic::OnlineServices::FAntiCheatClient; each validates its args and does ONE indirect
// call into the EAC module (which runs the AES-256-GCM above). The API has TWO distinct message paths:
// the anti-cheat protocol's own messages (AddNotifyMessageToServer / ReceiveMessageFromServer -- what the
// Photon event-66 blob carries, see vrc_eac), and ProtectMessage / UnprotectMessage, which seal arbitrary
// GAME payloads. VAs in EOSSDK-Win64-Shipping.dll (base 0x180000000); roles in vrc_eac::EacApiCall. Not a
// byte layout: a table of constants. eac_protocol.hpp api [seen:1]
struct EacEosApi {
    std::uint64_t begin_session;            // 0x180666990 EOS_AntiCheatClient_BeginSession
    std::uint64_t end_session;              // 0x180666A00 EOS_AntiCheatClient_EndSession
    std::uint64_t add_notify_msg_to_server; // 0x1806665D0 anti-cheat channel: register the outbound-blob callback
    std::uint64_t receive_msg_from_server;  // 0x180666D20 anti-cheat channel: feed an inbound event-66 blob
    std::uint64_t get_protect_out_length;   // 0x180666D90 EOS_AntiCheatClient_GetProtectMessageOutputLength
    std::uint64_t protect_message;          // 0x180666E00 seal an outbound GAME message (not the anti-cheat channel above)
    std::uint64_t unprotect_message;        // 0x180666E80 open an inbound protected GAME message
};
inline constexpr EacEosApi kEacEosApi{
    0x180666990, 0x180666A00, 0x1806665D0, 0x180666D20, 0x180666D90, 0x180666E00, 0x180666E80};

// Each export does: if (args ok) return (*(fn**)(*(void**)*a1 + OFF))(*a1); else return 10
// (EOS_InvalidParameters). OFF selects the method on the inner object's vtable (slot = OFF/8).
// Not a byte layout. eac_protocol.hpp vtable; [xref decompiled EOS_AntiCheatClient_ProtectMessage] [seen:1]
struct EacEosVtable {
    std::uint32_t begin_session_off;  // 80  (0x50, slot 10)
    std::uint32_t get_out_length_off; // 152 (0x98, slot 19)
    std::uint32_t protect_off;        // 160 (0xA0, slot 20)
    std::uint32_t unprotect_off;      // 168 (0xA8, slot 21)
};
inline constexpr EacEosVtable kEacEosVtable{80, 152, 160, 168};
inline constexpr std::int32_t kEacEosInvalidParameters = 10; // returned on a null/bad argument

// Error strings in EOSSDK .rdata that pin the scheme down: ProtectMessage needs a KEY established
// first (not a static secret), and protection must be initialised and the mode valid. eac_protocol.hpp
inline constexpr std::string_view kEacErrSessionKeyRequired    = "EOS_AntiCheat_ProtectMessageSessionKeyRequired";
inline constexpr std::string_view kEacErrValidationFailed      = "EOS_AntiCheat_ProtectMessageValidationFailed";
inline constexpr std::string_view kEacErrInitFailed            = "EOS_AntiCheat_ProtectMessageInitializationFailed";
inline constexpr std::string_view kEacErrProtectionUnavailable = "EOS_AntiCheat_ClientProtectionNotAvailable";
inline constexpr std::string_view kEacErrInvalidMode           = "EOS_AntiCheat_InvalidMode";

// EOS_AntiCheatClient_ProtectMessage output format, per the EOS SDK contract and the
// GetProtectMessageOutputLength = plaintext_len + 16 decider: AEAD (AES-256-GCM) ciphertext the same
// length as the plaintext, then a 16-byte GCM tag. ProtectMessage/UnprotectMessage seal arbitrary GAME
// payloads; they are NOT the anti-cheat message channel that carries the Photon event-66 blob
// (vrc_eac::EacBlob rides ReceiveMessageFromServer / the AddNotifyMessageToServer callback). [uncertain]
// how the two relate: the source research saw a matching 0x14 prefix (vrc_eac::EacBlobPrefix -- 02 00, a
// kind byte, a per-session tag) on event-66 blobs, so they likely share this AES-256-GCM machinery and the
// server-negotiated session key -- but the smallest event-66 blobs are 24 bytes, too short to hold a
// 16-byte GCM tag after a 0x14 prefix, so not every event-66 blob is a full AEAD envelope.
// eac_protocol.hpp "Wire envelope" [seen:1]
struct EacProtectMessageOutput {       // variable size; parse in member order
    std::vector<std::uint8_t> ciphertext;  // AEAD ciphertext, same length as the plaintext [uncertain] body layout
    std::uint8_t              auth_tag[16]; // trailing 16-byte GCM tag (GetProtectMessageOutputLength = plaintext_len + 16)
};

// THE HARD LIMIT (a property, not a layout): ProtectMessage/UnprotectMessage are keyed by a
// per-session key established during the authenticated RegisterClient/BeginSession handshake with the
// EAC backend. The key is not a static client secret and not purely client-derivable, so even a full,
// correct AES-256-GCM implementation cannot forge a blob a VRChat server accepts without the live
// session key. This is the same boundary vrc_eac describes from the wire side (the op-226 join gate and
// the continuous event-66 attestation): understanding the cipher does not remove the need for a genuine
// session. eac_protocol.hpp "THE HARD LIMIT".

// ---------------------------------------------------------------------------------------
// Kernel driver process protection
// ---------------------------------------------------------------------------------------

// When the kernel driver (EasyAntiCheat_EOS.sys) protects VRChat.exe, external tampering with the
// game process is refused. These are the operations observed to fail against a protected process;
// [uncertain] ones were not pinned down. Values index this list. EAC_RESEARCH_NOTES.md
// "Protection Mechanisms" [tested: injection attempts] [seen:1]
enum class EacBlockedNtCall : std::uint8_t {
    AllocateVirtualMemory, // NtAllocateVirtualMemory (VirtualAllocEx)
    WriteVirtualMemory,    // NtWriteVirtualMemory (WriteProcessMemory) -> ERROR_NOACCESS (998)
    ProtectVirtualMemory,  // NtProtectVirtualMemory (VirtualProtectEx)
    MapViewOfSection,      // NtMapViewOfSection -> STATUS_ACCESS_DENIED (0xC0000022)
    CreateThreadEx,        // NtCreateThreadEx (CreateRemoteThread)
    SetContextThread,      // NtSetContextThread (thread hijacking)
    QueueApcThread,        // NtQueueApcThread (APC injection)
    ReadVirtualMemory,     // NtReadVirtualMemory [uncertain] may be allowed
    OpenProcessAllAccess,  // NtOpenProcess PROCESS_ALL_ACCESS [uncertain]
    DuplicateProcessHandle,// NtDuplicateObject for process handles [uncertain]
};

// Status codes returned to a caller that the driver refuses. Stored as the raw NTSTATUS/Win32 value.
// EAC_RESEARCH_NOTES.md "Final Results" [tested]
enum class EacBlockedStatus : std::uint32_t {
    ErrorNoAccess       = 998,        // Win32 ERROR_NOACCESS, from a blocked WriteProcessMemory
    StatusAccessDenied  = 0xC0000022, // NTSTATUS, from a blocked NtMapViewOfSection
};

// When the kernel driver's per-process protection turns on, relative to the launch chain. The driver
// protects the game process (the launcher's child), not the launcher itself; the child is protected
// from creation (CREATE_SUSPENDED does not open a window, the driver hooks process creation). Values
// are ordered stages. EAC_RESEARCH_NOTES.md "Protection Timeline"
enum class EacProtectionStage : std::uint8_t {
    LauncherStarted,   // start_protected_game.exe running, driver not yet loaded
    ModuleMapped,      // EAC module decrypted and mapped; driver loading via SCM
    DriverLoaded,      // driver up; it protects child processes, so the launcher is still unprotected
    GameProtected,     // VRChat.exe created and immediately protected; external mem/thread ops refused
};

// Respawn: start_protected_game.exe re-launches VRChat.exe clean if it sees an unauthorised module in
// the first game process (observed even with the EAC service stopped, so the respawn logic is in the
// launcher, not the driver service). The launcher creates the game with these flags and a startup
// timestamp on the command line. A VRChat.exe started directly (not through the launcher) runs
// offline only ("Can't Travel"). EAC_RESEARCH_NOTES.md "Process Respawn Mechanism" [tested] [seen:1]
inline constexpr std::uint32_t kEacRespawnCreateFlags = 0x04000400; // CreateProcessW dwCreationFlags observed
inline constexpr std::string_view kEacStartupTsArg    = "--startup-begin-ts="; // launcher -> VRChat.exe cmdline

} // namespace vrc_eac_module
