/*----------------------------------------------------------*/
///	Author: brianuuuSonic https://github.com/brianuuu
///	Year: 2025
///	Description: Generic object without using ObjectPhysics
/*----------------------------------------------------------*/

#pragma once
class GenericObject : public Sonic::CObjectBase, public Sonic::CSetObjectListener
	, public Sonic::IAnimationContext, public Sonic::CAnimationStateMachine
{
public:
	BB_SET_OBJECT_MAKE("GenericObject");
	static void registerObject();

	virtual ~GenericObject() override;

private:
	struct Data
	{
		float m_CullingRange = 20.0f;
		Sonic::CParamTypeList* m_Name = nullptr;
		bool m_HasCollision = true;
		bool m_HasDamage = false;
		Sonic::CParamTypeList* m_BreakableName = nullptr;
		int m_BreakableCueID = 0;
	} m_Data;

private:
	boost::shared_ptr<hh::mr::CSingleElement> m_spModel;
	boost::shared_ptr<Sonic::CRigidBody> m_spRigidBody;

	boost::shared_ptr<hh::mr::CSingleElement> m_spModelBrk;
	boost::shared_ptr<Sonic::CRigidBody> m_spRigidBodyBrk;
	boost::shared_ptr<hh::anim::CAnimationPose> m_spAnimPose;

	bool m_broken = false;

public:
	void InitializeEditParam(Sonic::CEditParam& in_rEditParam) override;
	bool SetAddRenderables(Sonic::CGameDocument* in_pGameDocument, const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase) override;
	bool SetAddColliders(const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase) override;
	void SetUpdateParallel(const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo) override;
	bool ProcessMessage(Hedgehog::Universe::Message& message, bool flag) override;

	// from IAnimationContext
	Hedgehog::Animation::CAnimationPose* GetAnimationPose() override { return m_spAnimPose.get(); }
	Hedgehog::Math::CVector GetVelocityForAnimationSpeed() override { return hh::math::CVector::Ones(); }
	Hedgehog::Math::CVector GetVelocityForAnimationChange() override { return hh::math::CVector::Ones(); }

private:
	void Break(bool endAnimation = false);
};

