METRIC_KEYS = {
    'opening': ('claim_ticks', 'continue_ticks'),
    'fangs': ('combat_preparation_ticks', 'fangs_fight_phase_ticks',
              'fangs_damage_taken', 'fangs_minimum_health', 'fangs_food_used'),
    'heart': ('warden_supply_target', 'warden_preparation_ticks',
              'warden_tonics_purchased', 'warden_supply_coins',
              'warden_fight_phase_ticks', 'warden_damage_taken',
              'warden_damage_dealt', 'warden_minimum_health', 'warden_food_used'),
}


def collect_metrics(mode, output):
    """Parse the pinned probe's diagnostic fields without inventing missing values."""
    if mode not in METRIC_KEYS:
        return {}, ['unknown replay mode']
    keys = METRIC_KEYS['opening']
    if mode != 'opening':
        keys += METRIC_KEYS['fangs']
    if mode == 'heart':
        keys += METRIC_KEYS['heart']
    known = {'ready_ticks', *(key for group in METRIC_KEYS.values() for key in group)}
    metrics = {'routes': {'Torren': {}, 'Nessa': {}}}
    errors = []
    route = None
    for line in output.splitlines():
        key, sep, value = line.partition('=')
        if not sep:
            continue
        if key == 'reward_contact':
            route = value if value in metrics['routes'] else None
        elif key in known:
            scope = metrics if key == 'ready_ticks' and route is None else metrics['routes'].get(route)
            if (scope is None or (key == 'ready_ticks' and route is not None)
                    or (key != 'ready_ticks' and key not in keys)):
                errors.append(f'unexpected metric {key} in {route or "prelude"}')
            elif key in scope:
                errors.append(f'duplicate metric {key} in {route or "prelude"}')
            elif not value.isascii() or not value.isdecimal() or len(value) > 10 or int(value) > 2147483647:
                errors.append(f'invalid metric {key} in {route or "prelude"}')
            else:
                scope[key] = int(value)
    if 'ready_ticks' not in metrics:
        errors.append('missing ready_ticks')
    for contact, values in metrics['routes'].items():
        for key in keys:
            if key not in values:
                errors.append(f'missing {key} in {contact}')
        if mode == 'heart' and all(key in values for key in (
                'warden_supply_target', 'warden_tonics_purchased', 'warden_supply_coins')):
            if (values['warden_supply_target'] != 32 or values['warden_tonics_purchased'] > 32
                    or values['warden_supply_coins'] != values['warden_tonics_purchased'] * 20):
                errors.append(f'inconsistent Warden supply budget in {contact}')
    return metrics, errors


def prefix_errors(steps):
    """Compare shared deterministic metrics, never turn a partial run into a pass."""
    modes = {step['name']: step for step in steps if step['name'] in METRIC_KEYS}
    errors = []
    for earlier, later in (('opening', 'fangs'), ('fangs', 'heart')):
        if earlier not in modes or later not in modes:
            continue
        a, b = modes[earlier], modes[later]
        if any(step.get('exit_code') != 0 or step.get('marker_errors') != []
               or step.get('metric_errors') != [] for step in (a, b)):
            continue
        left, right = a['metrics'], b['metrics']
        if left['ready_ticks'] != right['ready_ticks']:
            errors.append(f'{earlier}/{later}: ready_ticks differs ({left["ready_ticks"]} != {right["ready_ticks"]})')
        keys = METRIC_KEYS['opening']
        if earlier == 'fangs':
            keys += METRIC_KEYS['fangs']
        for contact in ('Torren', 'Nessa'):
            for key in keys:
                x, y = left['routes'][contact][key], right['routes'][contact][key]
                if x != y:
                    errors.append(f'{earlier}/{later}: {contact} {key} differs ({x} != {y})')
    return errors
