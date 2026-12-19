/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/* ScriptData
SDName: Instance Trial of the Champion
SDComment:
SDCategory: Trial Of the Champion
EndScriptData */

#include "ScriptMgr.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "trial_of_the_champion.h"

constexpr uint32 ToCEncounterCount = 4;

enum ToCAchievements
{
    CRITERIA_IVE_HAD_WORSE = 11789,

    NPC_MEMORY_HOGGER     = 34942,
    NPC_MEMORY_VANCLEEF   = 35028,
    NPC_MEMORY_MUTANUS    = 35029,
    NPC_MEMORY_HEROD      = 35030,
    NPC_MEMORY_LUCIFRON   = 35031,
    NPC_MEMORY_THUNDERAAN = 35032,
    NPC_MEMORY_CHROMAGGUS = 35033,
    NPC_MEMORY_HAKKAR     = 35034,
    NPC_MEMORY_VEKNILASH  = 35036,
    NPC_MEMORY_KALITHRESH = 35037,
    NPC_MEMORY_MALCHEZAAR = 35038,
    NPC_MEMORY_GRUUL      = 35039,
    NPC_MEMORY_VASHJ      = 35040,
    NPC_MEMORY_ARCHIMONDE = 35041,
    NPC_MEMORY_ILLIDAN    = 35042,
    NPC_MEMORY_DELRISSA   = 35043,
    NPC_MEMORY_ENTROPIUS  = 35044,
    NPC_MEMORY_INGVAR     = 35045,
    NPC_MEMORY_CYANIGOSA  = 35046,
    NPC_MEMORY_ECK        = 35047,
    NPC_MEMORY_ONYXIA     = 35048,
    NPC_MEMORY_HEIGAN     = 35049,
    NPC_MEMORY_IGNIS      = 35050,
    NPC_MEMORY_VEZAX      = 35051,
    NPC_MEMORY_ALGALON    = 35052,
};

struct MemoryCriteria
{
    uint32 criteriaId;
    uint32 memoryEntry;
};

MemoryCriteria const MemoryCriteriaTable[] =
{
    { 11863, NPC_MEMORY_HOGGER },
    { 11904, NPC_MEMORY_VANCLEEF },
    { 11905, NPC_MEMORY_MUTANUS },
    { 11906, NPC_MEMORY_HEROD },
    { 11907, NPC_MEMORY_LUCIFRON },
    { 11908, NPC_MEMORY_THUNDERAAN },
    { 11909, NPC_MEMORY_CHROMAGGUS },
    { 11910, NPC_MEMORY_HAKKAR },
    { 11911, NPC_MEMORY_VEKNILASH },
    { 11912, NPC_MEMORY_KALITHRESH },
    { 11913, NPC_MEMORY_MALCHEZAAR },
    { 11914, NPC_MEMORY_GRUUL },
    { 11915, NPC_MEMORY_VASHJ },
    { 11916, NPC_MEMORY_ARCHIMONDE },
    { 11917, NPC_MEMORY_ILLIDAN },
    { 11918, NPC_MEMORY_DELRISSA },
    { 11919, NPC_MEMORY_ENTROPIUS },
    { 11920, NPC_MEMORY_INGVAR },
    { 11921, NPC_MEMORY_CYANIGOSA },
    { 11922, NPC_MEMORY_ECK },
    { 11923, NPC_MEMORY_ONYXIA },
    { 11924, NPC_MEMORY_HEIGAN },
    { 11925, NPC_MEMORY_IGNIS },
    { 11926, NPC_MEMORY_VEZAX },
    { 11927, NPC_MEMORY_ALGALON },
};

