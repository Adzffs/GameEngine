"""Compare two successful, matched Warden funding arms without running the game."""
import argparse
import json
from pathlib import Path
import re
import sys

from check_warden_receipt import STAGES, check_directory


def read_integer_json(path):
    """Read the integer-only evidence format without ambiguous JSON members."""
    def unique_members(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f'{path.name}: duplicate JSON member {key!r}')
            result[key] = value
        return result

    def reject_number(value):
        raise ValueError(f'{path.name}: non-integer JSON number {value}')

    return json.loads(path.read_text(encoding='utf-8'),
                      object_pairs_hook=unique_members,
                      parse_float=reject_number, parse_constant=reject_number)


def load_arm(root, funding):
    manifest = read_integer_json(root / 'inputs.json')
    if not isinstance(manifest, dict) or manifest.get('funding') != funding:
        raise ValueError(f'{funding}: invalid manifest funding')
    target = manifest.get('target_tonics')
    timeout = manifest.get('timeout_seconds')
    if type(target) is not int or not 0 <= target <= 32 or type(timeout) is not int or not 1 <= timeout <= 600:
        raise ValueError(f'{funding}: invalid manifest target or timeout')
    command = manifest.get('command')
    if (not isinstance(command, list) or len(command) != 4 or
            not all(isinstance(arg, str) and arg for arg in command) or
            command[1:3] != ['--replay-starter-short-journey', '--world'] or
            command[0] == command[3]):
        raise ValueError(f'{funding}: invalid manifest command')
    hashes = manifest.get('sha256')
    if (not isinstance(hashes, dict) or set(hashes) != {command[0], command[3]} or
            not all(isinstance(h, str) and re.fullmatch(r'[0-9a-f]{64}', h) for h in hashes.values())):
        raise ValueError(f'{funding}: invalid manifest hashes')
    checked = check_directory(root, target, funding)
    saved = read_integer_json(root / 'warden-receipt.json')
    # Python equality treats True as 1 and False as 0; JSON does not.
    if json.dumps(checked, sort_keys=True) != json.dumps(saved, sort_keys=True):
        raise ValueError(f'{funding}: saved receipt differs from rechecked logs')
    if any(not r['tonic_target_explicit'] or r['supplies'] is None for r in checked['routes'].values()):
        raise ValueError(f'{funding}: explicit target and healing evidence required')
    return checked, hashes[command[0]], hashes[command[3]], timeout


