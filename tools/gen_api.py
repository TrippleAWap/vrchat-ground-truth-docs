#!/usr/bin/env python3
"""Generate the VRChat REST API headers and site data from the community OpenAPI spec.

Inputs (repo-relative):
  docs/openapi.yaml       vrchatapi/specification (MIT), https://github.com/vrchatapi/specification
  tools/api_overlay.yaml  capture-confirmed facts, keyed by operationId
  tools/client_endpoints.yaml  every endpoint the game client can request, from its binary

Outputs:
  docs/formats/vrchat-api.hpp            index header, includes the ones below in order
  docs/formats/vrchat-api/schemas.hpp    every components/schemas entry (namespace vrc_api)
  docs/formats/vrchat-api/<tag>.hpp      one request struct + one response variant per operation
  docs/formats/vrchat-api/client.hpp     the same for endpoints the spec does not have
  build/site/http-pages.js               HTTP_PAGES / HTTP_GROUPS for the docs-site template

Run from anywhere:  python tools/gen_api.py
Needs Python 3.8+ and PyYAML. Output is deterministic (same inputs, same bytes).
"""
import html
import http.client
import json
import os
import re
import sys

import yaml

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPEC_PATH = os.path.join(ROOT, 'docs', 'openapi.yaml')
OVERLAY_PATH = os.path.join(ROOT, 'tools', 'api_overlay.yaml')
CLIENT_PATH = os.path.join(ROOT, 'tools', 'client_endpoints.yaml')
CRESP_PATH = os.path.join(ROOT, 'tools', 'client_responses.yaml')
FMT_DIR = os.path.join(ROOT, 'docs', 'formats')
SUB = 'vrchat-api'
SITE_OUT = os.path.join(ROOT, 'build', 'site', 'http-pages.js')
GEN_DATE = '2026-12-21'
CLIENT_DATE = '2026-12-23'
CLIENT_TAG = 'client'
SPEC_URL = 'https://github.com/vrchatapi/specification'
NS = 'vrc_api'
WRAP = 100     # comment lines
WRAP_M = 124   # struct member lines (type, name and comment)

spec = yaml.safe_load(open(SPEC_PATH, encoding='utf-8'))
overlay = yaml.safe_load(open(OVERLAY_PATH, encoding='utf-8'))
client = yaml.safe_load(open(CLIENT_PATH, encoding='utf-8'))
CLIENT_BUILD = f'{client["build"]["name"]} {client["build"]["module"]}'
cresp = yaml.safe_load(open(CRESP_PATH, encoding='utf-8'))
CLIENT_MODELS = cresp.get('models') or {}       # client response model -> {base, file, fields}
CLIENT_RESP = cresp.get('responses') or {}      # "METHOD /path" -> {model|list|scalar|empty, from}
CLIENT_MODEL_NAMES = set()                       # schema names injected from CLIENT_MODELS; homed to client.hpp
COMP = spec['components']
SCHEMAS = COMP['schemas']


def client_prop_schema(f):
    """One client-model field -> an OpenAPI property schema; nested models stay by name."""
    enum = f" ({f['enum']} enum)" if f.get('enum') else ''
    if f['t'] == 'array':
        item = {'type': 'object'} if f.get('item', 'object') == 'object' else {'type': f['item']}
        return {'type': 'array', 'items': item, 'description': f['cs'] + enum}
    if f['t'] == 'object':
        return {'type': 'object', 'description': f['cs'] + enum}
    # plain scalar: the type column already shows it, so only note an enum
    return dict({'type': f['t']}, **({'description': enum.strip()} if enum else {}))


def client_model_schema(name, m):
    """A client response model -> an OpenAPI object schema (one struct in client.hpp)."""
    props, req = {}, []
    for f in m['fields']:
        props[f['k']] = client_prop_schema(f)
        if f.get('req'):
            req.append(f['k'])
    base = f" : {m['base']}" if m.get('base') else ''
    where = f"; see {m['file']}" if m.get('file') else ''
    aliases = ('. The client also reads, under keys that collide in PascalCase with a field above: '
               + '; '.join(m['aliases']) + '. These hold the same value') if m.get('aliases') else ''
    sch = {'type': 'object', 'properties': props,
           'description': (f'Client response model {name}{base}. The fields the iOS 2026.4.1 client types '
                           f'from this endpoint\u2019s JSON via [ApiField]{where}. Not in the community spec; '
                           f'the response may carry more keys that the client leaves untyped{aliases}.')}
    if req:
        sch['required'] = req
    return sch


def client_resp_200(key):
    """The 200 response object for a client endpoint, from CLIENT_RESP; None to keep the default."""
    r = CLIENT_RESP.get(key)
    if not r:
        return None
    prov = r.get('from', '')
    rev = f'rev {CLIENT_BUILD}+{prov}' if prov else ''
    if r.get('empty'):
        return {'description': ('No response body.' + (f' {rev}.' if rev else '')).strip()}

    def ref(name):
        return {'$ref': f'#/components/schemas/{name}'} if name in CLIENT_MODELS else {'type': 'object'}
    if 'model' in r:
        sch = ref(r['model'])
    elif 'list' in r:
        sch = {'type': 'array', 'items': ref(r['list'])}
    elif 'list_scalar' in r:
        sch = {'type': 'array', 'items': {'type': r['list_scalar']}}
    elif 'scalar' in r:
        sch = {'type': r['scalar']}
    else:
        sch = {}
    desc = (f'Response body the client parses. {rev}.' if rev else 'Response body the client parses.')
    return {'description': desc, 'content': {'application/json': {'schema': sch}}}
SPEC_VER = spec['info']['version']
OAS_VER = spec['openapi']
SERVER = spec['servers'][0]['url']                       # https://api.vrchat.cloud/api/1
HOST = re.sub(r'^https?://', '', SERVER).split('/')[0]
BASE_PATH = '/' + SERVER.split('://', 1)[1].split('/', 1)[1] if '/' in SERVER.split('://', 1)[1] else ''
CAPS = overlay.get('captures', {})
OV_OPS = overlay.get('ops', {}) or {}
WARN = []


def warn(msg):
    WARN.append(msg)


# ----------------------------------------------------------------------------------------
# text helpers

def clean(s):
    """One-line plain text from a markdown description."""
    if s is None:
        return ''
    s = str(s)
    s = re.sub(r'\[([^\]]+)\]\(([^)]+)\)', lambda m: m.group(1) if not re.match(r'https?://', m.group(1)) else m.group(2), s)
    s = s.replace('**', '').replace('\r', ' ')
    s = re.sub(r'[\x00-\x08\x0b-\x1f\x7f]', ' ', s)
    s = re.sub(r'\s+', ' ', s).strip()
    return s


def first_para(s, limit=600):
    if not s:
        return ''
    para = re.split(r'\n\s*\n', str(s).strip())[0]
    t = clean(para)
    if len(t) > limit:
        cut = t[:limit]
        t = cut[:cut.rfind(' ')] + ' ...' if ' ' in cut else cut + ' ...'
    return t


def short(s, limit=300):
    t = clean(s)
    if len(t) > limit:
        cut = t[:limit]
        t = (cut[:cut.rfind(' ')] if ' ' in cut else cut) + ' ...'
    return t


def safe_comment(s):
    return s.rstrip()


def wrap(text, width):
    words = text.split(' ')
    lines, cur = [], ''
    for w in words:
        if cur and len(cur) + 1 + len(w) > width:
            lines.append(cur)
            cur = w
        else:
            cur = w if not cur else cur + ' ' + w
    if cur:
        lines.append(cur)
    return lines or ['']


def comment_block(text, prefix='// ', width=WRAP, indent=''):
    out = []
    for ln in wrap(safe_comment(text), width - len(indent) - len(prefix)):
        out.append((indent + prefix + ln).rstrip())
    return out


def jstr(v):
    return json.dumps(v, ensure_ascii=False)


def esc(s):
    return html.escape(s, quote=False)


# ----------------------------------------------------------------------------------------
# identifiers

KEYWORDS = set('''alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t
char16_t char32_t class compl concept const consteval constexpr constinit const_cast continue co_await
co_return co_yield decltype default delete do double dynamic_cast else enum explicit export extern false
float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or
or_eq private protected public register reinterpret_cast requires return short signed sizeof static
static_assert static_cast struct switch template this thread_local throw true try typedef typeid typename
union unsigned using virtual void volatile wchar_t while xor xor_eq std errno assert NULL EOF stdin stdout
stderr offsetof'''.split())


def ident(s):
    s = re.sub(r'[^0-9A-Za-z_]', '_', s)
    s = re.sub(r'_+', '_', s)
    if not s or s == '_':
        s = 'key'
    if s[0].isdigit():
        s = 'n' + s
    if s.startswith('_') and len(s) > 1 and s[1].isupper():
        s = 'k' + s
    if s in KEYWORDS:
        s += '_'
    return s


def pascal(s):
    if s == '':
        return 'Empty'
    s = s.replace('+', ' Plus ').replace('-', ' ').replace('.', ' ').replace(':', ' ').replace('/', ' ')
    parts = [p for p in re.split(r'[^0-9A-Za-z]+', s) if p]
    if not parts:
        return 'Value'
    out = ''.join(p[0].upper() + p[1:] for p in parts)
    if out[0].isdigit():
        out = 'V' + out
    if out in KEYWORDS:
        out += '_'
    return out


def type_ident(s):
    out = pascal(s) if re.search(r'[^0-9A-Za-z_]', s) else s
    out = re.sub(r'[^0-9A-Za-z_]', '', out)
    if out[0].isdigit():
        out = 'T' + out
    return out


NAMES = set()


def claim(name):
    base, n = name, 2
    while name in NAMES:
        name = f'{base}{n}'
        n += 1
    NAMES.add(name)
    return name


# ----------------------------------------------------------------------------------------
# spec walking

def ref_target(ref):
    p = ref.split('/')
    return COMP[p[2]][p[3]], p[2], p[3]


def resolve(x):
    while isinstance(x, dict) and '$ref' in x:
        x = ref_target(x['$ref'])[0]
    return x


