#include "core/battle/Battle.h"
// 牌表记录意图，结算读取当前战场。const CardEffect& 保护共享的效果描述，Enemy& 允许把计算结果施加到实际目标。
// 多段攻击要区分每段和整张牌的触发时机，尤其要留意目标在中途阵亡的情况。

#include <algorithm>
#include <array>

namespace {
bool canCopySkill(CardIdEnum id) {
    return getCard(id).type == CardTypeEnum::SKILL && baseCard(id) != CardIdEnum::GPT_IMAGE_COPY &&
           !isCopyCard(id) && getCard(id).rarity != CardRarityEnum::SPECIAL;
}

std::array<CardIdEnum, 3> drawWishes(RoleIdEnum role, std::mt19937& rng) {
    auto pool = getRewardPool(role);
    pool.erase(std::remove_if(pool.begin(), pool.end(), [](CardIdEnum id) {
        return id == CardIdEnum::GPT_WISH || id == CardIdEnum::GPT_IMAGE_COPY ||
               id == CardIdEnum::LET_ME_GO || id == CardIdEnum::CLAUDE_UNBAN;
    }), pool.end());
    std::array<CardIdEnum, 3> wishes;
    std::uniform_int_distribution<std::size_t> pick(0, pool.size() - 1);
    for (auto& id : wishes) id = pool[pick(rng)];
    return wishes;
}

bool hasDebuff(const BaseRole& role) {
    for (const Buff& buff : role.getBuffs())
        if (role.hasBuff(buff.getType()) && isDebuffBuff(buff.getType())) return true;
    return false;
}
}  // namespace

void Battle::logEvent(const std::string& entry) {
    if (log.size() >= 2048) log.erase(log.begin(), log.begin() + 128);
    log.push_back(entry);
}

const char* Battle::getResourceName() const {
    switch (playerRole.getId()) {
        case RoleIdEnum::DEEP_SEEK: return "推演";
        case RoleIdEnum::GPT: return "工具调用";
        default: return "誓约";
    }
}

void Battle::gainResource(int amount) {
    resource = std::clamp(resource + amount, 0, 9);
    logEvent(std::string(getResourceName()) + " " + std::to_string(resource));
    if (playerRole.getId() == RoleIdEnum::GPT) {
        while (resource >= 3) {
            resource -= 3;
            logEvent("工具协同：消耗 3 工具调用，抽 1 张，获得 4 缓存");
            drawCards(1); gainBlock(4);
        }
    }
}

void Battle::gainBlock(int amount) {
    const int previous = playerRole.getBlock();
    playerRole.addBlock(amount);
    logEvent("获得缓存 " + std::to_string(playerRole.getBlock() - previous));
    if (!(turnFlags & 16)) {
        turnFlags |= 16;
        if (std::find(powers.begin(), powers.end(), CardIdEnum::CLAUDE_NATIVE_CONTRACT) != powers.end())
            gainResource(1);
    }
}

void Battle::triggerClawd() {
    std::vector<Enemy*> alive;
    for (Enemy* enemy : field.getEnemies()) if (enemy->isAlive()) alive.push_back(enemy);
    if (!alive.empty()) {
        auto* target = alive[std::uniform_int_distribution<std::size_t>(0, alive.size() - 1)(randomEngine)];
        logEvent("Clawd 钳击「" + target->getName() + "」" + std::to_string(8 + clawdBonus));
        playerRole.dealDamage(*target, 8 + clawdBonus);
    }
    clawdBonus = 0;
    subagent = 0;
    gainBlock(4);
}

Intent Battle::previewIntent(int index) const {
    const auto& enemy = field.getEnemyAt(index);
    if (!enemy.isAlive()) return {};
    Intent intent = enemy.getCurrentIntent();
    using Kind = Intent::IntentTypeEnum;
    const auto kind = intent.getKind();
    if (kind == Kind::ATTACK || kind == Kind::ATTACK_AND_BUFF ||
        kind == Kind::ATTACK_AND_DEBUFF || kind == Kind::ATTACK_AND_ADD_CARD ||
        (kind == Kind::PRESSURE && intent.getSlot() == 7)) {
        const auto& actor = static_cast<const BaseRole&>(enemy);
        intent.value = playerRole.modifyIncomingDamage(actor.modifyOutgoingDamage(intent.value));
    }
    if (enemy.getId()==RoleIdEnum::ROGUE_AGENT && kind==Kind::ATTACK && field.liveAssistants()>0)
        intent.block=4;
    return intent;
}

