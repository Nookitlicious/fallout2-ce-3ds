#pragma once
#include "ctr_achievements_state.h"
#include "stat.h"
#include "skill.h"
#include "perk.h"
namespace fallout::ctr_ach {
inline int artwork(int id){
    switch(id){
    case Trial:return skillGetFrmId(SKILL_UNARMED);
    case LeaveArroyo:return skillGetFrmId(SKILL_OUTDOORSMAN);
    case FirstBlood:return skillGetFrmId(SKILL_SMALL_GUNS);
    case Wanderer:return perkGetFrmId(PERK_SCOUT);
    case Level5:return perkGetFrmId(PERK_STRONG_BACK);
    case Speech:return skillGetFrmId(SKILL_SPEECH);
    case Doctor:return skillGetFrmId(SKILL_DOCTOR);
    case Repair:return skillGetFrmId(SKILL_REPAIR);
    case Level10:return perkGetFrmId(PERK_SWIFT_LEARNER);
    case Level20:return perkGetFrmId(PERK_TOUGHNESS);
    case Level30:return perkGetFrmId(PERK_HERE_AND_NOW);
    case Money:return skillGetFrmId(SKILL_BARTER);
    case Car:return perkGetFrmId(PERK_PATHFINDER);
    case Dogmeat:return perkGetFrmId(PERK_ANIMAL_FRIEND);
    case Party:return perkGetFrmId(PERK_MAGNETIC_PERSONALITY);
    case Armor:return statGetFrmId(STAT_ARMOR_CLASS);
    case Traveler:return perkGetFrmId(PERK_RANGER);
    case Warrior:return perkGetFrmId(PERK_BETTER_CRITICALS);
    case Geck:return skillGetFrmId(SKILL_SCIENCE);
    case Ending:return statGetFrmId(STAT_CHARISMA);
    case Vic:return skillGetFrmId(SKILL_REPAIR);
    case GeckoPlant:return perkGetFrmId(PERK_MR_FIXIT);
    case Citizen:return perkGetFrmId(PERK_VAULT_CITY_TRAINING);
    case Vault13:return perkGetFrmId(PERK_EXPLORER);
    case Navarro:return skillGetFrmId(SKILL_SNEAK);
    case Tanker:return perkGetFrmId(PERK_PATHFINDER);
    case Rats:return perkGetFrmId(PERK_ANIMAL_FRIEND);
    case Rounds:return perkGetFrmId(PERK_BONUS_RATE_OF_FIRE);
    case Criticals:return perkGetFrmId(PERK_MORE_CRITICALS);
    case UnarmedKills:return skillGetFrmId(SKILL_UNARMED);
    case Deathclaws:return perkGetFrmId(PERK_SLAYER);
    case OneShot:return perkGetFrmId(PERK_SNIPER);
    case OneHP:return perkGetFrmId(PERK_LIFEGIVER);
    case Apocalypse:return perkGetFrmId(PERK_BETTER_CRITICALS);
    case Steals:return perkGetFrmId(PERK_PICKPOCKET);
    case FiveSkills:return perkGetFrmId(PERK_EDUCATED);
    case Special10:return statGetFrmId(STAT_STRENGTH);
    case Millionaire:return perkGetFrmId(PERK_FORTUNE_FINDER);
    case Radiation:return perkGetFrmId(PERK_RAD_RESISTANCE);
    case Collector:return perkGetFrmId(PERK_PACK_RAT);
    case MadeMan:return perkGetFrmId(PERK_PRESENCE);
    case Boxer:return perkGetFrmId(PERK_BONUS_HTH_DAMAGE);
    case Bridge:return perkGetFrmId(PERK_EMPATHY);
    case Cafe:return perkGetFrmId(PERK_MYSTERIOUS_STRANGER);
    case Shuttle:return skillGetFrmId(SKILL_SCIENCE);
    case Head:return perkGetFrmId(PERK_STONEWALL);
    case Guardian:return perkGetFrmId(PERK_EXPLORER);
    case Solo:return perkGetFrmId(PERK_SURVIVALIST);
    case Pacifist:return perkGetFrmId(PERK_NEGOTIATOR);
    case Platinum:return statGetFrmId(STAT_LUCK);
    default:return -1;
    }
}
}
