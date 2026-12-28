"""Validate repeat logs from the opt-in continuous Warden diagnostic only."""
import argparse
import json
from pathlib import Path
import re
import sys

from warden_shield_batches import check_shield_batches
from warden_steel_reward import STEEL, check_steel_reward

STAGES = ('tutorial_completed', 'tracks_claimed', 'shield_claimed',
          'fangs_accepted', 'fangs_prepared', 'fangs_killed', 'heart_unlocked',
          'heart_accepted', 'warden_prepared', 'warden_defeated', 'heart_claimed')
PREP = ('continuous_warden_sales', 'continuous_warden_prep_ticks',
        'continuous_warden_tonics_purchased')
FIGHT = ('warden_fight_phase_ticks', 'warden_damage_taken', 'warden_damage_dealt',
         'warden_minimum_health', 'warden_food_used', 'warden_kills')
CONTACT = 'continuous_heart_reward_contact'
RELOAD = 'post_clock_warden_reload_pass'
TARGET = 'continuous_warden_target_tonics'
SUPPLY = 'continuous_warden_supplies'
ORDER = ('continuous_route', *(s + '_ticks' for s in STAGES[:8]), PREP[0],
         'warden_prepared_ticks', *FIGHT, 'warden_defeated_ticks', CONTACT,
         'heart_claimed_ticks', RELOAD)
FORBIDDEN = ('warden_attempt_failed', 'post_clock_reload_pass')


def check_log(log, status, route, target_tonics=32, funding='copper'):
    if funding not in ('copper', 'shields'):
        raise ValueError('invalid funding policy')
    funding_tags = [line for line in log.splitlines()
                    if line.lstrip().startswith('continuous_warden_funding')]
    expected_tags = ['continuous_warden_funding=shields'] if funding == 'shields' else []
    if funding_tags != expected_tags:
        raise ValueError(f'{route}: funding policy mismatch')
    if not 0 <= target_tonics <= 32:
        raise ValueError('target tonics must be between 0 and 32')
    if route not in ('Torren', 'Nessa') or status.strip() != '0':
        raise ValueError(f'{route}: invalid route or nonzero process exit')
    lines = []
    for line in log.splitlines():
        if line.lstrip().startswith(FORBIDDEN):
            raise ValueError(f'{route}: failure or obsolete reload marker')
        if line.lstrip().startswith((*ORDER, *PREP, TARGET, SUPPLY, STEEL)):
            lines.append(line)
    tagged = any(line.lstrip().startswith(TARGET) for line in lines)
    order = ORDER[:9] + (TARGET,) + ORDER[9:] if tagged else ORDER
    has_supply = any(line.lstrip().startswith(SUPPLY) for line in lines)
    if has_supply:
        i = order.index('warden_defeated_ticks')
        order = order[:i] + (SUPPLY,) + order[i:]
    has_steel = any(line.lstrip().startswith(STEEL) for line in lines)
    if has_steel:
        i = order.index(CONTACT)
        order = order[:i] + (STEEL,) + order[i:]
    if len(lines) != len(order) or any(not line.startswith(key + '=')
                                      for key, line in zip(order, lines)):
        raise ValueError(f'{route}: missing, repeated or out-of-order markers')
    values = dict(zip(order, lines))
    if (tagged and values[TARGET] != f'{TARGET}={target_tonics}') or (not tagged and target_tonics != 32):
        raise ValueError(f'{route}: tonic target mismatch or missing experiment marker')
    contact = 'Mara' if route == 'Torren' else 'Brann'
    if (lines[0] != f'continuous_route={route}' or values[CONTACT] != f'{CONTACT}={contact}'
            or lines[-1] != f'{RELOAD}=1'):
        raise ValueError(f'{route}: route, reward contact or reload mismatch')
    stages = {}
    for stage in STAGES:
        key = stage + '_ticks'
        match = re.fullmatch(key + r'=(\d+) world=(\d+) hp=(\d+) coins=(\d+) free=(\d+)', values[key])
        if not match:
            raise ValueError(f'{route}: malformed {key}')
        ticks, world, hp, coins, free = map(int, match.groups())
        if ticks <= 0 or hp <= 0 or free > 28:
            raise ValueError(f'{route}: invalid stage values')
        if stages and (ticks <= previous or world - ticks != offset):
            raise ValueError(f'{route}: invalid stage clock')
        previous, offset = ticks, world - ticks
        stages[stage] = dict(ticks=ticks, world=world, hp=hp, coins=coins, free=free)
    prep = re.fullmatch(' '.join(key + r'=(\d+)' for key in PREP), values[PREP[0]])
    if not prep:
        raise ValueError(f'{route}: malformed preparation metrics')
    metrics = dict(zip(PREP, map(int, prep.groups())))
    for key in FIGHT:
        match = re.fullmatch(key + r'=(\d+)', values[key])
        if not match:
            raise ValueError(f'{route}: malformed {key}')
        metrics[key] = int(match[1])
    if (metrics[PREP[0]] > 64 or metrics[PREP[2]] > target_tonics or
            metrics[PREP[1]] != stages['warden_prepared']['ticks'] - stages['heart_accepted']['ticks'] or
            metrics[FIGHT[0]] != stages['warden_defeated']['ticks'] - stages['warden_prepared']['ticks'] or
            metrics['warden_damage_dealt'] <= 0 or metrics['warden_kills'] != 1 or
            not 0 < metrics['warden_minimum_health'] <= min(stages[s]['hp'] for s in ('warden_prepared', 'warden_defeated'))):
        raise ValueError(f'{route}: inconsistent Warden metrics')
    shield_batches = check_shield_batches(
        log, funding, metrics[PREP[0]], metrics[PREP[1]],
        stages['heart_accepted']['coins'], stages['warden_prepared']['coins'], metrics[PREP[2]])
    supplies = None
    if has_supply:
        match = re.fullmatch(SUPPLY + r'=tonics_before:(\d+) meat_before:(\d+) tonics_after:(\d+) meat_after:(\d+)', values[SUPPLY])
        if not match:
            raise ValueError(f'{route}: malformed supply inventory')
        before, meat, after, meat_after = map(int, match.groups())
        if before < target_tonics or before < metrics[PREP[2]]:
            raise ValueError(f'{route}: inconsistent starting supplies')
        # The pinned Warden fight grants no healing items; each food action consumes one.
        if (after > before or meat_after > meat or
                (before - after) + (meat - meat_after) != metrics['warden_food_used']):
            raise ValueError(f'{route}: inconsistent healing consumption')
        supplies = dict(tonics_before=before, meat_before=meat,
                        tonics_after=after, meat_after=meat_after)
    record = dict(stages=stages, metrics=metrics, reward_contact=contact, supplies=supplies,
                  tonic_target=target_tonics, tonic_target_explicit=tagged,
                  shield_batches=shield_batches)
    # Preserve the exact historical receipt shape when the marker is absent.
    if has_steel:
        record['steel_reward'] = check_steel_reward(values[STEEL], route)
    return record


