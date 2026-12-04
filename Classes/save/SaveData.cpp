#include "save/SaveData.h"

#include <map>
#include <sstream>

namespace {
    //@brief 整数数组拼成 "1,2,3"。空数组返回 "-"
    
    std::string joinInts(const std::vector<int>& values) {
        if(values.empty()){
            return "-";
        }
        std::string out;
        for(std::size_t i = 0; i < values.size(); ++i){
            if(i != 0){
                out += ",";
            }
            out += std::to_string(values[i]);
        }
        return out;
    }

    //@brief 字符串拆成整数数组。空字符串返回空数组
    std::vector<int> splitInts(const std::string& text) {
        std::vector<int> out;
        if(text.empty() || text == "-"){
            return out;
        }
        std::istringstream iss(text);
        std::string ch;
        while(std::getline(iss,ch,',')){
            out.push_back(std::stoi(ch));
        }
        return out;
    }

}//namespace

std::string SaveData::serialize() const{
    std::vector<int> deckInts;
    deckInts.reserve(deck.size());
    for (const auto id : deck) {
        deckInts.push_back(static_cast<int>(id));
    }

    std::ostringstream oss;
    oss << "save.position=" << static_cast<int>(position) << '\n'
        << "save.seed=" << seed << '\n'
        << "save.random=" << randomState << '\n'
        << "save.chapter=" << chapter << '\n'
        << "save.maxHealth=" << maxHealth << '\n'
        << "save.health=" << health << '\n'
        << "save.credits=" << credits << '\n'
        << "save.deck="
        << joinInts(deckInts) << '\n'
        << "save.route=" << joinInts(route) << '\n'
        << "save.seenEvents=" << joinInts(seenEvents) << '\n'
        << "save.roomKinds=" << joinInts(roomKinds) << '\n'
        << "save.roomNext=" << joinInts(roomNext) << '\n'
        << "save.revealed=" << joinInts(revealedRooms) << '\n'
        << "save.pendingFloor=" << pendingFloor << '\n'
        << "save.pendingLane=" << pendingLane << '\n'
        << "save.finished=" << (isFinished ? 1 : 0) << '\n'
        << "save.lost=" << (isLost ? 1 : 0) << '\n';
    return oss.str();
}

/*@brief 反序列化。将字符串解析成 SaveData 对象
*@param text 序列化的字符串
*@param out 输出的 SaveData 对象
*/
bool SaveData::deserialize(const std::string& text, SaveData& out){
    try {
        //将序列化的text按行拆分成键值对表
        std::map<std::string, std::string> values;
        std::istringstream iss(text);//拆成行
        std::string line;
        while(std::getline(iss, line)){
            const auto stop = line.find('=');
            if(stop != std::string::npos){
                const auto key = line.substr(0, stop);
                const auto value = line.substr(stop + 1);
                values[key] = value;
            }

        }
        //@brief 读int值，如果没有找到对应的键，或者值为空，则返回默认值
        auto readInt = [&values](const std::string& key, int deFault)  {
            const auto it = values.find(key);
            if (it == values.end() || it->second.empty()) {
                    return deFault;//如果没有找到对应的键，或者值为空，则返回默认值
                }
            return std::stoi(it->second);
        };
        //@brief 读字符串值，如果没有找到对应的键，或者值为空，则返回默认值
        auto readText = [&values](const std::string& key, const std::string& deFault) {
            const auto it = values.find(key);
            if (it == values.end() || it->second.empty()) {
                return deFault;//如果没有找到对应的键，或者值为空，则返回默认值
            }
            return it->second;
        };
        //@brief 读 uint32 值。种子来自 std::random_device，会超过 INT_MAX，
        //       用 std::stoi 会抛 out_of_range，所以单独走 stoul。
        auto readUint32 = [&values](const std::string& key, std::uint32_t deFault) {
            const auto it = values.find(key);
            if (it == values.end() || it->second.empty()) {
                return deFault;
            }
            return static_cast<std::uint32_t>(std::stoul(it->second));
        };

        out.position = static_cast<SavePositionEnum>(readInt("save.position", 0));
        out.seed = readUint32("save.seed", 0);
        out.randomState = readText("save.random", "");
        out.chapter = readInt("save.chapter", 0);
        out.maxHealth = readInt("save.maxHealth", 0);
        out.health = readInt("save.health", 0);
        out.credits = readInt("save.credits", 0);
        out.deck.clear();
        for (const int v : splitInts(readText("save.deck", ""))) {
            out.deck.push_back(static_cast<CardIdEnum>(v));
        }
        out.route = splitInts(readText("save.route", ""));
        out.seenEvents = splitInts(readText("save.seenEvents", ""));
        out.roomKinds = splitInts(readText("save.roomKinds", ""));
        out.roomNext = splitInts(readText("save.roomNext", ""));
        out.revealedRooms = splitInts(readText("save.revealed", ""));
        out.pendingFloor = readInt("save.pendingFloor", -1);
        out.pendingLane = readInt("save.pendingLane", -1);
        out.isFinished = static_cast<bool>(readInt("save.finished", 0));
        out.isLost = static_cast<bool>(readInt("save.lost", 0));
        return true;       
    } 
    catch (...) {
        // std::stoi 遇到非法输入会抛异常。。
        return false;
    }
    
}