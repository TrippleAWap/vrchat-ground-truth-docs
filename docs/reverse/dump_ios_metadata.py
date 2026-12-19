"""
Direct IL2CPP global-metadata.dat v31 parser (Unity 2022.3+).
Produces a class/method/field dump WITHOUT needing the binary.

Fields that need binary runtime data (RVAs, method ptrs) are skipped.
What we CAN get from metadata alone: full class graph, method signatures,
field types, namespace structure, string literals.
"""
import struct, os, sys, io
from collections import defaultdict

META = r"C:\Users\user\AppData\Local\Temp\claude\f6c80f31650e7728\29e7dac7-5719-44af-b65c-000f5b0c8704\scratchpad\vrcmobile\ipa\Payload\VRChat.app\Data\Managed\Metadata\global-metadata.dat"
OUT_DIR = r"C:\Users\user\AppData\Local\Temp\claude\f6c80f31650e7728\29e7dac7-5719-44af-b65c-000f5b0c8704\scratchpad\vrcmobile\ios-dump-py"
os.makedirs(OUT_DIR, exist_ok=True)

with open(META, 'rb') as f:
    DATA = f.read()

def u32(off): return struct.unpack_from('<I', DATA, off)[0]
def i32(off): return struct.unpack_from('<i', DATA, off)[0]
def u16(off): return struct.unpack_from('<H', DATA, off)[0]
def i16(off): return struct.unpack_from('<h', DATA, off)[0]

sanity = u32(0)
version = i32(4)
print(f'sanity=0x{sanity:08X}  version={version}')
assert sanity == 0xFAB11BAF, 'bad sanity'

# Header is pairs of (offset, size) u32 starting at 8.
# v31 (Unity 2022.3+) has this layout — numbered from 0:
FIELD_NAMES = [
    'stringLiteral', 'stringLiteralData', 'string', 'events', 'properties',
    'methods', 'parameterDefaultValues', 'fieldDefaultValues',
    'fieldAndParameterDefaultValueData', 'fieldMarshaledSizes',
    'parameters', 'fields', 'genericParameters', 'genericParameterConstraints',
    'genericContainers', 'nestedTypes', 'interfaces', 'vtableMethods',
    'interfaceOffsets', 'typeDefinitions', 'images', 'assemblies',
    'fieldRefs', 'referencedAssemblies', 'attributeData', 'attributeDataRange',
    'unresolvedIndirectCallParameterTypes',
    'unresolvedIndirectCallParameterRanges',
    'windowsRuntimeTypeNames', 'windowsRuntimeStrings',
    'exportedTypeDefinitions',
]

hdr = {}
pos = 8
for n in FIELD_NAMES:
    o, s = u32(pos), u32(pos+4)
    hdr[n] = (o, s)
    pos += 8
print(f'Header read ok. Example: stringOff=0x{hdr["string"][0]:x} size=0x{hdr["string"][1]:x}')

# --- helpers ---
def read_str(off):
    """Null-terminated UTF-8 at `off` inside string table."""
    base = hdr['string'][0]
    # off is an index WITHIN the string table, but the table contains raw strings separated by nulls
    i = base + off
    end = DATA.find(b'\0', i)
    if end == -1: return ''
    return DATA[i:end].decode('utf-8', errors='replace')

