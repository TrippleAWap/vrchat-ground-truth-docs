#!/usr/bin/env python3
"""Generate the docs/api/ REST reference from the VRChat community OpenAPI spec.

Source spec: https://vrchatapi.github.io/specification/openapi.yaml
             (vrchatapi/specification, MIT). Run:

  pip install pyyaml
  curl -LO https://vrchatapi.github.io/specification/openapi.yaml
  python gen_api_reference.py openapi.yaml ../docs/api
"""
import sys, os, re, yaml

SPEC = sys.argv[1]
OUT  = sys.argv[2]   # docs/api dir
spec = yaml.safe_load(open(SPEC, encoding='utf-8'))
SCHEMAS = spec.get('components', {}).get('schemas', {})
VERSION = spec['info'].get('version')

# operationIds our own captures independently confirmed.
CONFIRMED = {
 'verifyAuthToken','getCurrentUser','logout','verify2FAEmailCode','verify2FA',
 'createDeviceCode','checkDeviceCode','approveDeviceAuth','getFriends','getNotifications',
 'getConfig','getSystemTime','getUser','searchUsers','getUserByName','getWorld',
 'getWorldInstance','getInstance','getInstanceByShortName','getShortName','getAvatar',
 'getFile','downloadFileVersion',
}

_URL_RE = re.compile(r'^https?://', re.I)
def fix_md_links(s):
    """Repair reversed markdown links ([url](label) -> [label](url)); leave
    valid [text](url) and relative [text](page.md) links untouched."""
    def repl(m):
        text, target = m.group(1), m.group(2)
        if _URL_RE.match(target):
            return m.group(0)
        if _URL_RE.match(text):
            return f'[{target}]({text})'
        return m.group(0)
    return re.sub(r'\[([^\]]+)\]\(([^)]+)\)', repl, s)

def esc(s):
    if s is None: return ''
    s = str(s).replace('\r',' ').replace('\n', ' ')
    s = re.sub(r'\s+', ' ', s).strip()
    s = fix_md_links(s)
    return s.replace('|', r'\|')

RANGES = [('A','C','a-c'),('D','F','d-f'),('G','I','g-i'),('J','L','j-l'),
          ('M','O','m-o'),('P','R','p-r'),('S','U','s-u'),('V','Z','v-z')]
def bucket(name):
    c = name[0].upper()
    for lo,hi,f in RANGES:
        if lo<=c<=hi: return f
    return 'misc'

def schema_link(name, prefix):
    return f"[`{name}`]({prefix}{bucket(name)}.md#schema-{name.lower()})"

def refname(ref): return ref.split('/')[-1]

def render_type(sch, prefix, depth=0):
    if sch is None or sch is True or sch is False: return 'Unknown'
    if isinstance(sch, list):
        return ' / '.join(render_type(x,prefix,depth+1) for x in sch)
    if '$ref' in sch: return schema_link(refname(sch['$ref']), prefix)
    for comb,sep in (('oneOf',' \\| '),('anyOf',' \\| '),('allOf',' & ')):
        if comb in sch:
            parts=[render_type(s,prefix,depth+1) for s in sch[comb]]
            parts=[p for p in parts if p and p!='Unknown']
            return sep.join(parts) or 'object'
    t = sch.get('type')
    if isinstance(t, list):
        nn=[x for x in t if x!='null']
        t = nn[0] if nn else (t[0] if t else None)
    if t=='array':
        items=sch.get('items')
        if isinstance(items,list):
            inner=' / '.join(render_type(i,prefix,depth+1) for i in items)
        else:
            inner=render_type(items if isinstance(items,dict) else {}, prefix, depth+1)
        return inner+'[]'
    if sch.get('enum'): return 'enum'
    if t:
        fmt=sch.get('format')
        return f"{t} ({fmt})" if fmt else t
    if 'properties' in sch: return 'object'
    return 'Unknown'

def prop_desc(sch):
    bits=[]
    d = sch.get('description')
    if d: bits.append(esc(d))
    if sch.get('enum'):
        vals = ', '.join(f"`{esc(v)}`" for v in sch['enum'])
        bits.append(f"one of: {vals}")
    if 'default' in sch:
        bits.append(f"default `{esc(sch['default'])}`")
    if sch.get('deprecated'): bits.append('**deprecated**')
    return ' — '.join(bits)

