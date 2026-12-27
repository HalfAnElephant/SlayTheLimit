#include "core/battle/Battle.h"
// 追踪一次出牌可以从 tryPlayCard 开始，先看哪些条件会提前返回，再看费用、手牌与效果如何变化。
// 验证失败路径时应比较前后的费用和牌区，单看返回值无法证明没有发生部分结算。

#include <algorithm>

/**
 * @brief Battle 类的构造函数。
 * @details 洗好初始牌组后立即开始首回合。
 */
Battle::Battle(RoleIdEnum enemyId)
    : Battle(enemyId,
             createStarterDeck(),
             72) {}

std::vector<CardIdEnum> Battle::createStarterDeck() { return getClaudeStarterDeck(); }

std::vector<CardIdEnum> Battle::createStarterDeck(RoleIdEnum role) {
    // 正式旅程按角色使用 v1.0 职业起手；无参入口保留旧战斗演示配置。
    if (role == RoleIdEnum::DEEP_SEEK) return getDeepSeekStarterDeck();
    if (role == RoleIdEnum::GPT) return getGPTStarterDeck();
    std::vector<CardIdEnum> deck(4, CardIdEnum::CLAUDE_STRIKE);
    deck.insert(deck.end(), 4, CardIdEnum::CLAUDE_DEFEND);
    deck.push_back(CardIdEnum::CLAUDE_POLITE_REFUSAL);
    deck.push_back(CardIdEnum::CLAUDE_REVIEW_TERMS);
    return deck;
}

std::uint32_t Battle::makeRandomSeed() {
    // random_device 只在第一次调用时构造，之后复用同一个源。
    static std::random_device device;
    return static_cast<std::uint32_t>(device());
}

Battle::Battle(RoleIdEnum enemyId,
               const std::vector<CardIdEnum>& deck,
               int startingHealth,
               std::uint32_t seed, RoleIdEnum role)
    : player(createRole(role)), randomEngine(seed), runDeck(deck), drawPile(deck) {
    // 单怪遭遇：造一只怪，摆在 0 号位。
    // 这条路径是给测试和旧界面用的，正式流程走下面那个按遭遇摆场的构造。
    field.addEnemy(enemyId, 0);

    finishSetup(startingHealth);
}

Battle::Battle(EncounterIdEnum encounter,
               const std::vector<CardIdEnum>& deck,
               int startingHealth,
               std::uint32_t seed, RoleIdEnum role, RelicBag bag)
    : player(createRole(role)), relics(bag), randomEngine(seed), runDeck(deck), drawPile(deck) {
    // 多怪遭遇：编队和站位全部来自遭遇表，Battle 不做任何取舍。
    // 随机编队（5 选 3、随机中型史莱姆）在这里才真正摇出来，
    // 所以同一场战斗的编队也受 seed 控制，可以复现。
    const EncounterInfo& info = getEncounter(encounter);
    const std::vector<EnemySlot> slots = resolveEncounter(info, randomEngine);
    if (slots.empty()) {
        throw std::invalid_argument("encounter has an empty formation");
    }

    // 摆场交给战场：它会校验站位必须紧接在末尾，
    // 编队写错（跳号、乱序）会在构造阶段就抛出来。
    for (const EnemySlot& slot : slots) {
        field.addEnemy(slot.monster, slot.position);
    }

    finishSetup(startingHealth);
}

Battle::Battle(Battle& owner, RoleIdEnum role, const std::vector<CardIdEnum>& deck,
               int health, std::uint32_t seed, RelicBag bag)
    : player(createRole(role)), relics(bag), randomEngine(seed), runDeck(deck), drawPile(deck),
      field(owner.field), host(&owner) {
    finishSetup(health);
}

Battle& Battle::addPartner(RoleIdEnum role, const std::vector<CardIdEnum>& deck,
                           int health, std::uint32_t seed, RelicBag bag) {
    if (host || partner || field.turn != 1 || getCardsPlayedTotal() || isOver() ||
        role < RoleIdEnum::DEEP_SEEK || role > RoleIdEnum::CLAUDE)
        throw std::invalid_argument("partner requires a fresh battle and a player role");
    partner.reset(new Battle(*this, role, deck, health, seed, bag));
    field.addPlayer(partner->playerRole);
    field.partnerPiles = &partner->localField;
    for (auto enemy : field.getEnemies()) {
        enemy->maxHealth += enemy->maxHealth / 2;
        enemy->health = enemy->maxHealth;
    }
    return *partner;
}

