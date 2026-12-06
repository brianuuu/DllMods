#include "WvoJumpSplinter.h"

WvoJumpSplinterPart::WvoJumpSplinterPart
(
	std::string const& name, 
	hh::mr::CTransform const& startTrans, 
	bool castShadow
)
	: m_name(name)
	, m_castShadow(castShadow)
{
	// initial transform
	m_spMatrixNodeTransform->m_Transform.SetRotationAndPosition(startTrans.m_Rotation, startTrans.m_Position);
	m_spMatrixNodeTransform->NotifyChanged();
}

bool WvoJumpSplinterPart::SetAddRenderables
(
	Sonic::CGameDocument* in_pGameDocument, 
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	// model
	hh::mr::CMirageDatabaseWrapper wrapper(in_spDatabase.get());
	boost::shared_ptr<hh::mr::CModelData> spModelBaseData = wrapper.GetModelData(m_name.c_str(), 0);
	m_spModel = boost::make_shared<hh::mr::CSingleElement>(spModelBaseData);
	m_spModel->BindMatrixNode(m_spMatrixNodeTransform);
	Sonic::CGameObject::AddRenderable("Object", m_spModel, m_castShadow);

	// player attach
	auto const attachNode = m_spModel->GetNode("Character");
	m_spPlayerNode = boost::make_shared<Sonic::CMatrixNodeTransform>();
	m_spPlayerNode->SetParent(attachNode.get());

	// animations
	m_spAnimPose = boost::make_shared<Hedgehog::Animation::CAnimationPose>(in_spDatabase, m_name.c_str());
	std::vector<hh::anim::SMotionInfo> entries = std::vector<hh::anim::SMotionInfo>(0, { "","" });
	entries.push_back(hh::anim::SMotionInfo("Break", m_name.c_str(), 1.0f, hh::anim::eMotionRepeatType_PlayOnce));
	m_spAnimPose->AddMotionInfo(&entries.front(), entries.size());
	m_spAnimPose->CreateAnimationCache();
	m_spModel->BindPose(m_spAnimPose);

	// states
	SetContext(this);
	AddAnimationState("Break");
	ChangeState("Break");

	SetCullingRange(0.0f);

	return true;
}

void WvoJumpSplinterPart::UpdateParallel
(
	const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo
)
{
	if (!m_started) return;

	Update(in_rUpdateInfo);
	m_spAnimPose->Update(in_rUpdateInfo.DeltaTime);
}

hh::mr::CTransform WvoJumpSplinterPart::GetPlayerTransform() const
{
	hh::mr::CTransform startTrans;
	startTrans.m_Rotation = m_spPlayerNode->GetWorldMatrix().rotation();
	startTrans.m_Position = m_spPlayerNode->GetWorldMatrix().translation();
	return startTrans;
}

BB_SET_OBJECT_MAKE_HOOK(WvoJumpSplinter)
void WvoJumpSplinter::registerObject()
{
	BB_INSTALL_SET_OBJECT_MAKE_HOOK(WvoJumpSplinter);
}

void WvoJumpSplinter::InitializeEditParam
(
	Sonic::CEditParam& in_rEditParam
)
{
	in_rEditParam.CreateParamBase(Sonic::CParamTarget::Create(&m_Data.m_TargetID), "TargetID");
}

bool WvoJumpSplinter::SetAddRenderables
(
	Sonic::CGameDocument* in_pGameDocument, 
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	// model
	char const* name = "wvo_obj_123jump";
	hh::mr::CMirageDatabaseWrapper wrapper(in_spDatabase.get());
	boost::shared_ptr<hh::mr::CModelData> spModelData = wrapper.GetModelData(name, 0);
	m_spModel = boost::make_shared<hh::mr::CSingleElement>(spModelData);
	m_spModel->BindMatrixNode(m_spMatrixNodeTransform);
	Sonic::CGameObject::AddRenderable("Object", m_spModel, m_pMember->m_CastShadow);

	// animations
	m_spAnimPose = boost::make_shared<Hedgehog::Animation::CAnimationPose>(in_spDatabase, name);
	std::vector<hh::anim::SMotionInfo> entries = std::vector<hh::anim::SMotionInfo>(0, { "","" });
	entries.push_back(hh::anim::SMotionInfo("Break", name, 1.0f, hh::anim::eMotionRepeatType_PlayOnce));
	m_spAnimPose->AddMotionInfo(&entries.front(), entries.size());
	m_spAnimPose->CreateAnimationCache();
	m_spModel->BindPose(m_spAnimPose);

	// states
	SetContext(this);
	AddAnimationState("Break");
	ChangeState("Break");

	SetCullingRange(0.0f);

	return true;
}

