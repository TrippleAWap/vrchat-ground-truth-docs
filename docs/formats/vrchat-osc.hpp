// Format:  VRChat OSC: the local, unencrypted Open Sound Control interface (OSC 1.0 messages
//          over UDP on localhost), the address set VRChat sends and accepts, the value enums of
//          its built-in parameters, the per-avatar OSC config JSON VRChat writes to disk, and the
//          OSCQuery HTTP/JSON discovery service advertised over mDNS. No EAC, no Photon.
// Files:   %USERPROFILE%\AppData\LocalLow\VRChat\VRChat\OSC\<usr_id>\Avatars\<avtr_id>.json
//          (OscAvatarConfig; UTF-8 with BOM).
// Covers:  the current desktop client (address literals from an Il2CppDumper dump.cs) and the
//          mobile build com.vrchat.mobile_v2026.4.10100 (global-metadata.dat string table); 439
//          on-disk avatar configs of one machine. Status tags of docs/protocol/vrchat-osc.md map to:
//          [dump] / [file] = unmarked (address literal in the string table / seen in the configs,
//          with [seen:N] where the note counts); [spec] = "[uncertain] VRChat docs only" (the
//          address is a dump literal, the argument shape is not captured); [osc] = OSC 1.0 spec.
//          Out of scope: OSC bundles ('#bundle'; VRChat sends single messages per parameter:
//          [uncertain], TODO confirm), OSC type tags VRChat is not documented to use (b, h, t, d,
//          ...), the mDNS wire format.
// Order:   OSC 1.0: every numeric argument is big-endian (marked BE); every item (address,
//          type-tag string, string argument) is NUL-terminated and padded with NULs to a multiple
//          of 4 bytes relative to the message start; int32 and float32 arguments are 4 bytes and
//          stay aligned. JSON: UTF-8; keys given in quotes in each member comment.
// Sources: docs/protocol/vrchat-osc.md (§1-§9).
// History: 2026-12-21 created from docs/protocol/vrchat-osc.md.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace vrc_osc {

// ---------------------------------------------------------------------------------------
// Transport
// ---------------------------------------------------------------------------------------

// UDP ports on localhost. The launch option --osc=<inPort>:<outIP>:<outPort> overrides them
// ([uncertain] VRChat docs only). Enabled in-game: Action Menu -> Options -> OSC -> Enabled.
// docs/protocol/vrchat-osc.md §1
enum class OscPort : std::uint16_t {
    Input  = 9000, // app -> VRChat; dump literal OSC_PORT
    Output = 9001, // VRChat -> app. [uncertain] VRChat docs only
};

// OSC 1.0 type tags VRChat uses (the characters after ',' in the type-tag string).
// docs/protocol/vrchat-osc.md §1 ([osc])
enum class OscTypeTag : char {
    Int32   = 'i', // OscInt32Arg
    Float32 = 'f', // OscFloat32Arg
    True    = 'T', // no argument bytes: the tag is the value
    False   = 'F', // no argument bytes
    String  = 's', // OSC-string argument
};

#pragma pack(push, 1)

// 'i' argument. docs/protocol/vrchat-osc.md §1
struct OscInt32Arg {           // 0x04 bytes
    std::uint32_t value;       // 0x00 BE int32 (two's complement)
};
static_assert(sizeof(OscInt32Arg) == 0x04);

// 'f' argument. docs/protocol/vrchat-osc.md §1
struct OscFloat32Arg {         // 0x04 bytes
    std::uint32_t value;       // 0x00 BE float (IEEE 754 binary32); read std::bit_cast<float>(std::byteswap(value))
};
static_assert(sizeof(OscFloat32Arg) == 0x04);

#pragma pack(pop)

// One decoded argument; which alternative is set by the matching type tag.
using OscArgument = std::variant<std::int32_t,    // 'i'
                                 float,           // 'f'
                                 std::uint8_t,    // 'T' (1) / 'F' (0): no bytes on the wire
                                 std::string>;    // 's'

// One OSC message (one UDP datagram). docs/protocol/vrchat-osc.md §1
// Example from the note (illustrative, not captured): "/avatar/parameters/VRCEmote" ,i 2 =
// address (27 chars + NUL, padded to 28), ",i" (+ NUL, padded to 4), then 00 00 00 02.
struct OscMessage {                       // variable size; parse in member order
    std::string              address;     // 0x00 ASCII, NUL-terminated, then pad to 4-byte boundary; starts with '/'
    std::string              type_tags;   // ',' then one OscTypeTag per argument; NUL-terminated, padded to 4
    std::vector<OscArgument> args;        // one per type tag, in tag order: 'i' 4 bytes BE, 'f' 4 bytes BE, 's' OSC-string,
                                          // 'T'/'F' no bytes; until end of datagram
};

