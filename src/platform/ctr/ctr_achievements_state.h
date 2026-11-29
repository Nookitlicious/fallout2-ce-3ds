#pragma once
#include <algorithm>
#include <array>
#include <cstdio>
#include <ctime>
#include <string>

namespace fallout { namespace ctr_ach {
constexpr int LegacyCount = 20;
constexpr int Count = 50;
// Stable IDs: append only; never reorder after a release.
enum Id { Trial, LeaveArroyo, FirstBlood, Wanderer, Level5, Speech, Doctor, Repair,
    Level10, Level20, Level30, Money, Car, Dogmeat, Party, Armor, Traveler, Warrior, Geck, Ending,
    Vic, GeckoPlant, Citizen, Vault13, Navarro, Tanker, Rats, Rounds, Criticals,
    UnarmedKills, Deathclaws, OneShot, OneHP, Apocalypse, Steals, FiveSkills,
    Special10, Millionaire, Radiation, Collector, MadeMan, Boxer, Bridge, Cafe,
    Shuttle, Head, Guardian, Solo, Pacifist, Platinum };
static_assert(Platinum + 1 == Count, "achievement count");
struct Definition { const char* name; const char* description; const char* rank; int target; bool secret; };
inline constexpr Definition defs[Count] = {
    {"The Chosen One","Complete the Temple of Trials.","BRONZE",1,false},
    {"Goodbye, Arroyo","Leave your home village.","BRONZE",1,false},
    {"First Blood","Record your first kill.","BRONZE",1,false},
    {"Wasteland Wanderer","Discover five locations.","BRONZE",5,false},
    {"Getting Stronger","Reach level 5.","BRONZE",5,false},
    {"Smooth Talker","Reach 100% Speech.","BRONZE",100,false},
    {"Doctor's Orders","Reach 100% Doctor.","BRONZE",100,false},
    {"Master Mechanic","Reach 150% Repair.","SILVER",150,false},
    {"Experienced Survivor","Reach level 10.","BRONZE",10,false},
    {"Wasteland Veteran","Reach level 20.","SILVER",20,false},
    {"Living Legend","Reach level 30.","GOLD",30,false},
    {"Made of Money","Carry $10,000.","SILVER",10000,false},
    {"Road Warrior","Acquire the Highwayman.","SILVER",1,false},
    {"Man's Best Friend","Recruit Dogmeat.","SILVER",1,false},
    {"Strength in Numbers","Have three companions at once.","SILVER",3,false},
    {"Walking Tank","Equip Advanced Power Armor.","SILVER",1,false},
    {"World Traveler","Discover 15 locations.","GOLD",15,false},
    {"Wasteland Warrior","Record 100 kills.","SILVER",100,false},
    {"Garden of Eden","Obtain the G.E.C.K.","SILVER",1,true},
    {"The Chosen Legend","Complete Fallout 2.","GOLD",1,true},
    {"A Man Named Vic","Meet Vic in the Den.","BRONZE",1,false},
    {"A Better Tomorrow","Repair Gecko's power plant.","SILVER",1,false},
    {"Citizen of Tomorrow","Become a Vault City citizen.","SILVER",1,false},
    {"Back to Our Roots","Discover Vault 13.","SILVER",1,false},
    {"Behind Enemy Lines","Visit Navarro.","SILVER",1,false},
    {"All Aboard","Reach the Enclave oil rig.","GOLD",1,true},
    {"Pest Control","Record 25 rat kills.","BRONZE",25,false},
    {"Trigger Happy","Spend 500 rounds of ammunition.","BRONZE",500,false},
    {"Critical Thinking","Land 50 critical hits.","SILVER",50,false},
    {"Bare Knuckles","Defeat 25 foes with unarmed attacks.","SILVER",25,false},
    {"Deathclaw Hunter","Record 10 deathclaw kills.","SILVER",10,false},
    {"One Shot, One Kill","Defeat a full-health foe in one attack.","SILVER",1,false},
    {"Not Today","Exit combat alive with 1 HP.","SILVER",1,false},
    {"Walking Apocalypse","Record 500 kills.","GOLD",500,false},
    {"Pocket Picker","Steal items successfully 25 times.","SILVER",25,false},
    {"Jack of All Trades","Reach 100% in five skills at once.","GOLD",5,false},
    {"Maximum Potential","Reach 10 in a base SPECIAL stat.","SILVER",10,false},
    {"Wasteland Millionaire","Carry $1,000,000.","GOLD",1000000,false},
    {"Glowing Personality","Be alive with 500 radiation points.","SILVER",500,false},
    {"The Collector","Carry 100 distinct item types at once.","GOLD",100,false},
    {"Made Man","Become a New Reno Made Man.","SILVER",1,true},
    {"The Italian Stallion","Earn New Reno prizefighter reputation.","GOLD",1,true},
    {"What Is Your Quest?","Discover the Bridgekeeper encounter.","SILVER",1,true},
    {"Broken Dreams","Discover the Cafe of Broken Dreams.","SILVER",1,true},
    {"Live Long and Prosper","Discover the crashed Federation shuttle.","SILVER",1,true},
    {"Rock Solid","Discover the talking stone head.","SILVER",1,true},
    {"Time Traveler","Discover the Guardian of Forever.","GOLD",1,true},
    {"Against All Odds","Finish the story with no active companions.","GOLD",1,true},
    {"The Pacifist","Reach level 10 with zero recorded kills.","GOLD",1,true},
    {"Master of the Wasteland","Unlock the other 49 achievements.","PLATINUM",49,false},
};
struct Entry { int best=0; long long date=0; };
struct Ledger {
    std::array<Entry,Count> entries{};
    bool dirty=false;
    bool observe(int id,int value,long long now) {
        if(id<0||id>=Count) return false;
        auto& e=entries[id];
        value=std::max(0,std::min(value,defs[id].target));
        if(value<=e.best) return false;
        e.best=value; dirty=true;
        if(value==defs[id].target) {e.date=now>0?now:1;return true;}
        return false;
    }
    bool completePlatinum(long long now) {
        int n=0;for(int i=0;i<Platinum;++i)n+=unlocked(i);
        return observe(Platinum,n,now);
    }
    bool unlocked(int id) const {return entries[id].best>=defs[id].target;}
    int total() const {int n=0;for(int i=0;i<Count;++i) n+=unlocked(i);return n;}
    // Validate all records before merging; a truncated write cannot unlock anything.
    bool read(const std::string& path) {
        FILE* f=std::fopen(path.c_str(),"rb"); if(!f)return false;
        char magic[32]={}; int n=0; std::array<Entry,Count> tmp{};
        bool ok=std::fscanf(f,"%31s %d",magic,&n)==2 && std::string(magic)=="FO2ACH1" && (n==LegacyCount||n==Count);
        for(int i=0;ok&&i<n;++i){int id=-1;auto& e=tmp[i];ok=std::fscanf(f,"%d %d %lld",&id,&e.best,&e.date)==3 && id==i && e.best>=0 && e.best<=defs[i].target && e.date>=0 && ((e.best==defs[i].target)==(e.date>0));}
        char end[8]={}; if(ok)ok=std::fscanf(f,"%7s",end)==1&&std::string(end)=="END";
        if(ok&&n==Count){int earned=0;for(int i=0;i<Platinum;++i)earned+=tmp[i].best==defs[i].target;ok=tmp[Platinum].best<=earned;}
        std::fclose(f); if(!ok)return false;
        for(int i=0;i<n;++i){auto& e=entries[i];const auto& a=tmp[i];e.best=std::max(e.best,a.best);if(a.date>0&&(e.date==0||a.date<e.date))e.date=a.date;}
        return true;
    }
    // Two alternating slots, always retain the last valid file while writing.
    bool write(const std::string& path) const {
        FILE* f=std::fopen(path.c_str(),"wb"); if(!f)return false;
        bool ok=std::fprintf(f,"FO2ACH1 %d\n",Count)>0;
        for(int i=0;ok&&i<Count;++i)ok=std::fprintf(f,"%d %d %lld\n",i,entries[i].best,entries[i].date)>0;
        if(ok)ok=std::fprintf(f,"END\n")>0;
        if(std::fflush(f)!=0)ok=false;
        if(std::fclose(f)!=0)ok=false;
        return ok;
    }
};
}}