def funding_budget(record, funding, target):
    """Reconcile the pinned wrapper's minimal purchase and sale policy."""
    purchased = record['metrics']['continuous_warden_tonics_purchased']
    initial_tonics = record['supplies']['tonics_before'] - purchased
    if initial_tonics < 0 or purchased != max(0, target - initial_tonics):
        raise ValueError('inconsistent tonic purchase budget')
    starting_coins = record['stages']['heart_accepted']['coins']
    prepared_coins = record['stages']['warden_prepared']['coins']
    cost = 20 * purchased
    shortfall = max(0, cost - starting_coins)
    unit_price, batch_cap = (2, 10) if funding == 'copper' else (24, 4)
    units = (shortfall + unit_price - 1) // unit_price
    sales = record['metrics']['continuous_warden_sales']
    if (prepared_coins != starting_coins + unit_price * units - cost or
            not (units + batch_cap - 1) // batch_cap <= sales <= units):
        raise ValueError(f'{funding}: inconsistent sale budget or visit count')
    if funding == 'shields' and record['shield_batches']['pairs'] != units:
        raise ValueError('shields: inconsistent required pair count')
    return dict(initial_tonics_inferred=initial_tonics, starting_coins=starting_coins,
                tonic_cost=cost, coins_earned=unit_price * units,
                copper_ore_sold_inferred=units if funding == 'copper' else None,
                shield_pairs=units if funding == 'shields' else None)


def journey_detail_metrics(record):
    """Expose phase timing and resource pressure from existing checked stages."""
    stages = record['stages']
    supplies = record['supplies']
    accepted = stages['heart_accepted']
    prepared = stages['warden_prepared']
    defeated = stages['warden_defeated']
    claimed = stages['heart_claimed']
    return dict(pre_funding_ticks=accepted['ticks'],
                heart_claim_ticks=claimed['ticks'] - defeated['ticks'],
                heart_accepted_free_slots=accepted['free'],
                prepared_free_slots=prepared['free'],
                defeated_free_slots=defeated['free'],
                claimed_free_slots=claimed['free'],
                defeated_health=defeated['hp'], claimed_health=claimed['hp'],
                tonics_used=supplies['tonics_before'] - supplies['tonics_after'],
                meat_used=supplies['meat_before'] - supplies['meat_after'])


def compare(copper_root, shield_root):
    copper, copper_binary, world, timeout = load_arm(copper_root, 'copper')
    shield, shield_binary, shield_world, shield_timeout = load_arm(shield_root, 'shields')
    if world != shield_world or timeout != shield_timeout or copper['tonic_target'] != shield['tonic_target']:
        raise ValueError('arms differ in world hash, timeout or tonic target')
    if copper_binary == shield_binary:
        raise ValueError('arms must use distinct instrumented binaries')
    has_steel = {('steel_reward' in record)
                 for arm in (copper, shield) for record in arm['routes'].values()}
    if len(has_steel) != 1:
        raise ValueError('mixed steel reward inventory evidence across arms')
    routes = {}
    for route in ('Torren', 'Nessa'):
        c, s = copper['routes'][route], shield['routes'][route]
        if any(c['stages'][stage] != s['stages'][stage] for stage in STAGES[:8]):
            raise ValueError(f'{route}: pre-funding checkpoints differ')
        if any(c['supplies'][key] != s['supplies'][key] for key in ('tonics_before', 'meat_before')):
            raise ValueError(f'{route}: actual starting healing supplies differ')
        try:
            cb = funding_budget(c, 'copper', copper['tonic_target'])
            sb = funding_budget(s, 'shields', shield['tonic_target'])
        except ValueError as exc:
            raise ValueError(f'{route}: {exc}') from exc
        if cb['initial_tonics_inferred'] != sb['initial_tonics_inferred']:
            raise ValueError(f'{route}: inferred pre-funding tonics differ')
        # Both funding policies only gather/craft/sell timber or copper and buy tonics.
        # A different steel starting inventory is not a matched experiment.
        if True in has_steel and c['steel_reward']['before_fight'] != s['steel_reward']['before_fight']:
            raise ValueError(f'{route}: pre-fight steel inventories differ')
        # The pinned probe checks Mara's 75 coins or Brann's two steel bars.
        # Historical stages contain coins only. New steel inventories are checked separately.
        expected_reward = 75 if route == 'Torren' else 0
        for policy, record in (('copper', c), ('shields', s)):
            stages = record['stages']
            if stages['heart_claimed']['coins'] - stages['warden_defeated']['coins'] != expected_reward:
                raise ValueError(f'{route}: {policy} Heart coin reward mismatch')
        def metrics(r):
            return dict(preparation_ticks=r['metrics']['continuous_warden_prep_ticks'],
                        sale_visits=r['metrics']['continuous_warden_sales'],
                        tonics_purchased=r['metrics']['continuous_warden_tonics_purchased'],
                        fight_ticks=r['metrics']['warden_fight_phase_ticks'],
                        total_ticks=r['stages']['heart_claimed']['ticks'],
                        minimum_health=r['metrics']['warden_minimum_health'],
                        damage_taken=r['metrics']['warden_damage_taken'],
                        damage_dealt=r['metrics']['warden_damage_dealt'],
                        food_used=r['metrics']['warden_food_used'],
                        prepared_health=r['stages']['warden_prepared']['hp'],
                        prepared_coins=r['stages']['warden_prepared']['coins'],
                        final_coins=r['stages']['heart_claimed']['coins'],
                        fight_coin_delta=r['stages']['warden_defeated']['coins'] - r['stages']['warden_prepared']['coins'],
                        heart_reward_coins=r['stages']['heart_claimed']['coins'] - r['stages']['warden_defeated']['coins'],
                        tonics_left=r['supplies']['tonics_after'], meat_left=r['supplies']['meat_after'],
                        **journey_detail_metrics(r))
        cm, sm = metrics(c), metrics(s)
        routes[route] = dict(copper=cm, shields=sm,
                             shields_minus_copper={key: sm[key] - cm[key] for key in cm},
                             funding_budget=dict(copper=cb, shields=sb),
                             shield_batch_evidence=s['shield_batches'])
        if True in has_steel:
            routes[route]['steel_reward_evidence'] = dict(copper=c['steel_reward'],
                                                          shields=s['steel_reward'])
    return dict(log_comparison_passed=True, tonic_target=copper['tonic_target'],
                world_sha256=world, copper_binary_sha256=copper_binary,
                shield_binary_sha256=shield_binary, timeout_seconds=timeout, routes=routes,
                steel_inventory_evidence_present=True in has_steel,
                build_provenance_verified=False, native_execution_performed_by_comparator=False,
                human_pacing_measured=False, balance_approved=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('copper', type=Path)
    parser.add_argument('shields', type=Path)
    args = parser.parse_args()
    try:
        result = compare(args.copper, args.shields)
    except (OSError, ValueError) as exc:
        print(f'Warden funding comparison rejected: {exc}', file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main())
