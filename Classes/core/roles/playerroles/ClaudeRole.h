// Classes/core/roles/playerroles/ClaudeRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_CLAUDE_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_CLAUDE_ROLE_H

#include "core/roles/BaseRole.h"

// Claude 的初始生命为 82，静态路径留空，动画资源由 getAnimationFile 提供。
// 公有继承 BasePlayerRole，沿用玩家费用检查和角色受伤流程。final 固定具体身份，其他职业可以从共同基类独立派生。
// getSpritePath 末尾的 const 是虚函数签名的一部分，漏写时 override 会报错。getAnimationFile 返回的 const char* 还限制了对路径字符的写入。
/** @brief Claude 娘：82 血，玩家角色。 */
class ClaudeRole final : public BasePlayerRole {
   public:
    ClaudeRole();
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/Claude/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_CLAUDE_ROLE_H