def deref(sch):
    """resolve a top-level $ref to its schema dict + name"""
    if sch and '$ref' in sch:
        n = refname(sch['$ref'])
        return SCHEMAS.get(n, {}), n
    return sch, None

def props_table(sch, prefix):
    """emit a property table for an (possibly $reffed / allOf) object schema"""
    target, _ = deref(sch)
    # merge allOf
    merged_props={}; required=set()
    def absorb(s):
        s,_=deref(s)
        if not s: return
        for sub in s.get('allOf',[]): absorb(sub)
        merged_props.update(s.get('properties',{}))
        for r in s.get('required',[]): required.add(r)
    absorb(sch)
    if not merged_props:
        return []
    out=['| Field | Type | Req | Description |','|---|---|:--:|---|']
    for name, p in merged_props.items():
        req = '✓' if name in required else ''
        out.append(f"| `{esc(name)}` | {render_type(p,prefix)} | {req} | {esc(prop_desc(p))} |")
    return out

def body_schema(content):
    if not content: return None, None
    for ct in ('application/json','application/x-www-form-urlencoded','*/*'):
        if ct in content:
            return content[ct].get('schema'), ct
    ct = next(iter(content))
    return content[ct].get('schema'), ct

def sec_render(sec):
    if sec is None: sec = spec.get('security')
    if sec==[] : return 'None (public)'
    if not sec: return 'None (public)'
    label={'authCookie':'auth cookie','authHeader':'`Authorization` header','twoFactorAuthCookie':'2FA cookie'}
    reqs=[]
    for req in sec:
        reqs.append(' + '.join(label.get(k,k) for k in req.keys()) or 'None')
    return ' *or* '.join(reqs)

METHODS=('get','post','put','delete','patch')

def op_anchor(method, path):
    s = f"op-{method}-{path}"
    return re.sub(r'[^a-zA-Z0-9]+','-', s).strip('-').lower()

def render_op(method, path, o, prefix):
    L=[]
    anchor = op_anchor(method, path)
    L.append(f'### <span class="http-method http-{method}">{method.upper()}</span> `{path}` {{ #{anchor} }}')
    L.append('')
    summary = o.get('summary') or o.get('operationId','')
    if summary: L.append(f"**{esc(summary)}**  ")
    meta=[f"`operationId: {o.get('operationId','')}`", f"auth: {sec_render(o.get('security'))}"]
    if o.get('deprecated'): meta.append('**DEPRECATED**')
    if o.get('operationId') in CONFIRMED:
        meta.append('✅ **capture-confirmed**')
    L.append(' · '.join(meta))
    L.append('')
    desc = o.get('description')
    if desc:
        d = esc(desc)
        if len(d)>600: d=d[:600].rstrip()+'…'
        L.append(d); L.append('')
    # parameters
    params = o.get('parameters', [])
    # resolve $ref params
    rp=[]
    for pr in params:
        if '$ref' in pr:
            pr = spec['components'].get('parameters',{}).get(refname(pr['$ref']),{})
        rp.append(pr)
    path_p=[p for p in rp if p.get('in')=='path']
    query_p=[p for p in rp if p.get('in')=='query']
    header_p=[p for p in rp if p.get('in')=='header']
    def ptable(ps, title):
        if not ps: return
        L.append(f"*{title}*")
        L.append('')
        L.append('| Name | Type | Req | Description |'); L.append('|---|---|:--:|---|')
        for p in ps:
            req='✓' if p.get('required') else ''
            L.append(f"| `{esc(p.get('name'))}` | {render_type(p.get('schema'),prefix)} | {req} | {esc(prop_desc_param(p))} |")
        L.append('')
    ptable(path_p,'Path parameters')
    ptable(query_p,'Query parameters')
    ptable(header_p,'Header parameters')
    # request body
    rb = o.get('requestBody')
    if rb:
        if '$ref' in rb:
            rb = spec['components'].get('requestBodies',{}).get(refname(rb['$ref']),{})
        sch, ct = body_schema(rb.get('content'))
        req = ' (required)' if rb.get('required') else ''
        _, nm = deref(sch)
        ref_s = f" — {schema_link(nm,prefix)}" if nm else ''
        L.append(f"*Request body* (`{ct}`){req}{ref_s}")
        L.append('')
        t=props_table(sch, prefix)
        if t: L.extend(t)
        L.append('')
    # responses
    L.append('*Responses*')
    L.append('')
    L.append('| Status | Description | Body |'); L.append('|---|---|---|')
    for code, r in (o.get('responses') or {}).items():
        if '$ref' in r:
            r = spec['components'].get('responses',{}).get(refname(r['$ref']),{})
        sch,ct = body_schema(r.get('content'))
        body='—'
        if sch is not None:
            _,nm=deref(sch)
            if nm: body=schema_link(nm,prefix)
            else: body=render_type(sch,prefix)
        L.append(f"| `{esc(code)}` | {esc(r.get('description'))} | {body} |")
    L.append('')
    L.append('---'); L.append('')
    return '\n'.join(L)