def count_refs():
    counts = {}

    def walk(x, where):
        if isinstance(x, dict):
            if '$ref' in x and isinstance(x['$ref'], str):
                counts.setdefault(x['$ref'], []).append(where)
            for k, v in x.items():
                walk(v, where)
        elif isinstance(x, list):
            for v in x:
                walk(v, where)
    for p, item in spec['paths'].items():
        for m, o in item.items():
            if m == 'parameters':
                walk(o, ('path', p))
                continue
            for k, v in o.items():
                walk(v, ('op', o['operationId'], k))
    for kind, group in COMP.items():
        for n, v in group.items():
            walk(v, ('comp', kind, n))
    return counts


REFS = count_refs()


# ----------------------------------------------------------------------------------------
# type IR:  ('prim', cpp, site) | ('named', name) | ('vec', T) | ('opt', T) | ('var', [T])
#           | ('map', T)

RAW = ('named', 'RawJson')
BYTES = ('prim', 'std::vector<std::uint8_t>', 'string')
STRING = ('prim', 'std::string', 'string')
BOOL = ('prim', 'std::uint8_t', 'bool')
DOUBLE = ('prim', 'double', 'f64')
MONO = ('prim', 'std::monostate', None)

INT_TYPES = [  # (cpp, lo, hi, site)
    ('std::uint8_t', 0, 2**8 - 1, 'u32'), ('std::int8_t', -2**7, 2**7 - 1, 'i32'),
    ('std::uint16_t', 0, 2**16 - 1, 'u32'), ('std::int16_t', -2**15, 2**15 - 1, 'i32'),
    ('std::uint32_t', 0, 2**32 - 1, 'u32'), ('std::int32_t', -2**31, 2**31 - 1, 'i32'),
    ('std::uint64_t', 0, 2**64 - 1, 'u64'), ('std::int64_t', -2**63, 2**63 - 1, 'i64')]
FMT_RANGE = {'int32': (-2**31, 2**31 - 1), 'int64': (-2**63, 2**63 - 1), 'uint32': (0, 2**32 - 1),
             'uint64': (0, 2**64 - 1), 'int8': (-2**7, 2**7 - 1), 'uint8': (0, 2**8 - 1),
             'int16': (-2**15, 2**15 - 1), 'uint16': (0, 2**16 - 1)}


def int_type(sch):
    lo, hi = FMT_RANGE.get(sch.get('format'), (None, None))
    mn = sch.get('minimum')
    if mn is None and 'exclusiveMinimum' in sch and not isinstance(sch['exclusiveMinimum'], bool):
        mn = sch['exclusiveMinimum'] + 1
    mx = sch.get('maximum')
    if mx is None and 'exclusiveMaximum' in sch and not isinstance(sch['exclusiveMaximum'], bool):
        mx = sch['exclusiveMaximum'] - 1
    if mn is not None:
        lo = mn if lo is None else max(lo, mn)
    if mx is not None:
        hi = mx if hi is None else min(hi, mx)
    if lo is None:
        lo = -2**63
    if hi is None:
        hi = 2**64 - 1 if lo >= 0 else 2**63 - 1
    for cpp, a, b, site in INT_TYPES:
        if a <= lo and hi <= b and (lo < 0 or a == 0):
            return ('prim', cpp, site)
    return ('prim', 'std::int64_t', 'i64')


class Decl:
    def __init__(self, name, kind, home, ptr):
        self.name, self.kind, self.home, self.ptr = name, kind, home, ptr
        self.desc = ''          # description text for the comment above
        self.notes = []         # extra comment lines above
        self.members = []       # struct: list of dict
        self.target = None      # alias: IR
        self.values = []        # enum: [(ident, json)]
        self.base = 'std::uint8_t'
        self.nullable = False   # the schema itself allows null
        self.extra = []         # extra text after alias / enum
        self.line = 0
        self.tuple = False
        self.status = ''        # '' | 'todo' | 'unc'
        self.owner = None       # outermost struct whose inline schema created this type


DECLS = {}
SCHEMA_DECL = {}     # component schema name -> decl name


OWNER_STACK = []


def new_decl(hint, kind, home, ptr):
    d = Decl(claim(hint), kind, home, ptr)
    d.owner = OWNER_STACK[0] if OWNER_STACK else None
    DECLS[d.name] = d
    return d


def is_null_schema(s):
    return isinstance(s, dict) and (s.get('type') == 'null' or s.get('type') == ['null'] or s.get('const', 0) is None)


def constraint_notes(sch):
    n = []
    if not isinstance(sch, dict):
        return n
    f = sch.get('format')
    if f and f not in ('int32', 'int64', 'binary', 'uint32', 'uint64'):
        n.append(f)
    if 'minLength' in sch and 'maxLength' in sch:
        n.append(f"{sch['minLength']}-{sch['maxLength']} chars")
    elif 'minLength' in sch and sch['minLength'] > 0:
        n.append(f"min {sch['minLength']} chars")
    elif 'maxLength' in sch:
        n.append(f"max {sch['maxLength']} chars")
    if 'pattern' in sch:
        n.append(f"pattern {sch['pattern']}")
    mn, mx = sch.get('minimum'), sch.get('maximum')
    if sch.get('type') in ('integer', 'number') or mn is not None or mx is not None:
        if mn is not None and mx is not None:
            n.append(f'{mn}-{mx}')
        elif mn is not None:
            n.append(f'>= {mn}')
        elif mx is not None:
            n.append(f'<= {mx}')
    if 'minItems' in sch and 'maxItems' in sch:
        n.append(f"{sch['minItems']}-{sch['maxItems']} items")
    elif 'minItems' in sch and sch['minItems'] > 0:
        n.append(f"min {sch['minItems']} items")
    elif 'maxItems' in sch:
        n.append(f"max {sch['maxItems']} items")
    if sch.get('uniqueItems'):
        n.append('unique items')
    if 'const' in sch and sch['const'] is not None:
        n.append(f"always {jstr(sch['const'])}")
    if 'default' in sch:
        n.append(f"default {jstr(sch['default'])}")
    if 'not' in sch:
        inner = sch['not']
        vals = inner.get('enum') or ([inner['const']] if 'const' in inner else None)
        if vals:
            n.append('not ' + ', '.join(jstr(v) for v in vals))
    if 'contentSchema' in sch or 'x-vrchat-double-encoding-type' in sch:
        cs = sch.get('contentSchema', {})
        tgt = cs['$ref'].split('/')[-1] if isinstance(cs, dict) and '$ref' in cs else sch.get('x-vrchat-double-encoding-type')
        n.append(f'JSON-encoded string: parse it again as {SCHEMA_DECL.get(tgt, tgt)}' if tgt else 'JSON-encoded string')
    if sch.get('deprecated'):
        n.append('deprecated')
    if sch.get('x-incomplete'):
        n.append('TODO the spec marks this incomplete')
    return n


def conv(sch, hint, home, ptr):
    """Schema -> (IR, nullable, notes)."""
    if sch is True or sch is None or (isinstance(sch, dict) and not sch):
        return RAW, False, ['any JSON value']
    if sch == {'untraced': True}:
        return RAW, False, ['TODO value type not traced']
    if sch is False:
        return RAW, False, ['never present (schema false)']
    notes = []
    if '$ref' in sch:
        tgt, kind, name = ref_target(sch['$ref'])
        if kind != 'schemas':
            return conv(tgt, hint, home, sch['$ref'][2:])
        dn = SCHEMA_DECL[name]
        notes += [x for x in constraint_notes({k: v for k, v in sch.items() if k != '$ref'})]
        if name == 'Unknown':
            notes.append('TODO contents not described by the spec')
        return ('named', dn), DECLS[dn].nullable, notes
    notes += constraint_notes(sch)
    for comb in ('oneOf', 'anyOf'):
        if comb in sch and 'properties' not in sch:
            alts = sch[comb]
            nonnull = [a for a in alts if not is_null_schema(a)]
            nullable = len(nonnull) < len(alts)
            if len(nonnull) == 1:
                T, n2, nt = conv(nonnull[0], hint, home, f'{ptr}/{comb}/0')
                return T, nullable or n2, notes + nt
            Ts, seen, alt_notes = [], set(), []
            for i, a in enumerate(nonnull):
                ah = hint + (pascal(a['const']) if isinstance(a, dict) and isinstance(a.get('const'), str) else f'Alt{i}')
                T, n2, nt = conv(a, ah, home, f'{ptr}/{comb}/{i}')
                nullable = nullable or n2
                key = render(T)
                if isinstance(a, dict) and 'const' in a:
                    alt_notes.append(f'{key} holds {jstr(a["const"])}')
                if key in seen:
                    continue
                seen.add(key)
                Ts.append(T)
            disc = sch.get('discriminator')
            if disc:
                mp = disc.get('mapping') or {}
                tag = f'tag = "{disc["propertyName"]}"'
                if mp:
                    tag += ': ' + ', '.join(f'{jstr(k)} {SCHEMA_DECL.get(v.split("/")[-1], v.split("/")[-1])}' for k, v in mp.items())
                notes.append(tag)
            else:
                notes.append(f'{comb} without a tag key: the alternative is told apart by the JSON type and keys')
            notes += alt_notes
            if len(Ts) == 1:
                return Ts[0], nullable, notes
            return ('var', Ts), nullable, notes
    if 'allOf' in sch:
        parts = sch['allOf']
        if len(parts) == 1 and 'properties' not in sch and 'oneOf' not in sch:
            T, n2, nt = conv(parts[0], hint, home, f'{ptr}/allOf/0')
            return T, n2, notes + nt
        d = build_struct(new_decl(hint, 'struct', home, ptr), sch)
        return ('named', d.name), False, notes
    t = sch.get('type')
    nullable = False
    if isinstance(t, list):
        nullable = 'null' in t
        nn = [x for x in t if x != 'null']
        if not nn:
            return RAW, True, notes + ['always null']
        if len(nn) > 1:
            Ts = [conv(dict(sch, type=x), hint, home, ptr)[0] for x in nn]
            return ('var', Ts), nullable, notes
        t = nn[0]
    if 'enum' in sch and t in ('string', None) and len(sch['enum']) > 0:
        vals = [v for v in sch['enum'] if v is not None]
        nullable = nullable or None in sch['enum']
        if all(isinstance(v, str) for v in vals):
            d = new_decl(hint, 'enum', home, ptr)
            fill_enum(d, vals)
            return ('named', d.name), nullable, notes
    if t == 'string':
        if sch.get('format') == 'binary':
            return BYTES, nullable, notes
        return STRING, nullable, notes
    if t == 'integer':
        return int_type(sch), nullable, notes
    if t == 'number':
        return DOUBLE, nullable, notes
    if t == 'boolean':
        return BOOL, nullable, notes + ['bool']
    if t == 'null':
        return RAW, True, notes + ['always null']
    if t == 'array':
        if 'prefixItems' in sch:
            d = new_decl(hint, 'struct', home, ptr)
            d.tuple = True
            d.desc = ((clean(sch.get('description', '')) + ' ') if sch.get('description') else '') + \
                'JSON array read by position (prefixItems): one member per element, in order.'
            for i, it in enumerate(sch['prefixItems']):
                T, n2, nt = conv(it, f'{hint}Item{i}', home, f'{ptr}/prefixItems/{i}')
                d.members.append(dict(key=None, idx=i, ident=f'item{i}', T=T, required=True, nullable=n2,
                                      desc=clean(it.get('description') if isinstance(it, dict) else ''), notes=nt))
            return ('named', d.name), nullable, notes
        items = sch.get('items', True)
        ih = hint[:-1] if hint.endswith('s') and len(hint) > 3 else hint + 'Item'
        T, n2, nt = conv(items, ih, home, f'{ptr}/items')
        if n2:
            T = ('opt', T)
            nt = nt + ['elements may be null']
        return ('vec', T), nullable, notes + [f'items: {x}' for x in nt if x not in ('bool',)]
    if t == 'object' or 'properties' in sch or 'additionalProperties' in sch:
        if sch.get('properties') or ('oneOf' in sch and 'properties' in sch):
            d = build_struct(new_decl(hint, 'struct', home, ptr), sch)
            return ('named', d.name), nullable, notes
        ap = sch.get('additionalProperties')
        if isinstance(ap, dict) or ap is True:
            d = new_decl(hint, 'alias', home, ptr)
            VT, n2, nt = conv(ap if isinstance(ap, dict) else True, hint + 'Value', home, f'{ptr}/additionalProperties')
            if n2:
                VT = ('opt', VT)
            d.target = ('map', VT)
            d.desc = 'JSON object used as a map: every key is a name chosen by the server, each value a ' + short_type(VT) + '.'
            d.notes = nt
            return ('named', d.name), nullable, notes
        return RAW, nullable, notes + ['JSON object; keys not described by the spec']
    return RAW, nullable, notes + ['type not given by the spec']


