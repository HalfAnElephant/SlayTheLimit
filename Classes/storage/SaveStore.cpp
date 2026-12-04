#include "storage/SaveStore.h"

#include "cocos2d.h"

namespace{
    constexpr const char* kSaveKey = "slay_the_limit_save";
}//namespace

bool SaveStore::isSaved() {
    return cocos2d::UserDefault::getInstance()->getStringForKey(kSaveKey, "").size() > 0;//读键的大小，空串=> 没有存档
}

bool SaveStore::load(SaveData& out){
    const std::string text = cocos2d::UserDefault::getInstance()->getStringForKey(kSaveKey, "");
    if (text.empty()) {
        return false;
    }
    return SaveData::deserialize(text, out);
}

bool SaveStore::save(const SaveData& data){
    const std::string text = data.serialize();
    cocos2d::UserDefault::getInstance()->setStringForKey(kSaveKey, text);
    cocos2d::UserDefault::getInstance()->flush();//提前强制写入在文件，防止直接关游戏丢档
    return true;
}

void SaveStore::clear(){
    cocos2d::UserDefault::getInstance()->setStringForKey(kSaveKey, "");
    cocos2d::UserDefault::getInstance()->flush();//提前强制清空文件
}