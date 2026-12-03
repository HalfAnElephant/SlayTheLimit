#include "core/battle/Battle.h"

#include <algorithm>

/**
 * @brief Battle 类的构造函数。
 * @details 洗好初始牌组后立即开始首回合。
 */
Battle::Battle(RoleIdEnum enemyId)
    : Battle(enemyId,
             createStarterDeck(),
             createRole(RoleIdEnum::DEEP_SEEK)->getMaxHealth()) {}

std::vector<CardIdEnum> Battle::createStarterDeck() {
    // shortcut: 原型牌组使用八张基础牌，接入角色专属牌后换成正式牌组。
    std::vector<CardIdEnum> deck(4, CardIdEnum::TOKEN_THROW);
    deck.insert(deck.end(), 4, CardIdEnum::ANALYZE_AND_DEFEND);
    return deck;
}

Battle::Battle(RoleIdEnum enemyId,
               const std::vector<CardIdEnum>& deck,
               int startingHealth)
    : enemy(createRole(enemyId)), drawPile(deck) {
    if (!enemyRole || deck.empty() || startingHealth <= 0) {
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
 * @brief 尝试使用手牌中的卡牌。
 * @param handIndex 手牌索引，表示要使用的卡牌在手牌中的位置。
 * @return 如果成功使用卡牌，返回 true；否则返回 false。
 * @details 战斗已结束、索引越界或能量不足时，出牌失败。
 */
bool Battle::tryPlayCard(std::size_t handIndex) {
    if (isOver() || handIndex >= hand.size()) {
        return false;
    }

    const CardIdEnum id = hand[handIndex];
    const Card& card = getCard(id);

    // 不可打出的状态牌（伤口一类）先挡住。
    // 必须放在扣费之前，否则玩家点一下就先掉了能量。
    if (card.keywords.contains(CardKeywordEnum::UNPLAYABLE)) {
        return false;
    }

    if (!playerRole.spendEnergy(card.cost)) {
        return false;  // 如果玩家没有足够的能量，出牌失败
    }

    hand.erase(hand.begin() + handIndex);  // 使用手牌
    switch (card.effect) {
        case CardEffectEnum::DAMAGE:
            // 走 dealDamage 而不是 enemy->takeDamage：
            // 玩家的力量/虚弱、敌人的易伤/格挡都会在这一句里自动结算。
            playerRole.dealDamage(*enemy, card.amount);
            break;
        case CardEffectEnum::BLOCK:
            playerRole.addBlock(card.amount);
            break;
        case CardEffectEnum::NOTHING:
            // 「黏液」：占手牌、吃能量，什么都不做。
            break;
    }
    // 打出后去哪，由标签决定：
    //   带「消耗」的牌进消耗堆，本场战斗不再回到任何牌堆；
    //   其余牌照旧进弃牌堆，洗牌后还能再抽到。
    if (card.keywords.contains(CardKeywordEnum::EXHAUST)) {
        exhaustPile.push_back(id);
    } else {
        discardPile.push_back(id);
    }
    return true;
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
    for (Enemy* foe : field.enemies) {
        if (foe == nullptr || !foe->isAlive()) continue;
        foe->clearBlock();
        foe->tickBuffs(BuffTimingEnum::TURN_START);
    }
    for (Enemy* foe : field.enemies) {
        if (foe == nullptr || !foe->isAlive()) continue;
        foe->takeTurn(field);
    }
    // 全部行动完毕后统一减层，语义是「一轮结束」。
    for (Enemy* foe : field.enemies) {
        if (foe == nullptr || !foe->isAlive()) continue;
        foe->decayBuffs();
    }

    // 玩家层数也在这里减，位置在敌人行动之后：
    // 这样本轮敌人打过来时玩家的易伤还在，N 层正好覆盖 N 次攻击。
    playerRole.decayBuffs();

    if (playerRole.isAlive()) {
        ++field.turn;
        startTurn();
    }
}

/**
 * @brief 开始新的一回合。
 * @details 先结算回合开始的 buff（中毒），再清除格挡、回满能量、抽牌。
 * @note 抽牌堆用尽时洗入弃牌堆。两堆均为空时停止抽牌。
 */
void Battle::startTurn() {
    // 中毒在这里扣血，且无视格挡，所以必须放在 clearBlock 之前——
    // 其实顺序不影响结果（中毒不看格挡），但语义上更清楚。
    playerRole.tickBuffs(BuffTimingEnum::TURN_START);
    if (!playerRole.isAlive()) {
        return;  // 被中毒打死，不再抽牌
    }

    playerRole.clearBlock();
    playerRole.resetEnergy();
    // 每只存活敌人各自决定这一回合的意图。
    // 传下标是因为有的怪物按站位决定起手（比特啃咬虫两只同时出场时）。
    for (std::size_t i = 0; i < field.enemies.size(); ++i) {
        Enemy* foe = field.enemies[i];
        if (foe == nullptr || !foe->isAlive()) continue;
        foe->rollIntent(field, static_cast<int>(i));
    }
    for (int drawn = 0; drawn < CARDS_PER_TURN; ++drawn) {
        if (drawPile.empty()) {
            drawPile.swap(discardPile);
            std::shuffle(drawPile.begin(), drawPile.end(), randomEngine);
        }
        if (drawPile.empty()) {
            break;
        }
        hand.push_back(drawPile.back());
        drawPile.pop_back();
    }
}
