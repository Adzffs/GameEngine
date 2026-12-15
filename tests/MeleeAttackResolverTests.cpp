#include "TestSupport.h"
#include "IntroductoryEncounterCases.h"

#include "../src/Combat/CombatFormulas.h"
#include "../src/Combat/MeleeAttackResolver.h"
#include "../src/Core/RandomSource.h"
#include "../src/Core/SeededRandom.h"
#include "../src/Equipment/EquipmentSlotType.h"
#include "../src/Inventory/ItemType.h"
#include "../src/Player/Player.h"
#include "../src/Skills/SkillType.h"
#include "../src/Stats/CombatRatings.h"
#include "../src/Stats/HealthPool.h"
#include "../src/Stats/StatType.h"

#include <utility>
#include <vector>

namespace
{
    class HealthPoolCombatant : public Combatant
    {
    public:
        explicit HealthPoolCombatant(int maximumHealth)
            : healthPool(maximumHealth)
        {
        }

        CombatRatings GetCombatRatings() const override
        {
            return CombatRatings{};
        }

        int GetCurrentHealth() const override
        {
            return healthPool.GetCurrentHealth();
        }

        int GetMaximumHealth() const override
        {
            return healthPool.GetMaximumHealth();
        }

        bool IsAlive() const override
        {
            return healthPool.IsAlive();
        }

        int ApplyDamage(int amount) override
        {
            return healthPool.ApplyDamage(amount);
        }

    private:
        HealthPool healthPool;
    };

    class SequenceRandomSource : public RandomSource
    {
    public:
        explicit SequenceRandomSource(std::vector<int> values)
            : values(std::move(values))
        {
        }

        int NextIntInclusive(
            int minimum,
            int maximum) override
        {
            callCount++;

            if (minimum > maximum)
            {
                int temp = minimum;
                minimum = maximum;
                maximum = temp;
            }

            if (minimum == maximum)
            {
                return minimum;
            }

            if (nextIndex >= static_cast<int>(values.size()))
            {
                return minimum;
            }

            int result = values[nextIndex];
            nextIndex++;
            return result;
        }

        int GetCallCount() const
        {
            return callCount;
        }

    private:
        std::vector<int> values;
        int nextIndex = 0;
        int callCount = 0;
    };

    CombatRatings MakeRatings(
        int attackAccuracy,
        int meleeStrength,
        int defence,
        int maximumHealth)
    {
        CombatRatings ratings;
        ratings.attackAccuracy = attackAccuracy;
        ratings.meleeStrength = meleeStrength;
        ratings.defence = defence;
        ratings.maximumHealth = maximumHealth;
        return ratings;
    }

    void AdvanceSkillToLevel(
        Player &player,
        SkillType skillType,
        int targetLevel)
    {
        while (player.GetSkills().GetSkill(skillType).GetLevel() < targetLevel)
        {
            const Skill &skill = player.GetSkills().GetSkill(skillType);
            int xpNeeded = skill.GetXPForNextLevel() - skill.GetXP();
            player.GetSkills().AddXP(
                skillType,
                xpNeeded);
        }
    }
}

