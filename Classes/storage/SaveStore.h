#pragma once

#include "save/SaveData.h"

// @brief 存档的磁盘读写。

// 静态函数封装读写入口，调用者无需持有一个长期存在的存储对象。SaveData 只描述内容，存储位置由这一层决定。
// save 的 const SaveData& 避免复制且不能通过它修改进度。load 的 SaveData& 需要写回结果，调用方应先检查返回值。
// status 可区分缺失、损坏或版本不兼容，避免把所有读取失败都当作首次游玩。
class SaveStore {
    public:
    static bool isSaved();
    static SaveStatusEnum status(SaveData& out);
    static bool load(SaveData& out);
    static bool save(const SaveData& data);
    static void clear();
};