#!/usr/bin/env python3
"""Trace the response body of every client-only REST endpoint from the game client.

The game client parses each API response into a typed C# model (an ``ApiModel``
subclass) whose ``[ApiField]`` members are the JSON keys it reads. This tool reads an
IL2CPP C# dump of the iOS build, finds the model each not-in-spec endpoint returns
(from the success callback's generic argument), and writes ``tools/client_responses.yaml``:
the models and, per endpoint, which model/list/scalar the response is.

``tools/gen_api.py`` merges that into the generated REST headers, so the not-in-spec
operations show real response fields instead of "any JSON value".

Re-dump (needs the decompiled dump, not in this repo):

    VRC_DECOMP_SRC=/path/to/decompiled/src python tools/trace_client_responses.py

The default path matches the dump these docs were built from. The output is sorted and
deterministic; commit it together with the regenerated headers.
"""
import os
import re
import sys
import yaml

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_SRC = ('C:/Users/meoww/Development/VRChat-decomps/'
               'com.vrchat.mobile_v2026.4.10100-decrypted/decompiled/src')
SRC = os.environ.get('VRC_DECOMP_SRC', DEFAULT_SRC)
OUT = os.path.join(ROOT, 'tools', 'client_responses.yaml')
CLIENT = os.path.join(ROOT, 'tools', 'client_endpoints.yaml')
SPEC = os.path.join(ROOT, 'docs', 'openapi.yaml')

# ---------------------------------------------------------------------------
# Parse the C# dump: ApiField members per class, base classes, enums, RVAs.
# ---------------------------------------------------------------------------
MODELS = {}    # class -> [(jsonkey, c#type, required, writeOnly)]
BASE = {}      # class -> base class
RVA2SIG = {}   # RVA -> (owner class, declaration line)
FILEOF = {}    # class -> source file
ENUMS = set()  # every enum type name


def parse_dump():
    for d, _, files in os.walk(SRC):
        for f in files:
            if not f.endswith('.cs'):
                continue
            lines = open(os.path.join(d, f), encoding='utf-8-sig', errors='replace').read().split('\n')
            stack, pend, rva = [], None, None

            def owner(ind):
                o = [x for x in stack if x[0] < ind]
                return o[-1][1] if o else (stack[-1][1] if stack else '')

            for l in lines:
                s = l.strip()
                ind = len(l) - len(l.lstrip('\t'))
                c = re.search(r'\b(?:class|struct|interface|enum)\s+([^\s:<(]+)(?:<[^>]*>)?\s*(?::\s*([\w.]+))?', s)
                if c and '(' not in s.split(c[1])[0] and not s.endswith(';'):
                    if re.match(r'\s*(?:public\s+)?enum\s', s):
                        ENUMS.add(c[1])
                    stack = [x for x in stack if x[0] < ind] + [(ind, c[1])]
                    if c[2]:
                        BASE[c[1]] = c[2]
                    FILEOF.setdefault(c[1], os.path.join(d, f))
                    pend, rva = None, None
                    continue
                if re.match(r'\[Address\(RVA = "0x[0-9A-Fa-f]+"', s):
                    rva = int(re.search(r'0x[0-9A-Fa-f]+', s)[0], 16)
                    continue
                am = re.match(r'\[ApiField\((.*)\)\]', s)
                if am:
                    pend = am[1]
                    continue
                if not s or s[0] == '[':
                    continue
                if rva is not None and '(' in s and re.search(r'\w\s*\(', s):
                    RVA2SIG[rva] = (owner(ind), s)
                    rva = None
                if pend is not None:
                    dm = (re.match(r'public\s+([\w.<>?\[\],\s]+?)\s+(\w+)\s*[;{=]', s)
                          or re.match(r'public\s+([\w.<>?\[\],\s]+?)\s+(\w+)$', s))
                    if dm:
                        name = dm[2]
                        ctype = re.sub(r'\s+', ' ', dm[1]).strip()
                        key = re.search(r'name = "([^"]+)"', pend)
                        key = key[1] if key else name
                        MODELS.setdefault(owner(ind), []).append(
                            (key, ctype, 'required = true' in pend, 'isApiWritableOnly = true' in pend))
                    pend = None
                rva = None