bool Battle::isDefeated() const {
    for (const auto* hero : field.getPlayers())
        if (!hero->isAlive()) return true;
    return false;
}

void Battle::finishSetup(int startingHealth) {
    localField.draw = &drawPile;
    localField.sealed = &sealedPile;
    if (getEnemyCount() == 0 || drawPile.empty() || startingHealth <= 0) {
        throw std::invalid_argument(
            "Battle requires an enemy, a deck and positive health");
    }

    playerRole.takeDamage(playerRole.getMaxHealth() - startingHealth);
    std::shuffle(drawPile.begin(), drawPile.end(), randomEngine);

    // 固有牌必须进入起始手牌。
    // 这里不直接把牌塞进 hand，而是挪到抽牌堆末尾：
    // 抽牌是从 back() 取的，末尾即牌堆顶，固有牌会被前 5 次抽牌必中。
    // 好处是抽牌逻辑（抽几张、手牌上限、保留叠加）完全不用改；
    // 代价是依赖「从 back() 抽」这个约定 —— 改动抽牌方向时这里必须同步。
    std::stable_partition(drawPile.begin(), drawPile.end(), [](CardIdEnum id) {
        return !getCard(id).keywords.contains(CardKeywordEnum::INNATE);
    });

    startTurn();
}

/**
 * @brief 这张牌当前的实际费用。
 * @details 在升级和临时费用的基础上，缠结让攻击牌额外消耗 1 算力。
 * @note 出牌判定和手牌 UI 都走这里，两边必须一致。
 */
int Battle::getCardCost(std::size_t handIndex) const {
    if (handIndex >= hand.size()) {
        return 0;
    }
    const Card& card = getCard(hand[handIndex]);
    // 缠结只加攻击牌。这里用 CardTypeEnum 而不是 effect：
    // 类型才是「这张牌算不算攻击牌」的权威来源，
    // 效果是「打出去做什么」——以后出现「攻击 + 格挡」的复合牌时，
    // 它的 effect 只能填一个值，但 type 仍然是 ATTACK。
    if (card.type == CardTypeEnum::ATTACK &&
        playerRole.hasBuff(BuffTypeEnum::ENTANGLE)) {
        return card.cost + 1;
    }
    return card.cost;
}

/**
 * @brief 把一个目标标记解析成实际要作用的角色列表。
 * @details 多段伤害每段都会重新调一次，所以随机目标每段单独重摇，
 *          上一段打死的敌人也会在下一段被自动跳过。
 */
std::vector<BaseRole*> Battle::resolveTargets(CardTargetEnum target, Enemy& primary) {
    switch (target) {
        case CardTargetEnum::SELF:
            return {&playerRole};

        case CardTargetEnum::ENEMY:
            // 选中的目标已经倒下就不再打：多段伤害打到一半把敌人打死时，
            // 后面的段数自然落空，不会转头去打别的敌人。
            if (!primary.isAlive()) {
                return {};
            }
            return {&primary};

        case CardTargetEnum::ALL_ENEMIES: {
            std::vector<BaseRole*> list;
            for (Enemy* enemy : field.getEnemies()) {
                if (enemy != nullptr && enemy->isAlive()) {
                    list.push_back(enemy);
                }
            }
            return list;
        }

        case CardTargetEnum::RANDOM_ENEMY: {
            // 先收集存活列表再掷点，保证摇到的一定是活着的敌人。
            std::vector<BaseRole*> alive;
            for (Enemy* enemy : field.getEnemies()) {
                if (enemy != nullptr && enemy->isAlive()) {
                    alive.push_back(enemy);
                }
            }
            if (alive.empty()) {
                return {};
            }
            std::uniform_int_distribution<std::size_t> dist(0, alive.size() - 1);
            return {alive[dist(randomEngine)]};
        }
    }
    return {};
}

/**
 * @brief 结算一条卡牌效果。
 * @details 分两类处理：
 *          1. 作用于自己的效果（缓存/抽牌/能量/回复）直接结算一次，
 *             不看 target，也不参与 hits 循环；
 *          2. 作用于目标的效果（伤害/上 buff/失去生命）按 hits 重复，
 *             每段重新解析目标。
 */
