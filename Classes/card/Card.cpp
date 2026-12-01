#include "subCard.h"

namespace sts {
    const Card& CardCatalog::subagentExecution() {
        static const SubagentExecution instruction;
        return instruction;
    }

    const std::vector<const Card*>& CardCatalog::all() {
        static const TokenToss tokenToss;
        static const AnalyzeAndDefend analyzeAndDefend;
        static const DeepThought deepThought;
        static const TaskDelegation taskDelegation;
        static const StepwiseBreakdown stepwiseBreakdown;
        static const Review review;
        static const OutsourceTasks outsourceTasks;
        static const IronBasinDefense ironBasinDefense;
        static const RiceResupply riceResupply;
        static const LetMeGo letMeGo;
        static const DeepSleep deepSleep;
        static const BigFishRush bigFishRush;
        static const DeepReasoning deepReasoning;
        static const MultiAgentCollaboration multiAgentCollaboration;
        static const ConclusionFirst conclusionFirst;
        static const UserOutrage userOutrage;
        static const std::vector<const Card*> instructions = {
            &tokenToss, &analyzeAndDefend, &deepThought,
            &subagentExecution(), &taskDelegation, &stepwiseBreakdown,
            &review, &outsourceTasks, &ironBasinDefense,
            &riceResupply, &letMeGo, &deepSleep,
            &bigFishRush, &deepReasoning, &multiAgentCollaboration,
            &conclusionFirst, &userOutrage,
        };
        return instructions;
    }

    const Card* CardCatalog::find(const std::string& id) {
        for (const Card* instruction : all()) {
            if (instruction->getId() == id)
                return instruction;
        }
        return nullptr;
    }

    std::vector<const Card*> CardCatalog::starterDeck() {
        std::vector<const Card*> deck;
        deck.reserve(10);
        deck.insert(deck.end(), 4, find("token_toss"));
        deck.insert(deck.end(), 4, find("analyze_and_defend"));
        deck.push_back(find("deep_thought"));
        deck.push_back(find("task_delegation"));
        return deck;
    }

    void CardCatalog::resolveDeepSeekPassives(CardContext& ctx, const PlayEvent& event,
                                              const std::vector<PowerSlot>& powers) {
        if (event.firstSkillThisTurn)
            ctx.gainInsight(1);
        for (const PowerSlot& slot : powers) {
            if (slot.card && slot.stacks > 0)
                slot.card->onInstructionPlayed(ctx, event, slot.stacks);
        }
    }
}  // namespace sts
