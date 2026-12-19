#include "TerrainGroupSubsetTrigger.h"

BB_SET_OBJECT_MAKE_HOOK(TerrainGroupSubsetTrigger)
void TerrainGroupSubsetTrigger::registerObject()
{
	BB_INSTALL_SET_OBJECT_MAKE_HOOK(TerrainGroupSubsetTrigger);
}

TerrainGroupSubsetTrigger::~TerrainGroupSubsetTrigger()
{
	if (m_Data.m_LoadSubsetIDs)
	{
		m_Data.m_LoadSubsetIDs->Release();
	}

	if (m_Data.m_UnloadSubsetIDs)
	{
		m_Data.m_UnloadSubsetIDs->Release();
	}
}

void TerrainGroupSubsetTrigger::InitializeEditParam
(
	Sonic::CEditParam& in_rEditParam
)
{
	uint32_t dummy = 0u;
	char const* loadSubsetIDs = "LoadSubsetIDs";
	m_Data.m_LoadSubsetIDs = Sonic::CParamTypeList::Create(&dummy, loadSubsetIDs);
	m_Data.m_LoadSubsetIDs->m_pMember->m_DefaultValue = 1;
	m_Data.m_LoadSubsetIDs->m_pMember->m_pFuncData->m_ValueMax = 1;
	if (m_Data.m_LoadSubsetIDs)
	{
		m_Data.m_LoadSubsetIDs->AddRef();
	}
	in_rEditParam.CreateParamBase(m_Data.m_LoadSubsetIDs, loadSubsetIDs);

	char const* unloadSubsetIDs = "UnloadSubsetIDs";
	m_Data.m_UnloadSubsetIDs = Sonic::CParamTypeList::Create(&dummy, unloadSubsetIDs);
	m_Data.m_UnloadSubsetIDs->m_pMember->m_DefaultValue = 1;
	m_Data.m_UnloadSubsetIDs->m_pMember->m_pFuncData->m_ValueMax = 1;
	if (m_Data.m_UnloadSubsetIDs)
	{
		m_Data.m_UnloadSubsetIDs->AddRef();
	}
	in_rEditParam.CreateParamBase(m_Data.m_UnloadSubsetIDs, unloadSubsetIDs);
}

void TerrainGroupSubsetTrigger::AddCallback
(
	const Hedgehog::Base::THolder<Sonic::CWorld>& in_rWorldHolder, 
	Sonic::CGameDocument* in_pGameDocument, 
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	Sonic::CObjectBase::AddCallback(in_rWorldHolder, in_pGameDocument, in_spDatabase);
	
	auto fnSplitIDs = [](hh::base::CSharedString const& sharedStr, std::vector<uint32_t>& ids)
	{
		if (sharedStr.empty()) return;

		auto fnTestHyphen = [&ids](std::string const& subStr)
		{
			size_t const dashPos = subStr.find('-');
			if (dashPos == std::string::npos)
			{
				uint32_t const id = std::stoi(subStr);
				if (id > 0)
				{
					ids.push_back(id);
				}
			}
			else
			{
				uint32_t startID = std::stoi(subStr.substr(0, dashPos));
				uint32_t endID = std::stoi(subStr.substr(dashPos + 1));
				for (uint32_t id = startID; id <= endID; ++id)
				{
					if (id > 0)
					{
						ids.push_back(id);
					}
				}
			}
		};

		size_t pos = 0;
		std::string str = sharedStr.c_str();
		while ((pos = str.find(',')) != std::string::npos)
		{
			fnTestHyphen(str.substr(0, pos));
			str.erase(0, pos + 1);
		}

		fnTestHyphen(str);
	};

	fnSplitIDs(m_Data.m_LoadSubsetIDs->m_pMember->m_DefaultValueName, m_loadIDs);
	fnSplitIDs(m_Data.m_UnloadSubsetIDs->m_pMember->m_DefaultValueName, m_unloadIDs);
}

bool TerrainGroupSubsetTrigger::ProcessMessage
(
	Hedgehog::Universe::Message& message, 
	bool flag
)
{
	if (flag)
	{
		if (message.Is<Sonic::Message::MsgNotifyObjectEvent>())
		{
			auto const* context = Sonic::Player::CPlayerSpeedContext::GetInstance();
			auto& msg = static_cast<Sonic::Message::MsgNotifyObjectEvent&>(message);
			if (msg.m_Event == 6)
			{
				Trigger();
			}
		}
	}

	return Sonic::CObjectBase::ProcessMessage(message, flag);
}

void TerrainGroupSubsetTrigger::Trigger()
{
	uint32_t const actorID = *(uint32_t*)((uint32_t)m_pMember->m_pGameDocument->m_pMember + 0x60);
	for (uint32_t id : m_loadIDs)
	{
		SendMessage(actorID, boost::make_shared<Sonic::Message::MsgChangeTerrainGroupSubsetLoadState>(id, true));
	}
	for (uint32_t id : m_unloadIDs)
	{
		SendMessage(actorID, boost::make_shared<Sonic::Message::MsgChangeTerrainGroupSubsetLoadState>(id, false));
	}
}