void Battle::resolveEffect(const CardEffect& effect, Enemy& primary) {
    // ---- 第一类：作用于自己 ----
    switch (effect.kind) {
        case CardEffectEnum::BLOCK:
            // addBlock 内部会加上敏捷层数。
            gainBlock(effect.amount);
            return;

        case CardEffectEnum::DRAW:
            // 抽牌走 drawCards：一张一张抽，手牌满了多出来的部分进弃牌堆。
            drawCards(effect.amount);
            return;

        case CardEffectEnum::GAIN_ENERGY:
            playerRole.gainEnergy(effect.amount);
            return;

        case CardEffectEnum::HEAL:
            // heal 内部会封顶到最大额度，多出来的部分浪费掉。
            playerRole.heal(effect.amount);
            return;

        case CardEffectEnum::RESOURCE: gainResource(effect.amount); return;
        case CardEffectEnum::GENERATE: addCard(CardIdEnum::AGENT_EXECUTE, CardZoneEnum::HAND, effect.amount); return;
        case CardEffectEnum::NOTHING:
            return;

        default:
            break;
    }

    // ---- 第二类：作用于目标，按段数重复 ----
    for (int hit = 0; hit < effect.hits; ++hit) {
        for (BaseRole* target : resolveTargets(effect.target, primary)) {
            switch (effect.kind) {
                case CardEffectEnum::DAMAGE:
                    // 走 dealDamage 而不是 target->takeDamage：
                    // 玩家的力量/虚弱、敌人的易伤/缓存都在这一句里自动结算。
                    {
                        const int health = target->getHealth(), block = target->getBlock();
                        playerRole.dealDamage(*target, effect.amount);
                        logEvent(target->getName() + "：缓存抵消 " + std::to_string(block - target->getBlock()) +
                                 "，额度减少 " + std::to_string(health - target->getHealth()));
                    }
                    break;

                case CardEffectEnum::APPLY_BUFF:
                    // 走 BaseRole::addBuff 而不是直接操作 buffs 容器：
                    // 「人工制品挡一次」「同类 buff 叠层」「缩小/紧缠绑定施加者」
                    // 这三件事都在 addBuff 里统一处理，卡牌这边不该重复实现。
                    //
                    // 不传 fresh：玩家在自己回合施加的状态，本轮敌人行动结束后
                    // 就该减一层，这样「2 层易伤」正好覆盖 2 个回合。
                    // （敌人给玩家上状态时才需要 fresh=true，因为它是在敌方阶段
                    //   施加、紧接着就被 decayBuffs 结算，不 fresh 会当场掉一层。）
                    //
                    // 来源传 &playerRole：缩小、紧缠这类「直到施加者死亡」的
                    // buff 靠它判断是否失效。
                    {
                        const bool blocked = isDebuffBuff(effect.buff) && target->hasBuff(BuffTypeEnum::ARTIFACT);
                        int duration = effect.amount;
                        if ((effect.buff == BuffTypeEnum::WEAK || effect.buff == BuffTypeEnum::VULNERABLE) &&
                            std::find(powers.begin(), powers.end(), CardIdEnum::CLAUDE_ORANGE_SCRIPTURE) != powers.end()) ++duration;
                        target->addBuff(effect.buff, duration, &playerRole);
                        logEvent(target->getName() + (blocked ? "：人工制品抵消" : "：施加") + getBuffInfo(effect.buff).name);
                        if (!blocked && target != &playerRole && isDebuffBuff(effect.buff) &&
                            playerRole.getId() == RoleIdEnum::CLAUDE && !(turnFlags & 32)) {
                            turnFlags |= 32; gainResource(1);
                            if (++subagent >= 3) triggerClawd();
                        }
                    }
                    break;

                case CardEffectEnum::LOSE_HEALTH:
                    // 走 loseHealth 而不是 dealDamage：失去生命无视缓存、
                    // 不吃易伤，只会被滑溜减免——「血书」的 2 点代价
                    // 不该被自己的缓存挡住，也不该被敌人的易伤放大。
                    target->loseHealth(effect.amount);
                    break;

                default:
                    break;
            }
        }
    }
}

/**
 * @brief 尝试使用手牌中的卡牌。
 * @param handIndex 手牌索引，表示要使用的卡牌在手牌中的位置。
 * @param target    目标敌人的下标，默认 0 号位（主位）。
 * @return 如果成功使用卡牌，返回 true；否则返回 false。
 * @details 战斗已结束、索引越界、目标非法或能量不足时，出牌失败。
 */