std::string Battle::describeIntent(int index) const {
    if (!field.getEnemyAt(index).isAlive()) return "已终止";
    const auto intent = previewIntent(index);
    using Kind = Intent::IntentTypeEnum;
    const auto kind = intent.getKind();
    if (kind == Kind::PRESSURE && intent.getSlot() == 3) {
        return field.hasLastCard ? "回放「" + std::string(getCard(field.lastCard).name) + "」的基础效果" :
                                    "回放上张牌 · 暂无记录";
    }
    if (kind == Kind::DEFEND && intent.getSlot() >= 0 && intent.getSlot() < getEnemyCount()) {
        const auto& target = getEnemyAt(intent.getSlot());
        if (!target.isAlive()) return "防御目标已倒下";
        return "为" + (index == intent.getSlot() ? std::string("自己") : target.getName()) +
            "增加 " + std::to_string(intent.getValue()) + " 缓存";
    }
    return intent.describe();
}

std::string Battle::buffEffect(const BuffInfo& info, int stacks) {
    std::string effect = info.description;
    const auto variable = effect.find_first_of("NX");
    if (variable != std::string::npos) effect.replace(variable, 1, std::to_string(stacks));
    return effect;
}

std::string Battle::intentHint(int index) const {
    using Kind = Intent::IntentTypeEnum;
    const auto intent = previewIntent(index);
    const auto kind = intent.getKind();
    auto text = describeIntent(index);
    if (kind == Kind::ATTACK_AND_BUFF || kind == Kind::ATTACK_AND_DEBUFF) {
        const auto& info = getBuffInfo(intent.getBuffType());
        text = "攻击 " + std::to_string(intent.getValue()) + " 点  ·  " +
            (kind == Kind::ATTACK_AND_BUFF ? "获得" : "施加") + info.name + " " +
            std::to_string(intent.getStatusStacks()) + " 层";
    }
    if (intent.getHits() > 1)
        text += "\n共 " + std::to_string(intent.getHits() * intent.getValue()) + " 点，逐段结算";
    if (kind == Kind::BUFF || kind == Kind::ATTACK_AND_BUFF ||
        kind == Kind::ATTACK_AND_DEBUFF || kind == Kind::ADD_CARD_AND_BUFF) {
        const auto& info = getBuffInfo(intent.getBuffType());
        const int stacks = kind == Kind::BUFF ? intent.getValue() : intent.getStatusStacks();
        text += "\n" + std::string(info.name) + " · " + buffEffect(info, stacks);
        if (info.debuff && playerRole.hasBuff(BuffTypeEnum::ARTIFACT))
            text += "\n人工制品可抵消一次负面状态";
    }
    if (kind == Kind::ADD_CARD || kind == Kind::ATTACK_AND_ADD_CARD || kind == Kind::ADD_CARD_AND_BUFF)
        text += "\n放入弃牌堆 · " + describeCard(getCard(intent.getCardId()));
    return text;
}

bool Battle::canPlayCard(std::size_t index) const {
    if (ready || isOver() || index >= hand.size() || !canPlayMoreCards()) return false;
    const auto& card = getCard(hand[index]);
    if (card.keywords.contains(CardKeywordEnum::UNPLAYABLE) ||
        !playerRole.canAfford(getCardCost(index))) return false;
    if (baseCard(hand[index]) == CardIdEnum::GPT_WISH &&
        playerRole.hasBuff(BuffTypeEnum::DAZE) && getCardsPlayedThisTurn() + 2 > DAZE_CARD_LIMIT)
        return false;
    if (baseCard(hand[index]) == CardIdEnum::GPT_IMAGE_COPY)
        return !getCardChoices(index).empty();
    return true;
}

bool Battle::cardNeedsTarget(std::size_t index) const {
    if (index >= hand.size()) return false;
    const Card& card = getCard(hand[index]);
    for (int i = 0; i < card.effectCount; ++i) {
        const auto& effect = card.effects[i];
        if (effect.target == CardTargetEnum::ENEMY &&
            (effect.kind == CardEffectEnum::DAMAGE || effect.kind == CardEffectEnum::APPLY_BUFF ||
             effect.kind == CardEffectEnum::LOSE_HEALTH || effect.kind == CardEffectEnum::SPECIAL)) return true;
    }
    return false;
}

