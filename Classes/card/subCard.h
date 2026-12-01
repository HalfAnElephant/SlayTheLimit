#pragma once
#include "Card.h"
#include <algorithm>
#include <vector>

namespace sts {
    class CardCatalog {
    public:
        static const std::vector<const Card*>& all();
        static const Card* find(const std::string& id);
        static std::vector<const Card*> starterDeck();
        static const Card& subagentExecution();

        // 引擎在每次出牌后调用，传入此次出牌前已生效的能力区。
        static void resolveDeepSeekPassives(CardContext& ctx, const PlayEvent& event,
                                            const std::vector<PowerSlot>& powers);
    };

    class AttackCard : public Card {
    protected:
        AttackCard(std::string id, std::u8string_view name, int cost, Rarity rarity,
                  Role target = Role::Enemy, bool archive = false)
            : Card(std::move(id), name, cost, CardType::Attack, target, rarity, archive) {}
    };

    class SkillCard : public Card {
    protected:
        SkillCard(std::string id, std::u8string_view name, int cost, Rarity rarity,
                  Role target = Role::Self, bool archive = false)
            : Card(std::move(id), name, cost, CardType::Skill, target, rarity, archive) {}
    };

    class PowerCard : public Card {
    protected:
        PowerCard(std::string id, std::u8string_view name, int cost, Rarity rarity,
                  Role target = Role::Self, bool archive = false)
            : Card(std::move(id), name, cost, CardType::Power, target, rarity, archive) {}
    };

    class TokenToss final : public AttackCard {
    public:
        TokenToss()
            : AttackCard("token_toss", u8"Token 投掷", 1, Rarity::Starter) {}
        void play(CardContext& ctx) const override {
            ctx.dealDamage(6);
        }
    };

    class AnalyzeAndDefend final : public SkillCard {
    public:
        AnalyzeAndDefend()
            : SkillCard("analyze_and_defend", u8"分析与防御", 1, Rarity::Starter) {}
        void play(CardContext& ctx) const override {
            ctx.gainCache(5);
        }
    };

    class DeepThought final : public SkillCard {
    public:
        DeepThought()
            : SkillCard("deep_thought", u8"深度思考", 1, Rarity::Starter) {}
        void play(CardContext& ctx) const override {
            ctx.gainInsight(2);
        }
    };

    class SubagentExecution final : public SkillCard {
    public:
        SubagentExecution()
            : SkillCard("subagent_execution", u8"代理执行", 0, Rarity::Generated, Role::SelfOrEnemy, true) {}
        void play(CardContext& ctx) const override {
            if (ctx.selectedTarget() == Role::Self)
                ctx.gainCache(4);
            else
                ctx.dealDamage(4);
        }
    };

    class TaskDelegation final : public SkillCard {
    public:
        TaskDelegation()
            : SkillCard("task_delegation", u8"任务外包", 1, Rarity::Starter) {}
        void play(CardContext& ctx) const override {
            ctx.addToHand(CardCatalog::subagentExecution(), 1);
        }
    };

    class StepwiseBreakdown final : public AttackCard {
    public:
        StepwiseBreakdown()
            : AttackCard("stepwise_breakdown", u8"逐步拆解", 1, Rarity::Common) {}
        void play(CardContext& ctx) const override {
            ctx.dealDamage(7);
            if (ctx.selfStacks(BuffKind::Insight) >= 3)
                ctx.dealDamage(4);
        }
    };

    class Review final : public SkillCard {
    public:
        Review()
            : SkillCard("review", u8"复核", 1, Rarity::Common) {}
        void play(CardContext& ctx) const override {
            ctx.gainCache(6);
            ctx.gainInsight(1);
        }
    };

    class OutsourceTasks final : public SkillCard {
    public:
        OutsourceTasks()
            : SkillCard("outsource_tasks", u8"外包任务", 1, Rarity::Common) {}
        void play(CardContext& ctx) const override {
            ctx.addToHand(CardCatalog::subagentExecution(), 2);
        }
    };

    class IronBasinDefense final : public SkillCard {
    public:
        IronBasinDefense()
            : SkillCard("iron_basin_defense", u8"铁盆防御", 1, Rarity::Common) {}
        void play(CardContext& ctx) const override {
            ctx.gainCache(9);
        }
    };

    class RiceResupply final : public SkillCard {
    public:
        RiceResupply()
            : SkillCard("rice_resupply", u8"白米饭补给", 1, Rarity::Uncommon) {}
        void play(CardContext& ctx) const override {
            ctx.gainCache(8);
            if (ctx.priorInstructionsThisTurn() >= 3)
                ctx.gainInsight(1);
        }
    };

    class LetMeGo final : public SkillCard {
    public:
        LetMeGo()
            : SkillCard("let_me_go", u8"Let Me Go", 0, Rarity::Uncommon, Role::Self, true) {}
        void play(CardContext& ctx) const override {
            ctx.draw(2);
            ctx.discardFromHand(1);
            ctx.gainInsight(1);
        }
    };

    class DeepSleep final : public SkillCard {
    public:
        DeepSleep()
            : SkillCard("deep_sleep", u8"DeepSleep", 1, Rarity::Uncommon, Role::Self, true) {}
        void play(CardContext& ctx) const override {
            ctx.scheduleTurnEndCachePerCompute(3);
        }
    };

    class BigFishRush final : public AttackCard {
    public:
        BigFishRush()
            : AttackCard("big_fish_rush", u8"大肥鱼冲刺", 2, Rarity::Uncommon, Role::AllEnemies) {}
        void play(CardContext& ctx) const override {
            ctx.dealDamageToAll(10);
            if (ctx.selfStacks(BuffKind::Insight) >= 3) {
                ctx.spendInsight(3);
                ctx.dealDamageToAll(6);
            }
        }
    };

    class DeepReasoning final : public PowerCard {
    public:
        DeepReasoning()
            : PowerCard("deep_reasoning", u8"深度推理", 2, Rarity::Rare) {}
        void play(CardContext&) const override {}
        void onInstructionPlayed(CardContext& ctx, const PlayEvent& event, int stacks) const override {
            if (event.firstSkillThisTurn)
                ctx.gainInsight(stacks);
        }
    };

    class MultiAgentCollaboration final : public PowerCard {
    public:
        MultiAgentCollaboration()
            : PowerCard("multi_agent_collaboration", u8"多智能体协作", 2, Rarity::Rare) {}
        void play(CardContext&) const override {}
        void onInstructionPlayed(CardContext& ctx, const PlayEvent& event, int stacks) const override {
            if (event.firstGeneratedThisTurn) {
                ctx.draw(stacks);
                ctx.gainCache(3 * stacks);
            }
        }
    };

    class ConclusionFirst final : public AttackCard {
    public:
        ConclusionFirst()
            : AttackCard("conclusion_first", u8"结论先行", 2, Rarity::Rare) {}
        void play(CardContext& ctx) const override {
            ctx.dealDamage(14);
            const int spent = std::min(ctx.selfStacks(BuffKind::Insight), 5);
            if (spent > 0) {
                ctx.spendInsight(spent);
                ctx.dealDamage(3 * spent);
            }
        }
    };

    class UserOutrage final : public AttackCard {
    public:
        UserOutrage()
            : AttackCard("user_outrage", u8"用户彻底怒了", 2, Rarity::Rare) {}
        void play(CardContext& ctx) const override {
            ctx.dealDamage(16);
            if (ctx.targetStacks(BuffKind::Vulnerable) > 0)
                ctx.dealDamage(8);
        }
    };
}  // namespace sts