Enemy* Battle::findCardTarget(std::size_t handIndex, int target) {
    if (target < 0 || target >= getEnemyCount()) return nullptr;
    if (cardNeedsTarget(handIndex)) {
        auto& enemy = field.getEnemyAt(target);
        return enemy.isAlive() ? &enemy : nullptr;
    }
    // 无需瞄准的牌也要给效果结算提供一个存活的主目标。
    for (int i = 0; i < getEnemyCount(); ++i) {
        auto& enemy = field.getEnemyAt(i);
        if (enemy.isAlive()) return &enemy;
    }
    return nullptr;
}

bool Battle::tryPlayCard(std::size_t handIndex, int target, int choice) {
    if (!canPlayCard(handIndex)) return false;
    const int count = getCardChoiceCount(handIndex);
    if (count == 0 && choice >= 0) return false;
    if (count > 0 && (choice < 0 || choice >= count)) return false;

    // 所有输入都合法后才扣费、移牌。
    auto primary = findCardTarget(handIndex, target);
    if (!primary || !playerRole.spendEnergy(getCardCost(handIndex))) return false;

    const CardIdEnum id = hand[handIndex];
    // 上面按值取出编号。erase 会使删除位置及之后的引用失效，若把 id 写成 const 引用，后面可能结算到另一张牌。
    hand.erase(hand.begin() + handIndex);
    resolvePlayedCard(id, *primary, choice);
    field.resolveDeaths();
    return true;
}

void Battle::resolvePlayedCard(CardIdEnum id, Enemy& primary, int choice) {
    const Card& card = getCard(id);
    logEvent("打出「" + std::string(card.name) + "」");
    const bool echo = !(turnFlags & 64) && std::find(powers.begin(), powers.end(), CardIdEnum::GPT_ECHO_FORM) != powers.end();
    turnFlags |= 64;
    if (card.type == CardTypeEnum::SKILL && !firstSkill) {
        firstSkill = true;
        if (playerRole.getId() == RoleIdEnum::DEEP_SEEK) {
            gainResource(1);
            if (std::find(powers.begin(), powers.end(), CardIdEnum::DEEP_REASONING) != powers.end()) gainResource(1);
        }
    }
    const int typeFlag = card.type == CardTypeEnum::ATTACK ? 2 :
                         card.type == CardTypeEnum::SKILL ? 1 :
                         card.type == CardTypeEnum::POWER ? 4 : 0;
    const bool newType = typeFlag && !(turnFlags & typeFlag);
    // 许愿机会在效果中打出另一张牌。先登记本牌的类型和触发窗口，再执行效果。
    turnFlags |= typeFlag;
    field.recordCardPlayed(playerRole, id);
    const bool triggerSora = getCardsPlayedThisTurn() == 3 && !(turnFlags & 128) &&
        std::find(powers.begin(), powers.end(), CardIdEnum::GPT_SORA) != powers.end();
    executeCardEffects(id, primary, choice, echo && card.type != CardTypeEnum::POWER);
    if (playerRole.getId() == RoleIdEnum::GPT && newType) gainResource(1);
    if (baseCard(id) == CardIdEnum::AGENT_EXECUTE && !(turnFlags & 8) &&
        std::find(powers.begin(), powers.end(), CardIdEnum::MULTI_AGENT) != powers.end()) {
        turnFlags |= 8; drawCards(1); gainBlock(3);
    }
    if (triggerSora && playerRole.isAlive()) {
        turnFlags |= 128;
        resolveEffect(Effects::damage(6, 1, CardTargetEnum::ALL_ENEMIES), primary);
    }
    // 打出后去哪，由标签决定：
    //   带「消耗」的牌进消耗堆，本场战斗不再回到任何牌堆；
    //   其余牌照旧进弃牌堆，洗牌后还能再抽到。
    if (card.type == CardTypeEnum::POWER) {
        powers.push_back(baseCard(id));
        logEvent("能力生效：「" + std::string(card.name) + "」");
    } else if (card.keywords.contains(CardKeywordEnum::EXHAUST)) {
        exhaustPile.push_back(id);
        logEvent("消耗：「" + std::string(card.name) + "」");
    } else {
        discardPile.push_back(id);
        logEvent("弃置：「" + std::string(card.name) + "」");
    }
}