// ---------------------------------------------------------------------------------------
// Value enums
// ---------------------------------------------------------------------------------------

// /avatar/parameters/GestureLeft and GestureRight (Int). Names: VRChat docs ([uncertain]
// [spec]); range 0-7 seen in the on-disk configs. docs/protocol/vrchat-osc.md §2, §6
enum class OscGesture : std::int32_t {
    Neutral     = 0,
    Fist        = 1,
    HandOpen    = 2,
    FingerPoint = 3,
    Victory     = 4,
    RockNRoll   = 5,
    HandGun     = 6,
    ThumbsUp    = 7,
};

// /avatar/parameters/Viseme (Int, 0-14). docs/protocol/vrchat-osc.md §2, §6
enum class OscViseme : std::int32_t {
    sil = 0, PP = 1, FF = 2, TH = 3, DD = 4, kk = 5, CH = 6, SS = 7,
    nn = 8, RR = 9, aa = 10, E = 11, I = 12, O = 13, U = 14,
};

// /avatar/parameters/TrackingType (Int). docs/protocol/vrchat-osc.md §2, §6
enum class OscTrackingType : std::int32_t {
    Uninitialized = 0,
    Generic       = 1, // generic rig / no tracking / desktop
    HandsOnly     = 2,
    ThreePoint    = 3, // head + 2 hands
    FourPoint     = 4,
    // 5 unused ([uncertain] VRChat docs only)
    FullBody      = 6, // 6+ points
};

// /avatar/parameters/VRMode (Int). docs/protocol/vrchat-osc.md §2
enum class OscVrMode : std::int32_t {
    Desktop = 0,
    Vr      = 1,
};

// OscAvatarConfigEndpoint "type". docs/protocol/vrchat-osc.md §7
enum class OscConfigValueType : std::uint8_t {
    Int,   // "Int"   -> OSC 'i'
    Float, // "Float" -> OSC 'f'
    Bool,  // "Bool"  -> OSC 'T' / 'F'
};

// Bit mask. OSCQuery node "ACCESS". docs/protocol/vrchat-osc.md §8
enum class OscQueryAccess : std::uint8_t {
    Read  = 0x01, // 1 read
    Write = 0x02, // 2 write; 3 = both
};

// ---------------------------------------------------------------------------------------
// Address tables
// ---------------------------------------------------------------------------------------

enum class OscDirection : std::uint8_t {
    Output, // VRChat -> app, port 9001
    Input,  // app -> VRChat, port 9000
};

// One address with its argument tags (OSC type-tag string without the ',').
struct OscAddress {
    std::string_view address;   // full OSC address
    std::string_view arg_tags;  // e.g. "i", "f", "T" (T or F), "fff"; "" = TODO shape unknown
    OscDirection     direction;
};

// Address prefixes (dump literals); VRChat appends the parameter / control name.
// docs/protocol/vrchat-osc.md §2-§4
inline constexpr std::string_view kAvatarParametersPrefix = "/avatar/parameters/";
inline constexpr std::string_view kInputPrefix            = "/input/";
inline constexpr std::string_view kTrackersPrefix         = "/tracking/trackers/"; // then <n> 1-8 or "head", then "/position" | "/rotation"
inline constexpr std::string_view kUserCameraPrefix       = "/usercamera/";
inline constexpr std::string_view kDollyPrefix            = "/dolly/";