class instance_trial_of_the_champion : public InstanceMapScript
{
public:
    instance_trial_of_the_champion() : InstanceMapScript(ToCScriptName, 650) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_trial_of_the_champion_InstanceMapScript(map);
    }

    struct instance_trial_of_the_champion_InstanceMapScript : public InstanceScript
    {
        instance_trial_of_the_champion_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(ToCEncounterCount);
            uiMovementDone = 0;
            uiGrandChampionsDeaths = 0;
            uiArgentSoldierDeaths = 0;
            teamInInstance = 0;

            bDone = false;

            _achievementIveHadWorse = true;
            _memoryEntry = 0;
            _grandChampionsPositioned = false;
        }

        uint32 teamInInstance;
        uint16 uiMovementDone;
        uint16 uiGrandChampionsDeaths;
        uint8 uiArgentSoldierDeaths;

        ObjectGuid uiAnnouncerGUID;
        ObjectGuid uiMainGateGUID;
        ObjectGuid uiSouthPortcullisGUID;
        ObjectGuid uiEastPortcullisGUID;
        ObjectGuid uiNorthPortcullisGUID;
        ObjectGuid uiGrandChampionVehicle1GUID;
        ObjectGuid uiGrandChampionVehicle2GUID;
        ObjectGuid uiGrandChampionVehicle3GUID;
        ObjectGuid uiGrandChampion1GUID;
        ObjectGuid uiGrandChampion2GUID;
        ObjectGuid uiGrandChampion3GUID;
        ObjectGuid uiChampionLootGUID;
        ObjectGuid uiArgentChampionGUID;

        GuidList VehicleList;

        bool bDone;
        bool _achievementIveHadWorse;
        bool _grandChampionsPositioned;
        uint32 _memoryEntry;

        void CloseArenaGates()
        {
            if (!uiMainGateGUID.IsEmpty())
                HandleGameObject(uiMainGateGUID, false);
            if (!uiSouthPortcullisGUID.IsEmpty())
                HandleGameObject(uiSouthPortcullisGUID, false);
            if (!uiEastPortcullisGUID.IsEmpty())
                HandleGameObject(uiEastPortcullisGUID, false);
            if (!uiNorthPortcullisGUID.IsEmpty())
                HandleGameObject(uiNorthPortcullisGUID, false);
        }

        void NotifyGrandChampionsInPosition()
        {
            if (_grandChampionsPositioned)
                return;

            _grandChampionsPositioned = true;
            CloseArenaGates();

            if (Creature* announcer = instance->GetCreature(uiAnnouncerGUID))
                announcer->AI()->SetData(DATA_IN_POSITION, 0);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (!teamInInstance)
                teamInInstance = player->GetTeam();
        }

        void OnCreatureCreate(Creature* creature) override
        {
            switch (creature->GetEntry())
            {
                case VEHICLE_ARGENT_WARHORSE:
                case VEHICLE_ARGENT_BATTLEWORG:
                    VehicleList.push_back(creature->GetGUID());
                    break;
                case NPC_EADRIC:
                case NPC_PALETRESS:
                    uiArgentChampionGUID = creature->GetGUID();
                    break;
                case NPC_JAEREN:
                case NPC_ARELAS:
                    uiAnnouncerGUID = creature->GetGUID();
                    break;
                default:
                    break;
            }
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType /*guidLow*/, CreatureData const* data) override
        {
            if (!teamInInstance)
            {
                Map::PlayerList const& players = instance->GetPlayers();
                if (!players.isEmpty())
                    if (Player* player = players.begin()->GetSource())
                        teamInInstance = player->GetTeam();
            }

            uint32 entry = data->id;
            switch (entry)
            {
                case VEHICLE_MOKRA_SKILLCRUSHER_MOUNT:
                    return teamInInstance == HORDE ? VEHICLE_MARSHAL_JACOB_ALERIUS_MOUNT : VEHICLE_MOKRA_SKILLCRUSHER_MOUNT;
                case VEHICLE_ERESSEA_DAWNSINGER_MOUNT:
                    return teamInInstance == HORDE ? VEHICLE_AMBROSE_BOLTSPARK_MOUNT : VEHICLE_ERESSEA_DAWNSINGER_MOUNT;
                case VEHICLE_RUNOK_WILDMANE_MOUNT:
                    return teamInInstance == HORDE ? VEHICLE_COLOSOS_MOUNT : VEHICLE_RUNOK_WILDMANE_MOUNT;
                case VEHICLE_ZUL_TORE_MOUNT:
                    return teamInInstance == HORDE ? VEHICLE_EVENSONG_MOUNT : VEHICLE_ZUL_TORE_MOUNT;
                case VEHICLE_DEATHSTALKER_VESCERI_MOUNT:
                    return teamInInstance == HORDE ? VEHICLE_LANA_STOUTHAMMER_MOUNT : VEHICLE_DEATHSTALKER_VESCERI_MOUNT;
                case NPC_JAEREN:
                    return teamInInstance == HORDE ? NPC_ARELAS : NPC_JAEREN;
                case VEHICLE_ORGRIMMAR_WOLF:
                    return teamInInstance == HORDE ? VEHICLE_IRONFORGE_RAM : entry;
                case VEHICLE_SILVERMOON_HAWKSTRIDER:
                    return teamInInstance == HORDE ? VEHICLE_GNOMEREGAN_MECHANOSTRIDER : entry;
                case VEHICLE_THUNDER_BLUFF_KODO:
                    return teamInInstance == HORDE ? VEHICLE_EXODAR_ELEKK : entry;
                case VEHICLE_DARKSPEAR_RAPTOR:
                    return teamInInstance == HORDE ? VEHICLE_DARNASSIA_NIGHTSABER : entry;
                case VEHICLE_FORSAKE_WARHORSE:
                    return teamInInstance == HORDE ? VEHICLE_STORMWIND_STEED : entry;
                default:
                    return entry;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            switch (go->GetEntry())
            {
                case GO_MAIN_GATE:
                    uiMainGateGUID = go->GetGUID();
                    HandleGameObject(go->GetGUID(), false, go);
                    break;
                case GO_SOUTH_PORTCULLIS:
                case GO_EAST_PORTCULLIS:
                    if (go->GetEntry() == GO_SOUTH_PORTCULLIS)
                        uiSouthPortcullisGUID = go->GetGUID();
                    else
                        uiEastPortcullisGUID = go->GetGUID();
                    HandleGameObject(go->GetGUID(), false, go);
                    break;
                case GO_NORTH_PORTCULLIS:
                    uiNorthPortcullisGUID = go->GetGUID();
                    HandleGameObject(go->GetGUID(), true, go);
                    break;
                case GO_CHAMPIONS_LOOT:
                case GO_CHAMPIONS_LOOT_H:
                    uiChampionLootGUID = go->GetGUID();
                    break;
            }
        }

        bool SetBossState(uint32 id, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(id, state))
                return false;

            switch (id)
            {
                case BOSS_GRAND_CHAMPIONS:
                    if (state == IN_PROGRESS)
                    {
                        for (ObjectGuid guid : VehicleList)
                            if (Creature* summon = instance->GetCreature(guid))
                                summon->RemoveFromWorld();
                    }
                    else if (state == DONE)
                    {
                        ++uiGrandChampionsDeaths;
                        if (uiGrandChampionsDeaths == 3)
                        {
                            if (Creature* pAnnouncer = instance->GetCreature(uiAnnouncerGUID))
                            {
                                pAnnouncer->CastSpell(nullptr, SPELL_GRAND_CHAMPIONS_CREDIT, true);
                                pAnnouncer->GetMotionMaster()->MovePoint(0, 748.309f, 619.487f, 411.171f);
                                pAnnouncer->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                                pAnnouncer->SummonGameObject(instance->IsHeroic() ? GO_CHAMPIONS_LOOT_H : GO_CHAMPIONS_LOOT, 746.59f, 618.49f, 411.09f, 1.42f, QuaternionData(), 25h);
                            }

                            if (instance->IsHeroic())
                                instance->ToInstanceMap()->PermBindAllPlayers();
                        }
                    }
                    break;
                case BOSS_ARGENT_CHALLENGE_E:
                    if (state == DONE)
                    {
                        if (Creature* pAnnouncer = instance->GetCreature(uiAnnouncerGUID))
                        {
                            pAnnouncer->GetMotionMaster()->MovePoint(0, 748.309f, 619.487f, 411.171f);
                            pAnnouncer->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                            pAnnouncer->SummonGameObject(instance->IsHeroic() ? GO_EADRIC_LOOT_H : GO_EADRIC_LOOT, 746.59f, 618.49f, 411.09f, 1.42f, QuaternionData(), 25h);
                        }
                    }
                    break;
                case BOSS_ARGENT_CHALLENGE_P:
                    if (state == DONE)
                    {
                        if (Creature* pAnnouncer = instance->GetCreature(uiAnnouncerGUID))
                        {
                            pAnnouncer->GetMotionMaster()->MovePoint(0, 748.309f, 619.487f, 411.171f);
                            pAnnouncer->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                            pAnnouncer->SummonGameObject(instance->IsHeroic() ? GO_PALETRESS_LOOT_H : GO_PALETRESS_LOOT, 746.59f, 618.49f, 411.09f, 1.42f, QuaternionData(), 25h);
                        }
                    }
                    break;
                case BOSS_BLACK_KNIGHT:
                    if (state == NOT_STARTED)
                        _achievementIveHadWorse = true;
                    else if (state == DONE)
                    {
                        if (Creature* pAnnouncer = instance->GetCreature(uiAnnouncerGUID))
                            pAnnouncer->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                    }
                    break;
            }
            return true;
        }

        void SetData(uint32 uiType, uint32 uiData) override
        {
            switch (uiType)
            {
                case DATA_MEMORY_ENTRY:
                    _memoryEntry = uiData;
                    break;
                case DATA_ACHIEVEMENT_IVE_HAD_WORSE:
                    if (_achievementIveHadWorse)
                        _achievementIveHadWorse = false;
                    break;
                case DATA_MOVEMENT_DONE:
                    if (uiMovementDone < 3)
                        ++uiMovementDone;
                    if (uiMovementDone >= 3)
                        NotifyGrandChampionsInPosition();
                    break;
                case DATA_ARGENT_SOLDIER_DEFEATED:
                    uiArgentSoldierDeaths = uiData;
                    if (uiArgentSoldierDeaths == 9)
                    {
                        if (Creature* pBoss =  instance->GetCreature(uiArgentChampionGUID))
                        {
                            pBoss->GetMotionMaster()->MovePoint(0, 746.88f, 618.74f, 411.06f);
                            pBoss->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                            pBoss->SetReactState(REACT_AGGRESSIVE);
                        }
                    }
                    break;
                case DATA_CLOSE_ARENA_GATES:
                    CloseArenaGates();
                    break;
            }

            if (uiData == DONE)
                SaveToDB();
        }

        uint32 GetData(uint32 uiData) const override
        {
            switch (uiData)
            {
                case DATA_MOVEMENT_DONE: return uiMovementDone;
                case DATA_ARGENT_SOLDIER_DEFEATED: return uiArgentSoldierDeaths;
            }

            return 0;
        }

        ObjectGuid GetGuidData(uint32 uiData) const override
        {
            switch (uiData)
            {
                case DATA_ANNOUNCER: return uiAnnouncerGUID;
                case DATA_MAIN_GATE: return uiMainGateGUID;
                case DATA_ENTER_GATE: return uiNorthPortcullisGUID;

                case DATA_GRAND_CHAMPION_1: return uiGrandChampion1GUID;
                case DATA_GRAND_CHAMPION_2: return uiGrandChampion2GUID;
                case DATA_GRAND_CHAMPION_3: return uiGrandChampion3GUID;
                case DATA_GRAND_CHAMPION_VEHICLE_1: return uiGrandChampionVehicle1GUID;
                case DATA_GRAND_CHAMPION_VEHICLE_2: return uiGrandChampionVehicle2GUID;
                case DATA_GRAND_CHAMPION_VEHICLE_3: return uiGrandChampionVehicle3GUID;
            }

            return ObjectGuid::Empty;
        }

        void SetGuidData(uint32 uiType, ObjectGuid uiData) override
        {
            switch (uiType)
            {
                case DATA_GRAND_CHAMPION_1:
                    uiGrandChampion1GUID = uiData;
                    break;
                case DATA_GRAND_CHAMPION_2:
                    uiGrandChampion2GUID = uiData;
                    break;
                case DATA_GRAND_CHAMPION_3:
                    uiGrandChampion3GUID = uiData;
                    break;
                case DATA_GRAND_CHAMPION_VEHICLE_1:
                    uiGrandChampionVehicle1GUID = uiData;
                    break;
                case DATA_GRAND_CHAMPION_VEHICLE_2:
                    uiGrandChampionVehicle2GUID = uiData;
                    break;
                case DATA_GRAND_CHAMPION_VEHICLE_3:
                    uiGrandChampionVehicle3GUID = uiData;
                    break;
            }
        }

        bool CheckAchievementCriteriaMeet(uint32 criteriaId, Player const* /*source*/, Unit const* /*target*/, uint32 /*miscValue1*/) override
        {
            if (criteriaId == CRITERIA_IVE_HAD_WORSE)
                return _achievementIveHadWorse;

            for (MemoryCriteria const& memory : MemoryCriteriaTable)
                if (memory.criteriaId == criteriaId)
                    return _memoryEntry == memory.memoryEntry;

            return false;
        }

        void WriteSaveDataMore(std::ostringstream& stream) override
        {
            stream << uiGrandChampionsDeaths << ' ' << uiMovementDone;
        }

        void ReadSaveDataMore(std::istringstream& stream) override
        {
            stream >> uiGrandChampionsDeaths >> uiMovementDone;
        }
    };
};

void AddSC_instance_trial_of_the_champion()
{
    new instance_trial_of_the_champion();
}
