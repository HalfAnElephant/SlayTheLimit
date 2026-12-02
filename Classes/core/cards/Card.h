#pragma once

enum class CardIdEnum { TOKEN_THROW, ANALYZE_AND_DEFEND };
enum class CardEffectEnum { DAMAGE, BLOCK };

class Card {
   public:
    const char* name;
    const char* imagePath;
    int cost;
    CardEffectEnum effect;
    int amount;
};

const Card& getCard(CardIdEnum id);
