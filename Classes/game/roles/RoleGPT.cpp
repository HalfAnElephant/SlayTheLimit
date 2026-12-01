#include "RoleGPT.h"

RoleGPT::RoleGPT()
    : Role(RoleID::GPT,
           "GPT 娘",
           72,
           {Card(TokenThrow), Card(TokenThrow), Card(TokenThrow),
            Card(TokenThrow), Card(AnalyzeAndDefend), Card(AnalyzeAndDefend),
            Card(AnalyzeAndDefend), Card(AnalyzeAndDefend), Card(DeepThought),
            Card(DelegateTask)}) {
    this->aniPaths[AnimationType::Idle] = "characters/GPT/idle.png";
    this->aniPaths[AnimationType::Attack] = "characters/GPT/attack.png";
    this->aniPaths[AnimationType::Skill] = "characters/GPT/skill.png";
    this->aniPaths[AnimationType::Hurt] = "characters/GPT/hurt.png";
    this->aniPaths[AnimationType::Die] = "characters/GPT/die.png";
}

const char* RoleGPT::getSpritePath() const {
    return "characters/GPT/gpt.png";
}
