/*----------------------------------------------------------*/
///	Author: brianuuuSonic https://github.com/brianuuu
///	Year: 2026
///	Description: wvo_ocra object from 06
/*----------------------------------------------------------*/
#include "Managers/PathManager.h"

#pragma once
class WvoOrca : public Sonic::CObjectBase, public Sonic::CSetObjectListener
	, public Sonic::IAnimationContext, public Sonic::CAnimationStateMachine
{
public:
	BB_SET_OBJECT_MAKE("WvoOrca");
	static void registerObject();

	virtual ~WvoOrca() override;

	enum class AnimType
	{
		None,
		Swim,
		Rodeo
	};

private:
	struct Data
	{
		Sonic::CParamTypeList* m_PathContainer = nullptr;
		Sonic::CParamTypeList* m_PathName = nullptr;
		int m_AnimType = 0;
		float m_Speed = 10.0f;
		float m_FailProp = 0.0f;
		float m_DamageProp = 0.0f;
		float m_WaterHeight = 0.0f;
		bool m_CanGrab = false;
	} m_Data;

private:
	bool m_started = false;
	bool m_failed = false;
	bool m_succeed = false;
	bool m_damaged = false;
	bool m_inWater = false;
	float m_waterDelay = 0.0f;
	PathFollowData m_followData;

	boost::shared_ptr<hh::mr::CSingleElement> m_spModel;
	boost::shared_ptr<Sonic::CRigidBody> m_spRigidBody;
	boost::shared_ptr<hh::anim::CAnimationPose> m_spAnimPose;

	uint32_t m_playerID = 0u;
	boost::shared_ptr<Sonic::CMatrixNodeTransform> m_spSonicControlNode;

public:
	void InitializeEditParam(Sonic::CEditParam& in_rEditParam) override;
	bool SetAddRenderables(Sonic::CGameDocument* in_pGameDocument, const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase) override;
	bool SetAddColliders(const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase) override;
	void AddCallback(const Hedgehog::Base::THolder<Sonic::CWorld>& in_rWorldHolder, Sonic::CGameDocument* in_pGameDocument, const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase) override;
	void GetObjectTriggerType(hh::vector<uint32_t>& in_rTriggerTypeList) override;
	void SetUpdateParallel(const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo) override;
	bool ProcessMessage(Hedgehog::Universe::Message& message, bool flag) override;

	// from IAnimationContext
	Hedgehog::Animation::CAnimationPose* GetAnimationPose() override { return m_spAnimPose.get(); }
	Hedgehog::Math::CVector GetVelocityForAnimationSpeed() override { return hh::math::CVector::Ones(); }
	Hedgehog::Math::CVector GetVelocityForAnimationChange() override { return hh::math::CVector::Ones(); }

private:
	void Start();
	void EnterWater(bool start = false);
	void LeaveWater();
	void CreateEffectOnHead(hh::base::CSharedString const& name);
};

