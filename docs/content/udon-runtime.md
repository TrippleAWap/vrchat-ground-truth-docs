# Udon runtime and networking

Udon is the scripting system of VRChat worlds. World code is compiled to byte code, stored in the
world bundle, and run by an interpreter inside the client. This page describes that program format,
the interpreter, and how synced variables, network events, ownership and persistence turn into
Photon events. The events themselves are laid out in
[vrchat-events](../protocol/vrchat-photon.md).

Everything here is for client **2026.4.1** (bundle 2026.4.10100, iOS arm64) unless a line says
otherwise. The desktop build has different native addresses, and platform-specific values may
differ.

Evidence marks:

- `[decomp: X]` type, field, enum or constant read from the decompiled metadata of this build.
- `[disasm: X @0xRVA]` behaviour read from the arm64 code at that address.
- `[docs]` or `[docs: URL]` official documentation only, not checked in the binary. Pages are listed
  under [Sources](#sources).
- `[uncertain]` inferred; the line says from what. `SPEC-GAP:` known unknown.

## 1. From world code to wire events

| World concept | Event code | Direction | Section |
|---|---|---|---|
| Synced variables, Manual, compact | 10 | owner → others | [6](#6-synced-variables) |
| Synced variables, Continuous, compact | 17 | owner → others | [6](#6-synced-variables) |
| Synced variables, chunked | 11 | owner → others | [6](#6-synced-variables) |
| `SendCustomNetworkEvent` | 18 | any → owner or others | [7](#7-custom-network-events-event-18) |
| `VRCObjectSync` | 16 (7 in one state) | owner → others | [9](#9-vrc-components) |
| Request ownership | 21 | requester → room | [8](#8-ownership) |
| Ownership changed | 22 | owner or requester → room | [8](#8-ownership) |
| Ownership of many objects | 20 | server → client | [8](#8-ownership) |
| State for a late joiner | 24 | server → client | [10](#10-late-joiners) |
| World description used by the server | 25 | client → server | [10](#10-late-joiners) |
| New master | 27 | server → client | [8](#8-ownership) |
| Saved player data applied | 28 | server → client | [11](#11-persistence) |
| Saved instance data applied | 29 | server → client | [11](#11-persistence) |
| Rate limits, counter reset | 34, 35 | server → client | [7](#rate-limits) |

Payload structs for these codes are in [vrchat-events](../protocol/vrchat-photon.md). The client has
its own debug name for each code, which settles several labels
`[disasm: network statistics class static constructor @0x21414A8]`:

| Code | Client name | Code | Client name |
|---|---|---|---|
| 7 | `vrc_serialization` | 22 | `ownership_transfer` |
| 9 | `vrc_reliable_serialization` | 23 | `restricted_views` |
| 10, 11 | `udon_serialization` | 24 | `serialization_recovery` |
| 12 | `player_serialization` | 25 | `instance_metadata` |
| 13 | `player_big_serialization` | 26 | `notify_suspend` |
| 14, 15, 61 | `prop_serialization` | 27 | `master_transfer` |
| 16 | `physics_serialization` | 28 | `on_player_restored` |
| 17 | `udon_unreliable_serialization` | 29 | `on_instance_restored` |
| 18 | `udon_network_call` | 30 | `request_no_persist` |
| 20 | `ownership_collection` | 34 | `set_network_limits` |
| 21 | `ownership_request` | 35 | `reset_event_counts` |

## 2. UdonBehaviour

`VRC.Udon.UdonBehaviour` is the component on the GameObject. These are the fields that matter to a
reader of a world bundle `[decomp: VRC.Udon/VRC/Udon/UdonBehaviour.cs]`. Offsets are in the live
object, not in the bundle.

| Field | Offset | Meaning |
|---|---|---|
| `SynchronizePosition` | 0x50 | Obsolete. Position sync is `VRCObjectSync` now |
| `SynchronizeAnimation` | 0x51 | Bool, legacy |
| `AllowCollisionOwnershipTransfer` | 0x52 | Obsolete, moved to `VRCObjectSync` |
| `Reliable` | 0x53 | Obsolete, replaced by `_syncMethod` |
| `_syncMethod` | 0x54 | `Networking.SyncType`, see below |
| `serializedProgramAsset` | 0x58 | Reference to the program container |
| `serializedPublicVariablesBytesString` | 0xC8 | Base64 of an Odin-serialized `UdonVariableTable` |
| `publicVariablesUnityEngineObjects` | 0xD0 | Unity references used by that table, by index |
| `publicVariablesSerializationDataFormat` | 0xD8 | Odin `DataFormat` |

`publicVariables` (0x48) is the decoded table and is not itself stored. A table entry is a symbol
name plus a typed value. The values override the defaults that are baked into the program heap.

`Networking.SyncType`: `Unknown` 0, `None` 1, `Continuous` 2, `Manual` 3
`[decomp: VRCSDKBase/VRC/SDKBase/Networking.cs]`.

At run time the behaviour keeps an event table that maps an event name to a list of code addresses.
Built-in events start with an underscore, for example `_start`, `_onDeserialization`,
`_onPreSerialization`, `_onPostSerialization`, `_onOwnershipRequest`, `_onOwnershipTransferred`,
`_onPlayerRestored` and `_onPlayerDataUpdated`. Event arguments are written into heap variables
before the program runs.

## 3. Program container

`VRC.Udon.ProgramSources.SerializedUdonProgramAsset` is a ScriptableObject
`[decomp: SerializedUdonProgramAsset]`.

| Field | Offset | Meaning |
|---|---|---|
| `serializedProgramCompressedBytes` | 0x18 | gzip of the serialized program |
| `serializedProgramBytesString` | 0x20 | Base64 text of the serialized program, not compressed |
| `serializedSignature` | 0x28 | Program signature |
| `programUnityEngineObjects` | 0x30 | Unity references used by the heap, by index |
| `networkCallingEntrypointMetadata` | 0x38 | One entry per `[NetworkCallable]` method |
| `serializationDataFormat` | 0x48 | Odin `DataFormat`: `Binary` 0, `JSON` 1, `Nodes` 2. Default `Binary` |

The loader works in this order `[disasm: ReadSerializedProgram @0xB7B8F88]`:

1. If `serializedProgramCompressedBytes` is not empty, gunzip it.
2. Otherwise Base64-decode `serializedProgramBytesString`.
3. Deserialize the bytes with the Odin serializer, using the data format and object list above.

`networkCallingEntrypointMetadata` entries hold `_maxEventsPerSecond` (0x10), `_name` (0x18) and
`_parameters` (0x20). A parameter is a `_name` and a `_type` (`VRCUdonSyncType`, see
[section 6](#variable-types)). Validation requires a name of 1 to 1024 characters, at most
8 parameters, a rate from 1 to 100, and a non-empty name and known type for each parameter
`[disasm: NetworkCallingEntrypointMetadata.Validate @0xEBDA188]`.

The client can require signed programs in a world. When the check fails it logs
`Program signature verification failed for ...`. The scheme is not covered here.

### UdonProgram

The deserialized object `[decomp: VRC.Udon.Common/VRC/Udon/Common/UdonProgram.cs]`:

| Member | Type | Notes |
|---|---|---|
| `InstructionSetIdentifier` | string | Must be `UDON` |
| `InstructionSetVersion` | int | Must be at most 1 |
| `ByteCode` | byte[] | See [section 4](#4-virtual-machine) |
| `Heap` | `IUdonHeap` | Initial values and types |
| `EntryPoints` | `IUdonSymbolTable` | Event name to code address |
| `SymbolTable` | `IUdonSymbolTable` | Variable name to heap address |
| `SyncMetadataTable` | `IUdonSyncMetadataTable` | Which variables are synced |
| `UpdateOrder` | int | Order among behaviours for `Update` events |

The identifier and version checks are in `[disasm: UdonVM.LoadProgram @0xB955DB8]`. Nested objects
use these serialized names, read from their deserialization constructors:

| Object | Names | Constructor |
|---|---|---|
| Heap | `HeapCapacity`, `HeapDump` | `@0xB799CB8` |
| Symbol | `Name`, `Type`, `Address` | `@0xB79A608` |
| Symbol table | `Symbols`, `ExportedSymbols` | `@0xB79C894` |
| Sync metadata | `Name`, `Properties` | `@0xB79D29C` |
| Sync property | `Name`, `InterpolationAlgorithm` | `@0xB79CF60` |

A sync entry names a variable, and its property carries the interpolation: `None` 0, `Linear` 1,
`Smooth` 2. Exported symbols are the public ones. An exported entry point can be called by name.

## 4. Virtual machine

`VRC.Udon.VM.UdonVM` is a stack machine. The stack holds only 32-bit unsigned integers, which are
heap addresses. There is no call instruction, no local variable and no arithmetic: all work is done
by calling C# functions with `EXTERN`.

Byte code is a sequence of 32-bit **big-endian** words, converted once at load
`[disasm: ProcessByteCode @0xB956050]`. Each instruction is an opcode word, followed by one operand
word for some opcodes. Addresses are byte offsets and must be multiples of 4.

### Opcodes

Values from `[decomp: VRC.Udon.VM/VRC/Udon/VM/Common/OpCode.cs]`. Effects from
`[disasm: UdonVM.Interpret @0xB95626C]`. Value 3 is not defined.

| Opcode | Value | Size (bytes) | Operand | Stack | Effect |
|---|---|---|---|---|---|
| `NOP` | 0 | 4 | none | 0 | Nothing |
| `PUSH` | 1 | 8 | heap address | +1 | Pushes the operand itself |
| `POP` | 2 | 4 | none | −1 | Discards the top |
| `JUMP_IF_FALSE` | 4 | 8 | code address | −1 | Pops the address of a bool. Jumps if it is false |
| `JUMP` | 5 | 8 | code address | 0 | Jumps |
| `EXTERN` | 6 | 8 | heap address of the signature | −N | Calls a C# function with N parameters |
| `ANNOTATION` | 7 | 8 | ignored | 0 | Nothing |
| `JUMP_INDIRECT` | 8 | 8 | heap address of a uint | 0 | Jumps to the stored value |
| `COPY` | 9 | 4 | none | −2 | Pops the destination address, then the source address, and copies |

Notes:

- For `EXTERN`, the first pushed address is the first parameter.
- The heap slot of an `EXTERN` starts as a string. On first use the VM looks up the function and its
  parameter count, and overwrites the slot with a cached delegate. A dump of a live heap therefore
  shows `CachedUdonExternDelegate` where the file has strings.
- The program ends when the program counter is `0xFFFFFFFF` or past the end of the code. Compilers
  emit `JUMP, 0xFFFFFFFC` for this `[docs]`.
- A jump to an unaligned address raises `Unaligned jump address`.

### Limits and errors

| Limit | Value | Source |
|---|---|---|
| Time per program run | 10,000 ms | `[decomp: UdonVM.MAX_VM_TIME_MS]`, compared in `Interpret` |
| Initial stack | 1024 entries, doubles when full | `[decomp: UdonVM.INITIAL_STACK_SIZE]`, `Interpret` |
| Default heap | 512 slots | `[decomp: UdonHeap.DEFAULT_CAPACITY]` |
| Maximum heap | 1,048,576 slots | `[decomp: UdonHeap.MAXIMUM_CAPACITY]` |

No instruction count limit was found in the interpreter. The clock is checked only at
`JUMP_IF_FALSE`, `JUMP`, `JUMP_INDIRECT` and `EXTERN`, so one slow extern can overrun the limit
before it is noticed. The check is skipped when a debugger is attached.

Any exception, including the timeout, stops the behaviour
`[disasm: UdonBehaviour.RunProgram @0xB7AB2B0]`:

1. The error is logged, with
   `Udon VM execution errored, this UdonBehaviour will be halted.`
2. The behaviour is flagged as errored and its `enabled` is set to false.
3. It runs no more events. Nothing restarts it for the rest of the instance `[uncertain]`: no
   reset was found in the code that was read.

A stack underflow does not throw. The VM returns result 1, and the behaviour halts with
`Udon VM returned a failure result code (no exception thrown).` Other behaviours keep running.

### Heap and strong boxes

`UdonHeap` is an array of `IStrongBox`. Each slot holds a `StrongBox<T>`, so the declared type stays
with the value. Slots are addressed by index, and one behaviour owns one heap.
`[decomp: VRC.Udon.Common/VRC/Udon/Common/UdonHeap.cs]`

`UdonGameObjectComponentHeapReference` is a placeholder with a `Type`. It stands for the behaviour's
own GameObject or component until load, which matches the assembler keyword `this`
`[uncertain, from the type and field name]`.

## 5. Externs and security

A signature has two parts separated by the first dot
`[disasm: UdonWrapper.GetExternFunctionDelegate @0xBE313D4]`:

```text
UnityEngineTransform.__Find__SystemString__UnityEngineTransform
└ module name        └ function name
```

| Part | Rule |
|---|---|
| Module name | C# type name with `.` and `+` removed, for example `VRCSDKBaseVRCPlayerApi` |
| Function name | `__` + method + `__` + parameter types joined by `_` + `__` + return type |
| No parameters | The parameter part is absent: `__DetachChildren__SystemVoid` |
| Property | `__get_position__UnityEngineVector3`, `__set_position__UnityEngineVector3__SystemVoid` |
| Constructor | Method name is `ctor` `[docs]` |
| Array type | `Array` suffix, for example `SystemInt32Array` |
| `ref` or `out` | `Ref` suffix `[docs]` |
| Generic | `T`, `TArray` or `ListT` in place of the type |

The instance (`this`) comes first in the pushed parameters and the return address comes last. The
instance does not appear in the signature, so a signature does not say whether a method is static
`[docs: https://creators.vrchat.com/worlds/udon/vm-and-assembly/]`. `UdonBehaviour` is written as
`VRCUdonCommonInterfacesIUdonEventReceiver` `[docs]`.

Only listed functions exist. Each module is a generated C# class with a fixed table of names, and an
unknown module gives `External module '...' is not supported.` This build has 642 module classes for
Unity, .NET and Udon types and 153 for the VRChat SDK
`[decomp: VRC.Udon.Wrapper and VRC.Udon.VRCWrapperModules]`.

The other layers, in outline:

- **Object blacklist.** The runtime holds an `IUdonSecurityBlacklist<UnityEngine.Object>` that filters
  heap objects. `UdonDefaultBlacklist` is a component with a list of protected objects. Udon gets
  null instead of a protected object `[uncertain, from the filter interface]`.
- **Program scan.** `UdonProgramScanner` runs when a program is loaded. It collects the GameObjects in
  the heap and passes them through the component filter and the UnityEvent filter
  `[disasm: @0x2D780D8]`.
- **Remote entry points.** See the underscore rule in [Who may be called](#who-may-be-called).

## 6. Synced variables

A synced behaviour is driven by a `UdonSync` component. One `FlatBufferNetworkSerializer` on the same
GameObject sends for it, together with any `VRCObjectSync` or `VRCObjectPool` there. Only the owner
sends.

### Which event is used

The code is chosen once, about five frames after the object starts
`[disasm: FlatBufferNetworkSerializer.Start @0x1695D24, code selection @0x16908B4]`.

1. Can every component on the object use the compact encoding? A Manual behaviour cannot if a synced
   variable is an array, a string or a `VRCUrl` `[disasm: UdonSync.CanSerialize8Bit @0x1701574]`.
2. The serializer then tries a real compact encode. If the data does not fit, the compact encoding
   is turned off for that object.

| Object | Compact encoding fits | Does not fit |
|---|---|---|
| Udon, Manual | **10** | **11** |
| Udon, Continuous | **17** | **11** |
| Udon on a user-placed prop, Manual | 61 | 15 |
| Udon on a user-placed prop, Continuous | 14 | 15 |
| Player | 12 | 13 |
| `VRCObjectSync` only | 16 or 7 | not seen |

So 10 and 11 are not "scene" and "player" sync, and 17 is not a pickup event. The difference is sync
mode and payload size.

### Payload

Little-endian, inside parameter 245 `[disasm: send @0x16910A8]`:

| Bytes | Compact events (10, 14, 16, 17, 61) | Chunked events (11, 13, 15) |
|---|---|---|
| 0–3 | View id, i32 | View id, i32 |
| 4–7 | Server time in ms, i32 | Server time in ms, i32 |
| 8 | FlatBuffer starts | Chunk index, u8 |
| 9 | | Chunk count, u8 |
| 10 | | FlatBuffer chunk starts |

Compact payloads use a vendored FlatBuffers variant with **1-byte offsets**
(`Google.FlatBuffers8`), so a standard FlatBuffers reader cannot parse them. Chunked payloads, once
joined, use normal 32-bit offsets (`Google.FlatBuffers32`). The root is
`SerializedObjects { objects_type:[SerializedType]; objects:[union] }`, with one entry per component.
In the 32-bit schema, `SerializedType` has `DataStorage` 8, `Udon` 9, `ObjectPool` 10 and
`PlayerData` 13. The Udon entry is `Udon { data_type:[UdonValue]; data:[UdonValue union] }`, with one
value per synced variable. An option named `Sparse` adds a bitmap of the components that are present
`[decomp: its tooltip text]`.

### Sending rules

| Rule | Manual | Continuous |
|---|---|---|
| Trigger | `RequestSerialization()` | Automatic |
| Photon delivery mode | Reliable (1) | UnreliableUnsequenced (2) |
| Default interval | 50 ms × number of chunks, at least one | 200 ms |
| Interval under congestion | At least 1,000 ms | 1,000 ms |
| Size limit | 255 chunks | 247 bytes when compact |

Sources: interval `[disasm: @0x1689A90]`, defaults `[disasm: static constructor @0xB56A18C]`,
delivery mode `[disasm: @0x16911D0]`. The server can change the intervals with event 34. Both kinds
set the encrypt flag.

The chunk size is `max(MTU − 100, maximumBunchSize)`, where `maximumBunchSize` comes from the
`events` object of the remote config and defaults to 255 `[disasm: @0xB56B0D8]`. An MTU of 1200 gives
1,100 bytes `[uncertain: the MTU is read at run time; 1200 is Photon's usual value]`. More than 255
chunks throws `Too much data requested to be encoded by ...`. That gives 280,500 bytes, close to the
documented 280,496.

The official page says about 200 bytes for Continuous and about 11 kB per second for all Udon output
`[docs: https://creators.vrchat.com/worlds/udon/networking/network-details/]`. No constant of 200 was
found in the client. The limit in the code is what fits the compact encoding, and larger Continuous
data moves to event 11.

`OnPostSerialization` receives `SerializationResult { success, byteCount }`. `OnDeserialization` can
receive `DeserializationResult { sendTime, receiveTime, isFromStorage }` `[decomp: VRC.Udon.Common]`.

### Variable types

`VRCUdonSyncType` is used for synced variables and network event parameters
`[decomp: VRCUdonSyncType]`. The FlatBuffers union `UdonValue` uses the same numbers from 0 to 37.
Size is the parameter size counted by the event limit `[disasm: @0x16F4250]`.

| C# type | Value | Array value | Element size (bytes) |
|---|---|---|---|
| none | 0 | | |
| short | 1 | 19 | 2 |
| ushort | 2 | 20 | 2 |
| char | 3 | 21 | 2 |
| sbyte (`Byte` in the schema) | 4 | 22 | 1 |
| byte (`UByte` in the schema) | 5 | 23 | 1 |
| long | 6 | 24 | 8 |
| ulong | 7 | 25 | 8 |
| double | 8 | 26 | 8 |
| bool | 9 | 27 | 1 |
| float | 10 | 28 | 4 |
| int | 11 | 29 | 4 |
| uint | 12 | 30 | 4 |
| Vector2 | 13 | 31 | 8 |
| Vector3 | 14 | 32 | 12 |
| Vector4 | 15 | 33 | 16 |
| Quaternion | 16 | 34 | 16 |
| Color | 17 | 35 | 16 |
| Color32 | 18 | 36 | 4 |
| string | 37 | 102 | UTF-8 bytes; in an array, plus 4 each |
| VRCUrl | 100 | 101 | UTF-8 bytes; in an array, plus 4 each |

A synced array must be initialised, or the behaviour does not sync `[docs]`.

## 7. Custom network events (event 18)

`SendCustomNetworkEvent(target, name, args...)` finds an entry point by name on the target
behaviour. The payload is a `Dictionary<byte, object>`
`[disasm: send @0x16F256C, receive @0x16F4854]`.

| Key | Name in the client enum | Type | Present | Meaning |
|---|---|---|---|---|
| 0 | `Target` | Byte | first message | 1 = owner, 2 = everyone else |
| 1 | `EventNameHash` | Int | first message | Hash of the entry point name, below |
| 2 | `NetworkID` | Int | first message | View id of the GameObject |
| 3 | `ComponentIndex` | Byte | `[NetworkCallable]` targets only | Which behaviour on that GameObject |
| 4 | `Parameters` | ByteArray | with parameters | FlatBuffer, below |
| 5 | `SplitInfo` | Int | split messages only | index \| count << 8 \| id << 16 |

`NetworkEventTarget` in the API is `All` 0, `Owner` 1, `Others` 2, `Self` 3. It is not the wire value.
`Self`, and `Owner` when the sender is the owner, never reach the network. `All` also runs locally on
the sender and goes out as 2.

Key 3 is **not** an argument count. **Key 255 is not sent by this build.** It is a local throttle key
that the sender adds for its own queue. The transport reads it as a UInt32 and removes it before
sending `[disasm: @0x214E028 to 0x214E0C4]`. Its value is
`Fletcher32Fast(name, LE32(view id) + LE32(component index))` `[disasm: @0x16F46B4]`. For per-player
objects the view id is reduced to 100000 + the local part, so all copies share one limit.

### Name hash

The hash is a Fletcher-32 over the UTF-16 code units of the name
`[disasm: VRC.SDKBase.Utilities.Fletcher32Fast @0xEC88E54]`. When a program loads,
`SerializedUdonProgramAsset.PopulateEntrypointHashes` `[disasm: @0xB7B9FDC, call @0xB7BA29C]` hashes
every exported entry point in table order. If a value is already taken it adds 1 until it is free
`[disasm: @0xB7BA2C8]`, so the value of a colliding name depends on the whole table.

```python
def fletcher32(name: str) -> int:
    sum1 = sum2 = 0
    units = name.encode("utf-16-le")
    for i in range(0, len(units), 2):
        sum1 = (sum1 + int.from_bytes(units[i:i + 2], "little")) % 65535
        sum2 = (sum2 + sum1) % 65535
    return sum1 | sum2 << 16
```

| Name | Hash |
|---|---|
| `SayHello` | `0x0D9C0321` (228328225) |
| `_start` | `0x08C4028D` (147063437) |

These two values come from running the function above, not from a capture. The key is a signed Int,
so values from `0x80000000` appear negative.

### Parameters

Key 4 is a 32-bit FlatBuffer with root `Udon { data_type:[UdonValue]; data:[UdonValue union] }`. This
is the same table as in [section 6](#payload), with one difference: the `data_type` vector is left
out. The receiver takes the types from its own `networkCallingEntrypointMetadata`. A null value is a
zero offset. `[disasm: Udon.CreateUdon @0xB6063F4, value encoder @0x16E56E4, decoder @0x16E760C]`

| Limit | Value |
|---|---|
| Name length | 1 to 1024 characters |
| Parameters | 8 |
| Size of all parameters | 16,384 bytes, sizes as in the type table |
| Split threshold | more than 1,024 bytes |

A split message has `(size + 1023) / 1024` parts. Part 0 has keys 0 to 5; later parts have only 4
and 5. The receiver groups parts by sender and id, joins them in index order, and drops an incomplete
group after 30 seconds `[disasm: @0x16F606C]`.

### Who may be called

- A name starting with `_` is refused by sender and receiver, unless the method is
  `[NetworkCallable]`. The log says `Events starting with an underscore may not be run remotely.`
- Parameters need `[NetworkCallable]`. A public method without it can still be called with no
  parameters.
- A behaviour with sync mode `None` ignores network events.
- A `[NetworkCallable]` method called without key 3 is reported as
  `Received malformed non-legacy network event`.
- `NetworkCalling.CallingPlayer` gives the sender during the call. No ownership check on the caller
  was found, so world code has to make its own.

### Rate limits

| Limit | Value | Source |
|---|---|---|
| Per method, default | 5 per second | `[decomp: NetworkCallableAttribute]` |
| Per method, maximum | 100 per second | `[decomp: RATE_LIMIT_MAX]` |
| All of event 18, client default | 100 per window | `[disasm: @0x21414A8]` |
| No known limit for the key or code | 10 per window | `[disasm: @0x380B018]` |

Outgoing messages wait in a priority queue. A message is held while its event code or its throttle
key has reached the limit for the window, or its code has used its byte budget
`[disasm: @0x2185914]`. `GetQueuedEvents(behaviour, name)` counts queued items with one throttle key,
and `GetAllQueuedEvents()` counts all of them `[disasm: @0x16F92C4, 0x16F945C]`.

A window is one second. The client clears the counters itself more than one second after the last
clear, and also when event 35 (`reset_event_counts`) arrives. Event 34 key 2 turns the client's own
timer off, so that only event 35 counts `[disasm: @0x214C390, 0x2145250]`.

Event 34 replaces the defaults `[disasm: handler @0x2149284]`. Known keys:

| Key | Type | Meaning |
|---|---|---|
| 0 | `Dictionary<byte,int>` | Events per window, by event code |
| 1 | `Dictionary<byte,int>` | Bytes per window, by event code |
| 2 | Bool | Only event 35 clears the counters. Default false |
| 3, 4, 9 | Int | Total bytes per window, bytes held back from it, queued commands. Defaults 24576, 7168, 100 |
| 5 | Int | Congestion interval, ms. Default 2000; half of it is used in the rule above |
| 6 | Int | Shortest send interval, ms. Default 50 |
| 10, 16, 17 | Int | Player movement interval on desktop, on mobile and in VR, ms. Defaults 200, 200, 50 |
| 7 | Int | Continuous Udon send interval, ms. Default 200 |
| 8 | Int | Manual Udon send interval, ms. Default 50 |
| 12 | `Dictionary<uint,int>` | Events per window, by throttle key |
| 13 | `Dictionary<byte,int>` | Extra bytes to count per message, by event code |
| 14 | `int[][]` | Persistence limits: bucket hash, warning bytes, error bytes (section 11) |

Keys 15, 18 and 19 do not concern Udon. All keys are in
[vrchat-events](../protocol/vrchat-photon.md).

The client also collects the rate and parameter types of every callable method into
`WorldMetadata.NetworkCallingViews`. Each entry has the view id, component index and name hash
`[disasm: @0x28C0DA0]`. This gives the server what it needs to enforce limits without loading the
world. The documentation says the rate is enforced on both sides
`[docs: https://creators.vrchat.com/worlds/udon/networking/events/]`.

## 8. Ownership

Every networked GameObject has a view id and an owner, given as a Photon actor number. View ids below
100000 belong to the scene. Per-player views use `actor × 100000 + local id`
`[disasm: PersistenceObjectStateManager.AdaptPlayerViewId @0xB624444]`.

`Networking.SetOwner` ends in one of these paths, by the view's `OwnershipTransfer` option
`[disasm: @0x16AB480]`. The names are Photon's; the values are read from the code:

| Option | Behaviour |
|---|---|
| 0 Fixed | Refused, with a log message |
| 1 Takeover | Sends event 22 at once and applies it locally |
| 2 Request, caller is owner | Sends event 22 |
| 2 Request, caller is not owner | Asks its own Udon, then sends event 21 |

The option is chosen when the view is created `[disasm: @0x28FA4CC, 0x1A3C724, 0x2CE4734]`:

| Object | Option |
|---|---|
| Object placed in the world, camera, drone, print | 1 Takeover |
| The same, with an Udon program that exports `_onOwnershipRequest` | 2 Request `[disasm: UdonSync setup @0x16FFDC4]` |
| Prop | 2 Request |
| Per-player object | 0 Fixed |
| Object made by the SDK object instantiator | 1 Takeover, or 0 Fixed for a short list of prefab names |

So a script switches its object to the asking mode only by having an `OnOwnershipRequest` handler.
The client writes `Setting {0} to request ownership` to the log when that happens. Each joining client
sends the ids of the world's Request objects to the server in event 23 `[disasm: @0x28CBDE4]`.

| Event | Payload | Source |
|---|---|---|
| 21 | Int array `[view id, current owner]` | `[disasm: @0x16ACB58, caller @0x16ABEE4]` |
| 22 | Int array `[view id, new owner]` | `[disasm: @0x16ACA9C]` |
| 20 | `int[][]`, pairs of `[view id, owner]` | `[disasm: @0x16AD57C]` |

Event 21 has no field for the new owner: the sender is the one who asks. The owner checks that it
still owns the object. It then runs `_onOwnershipRequest` with `requester` and `newOwner`, and answers
with event 22 unless the script returned false `[disasm: @0x16ACC14, 0x16AC494]`. If the object is
inactive, the behaviour disabled, or no script handles the event, the answer is yes. After a change,
`_onOwnershipTransferred` runs with the player `[disasm: @0x16AA148]`.

Extra rules `[disasm: @0x16AC0E0]`:

- A transfer caused by a collision needs `AllowCollisionOwnershipTransfer`.
- A held pickup with theft disabled cannot be taken. The log says
  `Attempted to steal ownership of a held pickup.`

`OnOwnershipRequest` runs in the clients, on the requester and the owner. Scripts must not treat it
as access control.

The first player to join is the master and owns every object that was never transferred. When an owner
leaves, a new one is assigned
`[docs: https://creators.vrchat.com/worlds/udon/networking/ownership/]`. Event 27, sent by the server only, announces a new
master, and event 26 (`notify_suspend`) tells the room that a player is suspended.

## 9. VRC components

| Component | What is synced | Encoding |
|---|---|---|
| `VRCObjectSync` | Transform and rigidbody state, with gravity, kinematic and discontinuity flags | Event 16, or 7 while important (below). Runs as `SyncPhysics` in the client |
| `VRCObjectPool` | Which pool objects are active | `ObjectPool { data:[byte] }`, one bit per object in `Pool` order `[disasm: encode @0x2CC79E8, apply @0x2CC5DE0]` |
| `VRCPlayerObject` | Nothing itself. Each player gets a copy of the GameObject | Per-player view ids |
| `VRCEnablePersistence` | Nothing itself. It marks a player object as saved | Must be a child of a `VRCPlayerObject` |

- `VRCObjectSync` next to an Udon behaviour with synced variables uses the Udon event codes, since
  the GameObject has one serializer. If components disagree on the mode, the whole object is Manual
  `[docs]`.
- An object whose synced components are all `VRCObjectSync` is sent as event 16. It is sent as event 7
  instead while it is important: held in a hand, part of a player, carrying a station with a player on
  it, or when its sleep state changed since the last send
  `[disasm: SyncPhysics.NeedsImportant @0x2910F5C, code choice @0x16908B4]`. For a local user in VR an
  important object also uses the shortest send interval `[disasm: @0x1689A90]`.
- Applying a pool also moves objects to their stored start position. Only the owner may call
  `TryToSpawn` and `Return` `[docs]`.
- The owner of a player object cannot be changed `[docs]`.
- Movement layouts are in [vrchat-movement](../protocol/vrchat-movement-avatars.md).

## 10. Late joiners

The server keeps the last serialized state of every object and gives it to a new player. The owner
does not have to resend, and network events are not replayed `[docs]`.

1. The joining client describes the world to the server in a gzip `WorldMetadata`. It lists each
   view, its components, variable names and types, and the callable methods. Every client sends it, not
   only the master, in event 25 after it enters the world and before it asks for the buffered state
   `[disasm: join steps @0x285C68C, sender @0x28CBDE4]`.
2. The state manager compares that description with the one recorded for the platform. On a mismatch
   it logs `Player {0} joining had incompatible metadata hash for platform {1}`
   `[disasm: TestAndRecordInstanceMetadata @0xB61EE94]`.
3. The state is sent in event 24 as three Ints and a byte array, in chunks of up to 1,200 bytes
   `[disasm: SendStateToPlayers @0xB622B0C]`. The client waits until all chunks are there.
4. The client decodes each object, and scripts see `OnDeserialization`.

The state classes that do this are included in the client, which uses them for a local simulator:
`VRC.Core.Networking.Codec.StateManagement.PersistenceObjectStateManager`
`[disasm: configuration @0x28BD8DC]`. That the live server runs the same code is
`[uncertain, from the shared event numbers]`.

The `WorldMetadata` tables `[decomp: VRC.Core.Networking, FlatBuffers32]`:

| Table | Fields |
|---|---|
| `WorldMetadata` | `Hash`, `PlayerPersistenceGuid`, `PlayerPersistenceMetadatas`, `ObjectMetadatas`, `MaximumViewIDs`, `MinimumViewID`, `FirstPlayerPersistenceID`, `MaxPlayerPersistenceID`, `NetworkCallingViews` |
| `ObjectMetadataPair` | `ViewId`, `Metadata` |
| `ObjectMetadata` | `is8Bit`, `DoNotPersist`, `Code`, `ComponentInfo`, `Payload:[ObjectBunch]`, `InitialPath` |
| `ObjectBunch` | `time`, `sender`, `index`, `data` |
| `ComponentInfo` | `TypeId`, `UniqueHash`, `Hashes`, `GameObjectHash`, `UdonInfo { Names, Types }` |
| `NetworkCallingView` | `ViewId`, `ComponentIndex`, `Entrypoints { NameHash, Ratelimit, Parameters { Type } }` |

FlatBuffers slot numbers follow this field order, starting at 0.

`ComponentInfo` identifies one synced component. All hashes are Fletcher-32, as in section 7
`[disasm: @0x168E640, 0x16FC340, 0x16FFCD4, 0x16FC6E8, 0x16FDA20]`:

| Field | Value |
|---|---|
| `TypeId`, `UniqueHash` | Both hold the same component type id: `SyncPhysics` 7, Udon 11 (0 when it has nothing to sync), object pool 19, player data 22 |
| `GameObjectHash` | Hash of the transform path from the view's object to the component |
| `Hashes`, Udon | One per synced variable: the hash of the type number in decimal followed directly by the variable name. For example a bool (type 9) named `isOpen` gives the text `9isOpen` |
| `Hashes`, object pool | One number: the pool size, not hashed |
| `Hashes`, `SyncPhysics` and player data | Empty |

The type number is `VRCUdonSyncType`, with two exceptions: `VRCUrl` counts as 37 (string), and
`string[]` and `VRCUrl[]` count as 22, the number of `sbyte[]`. Renaming a synced variable or changing its type therefore changes the metadata.

## 11. Persistence

State is saved in named buckets, each with its own limit
`[decomp: PersistenceObjectStateManager]`:

| Bucket | Content | API |
|---|---|---|
| `dataStorage` | One key-value table per player and world | `PlayerData` |
| `objects` | Synced variables of player objects with `VRCEnablePersistence` | Normal synced variables |
| `instance` | State of the instance. The code and events exist | No official page found |

The client falls back to **102,400 bytes**, with a warning at **71,680 bytes**, for each bucket when
the server has not sent other values `[disasm: @0x28BA67C]`. This matches the documented 100 KB for
each of the two player stores, counted after compression
`[docs: https://creators.vrchat.com/worlds/udon/persistence/]`. The saved form is a gzip of a
`WorldMetadata` FlatBuffer
`[disasm: HibernatePlayer @0xB6215C0, Compress.Deflate @0xB60EA28]`. Scripts see
`_onPlayerDataStorageWarning`, `_onPlayerDataStorageExceeded` and the same pair for player objects.

Player data uses the per-player view id `actor × 100000 + 100`, and persistent local ids run from 100
to 10000 `[disasm: IsPlayerStorageID @0xB62450C, 0x169F258, 0x169F35C]`. Changing any key sends the
whole table again `[docs]`.

The table is `PlayerData { pairs:[{ key, value }] }`, with this union type
`[decomp: PlayerDataType]`:

| Value | Type | Value | Type | Value | Type |
|---|---|---|---|---|---|
| 0 | none | 7 | string | 14 | ushort |
| 1 | Vector2 | 8 | short | 15 | byte (`WrappedUByte`) |
| 2 | Vector3 | 9 | int | 16 | uint |
| 3 | Vector4 | 10 | float | 17 | ulong |
| 4 | Quaternion | 11 | bool | 18 | double |
| 5 | Color | 12 | sbyte (`WrappedByte`) | 19 | long |
| 6 | Color32 | 13 | byte[] (`WrappedBytes`) | | |

These numbers differ from `VRCUdonSyncType`. The only array type is byte[].

`PlayerData.State`: `Unchanged` 0, `Added` 1, `Removed` 2, `Changed` 3, `Restored` 4
`[decomp: PlayerData]`. A key cannot be deleted by scripts, and reading with the wrong type gives the
default value `[docs: https://creators.vrchat.com/worlds/udon/persistence/player-data/]`.

Event 28 tells the clients that a player's saved data has been applied, and scripts get
`_onPlayerRestored`. World code should not read or write player data before that `[docs]`. Event 29
and `_onInstanceRestored` do the same for the instance bucket.

## Open questions

- `SPEC-GAP:` the server side is not visible. Limits here are client defaults, and event 34 can
  replace them.
- Whether instance persistence is enabled anywhere is unknown. The client only shows support for it.
- The name hash has been read from code but not yet matched against a captured event 18 with a known
  name.
- Everything was read from the iOS build. Event codes and payloads should match on all platforms that
  share an instance; timing and platform defaults may not `[uncertain]`.

## Sources

- Decompiled metadata and arm64 disassembly of the mobile client 2026.4.1: `VRC.Udon`,
  `VRC.Udon.Common`, `VRC.Udon.VM`, `VRC.Udon.Wrapper`, `VRC.Udon.VRCWrapperModules`, `VRCSDK3`,
  `VRCSDKBase`, `VRC.Core.Networking`, `Assembly-CSharp`.
- Creator documentation: [network details](https://creators.vrchat.com/worlds/udon/networking/network-details/),
  [events](https://creators.vrchat.com/worlds/udon/networking/events/),
  [ownership](https://creators.vrchat.com/worlds/udon/networking/ownership/),
  [late joiners](https://creators.vrchat.com/worlds/udon/networking/late-joiners/),
  [network components](https://creators.vrchat.com/worlds/udon/networking/network-components/),
  [persistence](https://creators.vrchat.com/worlds/udon/persistence/),
  [VM and assembly](https://creators.vrchat.com/worlds/udon/vm-and-assembly/).
- Wire layouts: [vrchat-events](../protocol/vrchat-photon.md),
  [vrchat-photon](../protocol/vrchat-photon.md).
