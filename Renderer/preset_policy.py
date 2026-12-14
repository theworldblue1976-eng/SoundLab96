"""Selection policy for new renders; explicit saved patch IDs are never rewritten."""
CURATED = 'enc96-curated-v1'
LEGACY = 'legacy-v0.6'
REPLACEMENTS = {'chords':'ENC96-P02','lead':'ENC96-L06-R2','arpeggio':'ENC96-L03','pad':'ENC96-P01','acid':'ENC96-A01','details':'ENC96-X01'}

# Owner listening feedback, 2026-12-14. Explicit recall still supported.
ARCHIVED_ENC96 = frozenset({'ENC96-X02','ENC96-L02','ENC96-L06'})

def active_catalog(catalog):
    out={}
    for key,p in catalog.items():
        if key in ARCHIVED_ENC96: continue
        if key.startswith('ENC96-'):
            out[key]={**p,'selection_status':'candidate-not-owner-approved'}
        elif p['type']=='drum' or p['role']=='bass':
            out[key]={**p,'selection_status':'retained-reference-not-blanket-approval'}
    return out

def choose_default(catalog,role,policy=CURATED):
    if policy not in (CURATED,LEGACY): raise ValueError('unknown preset_policy')
    if policy==CURATED and role in REPLACEMENTS:
        ident=REPLACEMENTS[role]
        if ident in ARCHIVED_ENC96 or ident not in catalog or catalog[ident]['role']!=role: raise ValueError('missing curated default '+ident)
        return ident
    return next(k for k,v in catalog.items() if not k.startswith('ENC96-') and v['role']==role)