bool WvoJumpSplinter::SetAddColliders
(
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	// Rigid body
	char const* rigidBodyName = "wvo_obj_bridgeA";
	AddRigidBody(m_spRigidBody, rigidBodyName, rigidBodyName, *(int*)0x1E0AFF0, m_spMatrixNodeTransform, in_spDatabase);

	return true;
}

void WvoJumpSplinter::AddCallback
(
	const Hedgehog::Base::THolder<Sonic::CWorld>& in_rWorldHolder,
	Sonic::CGameDocument* in_pGameDocument,
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	for (int i = 0; i < 4; i++)
	{
		std::string const name = "wvo_obj_jump0" + std::to_string(i);
		m_parts[i] = boost::make_shared<WvoJumpSplinterPart>(name.c_str(), m_spMatrixNodeTransform->m_Transform, m_pMember->m_CastShadow);
		in_pGameDocument->AddGameObject(m_parts[i], "main", this);
	}
	
	Sonic::CObjectBase::AddCallback(in_rWorldHolder, in_pGameDocument, in_spDatabase);
}

void WvoJumpSplinter::SetUpdateParallel
(
	const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo
)
{
	if (!m_started) return;
	
	Update(in_rUpdateInfo);
	m_spAnimPose->Update(in_rUpdateInfo.DeltaTime);

	if (Common::IsAnimationFinished(this))
	{
		Kill();
		return;
	}
}

bool WvoJumpSplinter::ProcessMessage
(
	Hedgehog::Universe::Message& message, 
	bool flag
)
{
	if (flag)
	{
		if (message.Is<Sonic::Message::MsgNotifyObjectEvent>())
		{
			auto& msg = static_cast<Sonic::Message::MsgNotifyObjectEvent&>(message);
			if (msg.m_Event == 6)
			{
				m_started = true;
				Common::ToggleRigidBodyCollision(m_spRigidBody.get(), false);

				SharedPtrTypeless sfx;
				Common::ObjectPlaySound(this, 200601008, sfx);

				for (int i = 0; i < 4; i++)
				{
					m_parts[i]->Start();
				}
			}
			return true;
		}

		if (message.Is<Sonic::Message::MsgGetJumpChainTransform>())
		{
			auto& msg = static_cast<Sonic::Message::MsgGetJumpChainTransform&>(message);
			if (msg.m_Index == 4)
			{
				if (!Common::fSendMessageToSetObject(this, m_Data.m_TargetID, boost::make_shared<Sonic::Message::MsgGetJumpChainTransform>(msg.m_pPosition, msg.m_pRotation)))
				{
					// if not Orca fallback to object transform
					Common::fSendMessageToSetObject(this, m_Data.m_TargetID, boost::make_shared<Sonic::Message::MsgGetPosition>(msg.m_pPosition));
					Common::fSendMessageToSetObject(this, m_Data.m_TargetID, boost::make_shared<Sonic::Message::MsgGetRotation>(msg.m_pRotation));
				}
			}
			else
			{
				// splinter parts
				hh::mr::CTransform const transform = m_parts[msg.m_Index]->GetPlayerTransform();
				*msg.m_pPosition = transform.m_Position;
				*msg.m_pRotation = transform.m_Rotation;
			}

			return true;
		}
	}

	return Sonic::CObjectBase::ProcessMessage(message, flag);
}