def prop_desc_param(p):
    bits=[]
    if p.get('description'): bits.append(esc(p['description']))
    sch=p.get('schema',{})
    if sch.get('enum'):
        bits.append('one of: '+', '.join(f"`{esc(v)}`" for v in sch['enum']))
    if 'default' in sch: bits.append(f"default `{esc(sch['default'])}`")
    return ' — '.join(bits)

# ---- group ops by tag ----
by_tag={}
for path, item in spec['paths'].items():
    common = item.get('parameters',[])
    for m in METHODS:
        if m in item:
            o=dict(item[m])
            if common and 'parameters' not in o:
                o['parameters']=common
            elif common:
                o['parameters']=common+o.get('parameters',[])
            for t in (o.get('tags') or ['miscellaneous']):
                by_tag.setdefault(t,[]).append((m,path,o))

os.makedirs(OUT, exist_ok=True)
TAG_DESC={t['name']:t.get('description','') for t in spec.get('tags',[])}
counts={}
for tag, ops in sorted(by_tag.items()):
    counts[tag]=len(ops)
    fn=os.path.join(OUT, f"{tag}.md")
    with open(fn,'w',encoding='utf-8') as f:
        f.write(f"# {tag.capitalize()}\n\n")
        if TAG_DESC.get(tag): f.write(esc(TAG_DESC[tag])+"\n\n")
        f.write(f"All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. "
                f"Source: community spec v{VERSION} unless marked ✅ capture-confirmed.\n\n")
        for m,path,o in sorted(ops, key=lambda x:(x[1],x[0])):
            f.write(render_op(m,path,o,prefix='schemas/'))

# ---- schema pages ----
sdir=os.path.join(OUT,'schemas'); os.makedirs(sdir, exist_ok=True)
buckets={}
for name in sorted(SCHEMAS):
    buckets.setdefault(bucket(name),[]).append(name)
for b, names in sorted(buckets.items()):
    with open(os.path.join(sdir,f"{b}.md"),'w',encoding='utf-8') as f:
        f.write(f"# Schemas `{b.upper()}`\n\n")
        f.write(f"Object schemas from the community spec v{VERSION}. "
                f"`Unknown` is the spec's own marker for an unverified value.\n\n")
        for name in names:
            sch=SCHEMAS[name]
            f.write(f"#### `{name}` {{ #schema-{name.lower()} }}\n\n")
            if sch.get('description'): f.write(esc(sch['description'])+"\n\n")
            if sch.get('enum'):
                f.write("Enum: "+', '.join(f"`{esc(v)}`" for v in sch['enum'])+"\n\n")
            else:
                t=props_table(sch, prefix='')
                if t: f.write('\n'.join(t)+"\n\n")
                elif sch.get('type'):
                    f.write(f"Type: `{render_type(sch,'')}`\n\n")
            f.write('\n')

# counts for index
import json
print(json.dumps({'counts':counts,'schemas':len(SCHEMAS),'version':VERSION,
                  'buckets':sorted(buckets)}))