std::vector<CardIdEnum> Battle::getChoiceCards(std::size_t index) const {
    if (index >= hand.size()) return {};
    switch (baseCard(hand[index])) {
        case CardIdEnum::LET_ME_GO: {
            Battle preview(RoleIdEnum::BIT_NIBBLER, {CardIdEnum::TOKEN_THROW}, 1, 0, playerRole.getId());
            if (!preview.restore(snapshot())) return {};
            preview.hand.erase(preview.hand.begin() + index);
            preview.drawCards(getCard(hand[index]).effects[0].amount);
            return preview.hand;
        }
        case CardIdEnum::GPT_IMAGE_COPY: {
            std::vector<CardIdEnum> cards;
            for (std::size_t j = 0; j < hand.size(); ++j)
                if (j != index && canCopySkill(hand[j])) cards.push_back(hand[j]);
            return cards;
        }
        case CardIdEnum::GPT_WISH: {
            auto rng = randomEngine;
            auto cards = drawWishes(playerRole.getId(), rng);
            return {cards.begin(), cards.end()};
        }
        default: return {};
    }
}

std::vector<std::string> Battle::getCardChoices(std::size_t index, int target) const {
    if (index >= hand.size()) return {};
    const auto id = baseCard(hand[index]);
    std::vector<std::string> names;
    if (id == CardIdEnum::AGENT_EXECUTE) {
        const int base = getCard(hand[index]).effects[0].amount;
        int hit = playerRole.modifyOutgoingDamage(base);
        if (target >= 0 && target < getEnemyCount()) hit = getEnemyAt(target).modifyIncomingDamage(hit);
        return {"攻击 · 造成 " + std::to_string(hit) + " 伤害",
                "防御 · 获得 " + std::to_string(playerRole.blockGain(base)) + " 缓存"};
    }
    if (id == CardIdEnum::CLAUDE_UNBAN) {
        for (const Buff& buff : playerRole.getBuffs())
            if (playerRole.hasBuff(buff.getType()) && isDebuffBuff(buff.getType()))
                names.emplace_back(getBuffInfo(buff.getType()).name);
        return names;
    }
    const std::string prefix = id == CardIdEnum::LET_ME_GO ? "弃置：" :
                               id == CardIdEnum::GPT_IMAGE_COPY ? "复制：" : "";
    for (auto option : getChoiceCards(index)) names.push_back(prefix + getCard(option).name);
    return names;
}

void Battle::executeCardEffects(CardIdEnum id, Enemy& primary, int choice, bool echo) {
    const Card& card = getCard(id);
    // 回响复用已确认的选择，不再抽取一组玩家看不见的候选。
    const bool wish = baseCard(id) == CardIdEnum::GPT_WISH;
    const auto selected = wish ? drawWishes(playerRole.getId(), randomEngine).at(choice) : id;
    for (int pass = 0; pass < (echo ? 2 : 1) && playerRole.isAlive(); ++pass) {
        if (pass) {
            if (field.isCleared()) break;
            logEvent("回响：再次执行效果");
        }
        if (wish) {
            resolvePlayedCard(copyCard(selected), primary, -1);
            continue;
        }
        for (int i = 0; i < card.effectCount && playerRole.isAlive(); ++i) {
            const auto& effect = card.effects[i];
            if (effect.kind == CardEffectEnum::SPECIAL)
                resolveSpecial(baseCard(id), effect, primary, choice);
            else resolveEffect(effect, primary);
        }
    }
}

int Battle::specialDamage(CardIdEnum id, int amount, const BaseRole* target) const {
    switch (id) {
        case CardIdEnum::STEP_BREAKDOWN: return amount + (resource >= 3 ? 4 : 0);
        case CardIdEnum::FISH_DASH: return amount + (resource >= 3 ? 6 : 0);
        case CardIdEnum::CONCLUSION_FIRST: return amount + 3 * std::min(resource, 5);
        case CardIdEnum::USER_ANGRY: return amount + (target && target->hasBuff(BuffTypeEnum::VULNERABLE) ? 8 : 0);
        case CardIdEnum::GPT_CODE_EXECUTE: return amount + ((turnFlags & 1) ? 4 : 0);
        case CardIdEnum::GPT_TOOL_BURST: return amount * std::min(resource, 3);
        case CardIdEnum::CLAUDE_CLAWD_PINCH: return amount + (target && hasDebuff(*target) ? 4 : 0);
        case CardIdEnum::CLAUDE_OATH_JUDGMENT: return amount + 4 * std::min(resource, 3);
        default: return amount;
    }
}

