#pragma once

#include "save/SaveData.h"

// @brief 存档的磁盘读写。

class SaveStore {
    public:
    static bool isSaved();
    static bool load(SaveData& out);
    static bool save(const SaveData& data);
    static void clear();
};