int main()
{
    TestContext test;

    {
        SeededRandom left(12345);
        SeededRandom right(12345);

        for (int index = 0; index < 32; ++index)
        {
            test.ExpectEqual(
                left.NextIntInclusive(-5, 11),
                right.NextIntInclusive(-5, 11),
                "Same seed and same calls produce the same integer sequence");
        }
    }

    {
        SeededRandom left(12345);
        SeededRandom right(54321);
        bool foundDifference = false;

        for (int index = 0; index < 32; ++index)
        {
            if (left.NextIntInclusive(0, 1000) != right.NextIntInclusive(0, 1000))
            {
                foundDifference = true;
                break;
            }
        }

        test.Expect(
            foundDifference,
            "Different seeds normally produce different sequences");
    }

    {
        SequenceRandomSource sequence({0, 5});

        test.ExpectEqual(
            sequence.NextIntInclusive(0, 5),
            0,
            "Controllable test RNG can produce the lower inclusive bound");
        test.ExpectEqual(
            sequence.NextIntInclusive(0, 5),
            5,
            "Controllable test RNG can produce the upper inclusive bound");
    }

    {
        SeededRandom random(99);

        test.ExpectEqual(
            random.NextIntInclusive(7, 7),
            7,
            "Equal bounds always return that bound");
    }

    {
        SeededRandom random(77);

        for (int index = 0; index < 64; ++index)
        {
            int rolled = random.NextIntInclusive(9, 2);

            test.Expect(
                rolled >= 2 && rolled <= 9,
                "Reversed bounds are handled by swapping into an inclusive range");
        }
    }

    {
        MeleeAttackResolver resolver;
        CombatRatings attacker = MakeRatings(10, 10, 5, 100);
        CombatRatings defender = MakeRatings(5, 5, 10, 100);
        HealthPoolCombatant defenderHealth(20);
        SequenceRandomSource sequence({3, 4, 7});

        MeleeAttackResult result = resolver.Evaluate(
            attacker,
            defender,
            sequence);

        test.Expect(
            !result.didHit,
            "Lower attacker roll result than defender roll result misses");
        test.ExpectEqual(
            result.rolledDamage,
            0,
            "Miss sets rolled damage to zero");
        test.ExpectEqual(
            result.actualDamageApplied,
            0,
            "Miss applies zero damage");
        test.ExpectEqual(
            defenderHealth.GetCurrentHealth(),
            20,
            "Miss does not reduce health");
        test.ExpectEqual(
            sequence.GetCallCount(),
            2,
            "Miss consumes only attack and defence rolls");
    }

    {
        MeleeAttackResolver resolver;
        CombatRatings attacker = MakeRatings(8, 10, 5, 100);
        CombatRatings defender = MakeRatings(5, 5, 8, 100);
        SequenceRandomSource sequence({5, 5, 9});

        MeleeAttackResult result = resolver.Evaluate(
            attacker,
            defender,
            sequence);

        test.Expect(
            !result.didHit,
            "Equal attacker and defender rolls miss");
        test.ExpectEqual(
            sequence.GetCallCount(),
            2,
            "Equal-roll miss does not consume a damage roll");
    }

    {
        MeleeAttackResolver resolver;
        CombatRatings attacker = MakeRatings(12, 20, 5, 100);
        CombatRatings defender = MakeRatings(5, 5, 6, 100);
        HealthPoolCombatant defenderHealth(20);
        SequenceRandomSource sequence({6, 2, 2});

        MeleeAttackResult result = resolver.Evaluate(
            attacker,
            defender,
            sequence);

        result.actualDamageApplied =
            resolver.ApplyRolledDamage(
                result.rolledDamage,
                defenderHealth);

        test.Expect(
            result.didHit,
            "Higher attacker roll result than defender roll result hits");
        test.ExpectEqual(
            sequence.GetCallCount(),
            3,
            "Hit consumes attack roll, defence roll, and damage roll");
        test.ExpectEqual(
            result.actualDamageApplied,
            2,
            "Actual damage reflects health removed when enough health is available");
        test.ExpectEqual(
            defenderHealth.GetCurrentHealth(),
            18,
            "Hit reduces health by actual applied damage");
    }

    {
        MeleeAttackResolver resolver;
        CombatRatings attacker = MakeRatings(12, 20, 5, 100);
        CombatRatings defender = MakeRatings(5, 5, 6, 100);
        HealthPoolCombatant defenderHealth(20);
        SequenceRandomSource sequence({6, 1, 0});

        MeleeAttackResult result = resolver.Evaluate(
            attacker,
            defender,
            sequence);

        result.actualDamageApplied =
            resolver.ApplyRolledDamage(
                result.rolledDamage,
                defenderHealth);

        test.Expect(
            result.didHit,
            "A successful hit can still roll zero damage");
        test.ExpectEqual(
            result.rolledDamage,
            0,
            "Zero damage roll is preserved");
        test.ExpectEqual(
            result.actualDamageApplied,
            0,
            "Zero rolled damage applies zero actual damage");
    }

    {
        MeleeAttackResolver resolver;
        CombatRatings attacker = MakeRatings(12, 20, 5, 100);
        CombatRatings defender = MakeRatings(5, 5, 6, 100);
        int maximumHit = CombatFormulas::CalculateMaximumHit(attacker);
        HealthPoolCombatant defenderHealth(20);
        SequenceRandomSource sequence({6, 1, maximumHit});

        MeleeAttackResult result = resolver.Evaluate(
            attacker,
            defender,
            sequence);

        test.ExpectEqual(
            result.rolledDamage,
            maximumHit,
            "Maximum possible damage can be rolled");
        test.Expect(
            result.rolledDamage <= result.maximumHit,
            "Resolved rolled damage never exceeds maximum hit");
    }

    {
        MeleeAttackResolver resolver;
        CombatRatings attacker = MakeRatings(12, 20, 5, 100);
        CombatRatings defender = MakeRatings(5, 5, 6, 100);
        HealthPoolCombatant defenderHealth(2);
        SequenceRandomSource sequence({6, 1, 5});

        MeleeAttackResult result = resolver.Evaluate(
            attacker,
            defender,
            sequence);

        result.actualDamageApplied =
            resolver.ApplyRolledDamage(
                result.rolledDamage,
                defenderHealth);

        test.ExpectEqual(
            result.actualDamageApplied,
            2,
            "Overkill reports only remaining defender health as actual damage");
        test.ExpectEqual(
            defenderHealth.GetCurrentHealth(),
            0,
            "Overkill still clamps defender health at zero");
    }

    {
        MeleeAttackResolver resolver;
        CombatRatings attacker = MakeRatings(12, 20, 5, 100);
        CombatRatings defender = MakeRatings(5, 5, 6, 100);
        HealthPoolCombatant defenderHealth(1);
        defenderHealth.ApplyDamage(1);

        SequenceRandomSource sequence({6, 1, 3});

        MeleeAttackResult result = resolver.Evaluate(
            attacker,
            defender,
            sequence);

        result.actualDamageApplied =
            resolver.ApplyRolledDamage(
                result.rolledDamage,
                defenderHealth);

        test.Expect(
            result.didHit,
            "Dead targets are still resolvable in this formula checkpoint");
        test.ExpectEqual(
            result.actualDamageApplied,
            0,
            "Dead target takes zero actual damage");
        test.ExpectEqual(
            defenderHealth.GetCurrentHealth(),
            0,
            "Dead target remains at zero health");
    }

    {
        HealthPool health(10);

        test.ExpectEqual(
            health.ApplyDamage(4),
            4,
            "HealthPool reports applied damage when enough health is available");
        test.ExpectEqual(
            health.ApplyDamage(50),
            6,
            "HealthPool reports only remaining health on overkill");
        test.ExpectEqual(
            health.ApplyDamage(3),
            0,
            "HealthPool reports zero damage when already dead");
        test.ExpectEqual(
            health.ApplyDamage(0),
            0,
            "HealthPool reports zero for zero damage");
        test.ExpectEqual(
            health.ApplyDamage(-3),
            0,
            "HealthPool reports zero for negative damage");
    }

    {
        Player attacker(3001);
        Player defender(3002);
        MeleeAttackResolver resolver;

        CombatRatings attackerRatings = attacker.GetCombatRatings();
        CombatRatings defenderRatings = defender.GetCombatRatings();

        SequenceRandomSource sequence({0, 0, 0});

        MeleeAttackResult baseline = resolver.Evaluate(
            attackerRatings,
            defenderRatings,
            sequence);

        test.ExpectEqual(
            baseline.attackerMaximumRoll,
            CombatFormulas::CalculateAttackRoll(attackerRatings),
            "Resolver exposes calculated attacker maximum roll");
        test.ExpectEqual(
            baseline.defenderMaximumRoll,
            CombatFormulas::CalculateDefenceRoll(defenderRatings),
            "Resolver exposes calculated defender maximum roll");
        test.ExpectEqual(
            baseline.maximumHit,
            CombatFormulas::CalculateMaximumHit(attackerRatings),
            "Resolver exposes calculated maximum hit");
    }

    {
        Player attacker(3003);
        Player defender(3004);
        MeleeAttackResolver resolver;

        AdvanceSkillToLevel(
            attacker,
            SkillType::ATTACK,
            6);

        CombatRatings beforeSwordRatings = attacker.GetCombatRatings();

        attacker.GetEquipment().Equip(
            EquipmentSlotType::WEAPON,
            ItemType::BRONZE_SWORD);

        CombatRatings swordRatings = attacker.GetCombatRatings();

        SequenceRandomSource beforeSequence({0, 0, 0});
        MeleeAttackResult beforeSwordResult = resolver.Evaluate(
            beforeSwordRatings,
            defender.GetCombatRatings(),
            beforeSequence);

        SequenceRandomSource swordSequence({0, 0, 0});
        MeleeAttackResult swordResult = resolver.Evaluate(
            swordRatings,
            defender.GetCombatRatings(),
            swordSequence);

        test.Expect(
            swordResult.attackerMaximumRoll > beforeSwordResult.attackerMaximumRoll,
            "Bronze sword increases attacker maximum roll through existing ratings");
        test.Expect(
            swordResult.maximumHit >= beforeSwordResult.maximumHit,
            "Bronze sword can increase maximum hit at strength thresholds");
    }

    {
        Player attacker(3005);
        Player defender(3006);
        MeleeAttackResolver resolver;

        CombatRatings defenderBeforeShield = defender.GetCombatRatings();

        defender.GetEquipment().Equip(
            EquipmentSlotType::SHIELD,
            ItemType::WOODEN_SHIELD);
        defender.RefreshDerivedState();

        CombatRatings defenderWithShield = defender.GetCombatRatings();

        SequenceRandomSource baseSequence({0, 0, 0});
        MeleeAttackResult baseResult = resolver.Evaluate(
            attacker.GetCombatRatings(),
            defenderBeforeShield,
            baseSequence);

        SequenceRandomSource shieldSequence({0, 0, 0});
        MeleeAttackResult shieldResult = resolver.Evaluate(
            attacker.GetCombatRatings(),
            defenderWithShield,
            shieldSequence);

        test.Expect(
            shieldResult.defenderMaximumRoll > baseResult.defenderMaximumRoll,
            "Wooden shield increases defender maximum roll through existing ratings");
    }

    {
        Player attacker(3007);
        Player defender(3008);
        MeleeAttackResolver resolver;

        CombatRatings beforeAttackXp = attacker.GetCombatRatings();

        attacker.GetSkills().AddXP(
            SkillType::ATTACK,
            5000);

        CombatRatings afterAttackXp = attacker.GetCombatRatings();

        SequenceRandomSource beforeSequence({0, 0, 0});
        MeleeAttackResult beforeResult = resolver.Evaluate(
            beforeAttackXp,
            defender.GetCombatRatings(),
            beforeSequence);

        SequenceRandomSource afterSequence({0, 0, 0});
        MeleeAttackResult afterResult = resolver.Evaluate(
            afterAttackXp,
            defender.GetCombatRatings(),
            afterSequence);

        test.Expect(
            afterAttackXp.attackAccuracy > beforeAttackXp.attackAccuracy,
            "Higher Attack skill increases attack accuracy rating");
        test.Expect(
            afterAttackXp.meleeStrength > beforeAttackXp.meleeStrength,
            "Higher Attack skill increases melee strength rating");
        test.Expect(
            afterResult.attackerMaximumRoll > beforeResult.attackerMaximumRoll,
            "Higher Attack skill increases attacker maximum roll in resolver");
    }

    {
        Player attacker(3009);
        Player defender(3010);
        MeleeAttackResolver resolver;

        CombatRatings beforeDefenceXp = defender.GetCombatRatings();

        defender.GetSkills().AddXP(
            SkillType::DEFENCE,
            5000);

        CombatRatings afterDefenceXp = defender.GetCombatRatings();

        SequenceRandomSource beforeSequence({0, 0, 0});
        MeleeAttackResult beforeResult = resolver.Evaluate(
            attacker.GetCombatRatings(),
            beforeDefenceXp,
            beforeSequence);

        SequenceRandomSource afterSequence({0, 0, 0});
        MeleeAttackResult afterResult = resolver.Evaluate(
            attacker.GetCombatRatings(),
            afterDefenceXp,
            afterSequence);

        test.Expect(
            afterDefenceXp.defence > beforeDefenceXp.defence,
            "Higher Defence skill increases defence rating");
        test.Expect(
            afterResult.defenderMaximumRoll > beforeResult.defenderMaximumRoll,
            "Higher Defence skill increases defender maximum roll in resolver");
    }

    // Exhaust the small inclusive roll space; the default remains the control.
    {
        MeleeAttackResolver resolver;
        const auto attacker = MakeRatings(4, 20, 1, 10);
        const auto defender = MakeRatings(1, 0, 4, 10);
        const int maximumHit = CombatFormulas::CalculateMaximumHit(attacker);
        for (int attack = 0; attack <= 4; ++attack)
        {
            for (int defence = 0; defence <= 4; ++defence)
            {
                for (int damage = 0; damage <= maximumHit; ++damage)
                {
                    SequenceRandomSource controlRandom({attack, defence, damage});
                    SequenceRandomSource lessonRandom({attack, defence, damage});
                    const auto control = resolver.Evaluate(attacker, defender, controlRandom);
                    const auto lesson = resolver.Evaluate(
                        attacker, defender, lessonRandom,
                        MeleeDamageRule::INTRODUCTORY_MINIMUM_ONE);
                    const bool hit = attack > defence;
                    test.ExpectEqual(control.didHit, hit, "Control accuracy is unchanged");
                    test.ExpectEqual(lesson.didHit, hit, "Lesson accuracy is unchanged");
                    test.ExpectEqual(control.rolledDamage, hit ? damage : 0, "Control damage is unchanged");
                    test.ExpectEqual(lesson.rolledDamage, hit ? (damage == 0 ? 1 : damage) : 0,
                        "Only successful zero damage is promoted");
                    test.ExpectEqual(lessonRandom.GetCallCount(), hit ? 3 : 2, "Lesson consumes original draws");
                    test.ExpectEqual(controlRandom.GetCallCount(), lessonRandom.GetCallCount(), "Draw counts match");
                    test.ExpectEqual(lesson.actualDamageApplied, 0, "Evaluation does not commit damage");
                    HealthPoolCombatant target(1);
                    const int applied = resolver.ApplyRolledDamage(lesson.rolledDamage, target);
                    test.ExpectEqual(applied, hit ? 1 : 0, "Committed damage remains health-capped");
                    test.ExpectEqual(resolver.ApplyRolledDamage(lesson.rolledDamage, target), 0,
                        "Dead targets do not take additional damage");
                }
            }
        }
    }

    TestIntroductoryEncounterState(test);
    return test.Finish();
}
