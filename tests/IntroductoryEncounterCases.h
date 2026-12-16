#pragma once

#include "TestSupport.h"
#include "../src/Tutorial/IntroductoryEncounterState.h"

#include <limits>

inline void TestIntroductoryEncounterState(TestContext &test)
{
    using State = IntroductoryEncounterState;
    using Commit = State::DamageCommit;
    constexpr auto safe = TutorialStep::SAFE_COMBAT;
    constexpr auto next = TutorialStep::LOOT_AND_BANK;
    constexpr int cap = State::MaximumHealth;
    for (int step = -1; step <= static_cast<int>(TutorialStep::COMPLETE) + 1; ++step)
    {
        for (int hp = -1; hp <= cap + 1; ++hp)
        {
            const auto stage = static_cast<TutorialStep>(step);
            const bool valid = step >= 0 && step <= static_cast<int>(TutorialStep::COMPLETE) &&
                hp >= 1 && hp <= cap && (stage == safe || hp == cap);
            auto state = State::FromSave(stage, hp);
            test.Expect(state.has_value() == valid, "Only canonical lesson health restores");
            if (state)
                test.Expect(state->SaveHealth(stage) == hp, "Canonical health round-trips");
        }
    }
    for (int hp = 1; hp <= cap; ++hp)
    {
        for (int after = -1; after <= cap + 1; ++after)
        {
            auto state = State::FromSave(safe, hp).value();
            test.Expect(!state.TryBind(next, 11, 22, hp, cap), "Later step cannot bind");
            test.Expect(!state.TryBind(safe, 0, 22, hp, cap), "Invalid owner cannot bind");
            test.Expect(!state.TryBind(safe, 11, -1, hp, cap), "Invalid target cannot bind");
            test.Expect(!state.TryBind(safe, 11, 11, hp, cap), "Self target cannot bind");
            test.Expect(!state.TryBind(safe, 11, 22, hp, 20), "Shared health cap cannot bind");
            test.Expect(!state.TryBind(safe, 11, 22, hp + 1, cap), "Refilled health cannot bind");
            test.Expect(state.TryBind(safe, 11, 22, hp, cap), "Exact owner and target can bind");
            test.Expect(!state.TryBind(safe, 11, 23, hp, cap), "Cannot replace a live binding");
            test.Expect(!state.CanAttack(safe, 12, 22, hp, cap), "Other player cannot attack");
            test.Expect(!state.CanAttack(safe, 11, 23, hp, cap), "Other target cannot receive policy");
            test.Expect(!state.CanAttack(next, 11, 22, hp, cap), "Stale checkpoint cannot attack");
            test.Expect(!state.CanAttack(safe, 11, 22, hp + 1, cap), "Stale target health rejects");
            test.Expect(!state.SaveHealth(next), "Live target must be retired before later-step save");
            test.Expect(state.RecordCommittedDamage(safe, 12, 22, hp, hp - 1, cap, 1) == Commit::REJECTED,
                "Foreign attacker cannot commit");
            test.Expect(state.RecordCommittedDamage(safe, 11, 23, hp, hp - 1, cap, 1) == Commit::REJECTED,
                "Foreign target cannot commit");
            test.Expect(state.RecordCommittedDamage(safe, 11, 22, hp, hp - 1, cap, 0) == Commit::REJECTED,
                "Inconsistent damage cannot commit");
            test.Expect(state.RecordCommittedDamage(safe, 11, 22, hp, std::numeric_limits<int>::min(), cap, 1) == Commit::REJECTED,
                "Invalid health cannot overflow");
            test.Expect(!state.TryUnbind(12, 22), "Foreign owner cannot unbind");
            test.Expect(state.GetRemainingHealth() == hp, "Rejected operations preserve health");
            const auto result = state.RecordCommittedDamage(safe, 11, 22, hp, after, cap, hp - after);
            const bool valid = after >= 0 && after <= hp;
            const auto expected = !valid ? Commit::REJECTED : after == hp ? Commit::NO_DAMAGE :
                after == 0 ? Commit::DEFEATED : Commit::DAMAGED;
            test.Expect(result == expected, "Committed damage has correct classification");
            const int remaining = valid ? after : hp;
            test.Expect(state.GetRemainingHealth() == remaining, "Health budget matches only committed damage");
            const bool defeated = valid && after == 0;
            test.Expect(state.HasCommittedDefeat(safe, 11, 22, 0, cap) == defeated,
                "Only the committed final hit authorizes private kill credit");
            test.Expect(!state.HasCommittedDefeat(safe, 12, 22, 0, cap), "Foreign killer cannot claim defeat");
            test.Expect(!state.HasCommittedDefeat(safe, 11, 23, 0, cap), "Foreign target cannot claim defeat");
            test.Expect(!state.HasCommittedDefeat(next, 11, 22, 0, cap), "Later checkpoint cannot claim defeat");
            test.Expect(!state.HasCommittedDefeat(safe, 11, 22, 1, cap), "Living target cannot claim defeat");
            test.Expect(!state.HasCommittedDefeat(safe, 11, 22, 0, cap + 1), "Wrong health cap cannot claim defeat");
            if (valid && after < hp)
                test.Expect(state.RecordCommittedDamage(safe, 11, 22, hp, after, cap, hp - after) == Commit::REJECTED,
                    "Positive commit cannot be replayed");
            test.Expect(state.TryUnbind(11, 22), "Matching target can be retired");
            test.Expect(!state.CanAttack(safe, 11, 22, remaining, cap), "Retired target rejects stale actions");
            test.Expect(!state.HasCommittedDefeat(safe, 11, 22, 0, cap), "Retired binding cannot claim defeat again");
            if (remaining == 0)
            {
                test.Expect(!state.SaveHealth(safe), "Cannot save half-completed defeat");
                test.Expect(!state.TryBind(safe, 11, 23, cap, cap), "Defeated encounter cannot refill");
                test.Expect(state.SaveHealth(next) == cap, "Advanced checkpoint has canonical inactive health");
            }
            else
            {
                const auto saved = state.SaveHealth(safe);
                test.Expect(saved == remaining, "Partial damage survives retirement");
                auto restored = State::FromSave(safe, saved.value()).value();
                test.Expect(restored.TryBind(safe, 31, 42, remaining, cap), "Reload binds new session identities");
                test.Expect(!restored.CanAttack(safe, 11, 22, remaining, cap), "Old session IDs are not restored");
                test.Expect(restored.CanAttack(safe, 31, 42, remaining, cap), "Restored owner can resume");
            }
        }
    }
    // Exhaust every partition of ten damage, retiring and restoring between hits.
    for (int cuts = 0; cuts < (1 << (cap - 1)); ++cuts)
    {
        auto state = State::FromSave(safe, cap).value();
        int awarded = 0;
        int before = cap;
        int target = 100;
        for (int point = 1; point <= cap; ++point)
        {
            if (point != cap && (cuts & (1 << (point - 1))) == 0) continue;
            const int after = cap - point;
            test.Expect(state.TryBind(safe, 11, target, before, cap), "Each resumed target binds at exact health");
            const auto result = state.RecordCommittedDamage(safe, 11, target, before, after, cap, before - after);
            test.Expect(result == (after == 0 ? Commit::DEFEATED : Commit::DAMAGED), "Partition damage commits");
            awarded += before - after;
            test.Expect(state.TryUnbind(11, target++), "Retire interrupted target");
            if (after > 0) state = State::FromSave(safe, state.SaveHealth(safe).value()).value();
            before = after;
        }
        test.Expect(awarded == cap, "All interrupted partitions have exactly ten awardable damage");
        test.Expect(!state.SaveHealth(safe), "Final hit must advance checkpoint before saving");
    }
}