def short_type(T):
    return render(T)


def fill_enum(d, vals):
    d.base = 'std::uint8_t' if len(vals) <= 256 else 'std::uint16_t'
    used = set()
    for v in vals:
        idn = pascal(v)
        base, n = idn, 2
        while idn in used:
            idn = f'{base}{n}'
            n += 1
        used.add(idn)
        d.values.append((idn, v))


def collect_props(sch, ptr, depth=0):
    """Flatten allOf: ordered [(key, schema, ptr)], required set, notes."""
    props, req, notes = {}, set(), []
    sch_r = resolve(sch) if '$ref' in sch else sch
    for i, part in enumerate(sch_r.get('allOf', [])):
        if '$ref' in part:
            notes.append(f'includes {SCHEMA_DECL.get(part["$ref"].split("/")[-1])} (allOf)')
            pp, rr, _ = collect_props(resolve(part), f'#/components/schemas/{part["$ref"].split("/")[-1]}', depth + 1)
        else:
            pp, rr, _ = collect_props(part, f'{ptr}/allOf/{i}', depth + 1)
        for k, v in pp.items():
            props[k] = v
        req |= rr
    for k, v in (sch_r.get('properties') or {}).items():
        props[k] = (v, f'{ptr}/properties/{k}')
    req |= set(sch_r.get('required') or [])
    return props, req, notes


def build_struct(d, sch):
    OWNER_STACK.append(d.name)
    try:
        return build_struct_(d, sch)
    finally:
        OWNER_STACK.pop()


def build_struct_(d, sch):
    d.kind = 'struct'
    props, req, notes = collect_props(sch, d.ptr)
    if not d.desc:
        d.desc = clean(sch.get('description', '')) if isinstance(sch, dict) else ''
    d.notes += notes
    used = set()
    for key, (ps, pptr) in props.items():
        T, nullable, nt = conv(ps, d.name + pascal(key), d.home, pptr)
        idn = ident(key)
        base, n = idn, 2
        while idn in used:
            idn = f'{base}{n}'
            n += 1
        used.add(idn)
        desc = clean(ps.get('description', '')) if isinstance(ps, dict) else ''
        if not desc and isinstance(ps, dict) and '$ref' in ps:
            desc = ''
        d.members.append(dict(key=key, ident=idn, T=T, required=key in req, nullable=nullable, desc=desc, notes=nt))
    ap = sch.get('additionalProperties') if isinstance(sch, dict) else None
    if ap is True or isinstance(ap, dict) and ap:
        VT, n2, nt = conv(ap if isinstance(ap, dict) else True, d.name + 'Extra', d.home, f'{d.ptr}/additionalProperties')
        if n2:
            VT = ('opt', VT)
        d.members.append(dict(key=None, ident=claim_member(used, 'other_keys'), T=('map', VT), required=True,
                              nullable=False, desc='every key not listed above (additionalProperties), in JSON order',
                              notes=nt, extra=True))
    if 'oneOf' in sch and isinstance(sch, dict) and 'properties' in sch:
        d.notes.append('the spec adds a oneOf constraint on these keys: ' + ', '.join(
            (x['$ref'].split('/')[-1] if '$ref' in x else 'inline') for x in sch['oneOf']))
    return d


def claim_member(used, name):
    base, n = name, 2
    while name in used:
        name = f'{base}{n}'
        n += 1
    used.add(name)
    return name


def render(T):
    k = T[0]
    if k == 'prim':
        return T[1]
    if k == 'named':
        return T[1]
    if k == 'vec':
        return f'std::vector<{render(T[1])}>'
    if k == 'opt':
        return f'std::optional<{render(T[1])}>'
    if k == 'var':
        return 'std::variant<' + ', '.join(render(x) for x in T[1]) + '>'
    if k == 'map':
        return f'std::vector<std::pair<std::string, {render(T[1])}>>'
    raise ValueError(T)


def build_schema(name, sch):
    d = DECLS[SCHEMA_DECL[name]]
    ptr = d.ptr
    d.desc = clean(sch.get('description', ''))
    t = sch.get('type')
    tl = t if isinstance(t, list) else [t]
    d.nullable = 'null' in tl
    if 'enum' in sch and all(isinstance(v, str) or v is None for v in sch['enum']):
        d.kind = 'enum'
        d.nullable = d.nullable or None in sch['enum']
        fill_enum(d, [v for v in sch['enum'] if v is not None])
        d.notes += constraint_notes(sch)
        return
    is_obj = (t == 'object' or 'properties' in sch or 'allOf' in sch and not (len(sch['allOf']) == 1 and 'properties' not in sch))
    if is_obj and (sch.get('properties') or 'allOf' in sch):
        build_struct(d, sch)
        d.notes += constraint_notes(sch)
        return
    d.kind = 'alias'
    if is_obj and isinstance(sch.get('additionalProperties'), (dict, bool)) and sch.get('additionalProperties') is not False:
        ap = sch['additionalProperties']
        VT, n2, nt = conv(ap if isinstance(ap, dict) else True, name + 'Value', d.home, f'{ptr}/additionalProperties')
        if n2:
            VT = ('opt', VT)
        d.target = ('map', VT)
        d.notes += ['JSON object used as a map: key -> ' + render(VT)] + nt + constraint_notes(sch)
        return
    T, nullable, nt = conv(sch, name + 'Value', d.home, ptr)
    d.target = T
    d.nullable = d.nullable or nullable
    d.notes += nt
    if name == 'Unknown':
        d.status = 'todo'
        d.desc = 'An unknown value: the spec does not describe its contents yet.'
        d.notes = ['TODO contents not described by the spec; kept as raw JSON text']


# ----------------------------------------------------------------------------------------
# operations

TAG_ORDER = [t['name'] for t in spec.get('tags', [])]
TAG_TITLE = {t['name']: t.get('summary', t['name']) for t in spec.get('tags', [])}
OPS = []
for p, item in spec['paths'].items():
    pl = item.get('parameters', [])
    for m, o in item.items():
        if m == 'parameters':
            continue
        OPS.append(dict(path=p, method=m.upper(), op=o, params=pl + o.get('parameters', []), tag=o['tags'][0]))


def path_key(method, path):
    """Same request, whatever the path parameters are called."""
    return method, re.sub(r'\{[^}]*\}', '{}', path).rstrip('/').lower()


def client_opid(method, path, taken):
    words = [w for w in re.split(r'[^A-Za-z0-9]+', re.sub(r'\{[^}]*\}', '', path)) if w]
    opid = CLIENT_TAG + method.capitalize() + ''.join(w[0].upper() + w[1:] for w in words)
    if opid in taken:
        opid += 'By' + ''.join(w[0].upper() + w[1:] for w in re.findall(r'\{(\w+)\}', path))
    assert opid not in taken, opid
    taken.add(opid)
    return opid


def client_origin(e):
    return ', '.join(f'0x{a:x}' for a in e['at']) + (f' ({", ".join(e["fn"])})' if e.get('fn') else '')


def keys_in_url(e):
    return e['m'] in ('GET', 'DELETE') or e.get('in') == 'query'


