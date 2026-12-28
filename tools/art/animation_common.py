"""Shared authored timing; GIF metadata changes never alter image pixels."""
import json
from pathlib import Path
import struct

REPO = Path(__file__).resolve().parents[2]


# GIF delays are unsigned 16-bit centiseconds; keep generated C++ integers
# and preview metadata within the same representable range.
MAX_DELAY_MS = 65535 * 10


def validate_delay(ms):
    if type(ms) is not int or not 10 <= ms <= MAX_DELAY_MS or ms % 10:
        raise ValueError('Animation delay must be an integer multiple of 10ms in [10, 655350]')


def validate_delays(durations, count):
    if not isinstance(durations, list) or len(durations) != count:
        raise ValueError(f'Animation timing requires {count} durations')
    for ms in durations:
        validate_delay(ms)


def load_timing():
    timing = json.loads((REPO / 'assets/embervale/player-animation.json').read_text(encoding='utf-8'))
    for key, count in [('walk_poses', 8), ('melee_poses', 8), ('chopping_poses', 8), ('mining_poses', 6)]:
        if type(timing[key]) is not int or timing[key] != count:
            raise ValueError(f'Current authored atlases require {count} poses for {key}')
    for key, count in [('walk_preview_ms', 8), ('chopping_ms', 8), ('mining_ms', 6)]:
        validate_delays(timing[key], count)
    if sum(timing['chopping_ms']) != 1200 or sum(timing['mining_ms']) != 1200:
        raise ValueError('Chopping and mining must retain their 1200ms cosmetic rhythm')
    if [profile['name'] for profile in timing['profiles']] != ['unarmed', 'sword', 'heavy', 'tool']:
        raise ValueError('Unknown melee timing profile order')
    for profile in timing['profiles']:
        validate_delay(profile['windup_ms'])
        validate_delays(profile['recovery_ms'], 5)
    return timing


def write_timing_header():
    timing = load_timing()
    rows = ',\n'.join('        {{' + ', '.join(str(ms) for ms in profile['recovery_ms']) + '}}'
                      for profile in timing['profiles'])
    header = '''// Generated from assets/embervale/player-animation.json by tools/art/animation_common.py.
#pragma once
#include <array>

namespace PlayerAnimationTiming
{
    inline constexpr int WalkPoses = 8, MeleePoses = 8, ChoppingPoses = 8, MiningPoses = 6;
    inline constexpr std::array<int, 8> WalkMilliseconds{{%s}};
    inline constexpr int WalkCycleMilliseconds = %s;
    inline constexpr std::array<int, 8> ChoppingMilliseconds{{%s}};
    inline constexpr std::array<int, 6> MiningMilliseconds{{%s}};
    inline constexpr std::array<int, 4> WindupMilliseconds{{%s}};
    inline constexpr std::array<std::array<int, 5>, 4> RecoveryMilliseconds{{
%s
    }};
}
''' % (', '.join(map(str, timing['walk_preview_ms'])), sum(timing['walk_preview_ms']),
       ', '.join(map(str, timing['chopping_ms'])), ', '.join(map(str, timing['mining_ms'])),
       ', '.join(str(profile['windup_ms']) for profile in timing['profiles']), rows)
    target = REPO / 'src/Animation/PlayerAnimationTiming.h'
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or target.read_text(encoding='utf-8') != header:
        target.write_bytes(header.encode('utf-8'))


def retime_gif(path, durations):
    """Edit only GIF Graphic Control Extension delays, in centiseconds."""
    for ms in durations:
        validate_delay(ms)
    data = bytearray(path.read_bytes())
    if data[:6] not in (b'GIF89a', b'GIF87a'):
        raise ValueError('Not a GIF')
    cursor = 13 + (3 * (2 ** ((data[10] & 7) + 1)) if data[10] & 128 else 0)
    controls = []
    images = 0

    def skip_blocks(position):
        while data[position]:
            position += data[position] + 1
        return position + 1

    while cursor < len(data):
        marker = data[cursor]
        if marker == 0x3B:
            break
        if marker == 0x21:
            label = data[cursor + 1]
            if label == 0xF9:
                if data[cursor + 2] != 4:
                    raise ValueError('Invalid GIF control extension')
                controls.append(cursor + 4)
            cursor = skip_blocks(cursor + 2)
        elif marker == 0x2C:
            flags = data[cursor + 9]
            cursor += 10
            if flags & 128:
                cursor += 3 * (2 ** ((flags & 7) + 1))
            cursor = skip_blocks(cursor + 1)  # Skip LZW code size and data blocks.
            images += 1
        else:
            raise ValueError('Unknown GIF block')
    if images != len(durations) or len(controls) != images:
        raise ValueError('GIF timing does not match its frame count')
    for position, milliseconds in zip(controls, durations):
        struct.pack_into('<H', data, position, milliseconds // 10)
    path.write_bytes(data)


if __name__ == '__main__':
    write_timing_header()
