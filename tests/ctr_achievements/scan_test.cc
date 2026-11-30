#include "platform/ctr/ctr_achievements.h"
#include <cassert>
#include <filesystem>
namespace fallout {
Object player{},dog{},armor{},*gDude=&player;std::array<Object,100> items{};std::array<InventoryItem,100> inv{};
int gGameGlobalVarsLength=1000;
static bool mod=false, all=false;static int lvl=1,loc=0,skill=0,kills=0,cash=0,car=0,party=1,geck=0,mapid=MAP_ARROYO_TEMPLE,rad=0,base=5;static unsigned tick=1000;
static ctr_advanced::Values preferences;static int messages=0;
ctr_advanced::Values ctrAdvancedControls(){return preferences;}
bool ctrModProfileActive(){return mod;}
unsigned int getTicks(){return tick;}
void ctr_gfx_invalidate(){}
void displayMonitorAddMessage(char*){++messages;}
bool wmAreaIsKnown(int i){return i<loc||(all&&i>=CITY_SPECIAL_ENCOUNTER_WHALE&&i<=CITY_SPECIAL_ENCOUNTER_GUARDIAN_OF_FOREVER);}
int wmAreaVisitedState(int i){return i<loc?2:0;}
int mapGetCurrentMap(){return mapid;}
int killsGetByType(int i){return i==KILL_TYPE_MAN?kills:all&&i==KILL_TYPE_RAT?25:all&&i==KILL_TYPE_DEATH_CLAW?10:0;}
int pcGetStat(int){return lvl;}
int skillGetValue(Object*,int){return skill;}
int itemGetTotalCaps(Object*){return cash;}
int gameGetGlobalVar(int v){if(v==GVAR_PLAYER_GOT_CAR)return car;if(!all)return 0;switch(v){case GVAR_FIND_VIC:return 2;case GVAR_VAULT_GECKO_PLANT:return 9;case GVAR_VAULT_CITIZENSHIP:case GVAR_NEW_RENO_MADE_MAN:case GVAR_NEW_RENO_HAS_REP_PRIZEFIGHTER:case GVAR_ENTERED_GUARDIAN:return 1;default:return 0;}}
Object* partyMemberFindByPid(int p){return party>=4&&p==16777564?&dog:nullptr;}
bool critterIsDead(Object*){return false;}
int _getPartyMemberCount(){return party;}
Object* critterGetArmor(Object*){return armor.pid?&armor:nullptr;}
int objectGetCarriedQuantityByPid(Object*,int){return geck;}
int critterGetBaseStat(Object*,int){return base;}
int critterGetHitPoints(Object*){return 10;}
int critterGetRadiation(Object*){return rad;}
int itemGetType(Object*){return ITEM_TYPE_MISC;}
}
int main(){using namespace fallout;using namespace fallout::ctr_ach;
    std::filesystem::create_directories("sdmc:/3ds/fallout2");
    scan(true);assert(ledger.total()==0);
    preferences.achievements=false;mapid=MAP_ARROYO_VILLAGE;scan(true);event(Rounds,10);finishStory();assert(ledger.total()==0&&ledger.entries[Rounds].best==0&&collectionAvailable());
    preferences.achievements=true;preferences.achievementNotifications=false;
    scan(true);assert(ledger.total()==1&&toastCount==0&&messages==0);
    preferences.achievementNotifications=true;queueToast(Trial);assert(toastCount==1);
    preferences.achievementNotifications=false;assert(updateToast(true,tick)==-1&&toastCount==0);
    preferences.achievementNotifications=true;queueToast(Trial); // restore queue expected by original test
    preferences.achievements=false;assert(!supported()&&collectionAvailable()&&ledger.unlocked(Trial));
    const int beforeMessages=messages;
    event(Rounds,500);scan(true);finishStory();assert(ledger.total()==1&&messages==beforeMessages&&ledger.entries[Rounds].best==0);
    preferences.achievements=true;

    mapid=MAP_ARROYO_VILLAGE;scan(true);assert(ledger.total()==1);
    lvl=10;scan(true);assert(ledger.unlocked(Pacifist));
    lvl=30;loc=17;skill=150;kills=500;cash=1000000;car=1;party=4;geck=1;armor.pid=PROTO_ID_ADVANCED_POWER_ARMOR;rad=500;base=10;all=true;
    for(int i=0;i<100;++i){items[i].pid=i+1;inv[i].item=&items[i];inv[i].quantity=1;}
    player.data.inventory.length=100;player.data.inventory.capacity=100;player.data.inventory.items=inv.data();
    mod=true;int old=ledger.total();scan(true);event(Rounds,500);finishStory();assert(ledger.total()==old);
    mod=false;scan(true);
    for(int i=0;i<Platinum;++i)if(!ledger.unlocked(i)&&i!=Ending&&i!=Rounds&&i!=Criticals&&i!=UnarmedKills&&i!=OneShot&&i!=OneHP&&i!=Steals&&i!=Solo){printf("Missing %d %s\n",i,defs[i].name);return 1;}
    assert(!ledger.unlocked(Platinum));
    event(Rounds,250);assert(ledger.entries[Rounds].best==250);event(Rounds,250);event(Criticals,50);event(UnarmedKills,25);event(OneShot);event(OneHP);event(Steals,25);assert(ledger.total()==47);
    finishStory();assert(ledger.total()==48);party=1;finishStory();assert(ledger.total()==50);
    assert(toastCount==Count);
    std::array<bool,Count> seen{};
    int id=updateToast(true,tick);assert(id>=0);assert(updateToast(false,tick+500)==-1);
    tick+=10000;assert(updateToast(true,tick)==id);
    for(int i=0;i<Count;++i){id=updateToast(true,tick);assert(id>=0&&id<Count&&!seen[id]);seen[id]=true;tick+=4000;}
    assert(updateToast(true,tick)==-1&&toastCount==0);
    lvl=1;loc=0;skill=0;kills=0;cash=0;car=0;party=1;geck=0;armor.pid=0;all=false;scan(true);assert(ledger.total()==50);
    Ledger r;assert(r.read(pathA)||r.read(pathB));r.read(pathA);r.read(pathB);assert(r.total()==50);
    std::puts("PASS: mocked engine scanner, all 50 unlocks, event thresholds, mod isolation, retroactive scan, popup, reload and persistent ledger");}