def client_op(method, path, e):
    """An operation for an endpoint the spec lacks, in the spec's own form."""
    keys, note = e.get('keys') or [], e.get('note', '')
    r200 = client_resp_200(f"{method} {path}") or {
        'description': 'TODO response body not traced; [uncertain] success status',
        'content': {'application/json': {'schema': {}}}}
    op = dict(tags=[CLIENT_TAG], summary='not in the community spec', responses={'200': r200})
    if keys_in_url(e):
        op['parameters'] = [{'name': k, 'in': 'query', 'schema': {'type': 'string'},
                             'description': 'TODO value type not traced'} for k in keys]
        keys = []
    if method not in ('GET', 'DELETE') and e.get('body') != 'none':
        form = 'multipart form' in note
        props = {k: ({'type': 'string', 'format': 'binary'} if form and k in ('file', 'image') else {'untraced': True})
                 for k in keys}
        op['requestBody'] = {
            'content': {'multipart/form-data' if form else 'application/json':
                        {'schema': {'type': 'object', 'properties': props} if props else {}}},
            'description': 'TODO value types and required keys not traced' if props else
                           'TODO whether a body is sent, and its keys, not traced'}
    op['parameters'] = [{'name': n, 'in': 'path', 'required': True, 'schema': {'type': 'string'}}
                        for n in re.findall(r'\{(\w+)\}', path)] + op.get('parameters', [])
    return op


CLIENT_CALLS = {}    # operationId -> the client_endpoints.yaml entries that request it
CLIENT_ORIGIN = {}   # operationId outside the spec -> where it is known from
SPEC_OPS = len(OPS)
_by_path = {path_key(x['method'], x['path']): x['op']['operationId'] for x in OPS}
_taken = {x['op']['operationId'] for x in OPS}
for e in client['endpoints'] + overlay['capture_only']:
    known = e.get('spec') or [i for i in [_by_path.get(path_key(e['m'], e['p']))] if i]
    if not known:
        opid = client_opid(e['m'], e['p'], _taken)
        op = dict(client_op(e['m'], e['p'], e), operationId=opid)
        OPS.append(dict(path=e['p'], method=e['m'], op=op, params=op['parameters'], tag=CLIENT_TAG))
        CLIENT_ORIGIN[f'#/paths/{e["p"]}/{e["m"].lower()}/'] = CLIENT_ORIGIN[opid] = \
            f'rev {CLIENT_BUILD}+{client_origin(e)}' if e.get('at') else e['origin']
        known = [opid]
    for opid in known:
        assert opid in _taken, opid
        if e.get('at'):
            CLIENT_CALLS.setdefault(opid, []).append(e)
TAG_TITLE[CLIENT_TAG] = 'Client only (not in the spec)'
TAGS = [t for t in TAG_ORDER if any(x['tag'] == t for x in OPS)]
TAGS += sorted({x['tag'] for x in OPS} - set(TAGS))

# body-local schemas: referenced exactly once, by one operation's requestBody
BODY_LOCAL = {}
for x in OPS:
    rb = x['op'].get('requestBody')
    if not rb:
        continue
    for ct, v in rb['content'].items():
        r = v.get('schema', {}).get('$ref')
        if r and r.startswith('#/components/schemas/') and len(REFS.get(r, [])) == 1:
            BODY_LOCAL[r.split('/')[-1]] = x['tag']

# client response models: register as schemas, homed into client.hpp next to the client ops
for _mn, _m in CLIENT_MODELS.items():
    if _mn not in SCHEMAS:
        SCHEMAS[_mn] = client_model_schema(_mn, _m)
        CLIENT_MODEL_NAMES.add(_mn)

# claim names: RawJson, all schema names
NAMES.add('RawJson')
for n in SCHEMAS:
    dn = claim(type_ident(n))
    SCHEMA_DECL[n] = dn
    home = CLIENT_TAG if n in CLIENT_MODEL_NAMES else BODY_LOCAL.get(n, 'schemas')
    d = Decl(dn, 'alias', home, f'#/components/schemas/{n}')
    DECLS[dn] = d
for n, sch in SCHEMAS.items():
    build_schema(n, sch)

# component responses with an inline schema that needs a named type
RESP_TYPE = {}   # component response name -> (IR, nullable, notes, content type)


def resp_ir(r, rname, home):
    content = r.get('content') or {}
    if not content:
        return MONO, False, [], None
    ct = 'application/json' if 'application/json' in content else sorted(content)[0]
    sch = content[ct].get('schema', {})
    if ct != 'application/json':
        if ct.startswith('text/') or ct == 'application/javascript':
            return STRING, False, [f'{ct} body, raw text'], ct
        return BYTES, False, [f'{ct} body, raw bytes'], ct
    if '$ref' in sch:
        return conv(sch, rname, home, f'#/components/responses/{rname}') + (ct,)
    T, nl, nt = conv(sch, type_ident(rname), home, f'#/components/responses/{rname}')
    if T[0] == 'var':
        d = new_decl(type_ident(rname), 'alias', home, f'#/components/responses/{rname}')
        d.target, d.notes = T, nt
        d.desc = clean(r.get('description', ''))
        return ('named', d.name), nl, [], ct
    return T, nl, nt, ct


for rn, r in COMP['responses'].items():
    RESP_TYPE[rn] = resp_ir(r, rn, 'schemas')


def op_pascal(opid):
    return opid[0].upper() + opid[1:]


STATUS_TEXT = dict(http.client.responses)


def status_text(code):
    try:
        return STATUS_TEXT.get(int(code), '')
    except ValueError:
        return ''


# ----------------------------------------------------------------------------------------
# rendering helpers for comments

def type_word(T):
    """Short human-readable type for parameter comment lines."""
    if T[0] == 'named':
        d = DECLS.get(T[1])
        if d is None:
            return T[1]
        if d.kind == 'alias' and d.target is not None and d.target[0] == 'prim':
            return f'{render(d.target)} ({T[1]})'
        return T[1]
    return render(T)


def member_comment(mb):
    parts = []
    if mb.get('key') is not None:
        head = jstr(mb['key']) + ':'
    elif mb.get('idx') is not None:
        head = f'[{mb["idx"]}]:'
    else:
        head = '(other keys):'
    txt = mb['desc']
    if txt:
        parts.append(txt.rstrip('.'))
    nts = [n for n in mb['notes'] if n]
    T = mb['T']
    if T[0] == 'named' and T[1] in DECLS and DECLS[T[1]].kind == 'enum' and not any('JSON string' in x for x in nts):
        nts = ['JSON string'] + nts
    parts += nts
    if mb['nullable']:
        parts.append('may be null' if mb['required'] else 'may be null when present')
    return head + (' ' + '; '.join(parts) if parts else '') if parts else head[:-1]


def member_status(text):
    if 'TODO' in text:
        return 'todo'
    if '[uncertain]' in text:
        return 'unc'
    return ''


def member_type(mb):
    T = mb['T']
    if (not mb['required'] or mb['nullable']) and T[0] != 'opt':
        return ('opt', T)
    return T


# ----------------------------------------------------------------------------------------
# dependency ordering

def strong_deps(T, in_vec=False):
    k = T[0]
    if k == 'prim':
        return set()
    if k == 'named':
        d = DECLS.get(T[1])
        if d is None:
            return set()
        if in_vec and d.kind == 'struct':
            return set()
        return {T[1]}
    if k == 'vec':
        return strong_deps(T[1], True)
    if k in ('opt', 'map'):
        return strong_deps(T[1], False)
    if k == 'var':
        out = set()
        for x in T[1]:
            out |= strong_deps(x, False)
        return out
    return set()


def decl_deps(d):
    if d.kind == 'struct':
        out = set()
        for mb in d.members:
            out |= strong_deps(member_type(mb))
        return out
    if d.kind == 'alias':
        return strong_deps(d.target)
    return set()


def order_decls(decls):
    """Topological order on strong deps; break struct cycles by turning a std::optional<S> member
    into std::vector<S> (0 or 1 element)."""
    names = [d.name for d in decls]
    inset = set(names)
    while True:
        deps = {n: decl_deps(DECLS[n]) & inset for n in names}
        order, state, cycle = [], {}, None

        def visit(n, stack):
            nonlocal cycle
            if cycle:
                return
            st = state.get(n)
            if st == 2:
                return
            if st == 1:
                cycle = stack[stack.index(n):] + [n]
                return
            state[n] = 1
            for x in sorted(deps[n]):
                visit(x, stack + [n])
                if cycle:
                    return
            state[n] = 2
            order.append(n)
        for n in names:
            visit(n, [])
            if cycle:
                break
        if not cycle:
            return [DECLS[n] for n in order]
        if not break_cycle(cycle):
            raise SystemExit('cannot break dependency cycle: ' + ' -> '.join(cycle))


def break_cycle(cycle):
    for a, b in zip(cycle, cycle[1:]):
        d = DECLS[a]
        if d.kind != 'struct':
            continue
        for mb in d.members:
            T = member_type(mb)
            if T[0] == 'opt' and T[1] == ('named', b) and DECLS[b].kind == 'struct':
                mb['T'] = ('vec', ('named', b))
                mb['required'] = True
                mb['recursive_opt'] = True
                mb['notes'] = mb['notes'] + [f'absent or null = empty vector, else 1 element (std::vector because {b} contains {a}: std::optional of an incomplete type does not compile)']
                if mb['nullable']:
                    mb['nullable'] = False
                return True
    return False


# ----------------------------------------------------------------------------------------
# header writing

class Out:
    def __init__(self):
        self.lines = []

    def add(self, *ls):
        for l in ls:
            assert '\n' not in l, l
            l = l.rstrip()
            if l.endswith('\\'):   # a trailing backslash would splice the next line into the comment
                l += ' (end of line)'
            self.lines.append(l)

    @property
    def n(self):
        return len(self.lines) + 1


def includes_for(lines):
    text = '\n'.join(l.split('//', 1)[0] for l in lines)
    inc = []
    if 'std::' in text and re.search(r'std::u?int\d+_t', text):
        inc.append('<cstdint>')
    if 'std::optional' in text:
        inc.append('<optional>')
    if 'std::string' in text or 'RawJson' in text:
        inc.append('<string>')
    if 'std::pair' in text:
        inc.append('<utility>')
    if 'std::variant' in text or 'std::monostate' in text:
        inc.append('<variant>')
    if 'std::vector' in text:
        inc.append('<vector>')
    return inc