/**
 * @brief 本回合还能不能再打一张牌。
 * @details 只有昏眩会压低上限：它生效时一回合只能打 DAZE_CARD_LIMIT 张。
 *          判据是「本回合已打出的张数」而不是算力，
 *          因为昏眩限制的是出牌次数——0 费的牌也照样打不出去。
 * @note 纯查询，不推进任何状态：手牌 UI 每次刷新都会调它。
 */
bool Battle::canPlayMoreCards() const {
    if (!playerRole.hasBuff(BuffTypeEnum::DAZE)) {
        return true;
    }
    return field.getCardsPlayedThisTurn(playerRole) < DAZE_CARD_LIMIT;
}

/**
 * @brief 结束当前回合。
 * @details 弃掉剩余手牌，结算敌人意图，然后统一处理 buff 的减层。
 * @note 战斗结束后调用此函数无效。
 *
 * buff 的结算顺序是这里最需要注意的地方：
 *   敌人「先触发、再行动、最后减层」，玩家「先被攻击、最后减层」。
 *   把玩家的减层放在敌人行动之后，才能保证「N 层 = N 次敌方行动」——
 *   否则 2 层易伤只顶得住 1 次攻击。
 */
void Battle::endTurn() {
    if (isOver()) {
        return;
    }

    if (host || partner) {
        ready = !ready;
        Battle& leader = host ? *host : *this;
        if (!leader.ready || !leader.partner->ready) return;
        leader.ready = leader.partner->ready = false;
        leader.partner->finishHand();
        if (leader.isDefeated()) return;
        leader.resolveRound();
        return;
    }
    resolveRound();
}

void Battle::finishHand() {
    lastEnemyActions.clear();
    const int boundaryHealth = playerRole.getHealth();
    logEvent("回合结束：敌方行动");
    if (delayedBlock > 0) gainBlock(delayedBlock * playerRole.getEnergy());
    delayedBlock = 0;
    const int boundaryBlock = playerRole.getBlock();
    // 本回合零费在回合结束时恢复，不修改永久升级标记。
    const auto expireFree = [](std::vector<CardIdEnum>& pile) {
        for (CardIdEnum& id : pile) id = expireTemporaryCost(id);
    };
    expireFree(hand); expireFree(drawPile); expireFree(discardPile);
    // 先结算「留在手上就会掉额度」的牌（感染）。
    // 必须在下面清空手牌之前，因为它的触发条件正是「回合结束时还在手上」。
    // 走 takeFixedDamage 而不是 loseHealth：这 3 点是伤害，会被格挡吃掉；
    // 但它是固定值，不因为玩家身上有易伤就变成 4 点。
    for (CardIdEnum id : hand) {
        const int damage = getCard(id).endTurnDamage;
        if (damage > 0) {
            playerRole.takeFixedDamage(damage);
        }
    }
    if (!playerRole.isAlive()) {
        lastEnemyActions.push_back({-1, boundaryHealth, boundaryBlock - playerRole.getBlock(), false,
                                    playerRole.getHealth(), playerRole.getBlock()});
        logEvent("感染：额度耗尽");
        return;  // 被感染打死，后面的敌人行动没有意义
    }

    // 回合结束时逐张判断手牌去向，优先级从高到低：
    //   1. 虚无 —— 不管有没有「保留」，一律进消耗堆；
    //   2. 保留 —— 留在手牌里，不参与这次弃置；
    //   3. 其余 —— 进弃牌堆。
    // 「保留」只是「不清掉」，它不会回到抽牌堆，也不会进弃牌堆。
    std::vector<CardIdEnum> retained;
    for (CardIdEnum id : hand) {
        const CardKeywords& keywords = getCard(id).keywords;
        if (keywords.contains(CardKeywordEnum::ETHEREAL)) {
            exhaustPile.push_back(id);
            logEvent("虚无：消耗「" + std::string(getCard(id).name) + "」");
        } else if (keywords.contains(CardKeywordEnum::RETAIN)) {
            retained.push_back(id);
        } else {
            discardPile.push_back(id);
        }
    }

    // 手牌统一清空，再把保留的牌放回去。
    // 这样 hand 的最终内容只由上面那次遍历决定：
    // 该烧的已经进了消耗堆，该弃的已经进了弃牌堆，
    // clear() 之后残留的任何牌都不可能再漏掉。
    if (hand.size() != retained.size()) logEvent("回合末移出手牌 " + std::to_string(hand.size() - retained.size()) + " 张");
    hand.clear();
    hand.insert(hand.end(), retained.begin(), retained.end());

    // 玩家侧的回合结束结算，和敌人 takeTurn 末尾的 tickBuffs(TURN_END) 对称。
    // 位置放在敌人行动之前：玩家主动出牌到此为止，后面发生的都属于敌人的回合。
    // 这样「回合结束获得格挡」这类效果能挡住紧接着打过来的这一轮攻击，
    // 和杀戮尖塔里「覆甲」的结算时机一致。
    playerRole.tickBuffs(BuffTimingEnum::TURN_END);

    // 敌人阶段分三步，每一步都遍历全体敌人：
    //   1. 清格挡 —— 必须在行动之前，否则敌人刚加的格挡会被自己清掉；
    //   2. 回合开始结算（中毒扣血），也要在行动之前；
    //   3. 依次执行意图。
    // 之所以拆成三个循环、而不是「每只敌人走完三步再换下一只」：
    // 「格挡」意图可以给别的站位加格挡，先全体清空再全体行动，那份格挡才留得住。
    //
    // 上界用快照而不是实时数量：第 3 步里可能有敌人召唤新单位，
    // 战场会因此变长，而新单位这一回合不该行动（它还没有意图）。
    const int spentBlock = std::max(0, boundaryBlock - playerRole.getBlock());
    if (spentBlock>0) logEvent("回合末缓存抵消 " + std::to_string(spentBlock));
    if (boundaryHealth > playerRole.getHealth())
        logEvent("回合末额度流失 " + std::to_string(boundaryHealth - playerRole.getHealth()));
    if (spentBlock>0 || boundaryHealth > playerRole.getHealth()) {
        lastEnemyActions.push_back({-1, boundaryHealth - playerRole.getHealth(), spentBlock, false,
                                    playerRole.getHealth(), playerRole.getBlock()});
    }
}

