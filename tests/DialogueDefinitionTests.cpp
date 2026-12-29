#include "TestSupport.h"
#include "../src/Content/ContentValidator.h"
#include "../src/Dialogue/DialogueDefinitionDatabase.h"
#include "../src/NPC/NpcDefinitionDatabase.h"

int main()
{
    TestContext test;
    const DialogueDefinition *dialogue = DialogueDefinitionDatabase::TryGet(
        DialogueId::DEVELOPMENT_GUIDE_INTRO);
    test.Expect(dialogue != nullptr, "Development dialogue resolves");
    test.Expect(DialogueDefinitionDatabase::TryGet(DialogueId::NONE) == nullptr,
                "NONE dialogue fails safely");
    test.Expect(DialogueDefinitionDatabase::TryGet(static_cast<DialogueId>(999)) == nullptr,
                "Unknown dialogue fails safely");
    const DialogueDefinition *torrenDialogue =
        DialogueDefinitionDatabase::TryGet(DialogueId::TORREN_ASH_INTRO);
    test.Expect(torrenDialogue != nullptr &&
                    torrenDialogue->startNodeId == DialogueNodeId::TORREN_ASH_WELCOME &&
                    torrenDialogue->nodes.size() == 2 &&
                    torrenDialogue->nodes[0].kind == DialogueNodeKind::CONTINUE &&
                    torrenDialogue->nodes[0].nextNodeId ==
                        DialogueNodeId::TORREN_ASH_FAREWELL &&
                    torrenDialogue->nodes[1].kind == DialogueNodeKind::TERMINAL &&
                    ContentValidator::ValidateDialogueDefinition(
                        *torrenDialogue).IsValid(),
                "Torren has valid authored workshop dialogue");
    if (dialogue != nullptr)
    {
        test.Expect(dialogue->startNodeId == DialogueNodeId::DEVELOPMENT_GUIDE_WELCOME,
                    "Start node has stable identity");
        const auto *welcome = DialogueDefinitionDatabase::TryGetNode(
            dialogue->id, DialogueNodeId::DEVELOPMENT_GUIDE_WELCOME);
        const auto *explanation = DialogueDefinitionDatabase::TryGetNode(
            dialogue->id, DialogueNodeId::DEVELOPMENT_GUIDE_EXPLANATION);
        const auto *prompt = DialogueDefinitionDatabase::TryGetNode(
            dialogue->id, DialogueNodeId::DEVELOPMENT_GUIDE_TOPIC_PROMPT);
        const auto *gathering = DialogueDefinitionDatabase::TryGetNode(
            dialogue->id, DialogueNodeId::DEVELOPMENT_GUIDE_GATHERING_RESPONSE);
        const auto *combat = DialogueDefinitionDatabase::TryGetNode(
            dialogue->id, DialogueNodeId::DEVELOPMENT_GUIDE_COMBAT_RESPONSE);
        const auto *future = DialogueDefinitionDatabase::TryGetNode(
            dialogue->id, DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE);
        test.Expect(welcome != nullptr && explanation != nullptr && prompt != nullptr &&
                        gathering != nullptr && combat != nullptr && future != nullptr,
                    "All stable nodes resolve");
        test.Expect(welcome->text == "Welcome to Embervale. I'm Mara Vale, the village warden. Accept a task before gathering, crafting or fighting for its progress.",
                    "Welcome text is exact");
        test.Expect(explanation->text ==
            "Prepare a sword, shield and food. Start with a Mossling; ask me about Tracks in the Ash when you want to follow Sera's report.",
            "Explanation text is exact");
        test.Expect(future->text ==
            "After Tracks in the Ash, see Torren for Shield or Shelter, Sera for Fangs at the Gate, then me for Heart of the Ash.",
            "Terminal text is exact");
        test.Expect(welcome->nextNodeId == DialogueNodeId::DEVELOPMENT_GUIDE_EXPLANATION,
                    "Welcome points to explanation");
        test.Expect(explanation->nextNodeId == DialogueNodeId::DEVELOPMENT_GUIDE_TOPIC_PROMPT,
                    "Explanation points to topic prompt");
        test.Expect(prompt->kind == DialogueNodeKind::CHOICE && prompt->choices.size() == 3,
                    "Topic prompt has three authored choices");
        test.Expect(prompt->choices[0].id == DialogueChoiceId::DEVELOPMENT_GUIDE_GATHERING &&
                        prompt->choices[1].id == DialogueChoiceId::DEVELOPMENT_GUIDE_COMBAT,
                    "Choice order is deterministic");
        test.Expect(gathering->nextNodeId == DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE &&
                        combat->nextNodeId == DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE,
                    "Both branches reconverge at future");
        test.Expect(!future->nextNodeId.has_value(), "Future node is terminal");
        test.Expect(ContentValidator::ValidateDialogueDefinition(*dialogue).IsValid(),
                    "Built-in dialogue validates");

        DialogueDefinition duplicateNode = *dialogue;
        duplicateNode.nodes.push_back(duplicateNode.nodes.front());
        test.Expect(!ContentValidator::ValidateDialogueDefinition(duplicateNode).IsValid(),
                    "Duplicate node ID is rejected");
        DialogueDefinition missingStart = *dialogue;
        missingStart.startNodeId = static_cast<DialogueNodeId>(999);
        test.Expect(!ContentValidator::ValidateDialogueDefinition(missingStart).IsValid(),
                    "Missing start node is rejected");
        DialogueDefinition brokenNext = *dialogue;
        brokenNext.nodes[0].nextNodeId = static_cast<DialogueNodeId>(999);
        test.Expect(!ContentValidator::ValidateDialogueDefinition(brokenNext).IsValid(),
                    "Broken next reference is rejected");
        DialogueDefinition emptyText = *dialogue;
        emptyText.nodes[1].text.clear();
        test.Expect(!ContentValidator::ValidateDialogueDefinition(emptyText).IsValid(),
                    "Empty node text is rejected");
        DialogueDefinition cycle = *dialogue;
        cycle.nodes[3].nextNodeId = DialogueNodeId::DEVELOPMENT_GUIDE_WELCOME;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(cycle).IsValid(),
                    "Cycle is rejected");
        DialogueDefinition unreachable = *dialogue;
        unreachable.nodes[0].nextNodeId = DialogueNodeId::DEVELOPMENT_GUIDE_FUTURE;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(unreachable).IsValid(),
                    "Unreachable node is rejected");
        DialogueDefinition noTerminal = *dialogue;
        noTerminal.nodes.back().kind = DialogueNodeKind::CONTINUE;
        noTerminal.nodes.back().nextNodeId = DialogueNodeId::DEVELOPMENT_GUIDE_EXPLANATION;
        test.Expect(!ContentValidator::ValidateDialogueDefinition(noTerminal).IsValid(),
                    "Graph without terminal is rejected");
        test.Expect(!ContentValidator::ValidateDialogueDefinitions({*dialogue, *dialogue}).IsValid(),
                    "Duplicate dialogue IDs are rejected");
    }

    const auto *seraFarewell = DialogueDefinitionDatabase::TryGetNode(
        DialogueId::SERA_FLINT_INTRO, DialogueNodeId::SERA_FLINT_FAREWELL);
    test.Expect(seraFarewell != nullptr &&
                    seraFarewell->kind == DialogueNodeKind::TERMINAL &&
                    !seraFarewell->nextNodeId.has_value() &&
                    seraFarewell->text ==
                        "After Shield or Shelter, accept Fangs at the Gate here. Defeat three Ashfangs, claim food here, then ask Mara for Heart of the Ash.",
                "Sera explains the Ashfang goal, reward and next quest contact");

    std::vector<std::pair<DialogueId, const DialogueDefinition *>> registrations;
    for (DialogueId id : DialogueDefinitionDatabase::GetAllDialogueIds())
        registrations.emplace_back(id, DialogueDefinitionDatabase::TryGet(id));
    test.Expect(ContentValidator::ValidateDialogueRegistrations(registrations).IsValid(),
                "All authored dialogue registrations validate as a catalogue");
    if (dialogue != nullptr && torrenDialogue != nullptr)
    {
        const auto hasMessage = [](const ContentValidationReport &report, const std::string &message)
        {
            for (const auto &issue : report.GetIssues())
                if (issue.message == message)
                    return true;
            return false;
        };
        DialogueDefinition colliding = *dialogue;
        colliding.id = torrenDialogue->id;
        test.Expect(ContentValidator::ValidateDialogueDefinition(colliding).IsValid(),
                    "Second dialogue is individually valid before catalogue validation");
        test.Expect(hasMessage(ContentValidator::ValidateDialogueRegistrations(
                        {{dialogue->id, dialogue}, {colliding.id, &colliding}}),
                    "choice IDs must be globally unique across dialogues"),
                    "Distinct registered dialogues cannot reuse choice IDs");
        test.Expect(hasMessage(ContentValidator::ValidateDialogueRegistrations(
                        {{dialogue->id, dialogue}, {dialogue->id, dialogue}}),
                    "registered dialogue ID must be unique"),
                    "Repeated registry key is rejected");
        test.Expect(hasMessage(ContentValidator::ValidateDialogueRegistrations(
                        {{dialogue->id, nullptr}}), "registered dialogue must resolve"),
                    "Missing registration is rejected");
        test.Expect(hasMessage(ContentValidator::ValidateDialogueRegistrations(
                        {{torrenDialogue->id, dialogue}}),
                    "registered dialogue ID must match definition ID"),
                    "Registry key and definition ID must agree");
    }

    const NpcDefinition *guide = NpcDefinitionDatabase::TryGet(NpcType::DEVELOPMENT_GUIDE);
    const NpcDefinition *passive = NpcDefinitionDatabase::TryGet(
        NpcType::PASSIVE_DEVELOPMENT_MONSTER);
    test.Expect(guide->dialogueId == DialogueId::DEVELOPMENT_GUIDE_INTRO,
                "Guide references development dialogue");
    test.Expect(passive->dialogueId == DialogueId::NONE,
                "Monster has no dialogue reference");
    NpcDefinition dialogueWithoutTalk = *guide;
    dialogueWithoutTalk.interactions.clear();
    test.Expect(!ContentValidator::ValidateNpcDefinition(dialogueWithoutTalk).IsValid(),
                "Dialogue without TALK is rejected");
    NpcDefinition unknownDialogue = *guide;
    unknownDialogue.dialogueId = static_cast<DialogueId>(999);
    test.Expect(!ContentValidator::ValidateNpcDefinition(unknownDialogue).IsValid(),
                "Unknown dialogue reference is rejected");
    return test.Finish();
}