def emit_decl(o, d, blank=True):
    spec_ptr = d.ptr
    if d.name == 'RawJson':
        return
    if blank:
        o.add('')
    if d.desc:
        o.add(*comment_block(d.desc.rstrip()))
    for nt in d.notes:
        o.add(*comment_block(nt))
    if d.kind == 'enum' and d.nullable:
        o.add('// The value may also be JSON null (std::optional where it is used).')
    origin = next((v for k, v in CLIENT_ORIGIN.items() if spec_ptr.startswith(k)), None)
    source = comment_block(origin) if origin else [f'// {SPEC_URL} {spec_ptr}']
    if o.lines[-len(source):] != source:
        o.add(*source)
    d.line = o.n
    if d.kind == 'enum':
        o.add(f'enum class {d.name} : {d.base} {{  // JSON string' + ('; may be null' if d.nullable else ''))
        w = max(len(f'{i} = {k},') for k, (i, v) in enumerate(d.values))
        for k, (i, v) in enumerate(d.values):
            o.add(f'    {(i + " = " + str(k) + ","):<{w}}  // {jstr(v)}')
        o.add('};')
    elif d.kind == 'alias':
        c = []
        if d.nullable:
            c.append('may be null (std::optional where it is used)')
        if d.status == 'todo':
            c.insert(0, 'TODO undescribed')
        line = f'using {d.name} = {render(d.target)};'
        o.add(line + (f'  // {"; ".join(c)}' if c else ''))
    else:
        if d.tuple:
            pass
        rows = []
        for mb in d.members:
            T = member_type(mb)
            txt = member_comment(mb)
            mb['comment'] = txt
            rows.append((render(T), mb['ident'], txt))
        if not rows:
            o.add(f'struct {d.name} {{}};  // JSON object with no keys described')
            return
        tw = min(max(len(r[0]) for r in rows), 48)
        nw = min(max(len(r[1]) + 1 for r in rows), 32)
        o.add(f'struct {d.name} {{')
        for ty, nm, txt in rows:
            decl = f'    {ty:<{tw}} {(nm + ";"):<{nw}}'
            col = len(decl) + 1
            width = max(WRAP_M - col - 3, 50)
            cl = wrap(safe_comment(txt), width)
            o.add(f'{decl} // {cl[0]}')
            for more in cl[1:]:
                o.add(' ' * col + '//   ' + more)
        o.add('};')


def top_block(fmt, covers, extra_order=None, todo=None, notes=None):
    def block(label, text):
        ls = wrap(safe_comment(text), WRAP - 12)
        return [f'// {label:<8} {ls[0]}'] + [f'//          {l}' for l in ls[1:]]
    out = block('Format:', fmt)
    out += block('Covers:', covers)
    order = ('JSON over HTTPS, UTF-8. Members hold decoded JSON values, in the spec\'s key order; each '
             'member comment starts with the JSON key in quotes. std::optional = the key may be absent; '
             'a key that may also be null says "may be null". Booleans are std::uint8_t (0/1, "bool"). '
             'Integers use the narrowest fixed-width type that holds every value the spec allows (its '
             'format, minimum and maximum; no bounds = 64-bit). String enums are enum class with the '
             'JSON string in each enumerator comment. JSON objects used as maps are '
             'std::vector<std::pair<std::string, T>> in JSON order; any-JSON values are RawJson (raw JSON '
             'text). oneOf/anyOf are std::variant.')
    if extra_order:
        order += ' ' + extra_order
    out += block('Order:', order)
    out += block('Sources:', f'docs/openapi.yaml = {SPEC_URL} (MIT) info.version {SPEC_VER}, OpenAPI {OAS_VER}; '
                 'third-party, so a fact without capture evidence is the spec\'s word only. '
                 'tools/api_overlay.yaml = capture-confirmed facts from docs/protocol/ (see each operation\'s '
                 '"Capture:" line). tools/client_endpoints.yaml = requests found in the game client '
                 f'({CLIENT_BUILD}, sha256 {client["build"]["sha256"]}...; see the "Client:" lines, offsets are RVAs). '
                 'Generated by tools/gen_api.py; edit those inputs, not this file.')
    if notes:
        out += block('Notes:', notes)
    if todo:
        out += block('TODO:', todo)
    out += block('History:', f'{CLIENT_DATE} client endpoints added from the {client["build"]["name"]} binary; '
                 f'{GEN_DATE} generated from openapi.yaml.')
    return out


# ----------------------------------------------------------------------------------------
# operation blocks

def ov_caps(ids):
    return [i for i in ids if i != 'confirmed-list']


def ov_files(ids):
    return ', '.join(os.path.basename(CAPS[i]['file']) for i in ids)


def evidence(ids):
    caps = ov_caps(ids)
    s = (f'[seen:{len(caps)}] ' if caps else '') + ov_files(ids)
    return s


def build_op(x):
    op = x['op']
    opid = op['operationId']
    P = op_pascal(opid)
    tag = x['tag']
    ov = OV_OPS.get(opid, {})
    info = dict(opid=opid, tag=tag, method=x['method'], path=x['path'], ov=ov)
    # params
    params = []
    for prm in x['params']:
        prm = resolve(prm)
        sch = prm.get('schema', {})
        T, nl, nt = conv(sch, P + pascal(prm['name']), tag,
                         f'#/paths/{x["path"]}/{x["method"].lower()}/parameters/{prm["name"]}')
        rs = resolve(sch) if isinstance(sch, dict) and '$ref' in sch else sch
        ex = prm.get('example')
        if ex is None:
            for src in (prm.get('examples'), sch.get('examples') if isinstance(sch, dict) else None,
                        rs.get('examples') if isinstance(rs, dict) else None):
                if isinstance(src, list) and src:
                    ex = src[0]
                    break
                if isinstance(src, dict) and src:
                    v = list(src.values())[0]
                    ex = v.get('value') if isinstance(v, dict) else v
                    break
        if ex is None and isinstance(rs, dict):
            if rs.get('enum'):
                ex = rs['enum'][0]
            elif 'default' in rs:
                ex = rs['default']
            elif 'minimum' in rs:
                ex = rs['minimum']
        params.append(dict(name=prm['name'], where=prm['in'], T=T, nullable=nl, notes=nt,
                           required=bool(prm.get('required')), desc=clean(prm.get('description', '')),
                           ex=ex, deprecated=prm.get('deprecated', False), style=prm.get('style'),
                           explode=prm.get('explode')))
    info['params'] = params
    for pn in (ov.get('params') or {}):
        if not any(p['name'] == pn for p in params):
            warn(f'overlay {opid}: no parameter {pn}')
    # body
    rb = op.get('requestBody')
    body = None
    if rb:
        ct = sorted(rb['content'])[0] if 'application/json' not in rb['content'] else 'application/json'
        bs = rb['content'][ct].get('schema', {})
        body = dict(ct=ct, required=bool(rb.get('required')), desc=clean(rb.get('description', '')))
        if '$ref' in bs:
            sn = bs['$ref'].split('/')[-1]
            dn = SCHEMA_DECL[sn]
            body['schema'] = dn
            body['local'] = sn in BODY_LOCAL
        else:
            T, nl, nt = conv(bs, P + 'Request', tag, f'#/paths/{x["path"]}/{x["method"].lower()}/requestBody')
            if T[0] == 'named' and T != RAW and DECLS[T[1]].kind == 'struct':
                body['schema'], body['local'] = T[1], True
            else:
                body['schema'], body['local'], body['inline_ir'] = None, False, T
        bd = DECLS.get(body['schema']) if body.get('schema') else None
        for k in (ov.get('body') or {}):
            if not bd or bd.kind != 'struct' or not any(m['key'] == k for m in bd.members):
                warn(f'overlay {opid}: body has no key {k}')
    info['body'] = body
    # responses
    resps = []
    for code, r in op['responses'].items():
        rname = None
        if '$ref' in r:
            rname = r['$ref'].split('/')[-1]
            rr = COMP['responses'][rname]
            T, nl, nt, ct = RESP_TYPE[rname]
        else:
            rr = r
            T, nl, nt, ct = resp_ir(r, P + 'Response' + code, tag)
        hdrs = []
        for hn, hv in (rr.get('headers') or {}).items():
            hn = hn.replace('\\0', '').replace('\x00', '')
            hd = clean(hv.get('description', ''))
            hex_ = (hv.get('schema') or {}).get('examples')
            hdrs.append((hn, hd, hex_[0] if hex_ else None))
        exv = None
        content = rr.get('content') or {}
        if 'application/json' in content:
            c = content['application/json']
            if 'example' in c:
                exv = c['example']
            elif c.get('examples'):
                v = list(c['examples'].values())[0]
                exv = v.get('value') if isinstance(v, dict) else None
        resps.append(dict(code=code, rname=rname, T=T, nullable=nl, notes=nt, ct=ct,
                          desc=clean(rr.get('description', '')), headers=hdrs, ex=exv, spec=True))
    for code, st in (ov.get('status') or {}).items():
        code = str(code)
        if not any(r['code'] == code for r in resps):
            if not st.get('spec_absent'):
                warn(f'overlay {opid}: status {code} not in spec but not marked spec_absent')
            err = SCHEMA_DECL.get('Error')
            resps.append(dict(code=code, rname=None, T=('named', err), nullable=False, notes=[], ct='application/json',
                              desc='', headers=[], ex=None, spec=False))
        elif st.get('spec_absent'):
            warn(f'overlay {opid}: status {code} is in the spec but marked spec_absent')
    resps.sort(key=lambda r: (int(r['code']) if r['code'].isdigit() else 999))
    info['resps'] = resps
    return info


def resp_comment(r, ov):
    st = (ov.get('status') or {}).get(int(r['code']) if r['code'].isdigit() else r['code']) or \
         (ov.get('status') or {}).get(r['code'])
    txt = f'{r["code"]} {status_text(r["code"])}'.rstrip() + ' -> ' + resp_type_word(r)
    bits = []
    if r['rname'] and r['rname'] != resp_type_word(r):
        bits.append(r['rname'])
    if r['desc']:
        bits.append(r['desc'].rstrip('.'))
    bits += [n for n in r['notes'] if n]
    if r['nullable']:
        bits.append('the body may be JSON null')
    for hn, hd, hx in r['headers']:
        bits.append(f'header {hn}' + (f': {hd.rstrip(".")}' if hd else '') + (f', e.g. {redact(hx)}' if hx else ''))
    if not r['spec']:
        bits.append('[uncertain] not in the spec; body shape not recorded in the capture, Error assumed')
    if st:
        bits.append(f'Capture: {evidence(st.get("seen", []))}' + (f', {st["note"]}' if st.get('note') else ''))
    return txt + (': ' + '; '.join(bits) if bits else '')


