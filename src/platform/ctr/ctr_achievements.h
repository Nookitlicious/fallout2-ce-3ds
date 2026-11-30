#pragma once
#ifdef __3DS__
#include "ctr_achievements_state.h"
#include "ctr_mod_profiles.h"
#include "critter.h"
#include "combat.h"
#include "display_monitor.h"
#include "game.h"
#include "game_vars.h"
#include "inventory.h"
#include "item.h"
#include "map.h"
#include "object.h"
#include "party_member.h"
#include "stat.h"
#include "skill.h"
#include "worldmap.h"
#include "input.h"
#include "ctr_gfx.h"
#include "ctr_input.h"
namespace fallout { namespace ctr_ach {
inline Ledger ledger;
inline bool loaded=false, nextB=false, storageError=false;
inline unsigned int lastScan=0,lastWrite=0;
inline constexpr const char* pathA="sdmc:/3ds/fallout2/achievements-vanilla.a";
inline constexpr const char* pathB="sdmc:/3ds/fallout2/achievements-vanilla.b";
inline char notification[96]={};
// Queue each newly unlocked ID once. Time advances only while gameplay is visible.
inline std::array<int,Count> toastQueue{};
inline int toastHead=0,toastCount=0;
inline unsigned toastElapsed=0,toastTick=0;
inline bool toastVisible=false;
// Collection availability is independent of whether new progress is tracked.
inline bool collectionAvailable(){return !ctrModProfileActive();}
inline bool supported(){return collectionAvailable()&&ctrAdvancedControls().achievements;}
inline bool notificationsEnabled(){const auto v=ctrAdvancedControls();return v.achievements&&v.achievementNotifications;}
inline void clearToasts(){toastHead=toastCount=0;toastElapsed=toastTick=0;toastVisible=false;notification[0]='\0';}
inline void queueToast(int id){
    if(!notificationsEnabled()||id<0||id>=Count||toastCount>=Count)return;
    for(int i=0;i<toastCount;++i)if(toastQueue[(toastHead+i)%Count]==id)return;
    toastQueue[(toastHead+toastCount)%Count]=id;++toastCount;
    if(toastCount==1){toastElapsed=0;toastVisible=false;}
    ctr_gfx_invalidate();
}
inline int updateToast(bool visible,unsigned now){
    if(!notificationsEnabled()){clearToasts();return -1;}
    if(!visible||ctrModProfileActive()){toastVisible=false;return -1;}
    if(!toastCount){toastVisible=false;return -1;}
    if(toastVisible)toastElapsed+=std::min(now-toastTick,4000u);
    toastTick=now;toastVisible=true;
    if(toastElapsed>=4000u){toastHead=(toastHead+1)%Count;--toastCount;toastElapsed=0;}
    if(!toastCount){toastVisible=false;return -1;}
    return toastQueue[toastHead];
}
inline void load(){
    if(loaded)return;loaded=true;
    Ledger a,b;const bool av=a.read(pathA),bv=b.read(pathB);
    if(av)ledger=a;if(bv)ledger.read(pathB);
    if(supported()&&ledger.completePlatinum(static_cast<long long>(std::time(nullptr))))ledger.dirty=true;
    // Normal alternating writes are monotonic: the newer slot dominates.
    // Overwrite the older slot so a failed write leaves the newest valid one.
    int scoreA=0,scoreB=0;for(int i=0;i<Count;++i){scoreA+=a.entries[i].best;scoreB+=b.entries[i].best;}
    nextB=av&&(!bv||scoreA>=scoreB);
}
inline void flush(){if(!loaded||!ledger.dirty)return;lastWrite=getTicks();const char* path=nextB?pathB:pathA;Ledger check;if(ledger.write(path)&&check.read(path)){nextB=!nextB;ledger.dirty=false;storageError=false;}else storageError=true;}
inline void announce(int count,int last,bool imported){
    if(count<=0||!notificationsEnabled())return;
    if(imported||count>1)std::snprintf(notification,sizeof(notification),"%d achievements unlocked",count);
    else std::snprintf(notification,sizeof(notification),"%s",defs[last].name);
    if(imported){char message[96];std::snprintf(message,sizeof(message),"Achievements synced: %d unlocked.",count);displayMonitorAddMessage(message);}
    else {char message[128];std::snprintf(message,sizeof(message),"Achievement: %s",notification);displayMonitorAddMessage(message);}
    ctr_gfx_invalidate();
}
// Only new activity contributes to counters that the original save never recorded.
inline void event(int id,int delta=1){
    if(!supported()||!gDude||id<0||id>=Platinum||delta<=0)return;
    load();const auto stamp=static_cast<long long>(std::time(nullptr));
    int count=ledger.observe(id,ledger.entries[id].best+std::min(delta,defs[id].target),stamp)?1:0;
    if(count)queueToast(id);
    int last=id;if(ledger.completePlatinum(stamp)){++count;last=Platinum;queueToast(Platinum);}
    if(count||(ledger.dirty&&getTicks()-lastWrite>=10000u))flush();
    if(count)announce(count,last,false);
}
inline void collectTypes(Object* owner,std::array<int,100>& ids,int& n,int depth=0){
    if(!owner||depth>=16||n>=100)return;
    const auto& inv=owner->data.inventory;
    for(int i=0;i<inv.length&&n<100;++i){auto* item=inv.items[i].item;
        if(!item||inv.items[i].quantity<=0||PID_TYPE(item->pid)!=OBJ_TYPE_ITEM)continue;
        if(std::find(ids.begin(),ids.begin()+n,item->pid)==ids.begin()+n)ids[n++]=item->pid;
        if(itemGetType(item)==ITEM_TYPE_CONTAINER)collectTypes(item,ids,n,depth+1);
    }
}
inline int recordedKills(){int n=0;for(int i=0;i<KILL_TYPE_COUNT;++i)n+=std::max(0,std::min(500,killsGetByType(i)));return n;}
inline void scan(bool imported=false){
    if(!supported()||!gDude)return;
    load();const auto now=getTicks();
    if(!imported&&now-lastScan<500u)return;
    lastScan=now;
    int count=0,last=0;const auto stamp=static_cast<long long>(std::time(nullptr));
    auto add=[&](int id,int value){if(ledger.observe(id,value,stamp)){++count;last=id;queueToast(id);}};
    int cities=0,visitedOutside=0;
    // Count the original named major cities only, not random encounters.
    for(int i=CITY_ARROYO;i<=CITY_ENCLAVE;++i){if(wmAreaIsKnown(i))++cities;if(i!=CITY_ARROYO&&wmAreaVisitedState(i)>=2)++visitedOutside;}
    // Village/bridge or a visited town is evidence of having passed the trials.
    const int map=mapGetCurrentMap();
    add(Trial,map==MAP_ARROYO_VILLAGE||map==MAP_ARROYO_BRIDGE||map==MAP_ARROYO_WILDERNESS||visitedOutside>0);
    add(LeaveArroyo,visitedOutside>0);
    const int kills=recordedKills();
    add(FirstBlood,kills);add(Warrior,kills);add(Wanderer,cities);add(Traveler,cities);
    const int level=pcGetStat(PC_STAT_LEVEL);add(Level5,level);add(Level10,level);add(Level20,level);add(Level30,level);
    add(Speech,skillGetValue(gDude,SKILL_SPEECH));add(Doctor,skillGetValue(gDude,SKILL_DOCTOR));add(Repair,skillGetValue(gDude,SKILL_REPAIR));
    add(Money,itemGetTotalCaps(gDude));
    auto var=[](int i){return i>=0&&i<gGameGlobalVarsLength?gameGetGlobalVar(i):0;};
    add(Car,var(GVAR_PLAYER_GOT_CAR)>0);
    // Dogmeat base PID and six level-up variants from party.txt.
    bool hasDog=false;for(int pid=16777558;pid<=16777564;++pid){auto* dog=partyMemberFindByPid(pid);if(dog&&!critterIsDead(dog))hasDog=true;}add(Dogmeat,hasDog);
    add(Party,std::max(0,_getPartyMemberCount()-1));
    auto* armor=critterGetArmor(gDude);add(Armor,armor&&(armor->pid==PROTO_ID_ADVANCED_POWER_ARMOR||armor->pid==PROTO_ID_ADVANCED_POWER_ARMOR_MK_II));
    add(Geck,objectGetCarriedQuantityByPid(gDude,366)>0||var(GVAR_VAULT13_FOUND_GECK)>0);
    add(Vic,var(GVAR_FIND_VIC)==2);
    const int plant=var(GVAR_VAULT_GECKO_PLANT);
    add(GeckoPlant,plant==9||(plant>=12&&plant<=15));
    add(Citizen,var(GVAR_VAULT_CITIZENSHIP)==1);
    add(Vault13,wmAreaIsKnown(CITY_VAULT_13));
    add(Navarro,map==MAP_NAVARRO_ENTRANCE||wmAreaVisitedState(CITY_NAVARRO)>=2);
    add(Tanker,(map>=MAP_ENCLAVE_DETENTION&&map<=MAP_ENCLAVE_TRAP_ROOM)||wmAreaVisitedState(CITY_ENCLAVE)>=2);
    add(Rats,killsGetByType(KILL_TYPE_RAT));add(Deathclaws,killsGetByType(KILL_TYPE_DEATH_CLAW));add(Apocalypse,kills);
    int skills=0;for(int i=0;i<SKILL_COUNT;++i)skills+=skillGetValue(gDude,i)>=100;add(FiveSkills,skills);
    int bestStat=0;for(int i=STAT_STRENGTH;i<=STAT_LUCK;++i)bestStat=std::max(bestStat,critterGetBaseStat(gDude,i));add(Special10,bestStat);
    add(Millionaire,itemGetTotalCaps(gDude));
    if(!critterIsDead(gDude)&&critterGetHitPoints(gDude)>0)add(Radiation,critterGetRadiation(gDude));
    if(!ledger.unlocked(Collector)){std::array<int,100> ids{};int n=0;collectTypes(gDude,ids,n);add(Collector,n);}
    add(MadeMan,var(GVAR_NEW_RENO_MADE_MAN)>0);add(Boxer,var(GVAR_NEW_RENO_HAS_REP_PRIZEFIGHTER)>0);
    add(Bridge,map==MAP_SPECIAL_RND_BRIDGE||wmAreaIsKnown(CITY_SPECIAL_ENCOUNTER_MONTY_PYTHON_BRIDGE));
    add(Cafe,map==MAP_SPECIAL_RND_CAFE||wmAreaIsKnown(CITY_SPECIAL_ENCOUNTER_CAFE_OF_BROKEN_DREAMS));
    add(Shuttle,map==MAP_SPECIAL_RND_SHUTTLE||wmAreaIsKnown(CITY_SPECIAL_ENCOUNTER_FEDERATION_SHUTTLE));
    add(Head,map==MAP_SPECIAL_RND_HEAD||wmAreaIsKnown(CITY_SPECIAL_ENCOUNTER_BIG_HEAD));
    add(Guardian,map==MAP_SPECIAL_RND_GUARDIAN||var(GVAR_ENTERED_GUARDIAN)>0||wmAreaIsKnown(CITY_SPECIAL_ENCOUNTER_GUARDIAN_OF_FOREVER));
    add(Pacifist,level>=10&&kills==0);
    if(ledger.completePlatinum(stamp)){++count;last=Platinum;queueToast(Platinum);}
    if(count||imported||(ledger.dirty&&now-lastWrite>=10000u))flush();
    announce(count,last,imported);
}
inline void finishStory(){if(!supported()||!gDude)return;load();const auto stamp=static_cast<long long>(std::time(nullptr));int count=0,last=Ending;
    if(ledger.observe(Ending,1,stamp)){++count;queueToast(Ending);}
    if(_getPartyMemberCount()<=1&&ledger.observe(Solo,1,stamp)){++count;last=Solo;queueToast(Solo);}
    if(ledger.completePlatinum(stamp)){++count;last=Platinum;queueToast(Platinum);}
    if(count){flush();announce(count,last,false);}
}
}}
#endif
