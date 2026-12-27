#include "storage/SaveStore.h"
// isSaved 检查键里有没有内容，status 还会调用解析器。读取失败时区分存储不可用和数据损坏，避免误删本来仍能恢复的进度。

#include "cocos2d.h"

namespace{
    constexpr const char* kSaveKey = "slay_the_limit_save";

    // UserDefault::getInstance() 在存档文件创建失败时会返回 nullptr
    // （目录无写权限、磁盘满、内存不足都会走到这条路径）。
    // 缓存一次失败，避免每次调用都重试建文件。
    bool storageUnavailable = false;

    cocos2d::UserDefault* store() {
        if (storageUnavailable) {
            return nullptr;
        }
        auto* instance = cocos2d::UserDefault::getInstance();
        if (instance == nullptr) {
            storageUnavailable = true;
            cocos2d::log("SaveStore: UserDefault unavailable, saving disabled");
        }
        return instance;
    }
}//namespace

bool SaveStore::isSaved() {
    auto* instance = store();
    if (instance == nullptr) {
        return false;//没有存储就没有存档
    }
    return instance->getStringForKey(kSaveKey, "").size() > 0;//读键的大小，空串=> 没有存档
}

SaveStatusEnum SaveStore::status(SaveData& out) {
    auto* instance = store();
    if (!instance) return SaveStatusEnum::UNAVAILABLE;
    return SaveData::parse(instance->getStringForKey(kSaveKey, ""), out);
}

bool SaveStore::load(SaveData& out) {
    return status(out) == SaveStatusEnum::OK;
}

bool SaveStore::save(const SaveData& data){
    auto* instance = store();
    if (instance == nullptr) {
        return false;
    }
    instance->setStringForKey(kSaveKey, data.serialize());
    instance->flush();//提前强制写入在文件，防止直接关游戏丢档
    return true;
}

void SaveStore::clear(){
    auto* instance = store();
    if (instance == nullptr) {
        return;
    }
    instance->setStringForKey(kSaveKey, "");
    instance->flush();//提前强制清空文件
}