void Battle::resolveRound() {
    finishHand();
    if (isDefeated()) return;
    const std::size_t actingCount = field.getActingCount();

    for (std::size_t i = 0; i < actingCount; ++i) {
        Enemy& foe = field.getEnemyAt(static_cast<int>(i));
        if (!foe.isAlive()) continue;
        foe.clearBlock();
        const int before = foe.getHealth();
        foe.tickBuffs(BuffTimingEnum::TURN_START);
        if (before > foe.getHealth()) logEvent(foe.getName() + "：中毒流失 " + std::to_string(before - foe.getHealth()) + " 额度");
    }
    for (std::size_t i = 0; i < actingCount; ++i) {
        Enemy& foe = field.getEnemyAt(static_cast<int>(i));
        if (!foe.isAlive()) continue;
        logEvent(foe.getName() + "：" + describeIntent(static_cast<int>(i)));
        const int artifacts = playerRole.getBuffStacks(BuffTypeEnum::ARTIFACT);
        const int buffers = playerRole.getBuffStacks(BuffTypeEnum::BUFFER);
        const int hp = playerRole.getHealth(), block = playerRole.getBlock();
        const auto kind = foe.getCurrentIntent().getKind();
        const bool attack = kind == Intent::IntentTypeEnum::ATTACK || kind == Intent::IntentTypeEnum::ATTACK_AND_DEBUFF ||
            kind == Intent::IntentTypeEnum::ATTACK_AND_BUFF || kind == Intent::IntentTypeEnum::ATTACK_AND_ADD_CARD ||
            (kind == Intent::IntentTypeEnum::PRESSURE && (foe.getCurrentIntent().getSlot() == 3 || foe.getCurrentIntent().getSlot() == 7));
        foe.takeTurn(field);
        if (artifacts > playerRole.getBuffStacks(BuffTypeEnum::ARTIFACT)) logEvent("人工制品抵消负面状态");
        if (buffers > playerRole.getBuffStacks(BuffTypeEnum::BUFFER)) logEvent("缓冲抵消额度损失");
        lastEnemyActions.push_back({static_cast<int>(i), std::max(0, hp - playerRole.getHealth()),
                                    std::max(0, block - playerRole.getBlock()), attack,
                                    playerRole.getHealth(), playerRole.getBlock()});
        if (attack || hp != playerRole.getHealth())
            logEvent("缓存抵消 " + std::to_string(block - playerRole.getBlock()) +
                     "，额度减少 " + std::to_string(hp - playerRole.getHealth()));
        if (isDefeated()) break;
    }
    const auto expire = [this](BaseRole& role) {
        for (const auto& buff : role.getBuffs()) {
            if (getBuffInfo(buff.getType()).decays && buff.getStacks() == 1 &&
                !buff.freshStacks && role.hasBuff(buff.getType()))
                logEvent(role.getName() + "：" + getBuffInfo(buff.getType()).name + "已到期");
        }
        role.decayBuffs();
    };
    // 全部行动完毕后统一减层，语义是「一轮结束」。
    for (std::size_t i = 0; i < actingCount; ++i) {
        Enemy& foe = field.getEnemyAt(static_cast<int>(i));
        if (!foe.isAlive()) continue;
        expire(foe);
    }

    // 玩家层数也在这里减，位置在敌人行动之后：
    // 这样本轮敌人打过来时玩家的易伤还在，N 层正好覆盖 N 次攻击。
    expire(playerRole);
    if (partner) expire(partner->playerRole);

    // 敌人阶段也可能有单位阵亡：荆棘反伤、以及它自己身上的中毒。
    // 必须在 ++field.turn 之前结算——召唤物要赶上下一回合的掷意图，
    // 否则它会在场上白躺一整回合才有动作。
    field.resolveDeaths();

    if (!isOver()) {
        ++field.turn;
        if (partner) {
            partner->localField.turn = field.turn;
            partner->startTurn();
        }
        startTurn();
    }
}