def resp_type_word(r):
    T = r['T']
    if T == MONO:
        return 'no body'
    return render(T)


SECRET_PATTERNS = [
    (re.compile(r'authcookie_(?!0{8}-0{4}-0{4}-0{4}-0{12})[0-9a-fA-F-]{36}'), 'authcookie_<redacted>'),
    (re.compile(r'eyJ[A-Za-z0-9_-]{8,}\.[A-Za-z0-9_-]{8,}\.[A-Za-z0-9_-]{8,}'), '<redacted JWT>'),
]


def redact(v):
    if isinstance(v, str):
        for rx, rep in SECRET_PATTERNS:
            v = rx.sub(rep, v)
        return v
    if isinstance(v, list):
        return [redact(x) for x in v]
    if isinstance(v, dict):
        return {k: redact(x) for k, x in v.items()}
    return v


def param_line(p, ov):
    T = p['T']
    tw = 'bool ("true"/"false")' if T == BOOL else type_word(T)
    bits = [tw, 'required' if p['required'] else 'optional']
    bits += [n for n in p['notes'] if n and n != 'bool']
    if T[0] == 'vec':
        bits.append('array: repeat the parameter once per element' if p.get('explode') is not False else 'array: comma-separated')
    if p['ex'] is not None:
        bits.append(f'e.g. {jstr(p["ex"])}')
    if p['deprecated']:
        bits.append('deprecated')
    if p['desc']:
        bits.append(p['desc'].rstrip('.'))
    ovp = (ov.get('params') or {}).get(p['name'])
    if ovp:
        bits.append(f'Capture: {evidence(ov.get("seen", []))}, {ovp}')
    return f'{p["name"]}: ' + '; '.join(bits)


def client_lines(opid):
    """What the client's binary shows about an operation, one line per call path."""
    out = []
    for e in CLIENT_CALLS.get(opid, []):
        s = f'{CLIENT_BUILD}+{client_origin(e)}'
        if e.get('spec') or e['p'].endswith('/'):
            s += f'; sent as {e["m"]} {e["p"]}'
        if e.get('keys'):
            s += '; ' + ('query' if keys_in_url(e) else 'body') + ' keys ' + ', '.join(e['keys'])
        if e.get('body') == 'none':
            s += '; no body'
        out.append(s + (f'; {e["note"]}' if e.get('note') else ''))
    return out


def op_block(o, info, decl_home):
    """Write the comment block, the request struct (or alias) and the response variant."""
    op = next(x['op'] for x in OPS if x['op']['operationId'] == info['opid'])
    opid, P, ov = info['opid'], op_pascal(info['opid']), info['ov']
    full_path = BASE_PATH + info['path']
    body = info['body']
    if body and body['local'] and body.get('schema'):
        for sub in decl_home.get(body['schema'], []):
            emit_decl(o, sub)
    o.add('')
    o.add('// ' + '-' * (WRAP - 3))
    summary = clean(op.get('summary', '')).rstrip('.')
    info['summary'] = summary
    o.add(*comment_block(f'{opid}: {summary}'))
    o.add(f'// {info["method"]} https://{HOST}{full_path}')
    desc = first_para(op.get('description', ''))
    if desc and desc.rstrip('.') != summary:
        info['desc'] = desc
        o.add(*comment_block(desc))
    else:
        info['desc'] = ''
    if op.get('deprecated'):
        o.add('// Deprecated: the spec marks this operation deprecated.')
    auth, hdrs = auth_and_headers(op)
    info['auth'] = auth
    if info['body']:
        hdrs.append(('Content-Type', info['body']['ct'], ''))
    if ov.get('client_headers'):
        for h in overlay['client_headers']:
            if h['n'] == 'Cookie':
                continue
            hdrs.append((h['n'], h['v'], f'retail client ({evidence(["mitm-2026-12-06"])})' + (f'; {h["d"]}' if h.get('d') else '')))
    info['headers'] = hdrs
    o.add(*labeled('Auth:', auth))
    for i, (hn, hv, hd) in enumerate(hdrs):
        o.add(*labeled('Headers:' if i == 0 else '', f'{hn}: {hv}' + (f' ({hd})' if hd else ''), hang=2))
    for where, label in (('path', 'Path:'), ('query', 'Query:'), ('header', 'Header:'), ('cookie', 'Cookie:')):
        ps = [p for p in info['params'] if p['where'] == where]
        for i, p in enumerate(ps):
            line = param_line(p, ov)
            p['line_text'] = line
            o.add(*labeled(label if i == 0 else '', line, hang=2))
    for i, line in enumerate(client_lines(opid)):
        o.add(*labeled('Client:' if i == 0 else '', line, hang=2))
    if ov:
        seen = ov.get('seen', [])
        cap = f'{evidence(seen)}' + (f'; {ov["summary"]}' if ov.get('summary') else '')
        info['capture_line'] = cap
        o.add(*labeled('Capture:', cap))
        for n in ov.get('notes') or []:
            o.add(*labeled('', n, hang=2))
        for c in ov.get('corrections') or []:
            o.add(*labeled('', correction_text(c), hang=2))
    if body is not None:
        bdesc = []
        if body['ct'] == 'multipart/form-data':
            bdesc.append('multipart/form-data: one part per member, named by its key; binary members are file parts')
        if not body['required']:
            bdesc.append('optional (requestBody.required is false)')
        if body['desc']:
            bdesc.append(body['desc'])
        info['body_notes'] = bdesc
        for i, b in enumerate(bdesc):
            o.add(*labeled('Body:' if i == 0 else '', b, hang=2))
    o.add(*(comment_block(CLIENT_ORIGIN[opid]) if opid in CLIENT_ORIGIN else [f'// {SPEC_URL} operationId {opid}']))
    req_name = None
    if body is None:
        req_name = claim_op(P, 'Request')
        info['req_line'] = o.n
        o.add(f'struct {req_name} {{}};  // no body; the parameters above go in the URL')
        info['req_name'] = req_name
    else:
        if body['local'] and body.get('schema'):
            d = DECLS[body['schema']]    # the body struct itself is the request struct
            ovb = ov.get('body') or {}
            for mb in d.members:
                if mb.get('key') in ovb:
                    mb['notes'] = mb['notes'] + [f'Capture: {evidence(ov.get("seen", []))}, {ovb[mb["key"]]}']
            emit_decl(o, d, blank=False)
            info['req_line'] = d.line
            info['req_name'] = d.name
        else:
            T = info['body'].get('inline_ir') or ('named', body['schema'])
            req_name = claim_op(P, 'Request')
            info['req_line'] = o.n
            o.add(f'using {req_name} = {render(T)};  // JSON body')
            info['req_name'] = req_name
    # responses
    o.add('')
    for r in info['resps']:
        r['comment'] = resp_comment(r, ov)
        ls = wrap(safe_comment(r['comment']), WRAP - 5)
        o.add(f'// {ls[0]}')
        for more in ls[1:]:
            o.add(f'//     {more}')
        if r['ex'] is not None and r['code'].startswith('2'):
            exs = jstr(redact(r['ex']))
            if len(exs) <= 240:
                r['ex_text'] = exs
                o.add(*comment_block(f'{r["code"]} example (spec): {exs}', width=400))
    types, seen = [], {}
    for r in info['resps']:
        k = render(r['T'])
        if k not in seen:
            seen[k] = []
            types.append(k)
        seen[k].append(r['code'])
    rn = claim_op(P, 'Response')
    info['resp_name'] = rn
    info['resp_line'] = o.n
    mapping = '; '.join(f'{", ".join(seen[k])} -> {k}' for k in types)
    o.add(f'using {rn} = std::variant<{", ".join(types)}>;')
    o.add(*comment_block(f'by HTTP status: {mapping}', indent=''))


def labeled(label, text, hang=0):
    ls = wrap(safe_comment(text), WRAP - 12 - hang)
    return [f'// {label:<8} {ls[0]}'] + [f'//          {" " * hang}{l}' for l in ls[1:]]


def correction_text(c):
    return f'[uncertain] {c["what"]}: the spec says {c["spec"]}; the capture ({ov_files(c["ids"])}) shows {c["capture"]}'


def auth_and_headers(op):
    if CLIENT_TAG in op['tags']:
        return ('the client adds its auth and twoFactorAuth cookies to every API request once it is logged in '
                '(API.AuthenticateHTTPRequest, UnityFramework+0xea02110); TODO whether the server needs them here'), \
            [('User-Agent', 'VRC.Core.BestHTTP', evidence(['mitm-2026-12-06']))]
    sec = op.get('security')
    if sec is None:
        sec = spec.get('security', [])
    hdrs = [('User-Agent', '<application-name>/<application-version> <contact_url>',
             'required on every request, spec info.description')]
    if not sec:
        return 'none', hdrs
    alts, basic, cookies = [], False, []
    order = list(COMP['securitySchemes'])
    for alt in sec:
        alts.append(' + '.join(alt) if alt else 'none')
        for sname in alt:
            sc = COMP['securitySchemes'][sname]
            if sc['type'] == 'http' and sc.get('scheme') == 'basic':
                basic = sname
            elif sc['type'] == 'apiKey' and sc['in'] == 'cookie' and (sc['name'], sname) not in cookies:
                cookies.append((sc['name'], sname))
    cookies.sort(key=lambda c: order.index(c[1]))
    auth = alts[0] if len(alts) == 1 else 'any one of: ' + ' | '.join(alts)
    if basic:
        hdrs.append(('Authorization', 'Basic <base64(urlencode(username) ":" urlencode(password))>', basic))
    if cookies:
        hdrs.append(('Cookie', '; '.join(f'{n}=<{n}>' for n, _ in cookies),
                     ', '.join(f'{n}: {sn}' for n, sn in cookies)))
    return auth, hdrs


def claim_op(P, suffix):
    """<Op>Request / <Op>Response; if a spec schema already has that name, <Op>Call<suffix>."""
    name = P + suffix
    if name in NAMES:
        name = P + 'Call' + suffix
    return claim(name)


# ----------------------------------------------------------------------------------------
# main generation