def check_directory(root, target_tonics=32, funding='copper'):
    routes = {}
    for route in ('Torren', 'Nessa'):
        attempts = []
        for attempt in (1, 2):
            stem = root / f'{route}-{attempt}'
            attempts.append(check_log(stem.with_suffix('.log').read_text(encoding='utf-8'),
                                      stem.with_suffix('.exit').read_text(encoding='utf-8'), route, target_tonics, funding))
        if attempts[0] != attempts[1]:
            raise ValueError(f'{route}: repeated records differ')
        routes[route] = attempts[0]
    if len({record['tonic_target_explicit'] for record in routes.values()}) != 1:
        raise ValueError('mixed historical and explicit tonic target records')
    if len({record['supplies'] is None for record in routes.values()}) != 1:
        raise ValueError('mixed supply inventory evidence')
    if len({'steel_reward' in record for record in routes.values()}) != 1:
        raise ValueError('mixed steel reward inventory evidence')
    return dict(log_checks_passed=True, routes=routes, tonic_target=target_tonics, funding=funding,
                native_execution_performed_by_checker=False, human_pacing_measured=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--target-tonics', type=int, choices=range(33), default=32)
    parser.add_argument('--funding', choices=('copper', 'shields'), default='copper')
    args = parser.parse_args()
    try:
        receipt = check_directory(args.directory, args.target_tonics, args.funding)
    except (OSError, ValueError) as exc:
        print(f'Warden receipt rejected: {exc}', file=sys.stderr)
        return 1
    print(json.dumps(receipt, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main())
