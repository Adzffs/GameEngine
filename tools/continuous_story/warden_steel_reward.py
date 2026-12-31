import re

STEEL = 'continuous_heart_steel'


def check_steel_reward(line, route):
    match = re.fullmatch(STEEL + r'=before_fight:([0-9]+) before_claim:([0-9]+) after_claim:([0-9]+) after_duplicate:([0-9]+)', line)
    if not match:
        raise ValueError(f'{route}: malformed steel reward inventory')
    before_fight, before_claim, after_claim, after_duplicate = map(int, match.groups())
    expected = 0 if route == 'Torren' else 2
    if (before_claim < before_fight or after_claim - before_claim != expected or
            after_duplicate != after_claim):
        raise ValueError(f'{route}: inconsistent steel reward inventory')
    return dict(before_fight=before_fight, before_claim=before_claim,
                after_claim=after_claim, after_duplicate=after_duplicate,
                fight_steel_delta=before_claim - before_fight,
                heart_reward_steel=after_claim - before_claim)