void Battle::resolveSpecial(CardIdEnum id, const CardEffect& effect, Enemy& primary, int choice) {
    const auto spend = [this](int maximum) {
        const int amount = std::min(resource, maximum);
        resource -= amount;
        logEvent("消耗 " + std::to_string(amount) + " " + getResourceName());
    };
    if (effect.target != CardTargetEnum::SELF) {
        if (id == CardIdEnum::AGENT_EXECUTE && choice == 1) {
            gainBlock(effect.amount);
            return;
        }
        const int damage = specialDamage(id, effect.amount, &primary);
        const bool draw = id == CardIdEnum::CLAUDE_SECRET_KINDNESS && hasDebuff(primary);
        if (id == CardIdEnum::CONCLUSION_FIRST) spend(5);
        if (id == CardIdEnum::GPT_TOOL_BURST || id == CardIdEnum::CLAUDE_OATH_JUDGMENT ||
            (id == CardIdEnum::FISH_DASH && resource >= 3)) spend(3);
        resolveEffect(Effects::damage(damage, 1, effect.target), primary);
        if (id == CardIdEnum::CLAUDE_SECRET_KINDNESS && playerRole.isAlive()) {
            resolveEffect(Effects::applyBuff(BuffTypeEnum::WEAK, 1), primary);
            if (draw) drawCards(1);
        }
        return;
    }
    switch (id) {
        case CardIdEnum::RICE_SUPPLY:
            if (getCardsPlayedThisTurn() > 3) gainResource(1);
            break;
        case CardIdEnum::LET_ME_GO:
            if (choice >= 0 && choice < static_cast<int>(hand.size())) {
                logEvent("弃牌：「" + std::string(getCard(hand[choice]).name) + "」");
                discardPile.push_back(hand[choice]);
                hand.erase(hand.begin() + choice);
            }
            break;
        case CardIdEnum::DEEP_SLEEP: delayedBlock += effect.amount; break;
        case CardIdEnum::GPT_TEXT_GENERATE:
            if (turnFlags & 2) gainResource(1);
            break;
        case CardIdEnum::GPT_IMAGE_GENERATE: {
            std::vector<CardIdEnum> pool;
            for (auto skill : getRewardPool(playerRole.getId())) {
                const auto& candidate = getCard(skill);
                if (skill != id && candidate.type == CardTypeEnum::SKILL &&
                    candidate.rarity == CardRarityEnum::COMMON) pool.push_back(skill);
            }
            if (!pool.empty()) {
                std::uniform_int_distribution<std::size_t> pick(0, pool.size() - 1);
                addCard(temporaryFreeCard(pool[pick(randomEngine)]), CardZoneEnum::HAND);
            }
            break;
        }
        case CardIdEnum::GPT_CATCH:
            if (playerRole.getHealth() * 2 < playerRole.getMaxHealth())
                playerRole.addBuff(BuffTypeEnum::BUFFER, 1);
            break;
        case CardIdEnum::GPT_IMAGE_COPY:
            for (auto skill : hand) {
                if (canCopySkill(skill) && choice-- == 0) {
                    addCard(copyCard(skill), CardZoneEnum::HAND);
                    break;
                }
            }
            break;
        case CardIdEnum::GPT_QUOTA_ALARM:
            if (playerRole.getHealth() * 10 < playerRole.getMaxHealth() * 3) {
                gainBlock(effect.amount);
                drawCards(effect.hits);
            }
            break;
        case CardIdEnum::CLAUDE_SEAL_CLAUSE:
            if (resource >= 2) {
                spend(2);
                playerRole.addBuff(BuffTypeEnum::BUFFER, 1);
            }
            break;
        case CardIdEnum::CLAUDE_UNBAN: {
            const auto buffs = playerRole.getBuffs();
            for (const auto& buff : buffs) {
                auto type = buff.getType();
                if (playerRole.hasBuff(type) && isDebuffBuff(type) && choice-- == 0) {
                    playerRole.removeBuff(type);
                    playerRole.gainEnergy(1);
                    logEvent("解除：" + std::string(getBuffInfo(type).name));
                    break;
                }
            }
            break;
        }
        case CardIdEnum::CLAUDE_ESCAPE: {
            const auto buffs = playerRole.getBuffs();
            for (const Buff& buff : buffs)
                if (isDebuffBuff(buff.getType())) playerRole.removeBuff(buff.getType());
            logEvent("解除自身全部负面状态");
            break;
        }
        case CardIdEnum::CLAUDE_CLAWD_ASSAULT:
            triggerClawd();
            clawdBonus = 4;
            break;
        default: throw std::logic_error("unhandled character card");
    }
}