// Built-in output parameters: /avatar/parameters/<name>, VRChat -> app, read-only (writing has no
// effect). Present in 439/439 configs [seen:439] unless marked 93%; every name is also a dump
// literal. Custom avatar parameters use the same prefix in both directions (address and type from
// OscAvatarConfig; VRChat can remap the address there).
// docs/protocol/vrchat-osc.md §2
inline constexpr std::array<OscAddress, 30> kBuiltinOutputParameters{{
    {"/avatar/parameters/IsLocal",            "T", OscDirection::Output}, // Bool; true on the wearer's own client ([uncertain] [spec])
    {"/avatar/parameters/Viseme",             "i", OscDirection::Output}, // OscViseme
    {"/avatar/parameters/Voice",              "f", OscDirection::Output}, // 0-1 microphone loudness
    {"/avatar/parameters/GestureLeft",        "i", OscDirection::Output}, // OscGesture; 93% of configs
    {"/avatar/parameters/GestureRight",       "i", OscDirection::Output}, // OscGesture; 93% of configs
    {"/avatar/parameters/GestureLeftWeight",  "f", OscDirection::Output}, // 0-1 trigger analog
    {"/avatar/parameters/GestureRightWeight", "f", OscDirection::Output}, // 0-1
    {"/avatar/parameters/AngularY",           "f", OscDirection::Output}, // angular velocity about Y
    {"/avatar/parameters/VelocityX",          "f", OscDirection::Output}, // local velocity, right; 93%
    {"/avatar/parameters/VelocityY",          "f", OscDirection::Output}, // up
    {"/avatar/parameters/VelocityZ",          "f", OscDirection::Output}, // forward; 93%
    {"/avatar/parameters/VelocityMagnitude",  "f", OscDirection::Output}, // >= 0
    {"/avatar/parameters/Upright",            "f", OscDirection::Output}, // 0-1, 1 standing; 93%
    {"/avatar/parameters/Grounded",           "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/Seated",             "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/AFK",                "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/TrackingType",       "i", OscDirection::Output}, // OscTrackingType
    {"/avatar/parameters/VRMode",             "i", OscDirection::Output}, // OscVrMode
    {"/avatar/parameters/MuteSelf",           "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/InStation",          "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/Earmuffs",           "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/IsOnFriendsList",    "T", OscDirection::Output}, // Bool; wearer is on the viewer's friends list
    {"/avatar/parameters/IsAnimatorEnabled",  "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/ScaleModified",      "T", OscDirection::Output}, // Bool
    {"/avatar/parameters/ScaleFactor",        "f", OscDirection::Output}, // current / default scale
    {"/avatar/parameters/ScaleFactorInverse", "f", OscDirection::Output}, // 1 / ScaleFactor
    {"/avatar/parameters/EyeHeightAsMeters",  "f", OscDirection::Output}, // metres
    {"/avatar/parameters/EyeHeightAsPercent", "f", OscDirection::Output}, // 0-1 of the allowed range
    {"/avatar/parameters/PreviewMode",        "i", OscDirection::Output}, // non-zero in preview / thumbnail capture
    {"/avatar/parameters/AvatarVersion",      "i", OscDirection::Output}, // 3 for SDK3; dump literal only, in no config [seen:0]
}};

// Other VRChat -> app addresses. docs/protocol/vrchat-osc.md §2, §3
inline constexpr std::array<OscAddress, 7> kOtherOutputAddresses{{
    {"/avatar/change",                   "s", OscDirection::Output}, // new avtr_... id when the local avatar loads / changes
    {"/avatar/name",                     "",  OscDirection::Output}, // TODO shape; "(query) current avatar name"
    {"/avatar/eyeheight",                "",  OscDirection::Output}, // TODO shape; current eye height, metres
    {"/avatar/eyeheightmin",             "",  OscDirection::Output}, // TODO shape and direction
    {"/avatar/eyeheightmax",             "",  OscDirection::Output}, // TODO shape and direction
    {"/avatar/eyeheightscalingallowed",  "",  OscDirection::Output}, // TODO shape and direction
    {"/avatar/avatarfullfacetracking",   "",  OscDirection::Output}, // TODO shape and direction
}};

// /input/<Axis>: Float -1.0 .. 1.0, held until re-sent (send 0 to stop). Names are dump literals;
// shape [uncertain] VRChat docs only. docs/protocol/vrchat-osc.md §3
inline constexpr std::array<OscAddress, 10> kInputAxes{{
    {"/input/Vertical",       "f", OscDirection::Input}, // forward (+) / back (-)
    {"/input/Horizontal",     "f", OscDirection::Input}, // strafe right (+) / left (-)
    {"/input/LookHorizontal", "f", OscDirection::Input}, // turn right (+) / left (-)
    {"/input/LookVertical",   "f", OscDirection::Input}, // look up / down (VR / flight)
    {"/input/UseAxisRight",   "f", OscDirection::Input},
    {"/input/GrabAxisRight",  "f", OscDirection::Input},
    {"/input/MoveHoldFB",     "f", OscDirection::Input}, // held object forward / back
    {"/input/SpinHoldCwCcw",  "f", OscDirection::Input},
    {"/input/SpinHoldUD",     "f", OscDirection::Input},
    {"/input/SpinHoldLR",     "f", OscDirection::Input},
}};

