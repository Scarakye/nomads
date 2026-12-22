import unreal
paths=[p for p in unreal.EditorAssetLibrary.list_assets('/Game', recursive=True) if p.split('/')[-1].startswith('ST_Nomad.')]
st=unreal.load_asset(paths[0].split('.')[0])
SUB=unreal.get_editor_subsystem(unreal.StateTreeEditingSubsystem)
ed=SUB.get_editor_data(st)
out=[st.get_path_name()]
def nm(n):
    try:
        x=n.get_editor_property('node')
        return x.get_script_struct().get_name().replace('FNomads','').replace('Nomads','')
    except Exception as e:
        return 'err:'+str(e)[:50]
def walk(s,d):
    trs=[]
    for t in s.transitions:
        tg=t.get_editor_property('state')
        conds=[nm(c) for c in t.get_editor_property('conditions')]
        trig=str(t.get_editor_property('trigger')).split('.')[-1]
        ttype=str(tg.get_editor_property('link_type')).split('.')[-1]
        ev=''
        if 'EVENT' in trig.upper():
            try: ev=t.get_editor_property('required_event').get_editor_property('tag').export_text()
            except Exception as e: ev='?'
        tn=str(tg.get_editor_property('name'))
        trs.append('%s>%s(%s)%s%s' % (trig.replace('ON_',''), tn, ttype, conds if conds else '', ev))
    out.append('  '*d + str(s.name) + ' tasks=' + str([nm(x) for x in s.tasks]) + (' enter=' + str([nm(x) for x in s.enter_conditions]) if len(s.enter_conditions) else '') + '\n' + '  '*d + '   T=' + '; '.join(trs))
    for c in s.children: walk(c,d+1)
for r in ed.sub_trees: walk(r,0)
RESULT='\n'.join(out)
