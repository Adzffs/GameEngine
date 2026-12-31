"""Validate the pinned Warden shield-funding phase evidence, not game execution."""
import re

BATCH = 'shield_funding_batch'
TAG = 'continuous_warden_funding=shields'


def check_shield_batches(log, funding, sales, prep_ticks, coins_before,
                         coins_after, tonics_purchased):
    lines = log.splitlines()
    records = [(i, line) for i, line in enumerate(lines)
               if line.lstrip().startswith(BATCH)]
    if funding == 'copper':
        if records:
            raise ValueError('shield batch evidence in copper control')
        return None
    start = next((i for i, line in enumerate(lines)
                  if line.startswith('heart_accepted_ticks=')), -1)
    end = next((i for i, line in enumerate(lines) if line == TAG), -1)
    target = next((i for i, line in enumerate(lines)
                   if line.startswith('continuous_warden_target_tonics=')), -1)
    if not 0 <= start < end < target:
        raise ValueError('shield funding markers out of order or missing target')
    if len(records) != sales or not 0 <= sales <= 64:
        raise ValueError('shield batch count differs from sales')
    batches = []
    for expected, (index, line) in enumerate(records, 1):
        match = re.fullmatch(BATCH + r'=([0-9]+) pairs=([0-9]+) gather_ticks=([0-9]+) '
                             r'craft_ticks=([0-9]+) sale_ticks=([0-9]+)', line)
        if not match or not start < index < end:
            raise ValueError('malformed or misplaced shield batch')
        number, pairs, gather, craft, sale = map(int, match.groups())
        if number != expected or not 1 <= pairs <= 4:
            raise ValueError('invalid shield batch sequence or pair count')
        # A nonempty batch executes gathering, crafting and shop commands.
        # Zero ticks in any phase cannot describe the pinned wrapper's work.
        if min(gather, craft, sale) <= 0:
            raise ValueError('shield batch requires positive phase duration')
        batches.append(dict(batch=number, pairs=pairs, gather_ticks=gather,
                            craft_ticks=craft, sale_ticks=sale))
    totals = {key: sum(batch[key] for batch in batches)
              for key in ('pairs', 'gather_ticks', 'craft_ticks', 'sale_ticks')}
    phase_ticks = sum(totals[key] for key in ('gather_ticks', 'craft_ticks', 'sale_ticks'))
    if phase_ticks > prep_ticks:
        raise ValueError('shield batch ticks exceed preparation interval')
    earned = totals['pairs'] * 24
    if coins_before + earned - 20 * tonics_purchased != coins_after:
        raise ValueError('shield funding coin conservation mismatch')
    return dict(batches=batches, **totals, logs_gathered=3 * totals['pairs'],
                shields_sold=2 * totals['pairs'], coins_earned=earned,
                other_prep_ticks=prep_ticks - phase_ticks)
