// Classes/core/roles/playerroles/DeepSeekRole.h
#ifndef SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_DEEP_SEEK_ROLE_H
#define SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_DEEP_SEEK_ROLE_H

#include "core/roles/BaseRole.h"

// DeepSeek 的初始生命为 72，同时提供静态图和动画图集的路径。
// 公有继承 BasePlayerRole，沿用玩家费用检查和角色受伤流程。final 固定具体身份，其他职业可以从共同基类独立派生。
// getSpritePath 末尾的 const 是虚函数签名的一部分，漏写时 override 会报错。getAnimationFile 返回的 const char* 还限制了对路径字符的写入。
/** @brief DeepS 娘：72 血，玩家角色。 */
class DeepSeekRole final : public BasePlayerRole {
   public:
    DeepSeekRole();
    std::string getSpritePath() const override;
    const char* getAnimationFile() const override {
        return "characters/DeepSeek/sheets/animations.plist";
    }
};

#endif  // SLAY_THE_LIMIT_CORE_ROLES_PLAYERROLES_DEEP_SEEK_ROLE_H
