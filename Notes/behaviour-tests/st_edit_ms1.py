# MS1 ST_Nomad edit (behaviour-3): Rescuing state, rescue order, High priority for orders, night light check.
# Run AFTER build 2 (it needs the new C++ tags, task and conditions). Re-runnable: skips parts that already exist.
# Prints the tree before and after. Saves only when the tree compiles. Quits the Editor only in an -unattended (headless) run.
# Headless start: Notes/unreal-mcp-lessons.md, "Headless Editor tests" (-ExecCmds="py <this file>").
import re
import unreal

st = unreal.load_asset('/Game/Nomads/AI/ST_Nomad')
SUB = unreal.get_editor_subsystem(unreal.StateTreeEditingSubsystem)
ed = SUB.get_editor_data(st)
TRIGGER = unreal.StateTreeTransitionTrigger
GOTO = unreal.StateTreeTransitionType.GOTO_STATE
HIGH = unreal.StateTreeTransitionPriority.HIGH
ORDERS = ['Move', 'Gather', 'Consume', 'Meet', 'Deliver', 'Rescue']
log = []


def S(name):
    return unreal.find_object(None, '/Script/nomads_v1.' + name)


def tag(name):
    t = unreal.GameplayTag()
    t.import_text('(TagName="%s")' % name)
    return t


def node_name(n):
    try:
        text = n.get_editor_property('node').export_text()
        m = re.search(r'Nomads\w+', text)
        return m.group(0) if m else text[:60]
    except Exception as e:
        return 'err:' + str(e)[:50]


def target(t):
    return str(t.get_editor_property('state').get_editor_property('name'))


def event_of(t):
    try:
        text = t.get_editor_property('required_event').get_editor_property('tag').export_text()
    except Exception:
        return ''
    return text if 'Unit.' in text else ''


def conds(t):
    return [node_name(c) for c in t.get_editor_property('conditions')]


def describe(t):
    trig = str(t.get_editor_property('trigger')).split('.')[-1]
    prio = str(t.get_editor_property('priority')).split('.')[-1]
    return '%s>%s %s %s [%s]' % (trig, target(t), conds(t), event_of(t), prio)


def dump(title):
    log.append('--- %s ---' % title)

    def walk(s, depth):
        pad = '  ' * depth
        log.append('%s%s tasks=%s' % (pad, s.name, [node_name(x) for x in s.tasks]))
        for t in s.transitions:
            log.append(pad + '    ' + describe(t))
        for c in s.children:
            walk(c, depth + 1)

    for r in ed.sub_trees:
        walk(r, 0)


def set_data(guid, text):
    data = SUB.get_node_instance_data(st, guid)
    data.import_text(text)
    return SUB.set_node_instance_data(st, guid, data)


def collect_states(state, out):
    for c in state.children:
        out[str(c.name)] = c
        collect_states(c, out)


dump('before')
root = ed.sub_trees[0]
states = {}
collect_states(root, states)
missing = [n for n in ['Idle', 'Wandering', 'Gathering', 'Surviving'] if n not in states]
assert not missing, 'states not found: %s' % missing

# 1. State "Rescuing"
if 'Rescuing' not in states:
    r = root.add_child_state('Rescuing', unreal.StateTreeStateType.STATE)
    set_task = r.add_task(S('NomadsSetUnitStateTask'))
    log.append('set state data: %s' % set_data(set_task, '(StateTag=(TagName="Unit.State.Rescuing"))'))
    r.add_task(S('NomadsRescueTask'))
    back = r.add_transition(TRIGGER.ON_STATE_COMPLETED, GOTO, states['Gathering'], unreal.GameplayTag())
    r.add_transition_condition(back, S('NomadsHasGatherJobCondition'))
    r.add_transition(TRIGGER.ON_STATE_COMPLETED, GOTO, states['Idle'], unreal.GameplayTag())
    states['Rescuing'] = r
    log.append('+ Rescuing state')

# 2. Root: rescue order event, and the two new On Tick checks
if not any('Unit.Order.Rescue' in event_of(t) for t in root.transitions):
    root.add_transition(TRIGGER.ON_EVENT, GOTO, states['Rescuing'], tag('Unit.Order.Rescue'))
    log.append('root: + Rescue event')


def on_tick(t):
    return str(t.get_editor_property('trigger')).split('.')[-1].startswith('ON_TICK')


def has_tick(name):
    return any(on_tick(t) and target(t) == name for t in root.transitions)


if not has_tick('Rescuing'):
    g = root.add_transition(TRIGGER.ON_TICK, GOTO, states['Rescuing'], unreal.GameplayTag())
    root.add_transition_condition(g, S('NomadsShouldRescueCondition'))
    log.append('root: + Should Rescue')
if not has_tick('Wandering'):
    g = root.add_transition(TRIGGER.ON_TICK, GOTO, states['Wandering'], unreal.GameplayTag())
    root.add_transition_condition(g, S('NomadsShouldGoToLightCondition'))
    log.append('root: + Should Go To Light')


# 3. Root order: order events (High), Should Rest, Should Rescue, Should Go To Light, then anything else
def rank(t):
    ev = event_of(t)
    for i, order in enumerate(ORDERS):
        if 'Unit.Order.%s"' % order in ev:
            return i
    for i, name in enumerate(['Resting', 'Rescuing', 'Wandering']):
        if on_tick(t) and target(t) == name:
            return len(ORDERS) + i
    return len(ORDERS) + 3


wanted = [t.get_editor_property('id') for t in sorted(root.transitions, key=rank)]
for index, guid in enumerate(wanted):
    root.move_transition(guid, index)
for t in root.transitions:
    if event_of(t):
        root.set_transition_priority(t.get_editor_property('id'), HIGH)

# 4. Compile, check, save
SUB.mark_as_modified(st)
result = SUB.compile_with_result(st)
compiled = not SUB.needs_recompile(st)
dump('after')
log.append('compile result: ' + str(result)[:600])
log.append('events found: %d of %d' % (sum(1 for t in root.transitions if event_of(t)), len(ORDERS)))
if compiled:
    log.append('saved: %s' % unreal.EditorAssetLibrary.save_loaded_asset(st))
else:
    log.append('NOT SAVED: the tree did not compile')
RESULT = '\n'.join(log)
unreal.log(RESULT)
if '-unattended' in unreal.SystemLibrary.get_command_line():
    unreal.SystemLibrary.execute_console_command(None, 'QUIT_EDITOR')