// /input/<Button>: Int 1 pressed / 0 released ([uncertain] VRChat docs: "or Bool"). Names are dump
// literals. /input/system/click (internal UI click) is also a literal, not in the public set.
// docs/protocol/vrchat-osc.md §3
inline constexpr std::array<OscAddress, 21> kInputButtons{{
    {"/input/MoveForward",          "i", OscDirection::Input},
    {"/input/MoveBackward",         "i", OscDirection::Input},
    {"/input/MoveLeft",             "i", OscDirection::Input},
    {"/input/MoveRight",            "i", OscDirection::Input},
    {"/input/LookLeft",             "i", OscDirection::Input},
    {"/input/LookRight",            "i", OscDirection::Input},
    {"/input/Jump",                 "i", OscDirection::Input}, // if the world allows it
    {"/input/Run",                  "i", OscDirection::Input},
    {"/input/ComfortLeft",          "i", OscDirection::Input},
    {"/input/ComfortRight",         "i", OscDirection::Input},
    {"/input/DropRight",            "i", OscDirection::Input},
    {"/input/UseRight",             "i", OscDirection::Input},
    {"/input/GrabRight",            "i", OscDirection::Input},
    {"/input/DropLeft",             "i", OscDirection::Input},
    {"/input/UseLeft",              "i", OscDirection::Input},
    {"/input/GrabLeft",             "i", OscDirection::Input},
    {"/input/PanicButton",          "i", OscDirection::Input},
    {"/input/QuickMenuToggleLeft",  "i", OscDirection::Input},
    {"/input/QuickMenuToggleRight", "i", OscDirection::Input},
    {"/input/Voice",                "i", OscDirection::Input}, // toggle mic (push-to-talk)
    {"/input/system/click",         "",  OscDirection::Input}, // TODO shape; internal
}};

// /chatbox/input arguments, in order. Address is a dump literal; shape [uncertain] VRChat docs.
// docs/protocol/vrchat-osc.md §3
struct OscChatboxInput {
    std::string  text;             // 's'; posted text, max 144 chars
    std::uint8_t send_immediately; // 'T' / 'F'; true = post now, false = fill the keyboard
    std::uint8_t trigger_sfx;      // 'T' / 'F'; play the notification sound
};
// /chatbox/typing: one 'T' / 'F' (show / hide the typing indicator, no text).
inline constexpr std::array<OscAddress, 2> kChatbox{{
    {"/chatbox/input",  "sTT", OscDirection::Input}, // OscChatboxInput; each T may be F
    {"/chatbox/typing", "T",   OscDirection::Input},
}};

// Tracking input, app -> VRChat. Addresses are dump literals; argument shapes [uncertain] VRChat docs.
// docs/protocol/vrchat-osc.md §4
inline constexpr std::array<OscAddress, 14> kTrackingInput{{
    {"/tracking/trackers/head/position",    "fff", OscDirection::Input}, // metres, play space
    {"/tracking/trackers/head/rotation",    "fff", OscDirection::Input}, // Euler degrees
    {"/tracking/trackers/1/position",       "fff", OscDirection::Input}, // trackers 1-8: prefix is a literal, number appended
    {"/tracking/trackers/1/rotation",       "fff", OscDirection::Input}, //   ([uncertain] VRChat docs); 1 shown, 2-8 the same
    {"/tracking/vrsystem/head/pose",        "",    OscDirection::Input}, // TODO shape; /tracking/vrsystem is the root literal
    {"/tracking/vrsystem/leftwrist/pose",   "",    OscDirection::Input}, // TODO shape
    {"/tracking/vrsystem/rightwrist/pose",  "",    OscDirection::Input}, // TODO shape
    {"/tracking/eye/CenterPitchYaw",        "",    OscDirection::Input}, // combined gaze pitch + yaw, degrees; TODO tags
    {"/tracking/eye/CenterPitchYawDist",    "",    OscDirection::Input}, // + convergence distance; TODO tags
    {"/tracking/eye/CenterVec",             "",    OscDirection::Input}, // combined gaze vector; TODO tags
    {"/tracking/eye/CenterVecFull",         "",    OscDirection::Input}, // TODO tags
    {"/tracking/eye/LeftRightPitchYaw",     "",    OscDirection::Input}, // per eye; TODO tags
    {"/tracking/eye/LeftRightVec",          "",    OscDirection::Input}, // per eye vectors; TODO tags
    {"/tracking/eye/EyesClosedAmount",      "",    OscDirection::Input}, // TODO tags
}};
// /tracking/face/v1: face-tracking channel (v1 schema); TODO shape.