def fields(cls, seen=None):
    """All ApiField members of a model, base classes first, response keys only."""
    seen = seen or set()
    if cls in seen or (cls not in MODELS and cls not in BASE):
        return []
    seen.add(cls)
    out = []
    if BASE.get(cls):
        out += fields(BASE[cls], seen)
    have = {k for k, *_ in out}
    for key, ctype, req, wo in MODELS.get(cls, []):
        if wo or key in have:          # write-only keys are request-side, not response
            continue
        out.append((key, ctype, req))
        have.add(key)
    return out


# ---------------------------------------------------------------------------
# C# type -> JSON type token, with the referenced model/enum named.
# ---------------------------------------------------------------------------
MODIFIERS = ('public', 'private', 'protected', 'internal', 'static', 'virtual', 'override',
             'readonly', 'new', 'sealed', 'const', 'abstract', 'extern', 'unsafe', 'volatile')


def bare(t):
    for m in MODIFIERS:
        t = re.sub(r'^%s ' % m, '', t)
    return t.strip().rstrip('?')


def pascal(s):
    """Match the docs site's PascalCase: the C#/Go member name for a JSON key."""
    return ''.join(p[:1].upper() + p[1:] for p in re.split(r'[^A-Za-z0-9]+', s) if p)


def json_type(ctype):
    """Return (json_type, ref) where ref names a model/enum/element when useful."""
    t = bare(ctype)
    m = re.match(r'(?:List|IList|IReadOnlyList|IEnumerable|ICollection|HashSet)<(.+)>$', t) or re.match(r'(.+)\[\]$', t)
    if m:
        return 'array', bare(m[1])
    if re.match(r'(?:Dictionary|IDictionary|IReadOnlyDictionary)<', t):
        return 'object', None
    if t in ('string', 'String', 'Guid', 'DateTime', 'Uri', 'TimeSpan'):
        return 'string', None
    if t in ('bool', 'Boolean'):
        return 'boolean', None
    if t in ('int', 'long', 'short', 'byte', 'sbyte', 'uint', 'ulong', 'ushort', 'Int32', 'Int64'):
        return 'integer', None
    if t in ('float', 'double', 'decimal', 'Single', 'Double'):
        return 'number', None
    if t in ENUMS:
        return 'string', t
    if t in MODELS or t in BASE:
        return 'object', t
    return 'object', None


# ---------------------------------------------------------------------------
# Resolve an endpoint's response from the success callback.
# ---------------------------------------------------------------------------
def split_params(sig):
    inner = sig[sig.find('(') + 1:sig.rfind(')')]
    out, depth, cur = [], 0, ''
    for ch in inner:
        if ch in '<([':
            depth += 1
        elif ch in '>)]':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


SCALAR = {'string': 'string', 'bool': 'boolean', 'int': 'integer', 'long': 'integer',
          'float': 'number', 'double': 'number'}


def resolve(entry):
    """Return (kind, arg, provenance) for an endpoint, or (None, None, prov)."""
    for rva in entry.get('at', []):
        sig = RVA2SIG.get(rva)
        if not sig:
            continue
        owner, line = sig
        prov = f'0x{rva:x} ({owner}.{line.split("(")[0].split()[-1]})'
        # success callback = first Action-typed parameter
        cb = None
        for p in split_params(line):
            pt = p.split('=')[0].strip()
            if re.match(r'(?:System\.)?Action(<.*>)?\s+\w+$', pt) or pt.startswith('Action'):
                cb = pt
                break
        if cb is None:
            # No callback parameter (async state-machine MoveNext, or an obfuscated signature):
            # the response type is not visible here. Untraced, not empty.
            return 'unknown', None, prov
        g = re.match(r'(?:System\.)?Action<(.+)>\s+\w+$', cb)
        if not g:
            return 'none', None, prov            # bare Action: success with no body
        arg = g[1].strip()
        if ',' in arg and re.match(r'[^<]*,', arg):   # Action<a, b>: container-style, untraced
            return 'raw', arg, prov
        el = re.match(r'(?:List|IList|IReadOnlyList|IEnumerable|ICollection)<(.+)>$', arg) or re.match(r'(.+)\[\]$', arg)
        if el:
            inner = bare(el[1])
            if inner in MODELS or inner in BASE:
                return 'list', inner, prov
            if inner in SCALAR:
                return 'list_scalar', SCALAR[inner], prov
            return 'raw', arg, prov
        b = bare(arg)
        if b in MODELS or b in BASE:
            return 'model', b, prov
        if b in SCALAR:
            return 'scalar', SCALAR[b], prov
        return 'raw', arg, prov
    return None, None, 'no send function located'


