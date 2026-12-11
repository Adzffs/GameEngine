#pragma once

enum class TutorialStep
{
    MEET_GUIDE = 0,
    GATHER_LOG,
    MAKE_PLANKS,
    MINE_ORES,
    SMELT_BRONZE,
    CRAFT_WEAPON,
    EQUIP_WEAPON,
    SAFE_COMBAT,
    LOOT_AND_BANK,
    RETURN_AND_CHOOSE,
    COMPLETE
};

// Receipts describe events in this session. A checkpoint alone cannot prove delivery.
enum class LessonLoot { UNKNOWN, DELIVERED, NO_SPACE };

class TutorialState
{
public:
    TutorialStep GetStep() const { return step; }
    bool IsCompleted() const { return step == TutorialStep::COMPLETE; }
    bool IsSkipped() const { return skipped; }

    LessonLoot GetLessonLoot() const { return lessonLoot; }
    void RecordLessonLoot(bool delivered)
    {
        if (step == TutorialStep::SAFE_COMBAT)
            lessonLoot = delivered ? LessonLoot::DELIVERED : LessonLoot::NO_SPACE;
    }
    void RecordProtectedTool() { ++protectedToolNotice; }
    unsigned ProtectedToolNotice() const { return protectedToolNotice; }

    bool Advance()
    {
        if (IsCompleted()) return false;
        step = static_cast<TutorialStep>(static_cast<int>(step) + 1);
        return true;
    }

    void Skip()
    {
        step = TutorialStep::COMPLETE;
        skipped = true;
    }

    bool TryRestore(TutorialStep restoredStep, bool restoredSkipped)
    {
        const int value = static_cast<int>(restoredStep);
        if (value < static_cast<int>(TutorialStep::MEET_GUIDE) ||
            value > static_cast<int>(TutorialStep::COMPLETE) ||
            (restoredSkipped && restoredStep != TutorialStep::COMPLETE))
            return false;
        step = restoredStep;
        skipped = restoredSkipped;
        lessonLoot = LessonLoot::UNKNOWN;
        protectedToolNotice = 0;
        return true;
    }

private:
    TutorialStep step = TutorialStep::MEET_GUIDE;
    bool skipped = false;
    LessonLoot lessonLoot = LessonLoot::UNKNOWN;
    unsigned protectedToolNotice = 0;
};