// /usercamera/<name> controls (dump literals; argument shapes TODO, "mostly T/F toggles or f / i
// values" per the note). docs/protocol/vrchat-osc.md §5
inline constexpr std::array<std::string_view, 38> kUserCameraNames{{
    // capture and state
    "Capture", "CaptureDelayed", "Close", "Lock", "Mode", "Pose", "Duration", "PhotoRate",
    "TriggerTakesPhotos", "FlingToClose", "Streaming", "ShowUIInCamera", "ShowFocus", "AudioFromCamera",
    // visibility toggles
    "LocalPlayer", "RemotePlayer", "Environment", "GreenScreen", "DollyPathsStayVisible",
    "OrientationIsLandscape",
    // movement / flight
    "Flying", "FlySpeed", "TurnSpeed", "SmoothMovement", "SmoothingStrength", "RollWhileFlying",
    "AutoLevelRoll", "AutoLevelPitch", "LookAtMe", "LookAtMeXOffset", "LookAtMeYOffset",
    // optics / grade
    "Zoom", "Exposure", "FocalDistance", "Aperture", "Hue", "Saturation", "Lightness",
}};
// /dolly/<name> (dump literals; shapes TODO).
inline constexpr std::array<std::string_view, 5> kDollyNames{{
    "Import", "Export", "ExportLocal", "Play", "PlayDelayed",
}};

// ---------------------------------------------------------------------------------------
// Avatar OSC config file (JSON)
// ---------------------------------------------------------------------------------------

// docs/protocol/vrchat-osc.md §7
struct OscAvatarConfigEndpoint {
    std::string        address; // "address": OSC address; may differ from /avatar/parameters/<name> (remap)
    OscConfigValueType type;    // "type": "Int" | "Float" | "Bool"
};

// docs/protocol/vrchat-osc.md §7
struct OscAvatarConfigParameter {
    std::string                            name;   // "name": avatar parameter name
    std::optional<OscAvatarConfigEndpoint> input;  // "input": only if the parameter accepts input; absent = read-only
    std::optional<OscAvatarConfigEndpoint> output; // "output": only if VRChat sends it
};

// One file per loaded avatar: ...\OSC\<usr_id>\Avatars\<avtr_id>.json, UTF-8 with BOM (read as
// utf-8-sig). [seen:439] configs on one machine. docs/protocol/vrchat-osc.md §7
struct OscAvatarConfig {
    std::string                           id;         // "id": avtr_<uuid>
    std::string                           name;       // "name": avatar name
    std::string                           hash;       // "hash": TODO meaning / algorithm
    std::vector<OscAvatarConfigParameter> parameters; // "parameters": array
};

// ---------------------------------------------------------------------------------------
// OSCQuery (HTTP + JSON, advertised over mDNS)
// ---------------------------------------------------------------------------------------

// mDNS service types (dump literals _oscjson, _osc._udp). The HTTP server listens on an ephemeral
// port. Other dump literals: HOST_INFO, OSC_PORT, FULL_PATH, OSCQueryService, AdvertiseOSCQuery,
// OSCQueryExplorer.html. docs/protocol/vrchat-osc.md §1, §8
inline constexpr std::string_view kOscQueryService = "_oscjson._tcp";
inline constexpr std::string_view kOscService      = "_osc._udp";

// GET / (and any path below it): one node of the tree. docs/protocol/vrchat-osc.md §8
struct OscQueryNode {
    std::string                 full_path; // "FULL_PATH": OSC address of this node
    std::optional<std::string>  type;      // "TYPE": OSC type tags, e.g. "f"; only on leaf nodes. [uncertain] presence rule
    std::optional<std::uint8_t> access;    // "ACCESS": OscQueryAccess bits; 1 read, 2 write, 3 both
    std::optional<std::string>  value;     // "VALUE": current value, kept as raw JSON. TODO exact form; not captured
    std::vector<std::pair<std::string, OscQueryNode>> contents; // "CONTENTS": child name -> node; only on containers
};

// GET /?HOST_INFO. TODO capture: the EXTENSIONS map is not pinned. docs/protocol/vrchat-osc.md §8
struct OscQueryHostInfo {
    std::string   name;          // "NAME"
    std::string   osc_ip;        // "OSC_IP"
    std::uint16_t osc_port;      // "OSC_PORT": VRChat's input port, 9000
    std::string   osc_transport; // "OSC_TRANSPORT": TODO value; not captured
    std::vector<std::pair<std::string, std::string>> extensions; // "EXTENSIONS": object, name -> raw JSON value; TODO keys and value types
};

} // namespace vrc_osc
