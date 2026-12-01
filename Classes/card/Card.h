#pragma once
#include <string>
#include <string_view>
#include <utility>

namespace sts {
    enum class CardType { Attack, Skill, Power };
    enum class Role { Self, Enemy, AllEnemies, SelfOrEnemy };
    enum class Rarity { Starter, Common, Uncommon, Rare, Generated };
    enum class BuffKind { Strength, Dexterity, Weak, Vulnerable, Insight };

    class Card;

    // 引擎持有战斗状态与玩家选择，预览和实际执行使用同一套指令。
    class CardContext {
    public:
        virtual ~CardContext() = default;
        virtual void dealDamage(int amount, int times = 1) = 0;
        virtual void dealDamageToAll(int amount, int times = 1) = 0;
        virtual void loseQuota(int amount) = 0;
        virtual void gainCache(int amount) = 0;
        virtual void draw(int count) = 0;
        virtual void discardFromHand(int count) = 0; // 玩家选牌，最多弃掉现有手牌数
        virtual void gainCompute(int amount) = 0;
        virtual void applyBuffToSelf(BuffKind kind, int stacks) = 0;
        virtual void applyBuffToTarget(BuffKind kind, int stacks) = 0;
        virtual int selfStacks(BuffKind kind) const = 0;
        virtual int targetStacks(BuffKind kind) const = 0;
        virtual void spendInsight(int stacks) = 0;
        virtual void addToHand(const Card& instruction, int copies) = 0;
        virtual Role selectedTarget() const = 0; // SelfOrEnemy 指令实际选择的 Self 或 Enemy
        virtual int priorInstructionsThisTurn() const = 0; // 本回合在本指令之前打出的数量
        // 为本回合登记延迟效果，在回合结束时按当时的剩余算力结算。
        virtual void scheduleTurnEndCachePerCompute(int rate) = 0;
        virtual int xValue() const = 0;
        virtual int enemyCount() const = 0;

        void gainInsight(int amount) {
            const int remaining = 9 - selfStacks(BuffKind::Insight);
            if (remaining > 0 && amount > 0)
                applyBuffToSelf(BuffKind::Insight, amount < remaining ? amount : remaining);
        }
    };

    // 在引擎登记本次出牌时记录两个标记，供能力区使用。
    struct PlayEvent {
        bool firstSkillThisTurn;
        bool firstGeneratedThisTurn;
    };

    class Card {
    public:
        virtual ~Card() = default;
        Card(const Card&) = delete;
        Card& operator=(const Card&) = delete;

        const std::string& getId() const { return id; }
        const std::string& getName() const { return name; }
        int getCost() const { return cost; } // 算力费用
        bool isXCost() const { return cost < 0; }
        std::string getCostText() const { return isXCost() ? "X" : std::to_string(cost); }
        CardType getCardType() const { return type; }
        Role getRole() const { return target; }
        Rarity getRarity() const { return rarity; }
        bool archives() const { return archive; } // 执行后归档，本场战斗离开常规牌堆

        virtual void play(CardContext& ctx) const = 0;
        virtual void onInstructionPlayed(CardContext&, const PlayEvent&, int /*stacks*/) const {}
        virtual void onTurnStart(CardContext&, int /*stacks*/) const {}
        virtual void onTurnEnd(CardContext&, int /*stacks*/) const {}

    protected:
        Card(std::string id, std::u8string_view displayName, int cost, CardType type,
             Role target, Rarity rarity, bool archive)
            : id(std::move(id)), name(displayName.begin(), displayName.end()), cost(cost),
              type(type), target(target), rarity(rarity), archive(archive) {}

    private:
        std::string id;   // 存档标识，统一使用英文 snake_case
        std::string name; // UTF-8 显示名，与设计案一致
        int cost;
        CardType type;
        Role target;
        Rarity rarity;
        bool archive;
    };

    struct PowerSlot {
        const Card* card = nullptr;
        int stacks = 1;
    };
}  // namespace sts