def finish(path, head, o, decls, infos):
    """Prepend head + includes to the body lines in o; shift the recorded line numbers."""
    inc = includes_for(o.lines)
    head = head + [f'#include {i}' for i in inc if not (i == '<string>' and False)]
    off = len(head)
    for d in decls:
        d.line += off
    for i in infos:
        i['req_line'] += off
        i['resp_line'] += off
    lines = head + o.lines
    write(path, lines)
    return len(lines)


def main():
    os.makedirs(os.path.join(FMT_DIR, SUB), exist_ok=True)
    op_infos = [build_op(x) for x in OPS]
    sizes = {}
    # schemas.hpp
    sdecls = [d for d in DECLS.values() if d.home == 'schemas']
    enums = sorted([d for d in sdecls if d.kind == 'enum'], key=lambda d: d.name)
    rest = sorted([d for d in sdecls if d.kind != 'enum'], key=lambda d: d.name)
    ordered = order_decls(rest)
    head = top_block('VRChat REST API, shared JSON schemas: every components/schemas entry of the community spec '
                     '(plus the inline types they nest and the inline response bodies) in one namespace. The '
                     'per-operation request structs and response variants are in the per-tag headers beside '
                     'this one; ../vrchat-api.hpp includes them all.',
                     f'vrchatapi/specification info.version {SPEC_VER} (OpenAPI {OAS_VER}): {len(SCHEMAS) - len(CLIENT_MODEL_NAMES)} '
                     f'schemas, {len(sdecls)} types here ({len(BODY_LOCAL)} request-body schemas used by a single '
                     'operation are defined in that operation\'s tag header instead). The client-only response models '
                     'are in vrchat-api/client.hpp.',
                     extra_order='Definitions: enums (by name), forward declarations of every struct, then '
                                 'structs and aliases, each after the types it holds by value.')
    head.append('#pragma once')
    o = Out()
    o.add('')
    o.add(f'namespace {NS} {{')
    o.add('')
    o.add('// Any JSON value the spec leaves undescribed (schema true or {}, the Unknown schema, an object')
    o.add('// with no keys listed): its raw JSON text, undecoded. This header\'s own type, not a spec schema.')
    o.add('using RawJson = std::string;')
    for d in enums:
        emit_decl(o, d)
    o.add('')
    o.add('// Forward declarations: std::vector<S> members may name a struct defined further down.')
    for d in rest:
        if d.kind == 'struct':
            o.add(f'struct {d.name};')
    for d in ordered:
        emit_decl(o, d)
    o.add('')
    o.add(f'}} // namespace {NS}')
    sizes['schemas.hpp'] = finish(os.path.join(FMT_DIR, SUB, 'schemas.hpp'), head, o, sdecls, [])

    # tag headers
    for tag in TAGS:
        infos = [i for i in op_infos if i['tag'] == tag]
        tdecls = [d for d in DECLS.values() if d.home == tag]
        title = TAG_TITLE.get(tag, tag)
        scope = (f'spec tag "{tag}"' if tag != CLIENT_TAG else
                 'endpoints of the game client that the community spec does not have')
        covers = (f'vrchatapi/specification info.version {SPEC_VER} (OpenAPI {OAS_VER}): {len(infos)} '
                  f'operations, in spec order; {sum(1 for i in infos if i["ov"])} with capture evidence '
                  f'(their "Capture:" lines), {sum(1 for i in infos if i["opid"] in CLIENT_CALLS)} that the client '
                  f'can request (their "Client:" lines).'
                  if tag != CLIENT_TAG else
                  f'{CLIENT_BUILD} (sha256 {client["build"]["sha256"]}...): {len(infos)} operations, by path, '
                  f'of which {sum(1 for i in infos if i["opid"] not in CLIENT_CALLS)} is known from captures only. '
                  'Names, parameter names and body keys are from the binary; operation names are ours. TODO '
                  'value types and response bodies. Code being present does not show that the retail UI reaches it.')
        head = top_block(f'VRChat REST API, {title} operations ({scope}). Per operation: method, URL, '
                         'auth, headers and parameters on the comment lines, then the request struct (the JSON '
                         'body; an empty struct when there is none) and a std::variant of the response shapes '
                         'by HTTP status. Shared types: schemas.hpp.',
                         covers,
                         extra_order='Paths are relative to https://' + HOST + BASE_PATH + '.')
        head.append('#pragma once')
        local_structs = {i['body']['schema'] for i in infos if i['body'] and i['body']['local'] and i['body'].get('schema')}
        owner_subs, others = {}, []
        for d in tdecls:
            if d.name in local_structs:
                continue
            if d.owner in local_structs:
                owner_subs.setdefault(d.owner, []).append(d)
            else:
                others.append(d)
        o = Out()
        o.add('#include "schemas.hpp"')
        o.add('')
        o.add(f'namespace {NS} {{')
        for d in sorted([d for d in others if d.kind == 'enum'], key=lambda d: d.name):
            emit_decl(o, d)
        for d in order_decls(sorted([d for d in others if d.kind != 'enum'], key=lambda d: d.name)):
            emit_decl(o, d)
        for k in owner_subs:
            owner_subs[k] = sorted([d for d in owner_subs[k] if d.kind == 'enum'], key=lambda d: d.name) + \
                order_decls(sorted([d for d in owner_subs[k] if d.kind != 'enum'], key=lambda d: d.name))
        for info in infos:
            op_block(o, info, owner_subs)
        o.add('')
        o.add(f'}} // namespace {NS}')
        sizes[f'{tag}.hpp'] = finish(os.path.join(FMT_DIR, SUB, f'{tag}.hpp'), head, o, tdecls, infos)
        for info in infos:
            info['file'] = f'{SUB}/{tag}.hpp'

    # index header
    called = sum(1 for x in OPS if x['op']['operationId'] in CLIENT_CALLS)
    head = top_block('VRChat REST API (JSON over HTTPS at ' + SERVER + '), as the game client and web tools use '
                     'it. Index: includes the shared schemas, then one header per spec tag and '
                     'client.hpp for the endpoints only the client shows. The realtime '
                     'pipeline WebSocket and the Photon join are documented in their own headers.',
                     f'vrchatapi/specification info.version {SPEC_VER} (OpenAPI {OAS_VER}): all {SPEC_OPS} '
                     f'operations and {len(SCHEMAS) - len(CLIENT_MODEL_NAMES)} schemas, plus {len(OPS) - SPEC_OPS} '
                     f'operations and {len(CLIENT_MODEL_NAMES)} response models the spec lacks. '
                     f'{CLIENT_BUILD} can request {called} of the {len(OPS)} ("Client:" lines); no request for '
                     f'the rest was found in that build. {sum(1 for i in op_infos if i["ov"])} operations carry '
                     'capture evidence from tools/api_overlay.yaml. Out of scope: rate-limit numbers (none are '
                     'published; docs/protocol/vrchat-api.md section 1.5).',
                     notes='the client also requests these outside this API: '
                           + '; '.join(f'{u["url"]} ({u["note"]})' for u in client['other_urls']) + '.',
                     todo='endpoints only PC or Android builds request; one request whose path comes from the server '
                          '(an info-push recipe, POST, UnityFramework+0x1e729d0); value types and responses of the '
                          'operations in client.hpp.')
    head.append('#pragma once')
    o = Out()
    o.add(f'#include "{SUB}/schemas.hpp"')
    for tag in TAGS:
        o.add(f'#include "{SUB}/{tag}.hpp"')
    o.lines = head + o.lines
    write(os.path.join(FMT_DIR, 'vrchat-api.hpp'), o.lines)
    sizes['../vrchat-api.hpp'] = len(o.lines)

    write_site(op_infos)
    for w in WARN:
        print('warning:', w, file=sys.stderr)
    for k, v in sizes.items():
        print(f'{v:6d}  {SUB}/{k}' if not k.startswith('..') else f'{v:6d}  vrchat-api.hpp')
    print(f'{len(op_infos)} operations, {len(DECLS)} types; site: {os.path.relpath(SITE_OUT, ROOT)}')


def write(path, lines):
    data = '\n'.join(lines) + '\n'
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(data)


# ----------------------------------------------------------------------------------------
# site data

def site_t(T, need):
    k = T[0]
    if k == 'prim':
        return T[2] or 'string'
    if k == 'opt':
        return site_t(T[1], need)
    if k == 'vec':
        return site_t(T[1], need) + '[]'
    if k == 'var':
        return site_t(T[1][0], need)
    if k == 'map':
        return 'string'
    if k == 'named':
        d = DECLS.get(T[1])
        if d is None or T[1] == 'RawJson':
            return 'string'
        if d.kind == 'enum':
            return 'string'
        if d.kind == 'alias':
            if d.target[0] == 'map':
                need.add(d.name)
                return d.name
            return site_t(d.target, need)
        need.add(d.name)
        return d.name
    return 'string'


def site_fields(d, need, ev=None):
    F = []
    for mb in d.members:
        txt = mb.get('comment') or member_comment(mb)
        T = mb['T']
        f = dict(n=mb['key'] if mb.get('key') is not None else mb['ident'], t=site_t(T, need))
        c = txt.split(':', 1)[1].strip() if ':' in txt else ''
        f['c'] = (c[:90].rsplit(' ', 1)[0] + ' ...') if len(c) > 90 else c
        if not mb['required']:
            f['opt'] = True
        st = member_status(txt)
        if st:
            f['st'] = st
        f['d'] = esc(txt)
        if ev is not None:
            f['e'] = ev.get(mb.get('key'), 'spec')
        F.append(f)
    return F


def close_shapes(need, body_name=None):
    shapes, todo, done = {}, sorted(need), set()
    while todo:
        n = todo.pop(0)
        if n in done:
            continue
        done.add(n)
        d = DECLS[n]
        sub = set()
        if d.kind == 'alias' and d.target[0] == 'map':
            shapes[n] = []
        else:
            shapes[n] = site_fields(d, sub)
        todo += sorted(sub - done)
    return shapes