/**
 * @brief 往指定区域加牌。
 * @details 逐张放：手牌每放一张都重新判断上限，满了就转进弃牌堆。
 *          另外三个区域（抽牌堆顶、弃牌堆）直接追加。
 * @note 只改本场战斗的四个容器，和全局卡组无关。
 */
void Battle::addCard(CardIdEnum card, CardZoneEnum zone, int count) {
    if (count <= 0) {
        return;
    }

    getCard(card);
    for (int i = 0; i < count; ++i) {
        logEvent("生成：「" + std::string(getCard(card).name) + "」");
        switch (zone) {
            case CardZoneEnum::DRAW_PILE_TOP:
                // 抽牌堆的「顶」是 back()——drawCards 就是从 back() 取的。
                drawPile.push_back(card);
                break;

            case CardZoneEnum::HAND:
                if (static_cast<int>(hand.size()) < MAX_HAND_SIZE) {
                    hand.push_back(card);
                } else {
                    // 手牌满了，这张进弃牌堆——不是丢掉。
                    // 否则「生成 3 张牌」在手牌满时会白亏 3 张。
                    discardPile.push_back(card);
                }
                break;

            case CardZoneEnum::DISCARD_PILE:
                discardPile.push_back(card);
                break;
        }
    }
}

/**
 * @brief 抽牌：一张一张抽。
 * @details 每抽一张都单独判断手牌上限。手牌满了的话，这张牌照样被抽出
 *          抽牌堆，只是放不进手牌，直接进弃牌堆——也就是「抽了，但没留住」。
 *          抽牌堆空了则把弃牌堆洗回来继续。
 * @note 为什么不「手牌满了就停」：那样牌会一直留在抽牌堆，抽牌效果等于
 *       被手牌上限吞掉了。按原版语义，抽牌效果是「抽 N 张」，手牌满了
 *       只是留不住，抽牌这个动作本身已经发生。
 */
void Battle::drawCards(int count) {
    for (int i = 0; i < count; ++i) {
        // 抽牌堆空了，把弃牌堆洗回来再继续。
        // 这一步必须在取牌之前：手牌满时抽到的牌会进弃牌堆，
        // 它有可能在同一轮抽牌里被重新洗回抽牌堆。
        if (drawPile.empty()) {
            if (!discardPile.empty()) logEvent("洗牌：弃牌堆返回抽牌堆");
            drawPile.swap(discardPile);
            std::shuffle(drawPile.begin(), drawPile.end(), randomEngine);
        }
        if (drawPile.empty()) {
            return;  // 两堆都空，抽不出来了
        }

        // 先把牌从抽牌堆取出来，再决定它去哪。
        const CardIdEnum drawn = drawPile.back();
        logEvent("抽牌：「" + std::string(getCard(drawn).name) + "」");
        drawPile.pop_back();

        if (static_cast<int>(hand.size()) >= MAX_HAND_SIZE) {
            // 手牌已满：这张牌确实被抽出来了，但放不进手牌，直接进弃牌堆。
            discardPile.push_back(drawn);
        } else {
            hand.push_back(drawn);
        }
    }
}

