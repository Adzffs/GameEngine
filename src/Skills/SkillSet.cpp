#include "SkillSet.h"

SkillSet::SkillSet()
{
    skills.emplace(
        SkillType::ATTACK,
        Skill());

    skills.emplace(
        SkillType::DEFENCE,
        Skill());

    skills.emplace(
        SkillType::WOODCUTTING,
        Skill());

    skills.emplace(
        SkillType::MINING,
        Skill());

    skills.emplace(
        SkillType::SMITHING,
        Skill());
}

void SkillSet::AddXP(
    SkillType skillType,
    int amount)
{
    // Awards may only mutate the registered skill set; NONE and unknown IDs
    // must not create map entries through operator[].
    const auto found = skills.find(skillType);
    if (found != skills.end())
    {
        found->second.AddXP(amount);
    }
}

const Skill &SkillSet::GetSkill(
    SkillType skillType) const
{
    return skills.at(skillType);
}