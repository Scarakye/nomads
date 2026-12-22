# Batch 3 ST_Nomad edit (behaviour-2). Re-runnable: skips parts that already exist.
import unreal
st=unreal.load_asset('/Game/Nomads/AI/ST_Nomad')
SUB=unreal.get_editor_subsystem(unreal.StateTreeEditingSubsystem)
ed=SUB.get_editor_data(st)
T=unreal.StateTreeTransitionTrigger; GT=unreal.StateTreeTransitionType.GOTO_STATE
def tag(n):
    t=unreal.GameplayTag(); t.import_text('(TagName="%s")' % n); return t
def S(path): return unreal.find_object(None,'/Script/nomads_v1.'+path)
root=ed.sub_trees[0]
states={str(c.name):c for c in root.children}
for c in states['Gathering'].children: states[str(c.name)]=c
log=[]
def evtags(s):
    out=[]
    for t in s.transitions:
        try: out.append(t.get_editor_property('required_event').get_editor_property('tag').export_text())
        except Exception: pass
    return out
def set_data(guid, text):
    d=SUB.get_node_instance_data(st, guid)
    name=d.get_script_struct().get_path_name() if hasattr(d,'get_script_struct') else None
    ok=d.import_text(text)
    return SUB.set_node_instance_data(st, guid, d), d.export_text()[:160]
# 1 root deliver event -> Deliver
if not any('Unit.Order.Deliver' in e for e in evtags(root)):
    g=root.add_transition(T.ON_EVENT, GT, states['Deliver'], tag('Unit.Order.Deliver'))
    root.move_transition(g, 4)
    log.append('root: +Deliver event')
# 2 Watching state
if 'Watching' not in states:
    w=root.add_child_state('Watching', unreal.StateTreeStateType.STATE)
    g1=w.add_task(S('NomadsSetUnitStateTask'))
    log.append('setstate data: %s' % str(set_data(g1, '(StateTag=(TagName="Unit.State.Watching"))')))
    w.add_task(S('NomadsWatchTask'))
    tr=w.add_transition(T.ON_TICK, GT, states['Surviving'], unreal.GameplayTag())
    c=w.add_transition_condition(tr, S('NomadsHasSurvivalNeedCondition'))
    log.append('urgent data: %s' % str(set_data(c, '(bUrgentOnly=True)')))
    w.add_transition(T.ON_STATE_COMPLETED, GT, states['Idle'], unreal.GameplayTag())
    states['Watching']=w
    log.append('+Watching state')
# 3 Idle / Wandering -> Watching
for n in ['Idle','Wandering']:
    s=states[n]
    if not any(str(t.get_editor_property('state').get_editor_property('name'))=='Watching' for t in s.transitions):
        tr=s.add_transition(T.ON_TICK, GT, states['Watching'], unreal.GameplayTag())
        s.add_transition_condition(tr, S('NomadsWantsToWatchCondition'))
        log.append(n+': +Tick->Watching')
SUB.mark_as_modified(st)
res=SUB.compile_with_result(st)
log.append('compile: '+str(res)[:400])
RESULT='\n'.join(log)
