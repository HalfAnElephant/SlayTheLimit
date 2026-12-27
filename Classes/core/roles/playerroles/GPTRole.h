// Classes/core/roles/playerroles/GPTRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_GPT_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_GPT_ROLE_H

#include "core/roles/BaseRole.h"

// GPT 以 78 点生命进入战斗，静态图路径为空，显示时使用对应动画图集。
// 公有继承 BasePlayerRole，沿用玩家费用检查和角色受伤流程。final 固定具体身份，其他职业可以从共同基类独立派生。
// getSpritePath 末尾的 const 是虚函数签名的一部分，漏写时 override 会报错。getAnimationFile 返回的 const char* 还限制了对路径字符的写入。
/** @brief GPT 娘：78 血，玩家角色。 */
class GPTRole final : public BasePlayerRole {
   public:
    GPTRole();
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/GPT/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_GPT_ROLE_H
