/*----------------------------------------------------------*/
///	Author: brianuuuSonic https://github.com/brianuuu
///	Year: 2025
///	Description: Handles special events in STH2006
/*----------------------------------------------------------*/

#pragma once
class TerrainGroupSubsetTrigger : public Sonic::CObjectBase, public Sonic::CSetObjectListener
{
public:
	BB_SET_OBJECT_MAKE("TerrainGroupSubsetTrigger");
	static void registerObject();

	virtual ~TerrainGroupSubsetTrigger() override;

private:
	struct Data
	{
		Sonic::CParamTypeList* m_LoadSubsetIDs = nullptr;
		Sonic::CParamTypeList* m_UnloadSubsetIDs = nullptr;
	} m_Data;

private:
	void InitializeEditParam(Sonic::CEditParam& in_rEditParam) override;
	void AddCallback(const Hedgehog::Base::THolder<Sonic::CWorld>& in_rWorldHolder, Sonic::CGameDocument* in_pGameDocument, const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase) override;
	bool ProcessMessage(Hedgehog::Universe::Message& message, bool flag) override;
	
	std::vector<uint32_t> m_loadIDs;
	std::vector<uint32_t> m_unloadIDs;
	
	void Trigger();
};

