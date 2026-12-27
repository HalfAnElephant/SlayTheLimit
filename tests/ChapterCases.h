#pragma once
// 章节用例把怪物编号和实际行为联系起来。固定输入后再比较意图与阶段，有助于区分工厂选错类型和具体招式实现错误。

#include "core/battle/Battle.h"

#include <set>

// 在阶段刚切换、随从阵亡和连续出牌时保存，覆盖按整回合检查容易跳过的边界。
inline void runChapterCases() {
    using R=RoleIdEnum;
    using C=CardIdEnum;
    using K=Intent::IntentTypeEnum;
    const auto deck=Battle::createStarterDeck(R::DEEP_SEEK);
    {
        std::set<std::string> animationFiles;
        for (int i=0; i<getMonsterCount(); ++i) {
            auto enemy=createRole(toRoleId(getMonsterAt(i).id));
            const std::string path=enemy->getAnimationFile();
            require(path.ends_with("/sheets/animations.plist") && animationFiles.insert(path).second,
                    "every enemy has its own animation set");
        }
    }
    {
        Battle volley(EncounterIdEnum::INKLETS,deck,72,29,R::DEEP_SEEK);
        volley.getPlayer().addBlock(5);
        volley.endTurn();
        const auto& actions=volley.getLastEnemyActions();
        require(actions.size()==3 && actions[0].healthAfter==72 && actions[0].blockAfter==2 &&
                actions[1].healthAfter==68 && actions[1].blockAfter==0 &&
                actions[2].healthAfter==65 && actions[2].healthAfter==volley.getPlayer().getHealth(),
                "each hit carries its own health and block before the next enemy acts");
    }
    {
        Battle infection(R::BIT_NIBBLER,deck,72,3,R::DEEP_SEEK);
        infection.getPlayer().addBlock(7);
        infection.addCard(C::INFECTION,CardZoneEnum::HAND);
        infection.endTurn();
        const auto& actions=infection.getLastEnemyActions();
        require(actions.size()==2 && actions[0].index==-1 && actions[0].blockLost==3 &&
                actions[0].blockAfter==4 && actions[0].healthAfter==72 && actions[1].healthAfter==64,
                "infection spends block visibly before the enemy moves");
        Battle fatal(R::BIT_NIBBLER,deck,2,3,R::DEEP_SEEK);
        fatal.addCard(C::INFECTION,CardZoneEnum::HAND);
        fatal.endTurn();
        require(fatal.isOver() && fatal.getLastEnemyActions().size()==1 &&
                fatal.getLastEnemyActions()[0].healthAfter==0, "fatal infection prevents enemy action");
    }
    for (auto id:{R::GATEKEEPER,R::CURATOR,R::QUOTA_AUDITOR,R::THE_LIMIT}) {
        Battle played(id,deck,72,29,R::DEEP_SEEK);
        const int phases=id==R::THE_LIMIT?3:2;
        for(int phase=2;phase<=phases;++phase) {
            auto& boss=played.getEnemyAt(0);
            boss.loseHealth(boss.getMaxHealth()/phases);
            const auto state=boss.getAIState();
            require(state[0]==phase && boss.getCurrentIntent().getKind()==K::STUN,"phase begins with one stun");
            const int counter=id==R::QUOTA_AUDITOR?7:id==R::THE_LIMIT&&phase==3?5:-1;
            require(state[2]==counter,"correct countdown on phase transition");
            auto snapshot=played.snapshot();
            Battle resumed(id,deck,72,62,R::DEEP_SEEK);
            require(resumed.restore(snapshot)&&resumed.snapshot()==snapshot,"restore boss at exact phase transition");
            played.endTurn();resumed.endTurn();
            require(resumed.snapshot()==played.snapshot()&&played.getEnemyAt(0).getAIState()[2]==counter,
                    "stunned turn does not consume countdown, random sequence restored");
            if (counter<0) continue;
            resumed.getPlayer().addBuff(BuffTypeEnum::BUFFER,99);
            for (int left=counter;left>0;--left) {
                require(resumed.getEnemyAt(0).getAIState()[2]==left,"count only active turns");
                resumed.endTurn();
            }
            auto intent=resumed.previewIntent(0);
            require(intent.getKind()==K::PRESSURE && intent.getSlot()==4,"terminal action telegraphed");
            resumed.endTurn();
            require(!resumed.getPlayer().isAlive(),"termination bypasses buffer");
        }
    }
    {
        Battle rogue(R::ROGUE_AGENT,deck,72,13,R::DEEP_SEEK);
        rogue.endTurn();
        require(rogue.getEnemyCount()==2&&rogue.getEnemyAt(1).isMinion()&&
            rogue.getEnemyAt(1).getId()==R::MINI_AGENT,"agent summons a small assistant");
        require(rogue.previewIntent(0).getBlock()==4,"living assistant grants block");
        rogue.getEnemyAt(1).loseHealth(12);
        require(rogue.previewIntent(0).getBlock()==0,"destroying assistant removes predicted block");
        rogue.endTurn();
        require(rogue.getEnemyAt(0).getBlock()==0&&rogue.getEnemyCount()==2&&
            rogue.getEnemyAt(1).isAlive(),"assistant returns after block window without adding a slot");
        rogue.endTurn();
        require(rogue.getEnemyCount()==3&&rogue.getEnemyAt(0).getBlock()==4,"two assistant limit");
        rogue.getEnemyAt(0).loseHealth(95);
        require(rogue.isOver(),"assistants do not prolong a finished battle");
    }
    {
        Battle leech(R::TOKEN_LEECH,deck,72,37,R::DEEP_SEEK);
        auto& enemy=leech.getEnemyAt(0);
        enemy.loseHealth(15);
        const int hp=enemy.getHealth();
        leech.endTurn();
        leech.getPlayer().addBuff(BuffTypeEnum::BUFFER,1);
        leech.endTurn();
        require(enemy.getHealth()==hp,"absorbed health loss cannot heal the leech");
        leech.endTurn();
        require(enemy.getHealth()==hp+3,"leech heals actual quota loss");
    }
    {
        Battle judge(R::MEMORY_JUDGE,deck,72,13,R::DEEP_SEEK);
        const auto play=[&](C id) {
            const auto index=judge.getHand().size();
            judge.getPlayer().gainEnergy(3);
            judge.addCard(id,CardZoneEnum::HAND);
            require(judge.tryPlayCard(index),"judge test card playable");
        };
        play(C::ANALYZE_AND_DEFEND);
        const auto checkpoint=judge.snapshot();
        play(C::DEEP_THOUGHT);
        require(judge.getEnemyAt(0).getBlock()==6,"different skills count for judge defence");
        require(judge.restore(checkpoint),"restore partial skill counter");
        play(C::ANALYZE_AND_DEFEND);
        require(judge.getEnemyAt(0).getBlock()==9,"repeated skill adds resistance plus skill pair bonus");
        play(C::ANALYZE_AND_DEFEND);
        require(judge.getEnemyAt(0).getBlock()==15,"repeated card resistance grows");
        play(C::TOKEN_THROW);
        require(judge.getEnemyAt(0).getBlock()==0,"change type breaks resistance");
    }
    {
        Battle group(EncounterIdEnum::LONE_NIBBIT,deck,72,1126,R::DEEP_SEEK);
        auto& actor=group.getEnemyAt(0);
        const auto raw=actor.getCurrentIntent().getValue();
        actor.addBuff(BuffTypeEnum::STRENGTH,2);
        actor.addBuff(BuffTypeEnum::WEAK,2);
        group.getPlayer().addBuff(BuffTypeEnum::VULNERABLE,2);
        const auto preview=group.previewIntent(0);
        const auto hp=group.getPlayer().getHealth();
        require(actor.getCurrentIntent().getValue()==raw,"preview must leave the base intent immutable");
        group.endTurn();
        require(hp-group.getPlayer().getHealth()==preview.getValue()*preview.getHits(),"icon matches resolved attack");
    }
}