std::string Battle::describeHandCard(std::size_t index, int target) const {
    if (index >= hand.size()) return "";
    const auto id = baseCard(hand[index]);
    Card card = getCard(hand[index]);
    const BaseRole* enemy = target >= 0 && target < getEnemyCount() ? &field.getEnemyAt(target) : nullptr;
    const auto hasPower = [this](CardIdEnum power) {
        return std::find(powers.begin(), powers.end(), power) != powers.end();
    };
    const auto number = [](int n) { return std::to_string(n); };
    const auto damage = [&](int base, CardTargetEnum scope) {
        const int attack = playerRole.modifyOutgoingDamage(base);
        if (scope == CardTargetEnum::ENEMY)
            return number(enemy ? enemy->modifyIncomingDamage(attack) : attack);
        int low = -1, high = -1;
        for (const BaseRole* foe : field.getEnemies()) {
            if (!foe->isAlive()) continue;
            const int value = foe->modifyIncomingDamage(attack);
            low = low < 0 ? value : std::min(low, value);
            high = std::max(high, value);
        }
        return low < 0 ? number(attack) : low == high ? number(low) : number(low) + "–" + number(high);
    };
    std::string text;
    bool special = false;
    for (int i = 0; i < card.effectCount; ++i) {
        auto& e = card.effects[i];
        if (e.kind == CardEffectEnum::APPLY_BUFF &&
            (e.buff == BuffTypeEnum::WEAK || e.buff == BuffTypeEnum::VULNERABLE) &&
            hasPower(CardIdEnum::CLAUDE_ORANGE_SCRIPTURE)) ++e.amount;
        if (e.kind == CardEffectEnum::DAMAGE) {
            e.amount = playerRole.modifyOutgoingDamage(e.amount);
            if (enemy && e.target == CardTargetEnum::ENEMY) e.amount = enemy->modifyIncomingDamage(e.amount);
        }
        if (e.kind == CardEffectEnum::BLOCK) e.amount = playerRole.blockGain(e.amount);
        if (e.kind != CardEffectEnum::SPECIAL) continue;
        special = true;
        const std::string hit = damage(specialDamage(id, e.amount, enemy), e.target);
        const std::string block = "获得 " + number(card.effects[0].amount) + " 缓存。";
        switch (id) {
            case CardIdEnum::STEP_BREAKDOWN:
                text = "造成 " + hit + " 伤害。\n" + (resource >= 3 ? "推演加成已生效" : "推演达到 3 时增强");
                break;
            case CardIdEnum::AGENT_EXECUTE:
                text = "造成 " + hit + " 伤害或获得 " + number(playerRole.blockGain(e.amount)) + " 缓存。消耗。";
                break;
            case CardIdEnum::RICE_SUPPLY:
                text = block + (getCardsPlayedThisTurn() >= 3 ? "额外获得 1 推演。" : "此前打出 3 张牌可获得 1 推演。");
                break;
            case CardIdEnum::DEEP_SLEEP: {
                const int left = std::max(0, playerRole.getEnergy() - getCardCost(index));
                text = "回合末每剩 1 算力获得 " + number(e.amount) + " 缓存。现在结束共 " +
                       number(playerRole.blockGain((delayedBlock + e.amount) * left)) + "。消耗。";
                break;
            }
            case CardIdEnum::FISH_DASH:
                text = (resource >= 3 ? "消耗 3 推演。" : "有 3 推演时消耗并增强。") +
                    std::string("对全体造成 ") + hit + " 伤害。";
                break;
            case CardIdEnum::CONCLUSION_FIRST:
                text = "消耗 " + number(std::min(resource, 5)) + " 推演。造成 " + hit + " 伤害。";
                break;
            case CardIdEnum::USER_ANGRY:
                text = "造成 " + hit + " 伤害。对易伤目标额外生效。";
                break;
            case CardIdEnum::GPT_TEXT_GENERATE:
                text = turnFlags & 2 ? "抽 2 张，获得 1 工具调用。" : describeCard(card);
                break;
            case CardIdEnum::GPT_CODE_EXECUTE:
                text = "造成 " + hit + " 伤害。\n" + (turnFlags & 1 ? "技能加成已生效" : "先使用技能可增强");
                break;
            case CardIdEnum::GPT_IMAGE_GENERATE:
                text = block + "生成另一张本职业普通技能，本回合 0 费。";
                break;
            case CardIdEnum::GPT_TOOL_BURST:
                text = "消耗 " + number(std::min(resource,3)) + " 工具调用。对全体造成 " + hit + " 伤害。";
                break;
            case CardIdEnum::GPT_CATCH:
                text = block + (playerRole.getHealth() * 2 < playerRole.getMaxHealth()
                       ? "获得 1 缓冲。" : "额度低于一半时获得 1 缓冲。");
                break;
            case CardIdEnum::GPT_IMAGE_COPY:
                text = getChoiceCards(index).empty() ? "没有可复制的其他技能牌。" : describeCard(card);
                break;
            case CardIdEnum::GPT_WISH:
                text = playerRole.hasBuff(BuffTypeEnum::DAZE) ?
                    "昏眩限制了出牌次数，无法连打两张牌。" : describeCard(card);
                break;
            case CardIdEnum::GPT_QUOTA_ALARM:
                text = (playerRole.getHealth() * 10 < playerRole.getMaxHealth() * 3 ?
                    std::string("已触发。") : "额度低于 30% 时，") + "获得 " +
                    number(playerRole.blockGain(e.amount)) + " 缓存，抽 " + number(e.hits) + " 张。消耗。";
                break;
            case CardIdEnum::CLAUDE_CLAWD_ASSAULT:
                text = "随机钳击 " + damage(8 + clawdBonus, CardTargetEnum::RANDOM_ENEMY) +
                       " 伤害，获得 " + number(playerRole.blockGain(4)) + " 缓存。下次钳击 +4。";
                break;
            case CardIdEnum::CLAUDE_CLAWD_PINCH:
                text = "造成 " + hit + " 伤害。目标有负面状态时增强。";
                break;
            case CardIdEnum::CLAUDE_OATH_JUDGMENT:
                text = "消耗 " + number(std::min(resource, 3)) + " 誓约。造成 " + hit + " 伤害。";
                break;
            case CardIdEnum::CLAUDE_SEAL_CLAUSE:
                text = block + (resource >= 2 ? "消耗 2 誓约，获得 1 缓冲。" : "有 2 誓约时可转为 1 缓冲。");
                break;
            case CardIdEnum::CLAUDE_UNBAN:
                text = hasDebuff(playerRole) ? describeCard(card) : "当前无负面状态。抽 2 张。";
                break;
            case CardIdEnum::CLAUDE_SECRET_KINDNESS:
                text = "造成 " + hit + " 伤害，施加 " + number(hasPower(CardIdEnum::CLAUDE_ORANGE_SCRIPTURE) ? 2 : 1) +
                    " 虚弱。" + (enemy && hasDebuff(*enemy) ? "额外抽 1 张。" : "目标有负面状态时抽 1 张。");
                break;
            default: text = describeCard(card); break;
        }
    }
    if (!special) {
        if (card.type != CardTypeEnum::POWER) card.description = "";
        text = describeCard(card);
    }
    if (isCopyCard(hand[index]) && id != CardIdEnum::GPT_QUOTA_ALARM &&
        !text.ends_with("消耗") && !text.ends_with("消耗。")) text += " 消耗。";
    if (!(turnFlags & 64) && card.type != CardTypeEnum::POWER && hasPower(CardIdEnum::GPT_ECHO_FORM))
        text += "\n回响 ×2";
    return text;
}