/**
 * @brief 开始新的一回合。
 * @details 先结算回合开始的 buff（中毒），再清除格挡、回满能量、抽牌。
 * @note 抽牌堆用尽时洗入弃牌堆。两堆均为空时停止抽牌。
 */
void Battle::startTurn() {
    firstSkill = false;
    turnFlags = 0;
    logEvent("第 " + std::to_string(field.turn) + " 回合");
    // 新回合从「零张牌」开始算。整场累计不清，那是跨回合的统计。
    if (!host) field.resetTurnCardCounts();

    // 中毒在这里扣血，且无视格挡，所以必须放在 clearBlock 之前——
    // 其实顺序不影响结果（中毒不看格挡），但语义上更清楚。
    const int previousHP = playerRole.getHealth();
    playerRole.tickBuffs(BuffTimingEnum::TURN_START);
    if (previousHP > playerRole.getHealth())
        lastEnemyActions.push_back({-1, previousHP - playerRole.getHealth(), 0, false,
                                    playerRole.getHealth(), playerRole.getBlock()});
    if (!playerRole.isAlive()) {
        return;  // 被中毒打死，不再抽牌
    }

    playerRole.clearBlock();
    playerRole.resetEnergy();
    playerRole.spendEnergy(std::min(playerRole.getEnergy(), field.nextEnergyLoss));
    if (!host) field.nextEnergyLoss = 0;
    if (field.sealedUntil && field.turn >= field.sealedUntil) {
        discardPile.insert(discardPile.end(), sealedPile.begin(), sealedPile.end());
        sealedPile.clear();
        if (!host) field.sealedUntil = 0;
        logEvent("封存解除：卡牌返回弃牌堆");
    }

    if (!host) rollEnemies();
    // 原来是无条件抽 5 张，手里有「保留」牌时会超过上限。
    // 换成 drawCards 后顺带把手牌上限也修了。
    drawCards(CARDS_PER_TURN);
    using Id = RelicIdEnum;
    const auto trigger = [this](Id id) {
        if (!relics.has(id)) return false;
        const auto& info = RELICS[static_cast<int>(id)];
        logEvent(std::string(info.name) + " · " + info.effect);
        return true;
    };
    if (field.turn == 1) {
        if (trigger(Id::CELL)) playerRole.gainEnergy(1);
        if (trigger(Id::INDEX)) drawCards(2);
        if (trigger(Id::SHELL)) playerRole.addBlock(7);
        if (trigger(Id::AMPLIFIER)) playerRole.addBuff(BuffTypeEnum::STRENGTH, 1);
        if (trigger(Id::LENS)) playerRole.addBuff(BuffTypeEnum::DEXTERITY, 1);
        if (trigger(Id::FILTER)) playerRole.addBuff(BuffTypeEnum::ARTIFACT, 1);
        if (trigger(Id::SPIKE)) playerRole.addBuff(BuffTypeEnum::THORNS, 2);
    } else {
        if (field.turn % 3 == 0 && trigger(Id::CLOCK)) playerRole.gainEnergy(1);
        if (trigger(Id::BUFFER)) playerRole.addBlock(2);
        if (field.turn % 2 == 0 && trigger(Id::PREFETCH)) drawCards(1);
    }
}

void Battle::rollEnemies() {
    // 复活排在掷意图之前：死掉但常驻「幻象」的单位（幻觉之眼）
    // 在这里满血站起来，同一回合就能正常拿到意图。
    // 先复活再遍历，也避免遍历时容器里的对象状态中途变化。
    for (std::size_t i = 0; i < field.getActingCount(); ++i) {
        Enemy& foe = field.getEnemyAt(static_cast<int>(i));
        if (!foe.isAlive() && foe.revivesOnDeath()) {
            foe.revive();
        }
    }

    // 每只存活敌人各自决定这一回合的意图。
    // 传的是站位号：战场稠密，站位号就是下标。
    // 站位决定起手（比特啃咬虫两只同时出场、蠕虫进程按奇偶错开）。
    for (std::size_t i = 0; i < field.getActingCount(); ++i) {
        Enemy& foe = field.getEnemyAt(static_cast<int>(i));
        if (!foe.isAlive()) continue;
        // 这里是动态绑定的调用点。foe 的静态类型为 Enemy&，运行时根据实际对象选择覆盖版本，引用还保留了每只怪物自己的历史。
        foe.rollIntent(field, static_cast<int>(i));
    }
}