# Scan images (assemblies as files)
IMG_OFF, IMG_SIZE = hdr['images']
# Image: nameIndex u32, assemblyIndex u32, typeStart u32, typeCount u32, exportedTypeStart u32, exportedTypeCount u32, entryPointIndex u32, token u32
IMG_STRUCT = struct.Struct('<IIIIIIII')
images = []
for i in range(IMG_SIZE // IMG_STRUCT.size):
    o = IMG_OFF + i * IMG_STRUCT.size
    (nameIdx, asmIdx, tStart, tCount, etStart, etCount, ep, tok) = IMG_STRUCT.unpack_from(DATA, o)
    images.append({'name': read_str(nameIdx), 'typeStart': tStart, 'typeCount': tCount})
print(f'{len(images)} images (DLL assemblies)')

# --- Type definitions ---
# v31 type def layout — check sizes
TD_OFF, TD_SIZE = hdr['typeDefinitions']
# v29+:
#   uint32 nameIndex, namespaceIndex
#   uint32 byvalTypeIndex (unchanged in v29; was v26)
#   uint32 declaringTypeIndex, parentIndex, elementTypeIndex
#   uint32 genericContainerIndex
#   uint32 flags
#   uint32 fieldStart, methodStart, eventStart, propertyStart, nestedTypesStart, interfacesStart, vtableStart, interfaceOffsetsStart (8 x uint32)
#   uint16 method_count, property_count, field_count, event_count, nested_type_count, vtable_count, interfaces_count, interface_offsets_count (8 x uint16)
#   uint32 bitfield
#   uint32 token
# Total: 4*7 (first block) + 4 (flags) + 4*8 + 2*8 + 4 + 4 = 28+4+32+16+8 = 88 bytes
TD_STRUCT = struct.Struct('<IIIIIIIIIIIIIIIIHHHHHHHHII')
assert TD_STRUCT.size == 88, f'TD struct size = {TD_STRUCT.size}'
NUM_TD = TD_SIZE // TD_STRUCT.size
print(f'{NUM_TD} type definitions')

# --- Methods ---
M_OFF, M_SIZE = hdr['methods']
# v31 method def:
#   nameIndex (u32), declaringType (i32), returnType (i32), returnParameterToken (u32), parameterStart (i32)
#   genericContainerIndex (i32), token (u32), flags (u16), iflags (u16), slot (u16), parameterCount (u16)
# Total: 4*7 + 2*4 = 28+8 = 36 bytes
M_STRUCT = struct.Struct('<IiiIiiIHHHH')
print(f'M_STRUCT size: {M_STRUCT.size}; total methods block: {M_SIZE // M_STRUCT.size}')

# --- Fields ---
F_OFF, F_SIZE = hdr['fields']
F_STRUCT = struct.Struct('<IiI')  # nameIndex, typeIndex, token
print(f'F_STRUCT size: {F_STRUCT.size}; fields: {F_SIZE // F_STRUCT.size}')

# --- Dump ---
# Walk types and output a summary
byNamespace = defaultdict(list)
types_by_idx = [None] * NUM_TD
for i in range(NUM_TD):
    o = TD_OFF + i * TD_STRUCT.size
    t = TD_STRUCT.unpack_from(DATA, o)
    (nameIdx, nsIdx, byvalIdx, declIdx, parentIdx, elemIdx, gcIdx, flags,
     fieldStart, methodStart, eventStart, propStart, nestedStart, ifaceStart,
     vtableStart, ifaceOffStart,
     mCount, pCount, fCount, eCount, nCount, vCount, ifCount, ifOffCount,
     bitfield, token) = t
    name = read_str(nameIdx)
    ns = read_str(nsIdx)
    types_by_idx[i] = {
        'name': name, 'ns': ns,
        'fieldStart': fieldStart, 'fCount': fCount,
        'methodStart': methodStart, 'mCount': mCount,
        'flags': flags, 'token': token,
    }
    byNamespace[ns].append((name, i))

# Write index file (ns -> type list)
with open(os.path.join(OUT_DIR, 'types_index.txt'), 'w', encoding='utf-8') as f:
    f.write(f'# IL2CPP metadata dump — iOS global-metadata.dat v{version}\n')
    f.write(f'# {NUM_TD} types across {len(byNamespace)} namespaces\n\n')
    for ns in sorted(byNamespace):
        f.write(f'[namespace] {ns}\n')
        for name, idx in sorted(byNamespace[ns]):
            t = types_by_idx[idx]
            f.write(f'  type #{idx:5d}: {name}  (methods={t["mCount"]} fields={t["fCount"]})\n')
        f.write('\n')

# Write a flat dump of ALL methods (name + declaring type)
with open(os.path.join(OUT_DIR, 'methods.txt'), 'w', encoding='utf-8') as f:
    f.write(f'# All methods — {M_SIZE // M_STRUCT.size} total\n\n')
    NUM_M = M_SIZE // M_STRUCT.size
    for i in range(NUM_M):
        o = M_OFF + i * M_STRUCT.size
        (nameIdx, declType, retType, retParamTok, paramStart, gcIdx, tok,
         flags, iflags, slot, paramCount) = M_STRUCT.unpack_from(DATA, o)
        name = read_str(nameIdx)
        decl = types_by_idx[declType] if 0 <= declType < NUM_TD else None
        declStr = f'{decl["ns"]}.{decl["name"]}' if decl else f'<type#{declType}>'
        f.write(f'#{i:6d} {declStr}::{name}  params={paramCount} flags=0x{flags:04x}\n')

# Fields — similar
with open(os.path.join(OUT_DIR, 'fields.txt'), 'w', encoding='utf-8') as f:
    f.write(f'# All fields — {F_SIZE // F_STRUCT.size} total\n\n')
    NUM_F = F_SIZE // F_STRUCT.size
    # Build declaringType lookup: field belongs to type if idx in [fieldStart, fieldStart+fCount)
    field_type = [-1] * NUM_F
    for i, t in enumerate(types_by_idx):
        if t and 0 <= t['fieldStart'] < NUM_F:
            for k in range(t['fCount']):
                fi = t['fieldStart'] + k
                if 0 <= fi < NUM_F:
                    field_type[fi] = i
    for i in range(NUM_F):
        o = F_OFF + i * F_STRUCT.size
        (nameIdx, typeIdx, tok) = F_STRUCT.unpack_from(DATA, o)
        name = read_str(nameIdx)
        decl_idx = field_type[i]
        decl = types_by_idx[decl_idx] if 0 <= decl_idx < NUM_TD else None
        declStr = f'{decl["ns"]}.{decl["name"]}' if decl else '<orphan>'
        f.write(f'#{i:6d} {declStr}.{name}\n')

print(f'\nWrote outputs to {OUT_DIR}')
for n in sorted(os.listdir(OUT_DIR)):
    p = os.path.join(OUT_DIR, n)
    print(f'  {n}: {os.path.getsize(p):,} bytes')