# ---------------------------------------------------------------------------
# Drive it over the not-in-spec endpoints and write the YAML.
# ---------------------------------------------------------------------------
def path_key(method, path):
    return method, re.sub(r'\{[^}]*\}', '{}', path).rstrip('/').lower()


def main():
    if not os.path.isdir(SRC):
        sys.exit(f'decompiled source not found: {SRC}\nSet VRC_DECOMP_SRC to the dump\'s src folder.')
    parse_dump()
    spec = yaml.safe_load(open(SPEC, encoding='utf-8'))
    spec_paths = {path_key(m.upper(), p) for p, ms in spec['paths'].items()
                  for m in ms if m.lower() in ('get', 'post', 'put', 'delete', 'patch')}
    client = yaml.safe_load(open(CLIENT, encoding='utf-8'))

    responses, want_models, unresolved = {}, set(), []
    for e in client['endpoints']:
        if e.get('spec') or path_key(e['m'], e['p']) in spec_paths:
            continue                                  # in the spec: it already has a schema
        kind, arg, prov = resolve(e)
        key = f"{e['m']} {e['p']}"
        if kind == 'model':
            responses[key] = {'model': arg, 'from': prov}
            want_models.add(arg)
        elif kind == 'list':
            responses[key] = {'list': arg, 'from': prov}
            want_models.add(arg)
        elif kind == 'scalar':
            responses[key] = {'scalar': arg, 'from': prov}
        elif kind == 'list_scalar':
            responses[key] = {'list_scalar': arg, 'from': prov}
        elif kind == 'none':
            responses[key] = {'empty': True, 'from': prov}
        else:
            unresolved.append((key, kind, arg, prov))

    models = {}
    pending = sorted(want_models)
    done = set()
    while pending:
        cls = pending.pop()
        if cls in done:
            continue
        done.add(cls)
        fs = fields(cls)
        out_fields, aliases, seen_pascal = [], [], {}
        for key, ctype, req in fs:
            # C#/Go members are PascalCase of the key; two keys that collide there cannot both be
            # first-class (the generated code would not compile). Keep the first, note the rest.
            pc = pascal(key)
            if pc in seen_pascal:
                aliases.append(f'{key} ({bare(ctype)}), same as {seen_pascal[pc]}')
                continue
            seen_pascal[pc] = key
            jt, ref = json_type(ctype)
            fld = {'k': key, 't': jt, 'cs': bare(ctype)}
            if jt == 'array' and ref:                 # ref is the element C# type
                it, iref = json_type(ref)
                fld['item'] = it
                if iref and iref in ENUMS:
                    fld['enum'] = iref
                elif iref:
                    fld['ref'] = iref
            elif ref and ref in ENUMS:
                fld['enum'] = ref
            elif ref:
                fld['ref'] = ref            # a named model; documented by name, not expanded
            if req:
                fld['req'] = True
            out_fields.append(fld)
        src = FILEOF.get(cls, '')
        models[cls] = {
            'base': BASE.get(cls) if BASE.get(cls) in MODELS or BASE.get(cls) in BASE else None,
            'file': src.replace(SRC, '').replace('\\', '/').lstrip('/') if src else None,
            'fields': out_fields,
        }
        if aliases:
            models[cls]['aliases'] = aliases

    doc = {
        'meta': {
            'build': client.get('build'),
            'note': ('Response models of the client-only endpoints, from the IL2CPP C# dump: each '
                     'endpoint\'s success callback gives the model, whose [ApiField] members are the '
                     'JSON keys the client types. Fields marked isApiWritableOnly (request-only) are '
                     'left out. The client may read more keys from the raw response than it types here. '
                     'Regenerate with tools/trace_client_responses.py.'),
        },
        'models': dict(sorted(models.items())),
        'responses': dict(sorted(responses.items())),
    }

    class Dumper(yaml.SafeDumper):
        pass
    Dumper.add_representer(type(None), lambda d, _: d.represent_scalar('tag:yaml.org,2002:null', '~'))
    with open(OUT, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('# Generated by tools/trace_client_responses.py from the IL2CPP C# dump.\n')
        fh.write('# Hand edits are overwritten on the next run; change the tool instead.\n')
        yaml.dump(doc, fh, Dumper=Dumper, sort_keys=False, allow_unicode=True, width=120)

    print(f'{len(responses)} endpoints resolved, {len(models)} models, {len(unresolved)} unresolved')
    for key, kind, arg, prov in unresolved:
        print(f'  unresolved: {key}  ({kind} {arg})  [{prov}]')


if __name__ == '__main__':
    main()
