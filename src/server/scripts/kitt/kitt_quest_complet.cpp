#include "ScriptMgr.h"
#include "Player.h"
#include "Config.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "ReputationMgr.h"
#include <unordered_set>
#include "DatabaseEnv.h"
#include "Chat.h"
//#include "RBAC.h"
//#include "QuestMgr.h"
//#include "QuestDef.h"
//#include <vector>
//#include <string>
//#include <sstream>
//#include <algorithm>

using namespace Trinity::ChatCommands;

namespace
{
    static std::unordered_set<uint32> g_AutoCompleteQuests;
    static std::unordered_set<uint32> g_RepQuests;
}


class kitt_quest_db_loader : public WorldScript
{
public:
    kitt_quest_db_loader() : WorldScript("kitt_quest_db_loader") {}

    /*void OnStartup() override
    {
        LoadQuestAutoComplet();
    }*/

    void OnConfigLoad(bool /*reload*/) override
    {
        LoadQuestAutoComplet();
    }

private:
    void LoadQuestAutoComplet()
    {
        g_AutoCompleteQuests.clear();
        g_RepQuests.clear();

        QueryResult result = WorldDatabase.Query("SELECT questId, enableRep FROM kitt_quest_autocomplete");
        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 kitt auto-complete quests.");
            return;
        }

        do
        {
            Field* fields = result->Fetch();
            uint32 questId = fields[0].GetUInt32();
            bool enableRep = fields[1].GetBool();

            g_AutoCompleteQuests.insert(questId);
            if (enableRep)
                g_RepQuests.insert(questId);
        } while (result->NextRow());

        TC_LOG_INFO("server.loading", ">> Loaded {} kitt auto-complete quests ({} cu reputatie).",
            g_AutoCompleteQuests.size(), g_RepQuests.size());
    }
};

class kitt_quest_complet : public PlayerScript
{
public:
    kitt_quest_complet() : PlayerScript("kitt_quest_complet") {}

    static void CompleteObjectiveForKitt(Player* player, QuestObjective const& obj, uint32 questId, const std::unordered_set<uint32>& repQuests)
    {
        switch (obj.Type)
        {
        case QUEST_OBJECTIVE_ITEM:
        {
            uint32 curItemCount = player->GetItemCount(obj.ObjectID, true);
            if (curItemCount < (uint32)obj.Amount)
            {
                uint32 needCount = obj.Amount - curItemCount;
                ItemPosCountVec dest;
                if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, obj.ObjectID, needCount) == EQUIP_ERR_OK)
                    if (Item* item = player->StoreNewItem(dest, obj.ObjectID, true))
                        player->SendNewItem(item, needCount, true, false);
            }
            break;
        }
        case QUEST_OBJECTIVE_CURRENCY:
            player->ModifyCurrency(obj.ObjectID, obj.Amount, CurrencyGainSource::Cheat);
            break;

        case QUEST_OBJECTIVE_MIN_REPUTATION:
        case QUEST_OBJECTIVE_MAX_REPUTATION:
        case QUEST_OBJECTIVE_INCREASE_REPUTATION:
        {
            if (repQuests.find(questId) != repQuests.end())
            {
                if (FactionEntry const* factionEntry = sFactionStore.LookupEntry(obj.ObjectID))
                    player->GetReputationMgr().SetReputation(factionEntry, obj.Amount);
            }
            break;
        }

        case QUEST_OBJECTIVE_MONEY:
            player->ModifyMoney(obj.Amount);
            break;

        default:
            player->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj.Type), obj.ObjectID, obj.Amount);
            break;
        }
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if (g_AutoCompleteQuests.find(questId) == g_AutoCompleteQuests.end())
            return;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return;

        for (QuestObjective const& obj : quest->Objectives)
            CompleteObjectiveForKitt(player, obj, questId, g_RepQuests);

        player->CompleteQuest(questId);
        //player->SendQuestComplete(questId);
        //player->RewardQuest(quest, LootItemType::Item, 0, player, false);

        TC_LOG_INFO("server.loading", "Quest: {} auto-completat (Rep: {})",
            questId, g_RepQuests.count(questId) ? "ON" : "OFF");
    }
};

class kitt_quest_command : public CommandScript
{
public:
    kitt_quest_command() : CommandScript("kitt_quest_command") {}

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable commandTable =
        {
            {"kittquest", HandleKittQuestAdd, rbac::RBAC_PERM_COMMAND_GM, Console::No}
        };
        return commandTable;
    }

    static bool HandleKittQuestAdd(ChatHandler* handler,
        Variant<Hyperlink<::quest>, uint32> const& questArg,
        Optional<bool> enableRepArg)
    {
        uint32 questId = 0;

        if (Hyperlink<::quest> const* questLink = std::get_if<Hyperlink<::quest>>(&questArg))
        {
            questId = (*questLink)->Quest->GetQuestId();
        }
        else if (uint32 const* idPtr = std::get_if<uint32>(&questArg))
        {
            questId = *idPtr;
        }
        else
        {
            handler->SendSysMessage("|cffff0000Error:|r |cffffffffInvalid quest ID or link.|r");
            return true;
        }

        bool enableRep = enableRepArg.value_or(false);

        if (!sObjectMgr->GetQuestTemplate(questId))
        {
            handler->SendSysMessage("|cffff0000Error:|r |cffffffffInvalid quest ID.|r");
            return true;
        }

        if (g_AutoCompleteQuests.find(questId) != g_AutoCompleteQuests.end())
        {
            handler->SendSysMessage("|cffff0000Error:|r |cffffffffQuest already in the auto-complete list.|r");
            return true;
        }

        WorldDatabase.PExecute("INSERT INTO kitt_quest_autocomplete (questId, enableRep) VALUES ({}, {})",
            questId, enableRep ? 1 : 0);

        g_AutoCompleteQuests.insert(questId);
        if (enableRep)
            g_RepQuests.insert(questId);

        handler->PSendSysMessage("|cff00ccffSuccess!|r |cffffffffQuest |cff00ff00%u|r added to auto-complete (Rep: %s).",
            questId, enableRep ? "ON" : "OFF");
        return true;
    }

};


void AddSC_kitt_quest_complet()
{
    new kitt_quest_db_loader();
    new kitt_quest_complet();
    new kitt_quest_command();
}
