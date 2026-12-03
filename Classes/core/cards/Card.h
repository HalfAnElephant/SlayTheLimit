#pragma once

enum class CardIdEnum {
    TOKEN_THROW,
    ANALYZE_AND_DEFEND,
    SLIME,  // 「黏液」：敌人洗入弃牌堆的状态牌
};

enum class CardEffectEnum {
    DAMAGE,
    BLOCK,
    NOTHING,  // 没有效果，目前只有「黏液」用
};

class Card {
   public:
    const char* name;
    const char* imagePath;
    int cost;
    CardEffectEnum effect;
    int amount;
};

const Card& getCard(CardIdEnum id);