def site_resp_shape(T, need):
    """-> (shape, name note, alternatives)"""
    if T == MONO:
        return None, None
    if T[0] == 'vec':
        inner = T[1]
        st = site_t(inner, need)
        if st.endswith('[]') or st in ('string', 'bool', 'u32', 'i32', 'u64', 'i64', 'f64'):
            return None, f'JSON array of {render(inner)}'
        return st, f'JSON array of {st}'
    if T == RAW:
        return None, 'any JSON value (RawJson)'
    if T[0] == 'named':
        d = DECLS[T[1]]
        if d.kind == 'alias':
            if d.target[0] == 'var':
                alts = [site_t(a, need) for a in d.target[1]]
                objs = [a for a in alts if a in need]
                return (objs[0] if objs else None), f'{T[1]}: one of ' + ' | '.join(render(a) for a in d.target[1])
            if d.target[0] == 'map':
                need.add(d.name)
                return d.name, None
            s, nm = site_resp_shape(d.target, need)
            return s, (nm or T[1]) + (' or null' if d.nullable else '')
        if d.kind == 'struct':
            need.add(d.name)
            return d.name, None
        return None, f'JSON {render(T)}'
    if T[0] == 'var':
        alts = [site_t(a, need) for a in T[1]]
        objs = [a for a in alts if a in need]
        return (objs[0] if objs else None), 'one of ' + ' | '.join(render(a) for a in T[1])
    return None, f'JSON {render(T)}'


def fits(F, ex):
    if not isinstance(ex, dict):
        return False
    names = {f['n'] for f in F}
    if any(k not in names for k in ex):
        return False
    return all(f.get('opt') or f['n'] in ex for f in F)


def write_site(op_infos):
    pages, groups, all_shapes = {}, [], {}
    for tag in TAGS:
        keys = []
        for info in [i for i in op_infos if i['tag'] == tag]:
            key = f'api-{info["opid"]}'
            keys.append(key)
            pages[key] = site_page(info, all_shapes)
        groups.append([f'api-{tag}', TAG_TITLE.get(tag, tag), keys])
    rename_colliding_shapes(pages, all_shapes)
    os.makedirs(os.path.dirname(SITE_OUT), exist_ok=True)
    L = ['// Generated by tools/gen_api.py from docs/openapi.yaml, tools/api_overlay.yaml and tools/client_endpoints.yaml; do not edit.',
         '// HTTP pages for the docs-site template (PAGES entries of kind "http"). Shapes are shared',
         '// objects so the file stays small; SH holds every JSON shape once.',
         'const SH = {']
    for n in sorted(all_shapes):
        L.append(f'  {n}: {json.dumps(all_shapes[n], ensure_ascii=False, separators=(",", ":"))},')
    L.append('};')
    L.append('const pick = (...n) => Object.fromEntries(n.map(k => [k, SH[k]]));')
    L.append('export const HTTP_PAGES = {')
    for key, (pg, shp) in pages.items():
        js = json.dumps(pg, ensure_ascii=False, separators=(',', ':'))
        js = js[:-1] + ',"shapes":pick(' + ','.join(json.dumps(s) for s in shp) + ')}'
        L.append(f'  {json.dumps(key)}: {js},')
    L.append('};')
    L.append('export const HTTP_GROUPS = ' + json.dumps(groups, ensure_ascii=False, separators=(',', ':')) + ';')
    write(SITE_OUT, L)


def rename_colliding_shapes(pages, all_shapes):
    """The site's generated clients name the call <Op> (Go func) and its by-status result <Op>Response;
    a schema with either exact name (CreateUserModerationResponse for createUserModeration,
    RespondGroupJoinRequest for respondGroupJoinRequest) would be declared twice, so the site shape
    gets a Body suffix. The C++ headers keep the spec's name."""
    ren = {}
    for pg, shp in pages.values():
        if pg['body'] and pg['body']['name'].lower() == pg['op'].lower() and pg['body']['name'] not in shp:
            pg['body']['name'] += 'Body'      # an inline request body named like the call
        for n in shp:
            if n.lower() in (pg['op'].lower(), pg['op'].lower() + 'response'):
                ren[n] = n + 'Body'
    if not ren:
        return
    rt = lambda t: ren.get(t[:-2], t[:-2]) + '[]' if t.endswith('[]') else ren.get(t, t)
    for old, new in ren.items():
        all_shapes[new] = all_shapes.pop(old)
    for F in all_shapes.values():
        for f in F:
            f['t'] = rt(f['t'])
    for key, (pg, shp) in pages.items():
        for r in pg['resp']:
            if r.get('shape') in ren:
                r['shape'] = ren[r['shape']]
        if pg['body']:
            pg['body']['name'] = ren.get(pg['body']['name'], pg['body']['name'])
            for f in pg['body']['fields']:
                f['t'] = rt(f['t'])
        pages[key] = (pg, sorted(ren.get(n, n) for n in shp))


def site_page(info, all_shapes):
    ov = info['ov']
    full_path = BASE_PATH + info['path']
    need = set()
    pg = dict(kind='http', group=f'api-{info["tag"]}', title=f'{info["method"]} {full_path}', file=info['file'],
              line=info['req_line'], method=info['method'], host=HOST, path=full_path, op=info['opid'],
              rev=f'{CLIENT_BUILD}+' + '; '.join(client_origin(e) for e in CLIENT_CALLS[info['opid']])
              if info['opid'] in CLIENT_CALLS else f'no request in {CLIENT_BUILD}')
    pg['seen'] = (evidence(ov.get('seen', [])) if ov else 'not captured; ' + ('in the client binary' if info['opid'] in CLIENT_CALLS else 'spec only'))
    lead = esc(info['summary'] + '.') + (' ' + esc(info['desc']) if info['desc'] else '')
    pg['lead'] = lead
    # the template adds Content-Type: application/json itself when there is a body
    H = [dict(n=hn, v=hv, d=esc(hd)) for hn, hv, hd in info['headers'] if (hn, hv) != ('Content-Type', 'application/json')]
    pg['headers'] = H
    pg['params'], pg['query'] = [], []
    for p in info['params']:
        if p['where'] not in ('path', 'query'):
            continue
        t = site_t(p['T'], set())
        if t.endswith('[]') or t not in ('string', 'bool', 'u32', 'i32', 'u64', 'i64', 'f64'):
            t = 'string'
        e = (evidence(ov.get('seen', [])) if (ov.get('params') or {}).get(p['name']) else 'spec')
        ent = dict(n=p['name'], t=t, ex=p['ex'] if p['ex'] is not None else f'<{p["name"]}>', d=esc(p['line_text']), e=e)
        if p['where'] == 'path':
            pg['params'].append(ent)
        else:
            if not p['required']:
                ent['opt'] = True
            pg['query'].append(ent)
    # body
    body = info['body']
    pg['body'] = None
    if body:
        bev = {k: evidence(ov.get('seen', [])) for k in (ov.get('body') or {})}
        T = body.get('inline_ir') or ('named', body['schema'])
        bname = info['req_name']
        d = DECLS.get(T[1]) if T[0] == 'named' else None
        if d and d.kind == 'struct':
            fields = site_fields(d, need, bev)
            bname = d.name if body['local'] else info['req_name']
        else:
            sh, nm = site_resp_shape(T, need)
            fields = []
            if sh:
                fields = site_fields(DECLS[sh], need, bev)
        pg['body'] = dict(name=bname, ex=None, fields=fields)
    # responses
    resp = []
    names_by_shape = {}
    for r in info['resps']:
        sh, nm = site_resp_shape(r['T'], need)
        names_by_shape.setdefault(sh, []).append(r)
        e = dict(code=int(r['code']) if r['code'].isdigit() else r['code'], text=status_text(r['code']) or r['code'],
                 shape=sh)
        st = (ov.get('status') or {}).get(int(r['code']) if r['code'].isdigit() else r['code'])
        default_seen = 'client binary' if info['opid'] in CLIENT_ORIGIN else 'spec'
        e['seen'] = (evidence(st.get('seen', [])) + (f'; {st["note"]}' if st.get('note') else '')) if st else default_seen
        if not r['spec']:
            e['unc'] = True
        if nm:
            e['name'] = nm
        r['_site'] = e
        resp.append(e)
    for sh, rs in names_by_shape.items():
        if sh and len(rs) > 1:
            for r in rs:
                if 'name' not in r['_site'] and r['rname']:
                    r['_site']['name'] = r['rname']
    shapes = close_shapes(need)
    if pg['body'] and pg['body']['name'] in shapes:
        warn(f'{info["opid"]}: body {pg["body"]["name"]} is also a response shape')
    for r in info['resps']:
        e = r['_site']
        if r.get('ex_text') and e['shape'] and fits(shapes.get(e['shape'], []), r['ex']) and \
                not (r['T'][0] == 'vec'):
            e['ex'] = redact(r['ex'])
    pg['resp'] = resp
    notes = [['client', esc(line)] for line in client_lines(info['opid'])]
    if ov:
        for n in ov.get('notes') or []:
            notes.append(['capture', esc(n)])
        for c in ov.get('corrections') or []:
            notes.append([c['what'].split()[-1], esc(correction_text(c))])
    for r in info['resps']:
        if r['T'][0] == 'vec' or (r['_site'].get('name') or '').startswith(('JSON', 'one of')) or ': one of' in (r['_site'].get('name') or ''):
            notes.append([str(r['code']), esc(r['comment'])])
    for b in info.get('body_notes', []):
        notes.append(['body', esc(b)])
    pg['notes'] = notes
    in_spec = info['opid'] not in CLIENT_ORIGIN
    if not in_spec:
        pg['notInSpec'] = True
    src = [[SPEC_URL, f'operationId {info["opid"]} (v{SPEC_VER}, MIT)']] if in_spec else []
    if info['opid'] in CLIENT_CALLS:
        src.append(['tools/client_endpoints.yaml', f'{CLIENT_BUILD}, sha256 {client["build"]["sha256"]}...'])
    for cid in (ov.get('seen') or []):
        src.append([CAPS[cid]['file'], CAPS[cid]['what']])
    pg['sources'] = src
    pg['refs'] = []
    pg['history'] = [[GEN_DATE, 'Generated from openapi.yaml' + (' with capture facts from tools/api_overlay.yaml' if ov else '')]] if in_spec else \
        [[CLIENT_DATE, 'Added; the community spec does not have it']]
    for n, F in shapes.items():
        all_shapes[n] = F
    return pg, sorted(shapes)


if __name__ == '__main__':
    main()
