/*----------------------------------------------------------*/
///	Author: brianuuuSonic https://github.com/brianuuu
///	Year: 2027
///	Description: Helper object to switch map
/*----------------------------------------------------------*/

#pragma once
class MapTransitionHelper : public Sonic::CObjectBase, public Sonic::CSetObjectListener
{
public:
	BB_SET_OBJECT_MAKE("MapTransitionHelper");
	static void registerObject();

private:
	struct Data
	{
		float m_MachSpeed = 0.0f;
		int m_CueID = 0;
	} m_Data;

private:
	bool m_started = false;
	float m_loadingTime = 0.0f;
	uint32_t m_playerID = 0u;
	int m_terrainCompleteFrame = 0;
	float m_sfxVolume = 0.0f;
	float m_machSpeedTime = 0.0f;

public:
	void InitializeEditParam(Sonic::CEditParam& in_rEditParam) override;
	bool SetAddColliders(const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase) override;
	void SetUpdateParallel(const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo) override;
	bool ProcessMessage(Hedgehog::Universe::Message& message, bool flag) override;

private:
	void StartLoading();
	void StopLoading();
	void MachSpeedEvent();
};


