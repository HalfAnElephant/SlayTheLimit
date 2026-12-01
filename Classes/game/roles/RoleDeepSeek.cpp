#include "RoleDeepSeek.h"

RoleDeepSeek::RoleDeepSeek()
    : Role(RoleID::DeepSeek,
           "DeepS 娘",
           72,
           {Card(TokenThrow), Card(TokenThrow), Card(TokenThrow),
            Card(TokenThrow), Card(AnalyzeAndDefend), Card(AnalyzeAndDefend),
            Card(AnalyzeAndDefend), Card(AnalyzeAndDefend), Card(DeepThought),
            Card(DelegateTask)}) {}

const char* RoleDeepSeek::getSpritePath() const {
    return "characters/DeepSeek/deepseek.png";
}
