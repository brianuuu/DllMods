#include "NextGenPhysics.h"

#include "Configuration.h"
#include "System/Application.h"
#include "Utils/AnimationSetPatcher.h"

#include "NextGenSonic.h"
#include "NextGenBlaze.h"
#include "NextGenShadow.h"

//---------------------------------------------------
// CSonicRotation
//---------------------------------------------------
float const NextGenPhysics::c_funcMaxTurnRate = 400.0f;
float const NextGenPhysics::c_funcTurnRateMultiplier = PI_F * 10.0f;
HOOK(void, __stdcall, NextGenSonic_CSonicRotationAdvance, 0xE310A0, void* a1, float* targetDir, float turnRate1, float turnRateMultiplier, bool noLockDirection, float turnRate2)
{
    CSonicStateFlags* flags = Common::GetSonicStateFlags();
    if (flags->KeepRunning || flags->Boost)
    {
        // In auto-run section, reduce turning rate so player can tap joystick and not get flinged
        Eigen::Vector3f playerVelocity;
        Common::GetPlayerVelocity(playerVelocity);

        // 100 turn rate at speed 60, 90 turn rate at speed 85
        float speed = playerVelocity.norm();
        float turnRate = 0.4f * (85.0f - speed) + 90.0f;
        Common::ClampFloat(turnRate, 80.0f, flags->KeepRunning ? 100.0f : 110.0f);

        originalNextGenSonic_CSonicRotationAdvance(a1, targetDir, turnRate, NextGenPhysics::c_funcTurnRateMultiplier * 0.5f, noLockDirection, turnRate);
    }
    else if (noLockDirection && !Common::IsPlayerOnBoard())
    {
        // If direction is not locked, pump up turn rate
        originalNextGenSonic_CSonicRotationAdvance(a1, targetDir, NextGenPhysics::c_funcMaxTurnRate, NextGenPhysics::c_funcTurnRateMultiplier, noLockDirection, NextGenPhysics::c_funcMaxTurnRate);
    }
    else
    {
        originalNextGenSonic_CSonicRotationAdvance(a1, targetDir, turnRate1, turnRateMultiplier, noLockDirection, turnRate2);
    }
}

void NextGenPhysics::applyCSonicRotationAdvance(void* This, float* targetDir, float turnRate1, float turnRateMultiplier, bool noLockDirection, float turnRate2)
{
    originalNextGenSonic_CSonicRotationAdvance(This, targetDir, turnRate1, turnRateMultiplier, noLockDirection, turnRate2);
}

void NextGenPhysics::getActionButtonStates(bool& bDown, bool& bPressed, bool& bReleased)
{
    Sonic::SPadState const* padState = &Sonic::CInputState::GetInstance()->GetPadState();
    Sonic::EKeyState const actionButton = Sonic::EKeyState::eKeyState_X;

    bDown = padState->IsDown(actionButton);
    bPressed = padState->IsTapped(actionButton);

    // Release button doesn't work for keyboard, get from Application.h
    bReleased = Application::getKeyIsReleased(actionButton);
    //bReleased = padState->IsReleased(actionButton);
}

//---------------------------------------------------
// Light Speed Dash
//---------------------------------------------------
bool NextGenPhysics::checkUseLightSpeedDash()
{
    if (!*PLAYER_CONTEXT) return false;
    if (*(uint32_t*)((uint32_t)*PLAYER_CONTEXT + 0x12BC))
    {
        *(uint32_t*)((uint32_t)*PLAYER_CONTEXT + 0x12C0) = 0;
        StateManager::ChangeState(StateAction::LightSpeedDash, *PLAYER_CONTEXT);
        return true;
    }

    return false;
}

void __declspec(naked) lightDashHigherPriority()
{
    static uint32_t returnAddress = 0xDFDDD0;
    static uint32_t successAddress = 0xDFDDED;
    static uint32_t fpLightSpeedDash = 0xDFB3F0;
    __asm
    {
        // Check light speed dash
        call    [fpLightSpeedDash]
        test    al, al
        jz      jump
        jmp     [successAddress]

        // Original check B-button actions
        jump:
        push    [0x15F55A4]
        jmp     [returnAddress]
    }
}

float m_lightdashCountdown = 0.0f;
HOOK(int*, __fastcall, NextGenPhysics_CSonicStateLightSpeedDashAdvance, 0x1231810, void* This)
{
    if (m_lightdashCountdown < 1.5f && Common::GetSonicStateFlags()->KeepRunning)
    {
        WRITE_JUMP(0xE16CCE, (void*)0xE16EEB);
        m_lightdashCountdown = 1.5f;
    }
    return originalNextGenPhysics_CSonicStateLightSpeedDashAdvance(This);
}

HOOK(void, __fastcall, NextGenPhysics_CSonicUpdate, 0xE6BF20, void* This, void* Edx, float* dt)
{
    if (m_lightdashCountdown > 0.0f)
    {
        m_lightdashCountdown -= *dt;
        if (m_lightdashCountdown <= 0.0f)
        {
            WRITE_MEMORY(0xE16CCE, uint8_t, 0x0F, 0x85, 0x17, 0x02, 0x00, 0x00);
        }
    }
    originalNextGenPhysics_CSonicUpdate(This, Edx, dt);
}

//---------------------------------------------------
// Utils
//---------------------------------------------------
void NextGenPhysics::keepConstantHorizontalVelocity(float hSpeed)
{
    Eigen::Vector3f velocity;
    Common::GetPlayerVelocity(velocity);
    float vSpeed = velocity.y();
    Eigen::Vector3f hVel = velocity;
    hVel.y() = 0.0f;

    // Keep constant horizontal velocity
    velocity = hVel.normalized() * hSpeed;
    velocity.y() = vSpeed;
    Common::SetPlayerVelocity(velocity);
}

void __declspec(naked) NextGenPhysics_disableGroundBoost()
{
    static uint32_t returnAddress = 0xDFF270;
    static uint32_t failAddress = 0xDFF2CB;
    __asm
    {
        // disable air boost for normal Sonic
        mov     eax, [ebx + 534h]
        mov     eax, [eax + 4]
        cmp     byte ptr[eax + 6Fh], 0
        jz      jump

        // original function
        movss   xmm0, dword ptr[ebx + 5BCh]
        jmp     [returnAddress]

        jump:
        jmp     [failAddress]
    }
}

void __declspec(naked) NextGenPhysics_disableAirBoost()
{
    static uint32_t returnAddress = 0xDFE094;
    static uint32_t failAddress = 0xDFDFE6;
    __asm
    {
        // disable air boost for normal Sonic
        mov     eax, [esi + 534h]
        mov     eax, [eax + 4]
        cmp     byte ptr[eax + 6Fh], 0
        jz      jump

        // original function
        movss   xmm0, dword ptr[esi + 5BCh]
        jmp     [returnAddress]

        jump:
        jmp     [failAddress]
    }
}

void NextGenPhysics::toggleBoost(bool enabled)
{
    if (enabled)
    {
        WRITE_MEMORY(0xDFF268, uint8_t, 0xF3, 0x0F, 0x10, 0x83, 0xBC);
        WRITE_MEMORY(0xDFE05F, uint8_t, 0xF3, 0x0F, 0x10, 0x86, 0xBC);
    }
    else
    {
        // Disable boost for normal Sonic only
        WRITE_JUMP(0xDFF268, NextGenPhysics_disableGroundBoost);
        WRITE_JUMP(0xDFE05F, NextGenPhysics_disableAirBoost);
    }
}

bool NextGenPhysics::m_enableAutoRunAction = true;
bool NextGenPhysics::m_enableStomp = true;
void NextGenPhysics::toggleAutoRunAction(bool enabled)
{
    if (enabled && !NextGenPhysics::m_enableAutoRunAction)
    {
        // Enable stomping (if it wasn't disabled)
        if (m_enableStomp)
        {
            WRITE_MEMORY(0xDFDDB3, uint8_t, 0x75);
        }
    }
    else if (!enabled && NextGenPhysics::m_enableAutoRunAction)
    {
        // Disable stomping
        m_enableStomp = *(uint8_t*)0xDFDDB3 == 0x75;
        WRITE_MEMORY(0xDFDDB3, uint8_t, 0xEB);
    }

    NextGenPhysics::m_enableAutoRunAction = enabled;
}

FUNCTION_PTR(void, __thiscall, UpdateHomingCollision2D, 0xE642F0, Sonic::Player::CPlayerSpeedContext* This);
FUNCTION_PTR(void, __thiscall, UpdateHomingCollision3D, 0xE64410, Sonic::Player::CPlayerSpeedContext* This);
float HomingLockonCollisionFar2DPrev = 0.0f;
float HomingLockonCollisionFarN2DPrev = 0.0f;
float HomingLockonCollisionFar3DPrev = 0.0f;
float HomingLockonCollisionFarN3DPrev = 0.0f;
float* HomingLockonCollisionFar2D = nullptr;
float* HomingLockonCollisionFarN2D = nullptr;
float* HomingLockonCollisionFar3D = nullptr;
float* HomingLockonCollisionFarN3D = nullptr;
void NextGenPhysics::setHomingCollisionDistance(float dist)
{
    auto* context = Sonic::Player::CPlayerSpeedContext::GetInstance();

    if (dist <= 0.0f)
    {
        // Revert homing attack param
        if (HomingLockonCollisionFar2D && HomingLockonCollisionFarN2D && HomingLockonCollisionFar3D && HomingLockonCollisionFarN3D)
        {
            *HomingLockonCollisionFar2D = HomingLockonCollisionFar2DPrev;
            *HomingLockonCollisionFarN2D = HomingLockonCollisionFarN2DPrev;
            *HomingLockonCollisionFar3D = HomingLockonCollisionFar3DPrev;
            *HomingLockonCollisionFarN3D = HomingLockonCollisionFarN3DPrev;

            UpdateHomingCollision2D(context);
            UpdateHomingCollision3D(context);
        }

        // Disable pointers
        HomingLockonCollisionFar2D = nullptr;
        HomingLockonCollisionFarN2D = nullptr;
        HomingLockonCollisionFar3D = nullptr;
        HomingLockonCollisionFarN3D = nullptr;
    }
    else if(Common::fGetPlayerParameterPtr(EPlayerParameter::HomingLockonCollisionFar, *(void**)0x1E61C5C, HomingLockonCollisionFar2D)
         && Common::fGetPlayerParameterPtr(EPlayerParameter::HomingLockonCollisionFarN, *(void**)0x1E61C5C, HomingLockonCollisionFarN2D)
         && Common::fGetPlayerParameterPtr(EPlayerParameter::HomingLockonCollisionFar, *(void**)0x1E61C54, HomingLockonCollisionFar3D)
         && Common::fGetPlayerParameterPtr(EPlayerParameter::HomingLockonCollisionFarN, *(void**)0x1E61C54, HomingLockonCollisionFarN3D))
    {
        HomingLockonCollisionFar2DPrev = *HomingLockonCollisionFar2D;
        HomingLockonCollisionFarN2DPrev = *HomingLockonCollisionFarN2D;
        HomingLockonCollisionFar3DPrev = *HomingLockonCollisionFar3D;
        HomingLockonCollisionFarN3DPrev = *HomingLockonCollisionFarN3D;

        *HomingLockonCollisionFar2D = dist;
        *HomingLockonCollisionFarN2D = dist;
        *HomingLockonCollisionFar3D = dist;
        *HomingLockonCollisionFarN3D = dist;

        UpdateHomingCollision2D(context);
        UpdateHomingCollision3D(context);
    }
}

void NextGenPhysics::setLockOnFilter(uint32_t filter)
{
    auto* context = Sonic::Player::CPlayerSpeedContext::GetInstance();

    // allow keeping previous target if it's in the new filter list
    if (filter > 0 && context->m_HomingAttackTargetActorID)
    {
        uint32_t lockOnType = 0u;
        context->m_pPlayer->SendMessageImm(context->m_HomingAttackTargetActorID, boost::make_shared<Sonic::Message::MsgGetLockOnType>(lockOnType));

        if ((lockOnType & filter) == 0)
        {
            Common::SonicContextHudHomingAttackClear(context);
        }
    }

    m_lockOnFilter = filter;
}

std::vector<NextGenPhysics::TargetData> NextGenPhysics::m_targetData;
uint32_t NextGenPhysics::m_lockOnFilter = 0;

HOOK(int, __stdcall, NextGenPhysics_HomingUpdate, 0xE5FF10, Sonic::Player::CPlayerSpeedContext* context)
{
    return originalNextGenPhysics_HomingUpdate(context);
}

bool NextGenPhysics::addTargetData(uint32_t actorID, float dist, uint32_t priority)
{
    if (m_lockOnFilter > 0)
    {
        auto* context = Sonic::Player::CPlayerSpeedContext::GetInstance();

        bool matched = false;
        if (m_lockOnFilter & LockOnType::LOT_Enemy)
        {
            // check enemy manually for legacy support
            uint32_t enemyType = 0u;
            context->m_pPlayer->SendMessageImm(actorID, boost::make_shared<Sonic::Message::MsgGetEnemyType>(&enemyType));
            matched = enemyType > 0;
        }

        if (!matched)
        {
            uint32_t lockOnType = 0u;
            context->m_pPlayer->SendMessageImm(actorID, boost::make_shared<Sonic::Message::MsgGetLockOnType>(lockOnType));
            matched = (lockOnType & m_lockOnFilter) > 0;
        }

        if (!matched)
        {
            return false;
        }
    }

    for (TargetData const& data : m_targetData)
    {
        if (data.m_actorID == actorID)
        {
            return false;
        }
    }

    m_targetData.push_back(TargetData{ actorID, dist, priority });
    return true;
}

void NextGenPhysics::removeTargetData(uint32_t actorID)
{
    for (auto it = m_targetData.begin(); it != m_targetData.end(); it++)
    {
        if (it->m_actorID == actorID)
        {
            m_targetData.erase(it);
            return;
        }
    }
}

void NextGenPhysics::sortTargetData()
{
    // sort by priority then distance
    std::sort(NextGenPhysics::m_targetData.begin(), NextGenPhysics::m_targetData.end(),
        [](NextGenPhysics::TargetData const& a, NextGenPhysics::TargetData const& b)
        {
            return a.m_priority > b.m_priority || (a.m_priority == b.m_priority && a.m_dist < b.m_dist);
        }
    );
}

void __declspec(naked) NextGenPhysics_GetAllHomingTargets()
{
    static uint32_t returnAddress = 0xE7484F;
    static uint32_t failAddress = 0xE7487B;
    __asm
    {
        fstp    [esp + 14h]
        
        mov     esi, [esp + 18h]
        mov     ecx, [esp + 14h]
        mov     eax, [esp + 34h]

        push    esi
        push    ecx
        push    eax
        call    NextGenPhysics::addTargetData
        add     esp, 0xC

        // fail lock-on filter
        test    al, al
        jnz     jump
        jmp     [failAddress]

        // original function
        jump:
        fld     [esp + 14h]
        jmp     [returnAddress]
    }
}

void NextGenPhysics::homingUpdate(bool getAll)
{
    if (getAll)
    {
        // Ignore priority comparison
        WRITE_NOP(0xE74593, 6);
        WRITE_JUMP(0xE74847, NextGenPhysics_GetAllHomingTargets);
    }

    m_targetData.clear();
    originalNextGenPhysics_HomingUpdate(Sonic::Player::CPlayerSpeedContext::GetInstance());

    if (getAll)
    {
        // Resume
        WRITE_MEMORY(0xE74593, uint8_t, 0x0F, 0x8C, 0xE5, 0x02, 0x00, 0x00);
        WRITE_MEMORY(0xE74847, uint8_t, 0xD9, 0x5C, 0x24, 0x14, 0xD9);
    }
}

//---------------------------------------------------
// CSonicSetMaxSpeed
//---------------------------------------------------
HOOK(void, __fastcall, NextGenPhysics_CSonicSetMaxSpeedBasis, 0xDFBCA0, int* This)
{
    originalNextGenPhysics_CSonicSetMaxSpeedBasis(This);

    if (Common::IsPlayerOnBoard() && !Common::GetSonicStateFlags()->Boost)
    {
        *Common::GetPlayerMaxSpeed() = 26.0f;
    }
}

//---------------------------------------------------
// CEnemyPawnSheild
//---------------------------------------------------
HOOK(bool, __fastcall, NextGenPhysics_CEnemyPawnSheildMsgHitEventCollision, 0xB87A50, bool* This, void* Edx, hh::fnd::Message& message)
{
    bool result = originalNextGenPhysics_CEnemyPawnSheildMsgHitEventCollision(This, Edx, message);
   
    // don't get stuck in guard state if not hit by Sonic
    auto* context = Sonic::Player::CPlayerSpeedContext::GetInstance();
    if (message.m_SenderActorID != context->m_pPlayer->m_ActorID)
    {
        This[769] = 0;
    }

    return result;
}

//---------------------------------------------------
// Trick System
//---------------------------------------------------
HOOK(void, __fastcall, NextGenPhysics_MsgApplyImpulse, 0xE6CFA0, void* This, void* Edx, MsgApplyImpulse* message)
{
    // Fix trick start animation
    WRITE_MEMORY(0xE6D3E8, uint32_t, 0x15F8CC4); // TrickPrepare

    if (Common::IsPlayerSuper())
    {
        // Fix Super Form JumpBoard animation
        WRITE_MEMORY(0xE6D1C2, uint32_t, 0x15F8A04); // JumpBoard
        WRITE_MEMORY(0xE6D23F, uint32_t, 0x15F8A04); // JumpBoardSpecialL
        WRITE_MEMORY(0xE6D209, uint32_t, 0x15F8A04); // JumpBoardSpecialR
    }
    else
    {
        // Original code
        WRITE_MEMORY(0xE6D1C2, uint32_t, 0x15F89C0); // JumpBoard
        WRITE_MEMORY(0xE6D23F, uint32_t, 0x15F89DC); // JumpBoardSpecialL
        WRITE_MEMORY(0xE6D209, uint32_t, 0x15F89F0); // JumpBoardSpecialR
    }

    originalNextGenPhysics_MsgApplyImpulse(This, Edx, message);
}

void __declspec(naked) noTrickRainbowRing()
{
    static uint32_t returnAddress = 0xE6D417;
    __asm
    {
        // Copied from dash ring case 8
        mov     eax, [ebx]
        mov     edx, [eax + 11Ch]
        push    1
        push    1
        push    ecx
        lea     ecx, [esp + 0ACh - 64h]
        fstp    [esp]
        push    ecx
        mov     ecx, ebx
        call    edx

        jmp     [returnAddress]
    }
}

//---------------------------------------------------
// Homing Attack
//---------------------------------------------------
bool NextGenPhysics::m_useHomingDownSpeed = true;
float NextGenPhysics::m_homingDownSpeed = 0.0f;
float const c_homingDownSpeedAdd = 15.0f;
SharedPtrTypeless homingPfxHandle;
HOOK(int, __fastcall, NextGenPhysics_CSonicStateHomingAttackBegin, 0x1232040, hh::fnd::CStateMachineBase::CStateBase* This)
{
    // Remember down speed just before homing attack
    if (Configuration::m_physics)
    {
        Eigen::Vector3f playerVelocity;
        Common::GetPlayerVelocity(playerVelocity);
        NextGenPhysics::m_homingDownSpeed = min(playerVelocity.y(), 0.0f);
        //printf("Down speed = %.3f\n", NextGenPhysics::m_homingDownSpeed);
    }

    auto* context = (Sonic::Player::CPlayerSpeedContext*)This->GetContextBase();
    bool disableEffect = NextGenShadow::CheckChaosSnapTarget();

    // Play homing attack pfx
    if (!disableEffect)
    {
        void* matrixNode = (void*)((uint32_t)*PLAYER_CONTEXT + 0x30);
        Common::fCGlitterCreate(*PLAYER_CONTEXT, homingPfxHandle, matrixNode, "ef_ch_sng_homing", 1);
    }

    // Apply motion blur
    WRITE_NOP(0x6577F4, 6);

    return originalNextGenPhysics_CSonicStateHomingAttackBegin(This);
}

HOOK(int*, __fastcall, NextGenPhysics_CSonicStateHomingAttackEnd, 0x1231F80, void* This)
{
    // Apply down speed before homing attack
    if (Configuration::m_physics && StateManager::isCurrentAction(StateAction::Fall) && NextGenPhysics::m_useHomingDownSpeed)
    {
        Eigen::Vector3f playerVelocity;
        Common::GetPlayerVelocity(playerVelocity);
        playerVelocity.y() += NextGenPhysics::m_homingDownSpeed - c_homingDownSpeedAdd;
        Common::SetPlayerVelocity(playerVelocity);
    }

    NextGenPhysics::m_useHomingDownSpeed = true;

    // Kill homing pfx
    Common::fCGlitterEnd(*PLAYER_CONTEXT, homingPfxHandle, Configuration::m_model == Configuration::ModelType::Shadow);

    // Disable motion blur
    WRITE_MEMORY(0x6577F4, uint8_t, 0x0F, 0x84, 0xE5, 0x01, 0x00, 0x00);

    return originalNextGenPhysics_CSonicStateHomingAttackEnd(This);
}

void NextGenPhysics::killHomingAttackParticle()
{
    // Kill homing pfx
    Common::fCGlitterEnd(*PLAYER_CONTEXT, homingPfxHandle, true);
}

void __declspec(naked) noAirDashOutOfControl()
{
    static uint32_t returnAddress = 0x1232445;
    static uint32_t skipAddress = 0x1232450;
    __asm
    {
        mov     byte ptr [ecx + 17h], 0

        // Check where we have lock-on target
        cmp     dword ptr[ebx + 0E98h], 0
        jnz     jump

        // Air dash, skip out of control
        mov     [esi + 80h], 0
        jmp     [skipAddress]

        // Out of control prep
        jump:
        push    ecx
        fstp    [esp]
        push    ebx
        jmp     [returnAddress]
    }
}

//---------------------------------------------------
// Handle MsgGetEnemyType (for Shadow's Chaos Snap)
//---------------------------------------------------
bool ProcessEnemyMessage(hh::fnd::CMessageActor* This, hh::fnd::Message& message, bool flag, EnemyType enemyType)
{
    if (flag && message.Is<Sonic::Message::MsgGetEnemyType>())
    {
        auto& msg = static_cast<Sonic::Message::MsgGetEnemyType&>(message);
        *msg.m_pType = enemyType;
        return true;
    }

    if (flag && message.Is<Sonic::Message::MsgGetLockOnType>())
    {
        auto& msg = static_cast<Sonic::Message::MsgGetLockOnType&>(message);
        *msg.m_pType = LockOnType::LOT_Enemy;
        return true;
    }

    return false;
}

HOOK(bool, __fastcall, NextGenPhysics_CEnemyBaseProcessMessage, 0xBE0790, hh::fnd::CMessageActor* This, void* Edx, hh::fnd::Message& message, bool flag)
{
    if (ProcessEnemyMessage(This, message, flag, EnemyType::ET_Normal))
    {
        return true;
    }

    return originalNextGenPhysics_CEnemyBaseProcessMessage(This, Edx, message, flag);
}

HOOK(bool, __fastcall, NextGenPhysics_CRivalMetalSonicProcessMessage, 0xCD2760, hh::fnd::CMessageActor* This, void* Edx, hh::fnd::Message& message, bool flag)
{
    if (ProcessEnemyMessage(This, message, flag, EnemyType::ET_Boss))
    {
        return true;
    }

    return originalNextGenPhysics_CRivalMetalSonicProcessMessage(This, Edx, message, flag);
}

HOOK(bool, __fastcall, NextGenPhysics_CRivalShadowProcessMessage, 0xCB4CB0, hh::fnd::CMessageActor* This, void* Edx, hh::fnd::Message& message, bool flag)
{
    if (ProcessEnemyMessage(This, message, flag, EnemyType::ET_Boss))
    {
        return true;
    }

    return originalNextGenPhysics_CRivalShadowProcessMessage(This, Edx, message, flag);
}

HOOK(bool, __fastcall, NextGenPhysics_CRivalSilverProcessMessage, 0xC8B8F0, hh::fnd::CMessageActor* This, void* Edx, hh::fnd::Message& message, bool flag)
{
    if (ProcessEnemyMessage(This, message, flag, EnemyType::ET_ChaseBoss))
    {
        return true;
    }

    return originalNextGenPhysics_CRivalSilverProcessMessage(This, Edx, message, flag);
}

HOOK(bool, __fastcall, NextGenPhysics_CBossPerfectChaosProcessMessage, 0xC122D0, hh::fnd::CMessageActor* This, void* Edx, hh::fnd::Message& message, bool flag)
{
    if (ProcessEnemyMessage(This, message, flag, EnemyType::ET_Boss))
    {
        return true;
    }

    return originalNextGenPhysics_CBossPerfectChaosProcessMessage(This, Edx, message, flag);
}

HOOK(bool, __fastcall, NextGenPhysics_CBossEggDragoonTargetProcessMessage, 0xC38C30, hh::fnd::CMessageActor* This, void* Edx, hh::fnd::Message& message, bool flag)
{
    if (ProcessEnemyMessage(This, message, flag, EnemyType::ET_ChaseBoss))
    {
        return true;
    }

    return originalNextGenPhysics_CBossEggDragoonTargetProcessMessage(This, Edx, message, flag);
}

//---------------------------------------------------
// PlaTram Buttom Fix
//---------------------------------------------------
void __declspec(naked) CObjPlaTramCarBoostButtonChange()
{
    static uint32_t successAddress = 0xF368C4;
    static uint32_t returnAddress = 0xF3691D;
    __asm
    {
        test    word ptr [esi], 0x8000
        jz      jump
        jmp     [successAddress]

        jump:
        jmp     [returnAddress]
    }
}

//---------------------------------------------------
// CSonicStateFall
//---------------------------------------------------
uint8_t pendingFallAnimation = 0;
HOOK(int, __fastcall, NextGenPhysics_CSonicStateFallBegin, 0x1118FB0, void* This)
{
    alignas(16) MsgGetAnimationInfo message {};
    Common::SonicContextGetAnimationInfo(message);
    //printf("Animation = %s\n", message.m_name);

    if (message.IsAnimation("UpReelEnd") ||
        message.IsAnimation("LookBack") ||
        message.IsAnimation("DashRingL") ||
        message.IsAnimation("DashRingR") ||
        message.IsAnimation("JumpSpring") ||
        message.IsAnimation("JumpBoard") ||
        message.IsAnimation("JumpBoardRev") ||
        message.IsAnimation("JumpBoardSpecialL") ||
        message.IsAnimation("JumpBoardSpecialR"))
    {
        // Delay transition to SpinFall until we start falling
        pendingFallAnimation = 1;
        
    }
    else if (message.IsAnimation("TrickPrepare"))
    {
        // fixed time to change animation
        pendingFallAnimation = 2;
    }
    else if (message.IsAnimation("TrickJumpStart") || message.IsAnimation("TrickSG"))
    {
        // do not change animation for QTE
        pendingFallAnimation = 3;
    }
    else
    {
        pendingFallAnimation = 0;
    }

    if (pendingFallAnimation == 0)
    {
        // revert default changing to Fall
        WRITE_MEMORY(0x111911F, uint8_t, 0x8D, 0x8E, 0xA0, 0x02, 0x00, 0x00);
    }
    else
    {
        // handle animation change ourself
        WRITE_JUMP(0x111911F, (void*)0x1119188);
    }

    return originalNextGenPhysics_CSonicStateFallBegin(This);
}

HOOK(bool, __fastcall, NextGenPhysics_CSonicStateFallAdvance, 0x1118C50, void* This)
{
    switch (pendingFallAnimation)
    {
    case 2:
    {
        // Trick animation
        alignas(16) MsgGetAnimationInfo message {};
        Common::SonicContextGetAnimationInfo(message);

        if (message.m_frame >= 92.0f)
        {
            Common::SonicContextChangeAnimation("Fall");
            pendingFallAnimation = false;
        }

        break;
    }
    case 1:
    {
        // Other animations
        Eigen::Vector3f playerVelocity;
        Common::GetPlayerVelocity(playerVelocity);
        float const vSpeed = playerVelocity.y();
        playerVelocity.y() = 0.0f;
        float const hSpeed = playerVelocity.norm();

        if (vSpeed < 5.0f)
        {
            Common::SonicContextChangeAnimation(hSpeed <= 5.0f ? AnimationSetPatcher::SpinFallSpring : AnimationSetPatcher::SpinFall);
            pendingFallAnimation = false;
        }

        break;
    }
    default: break;
    }

    return originalNextGenPhysics_CSonicStateFallAdvance(This);
}

//---------------------------------------------------
// Fix Generations layout
//---------------------------------------------------
std::string m_setdataLayer;
HOOK(bool, __stdcall, NextGenPhysics_ParseSetdata, 0xEB5050, void* a1, char** pFileName, void* a3, void* a4, uint8_t a5, uint8_t a6)
{
    m_setdataLayer = std::string(*(char**)pFileName);
    bool result = originalNextGenPhysics_ParseSetdata(a1, pFileName, a3, a4, a5, a6);
    m_setdataLayer.clear();

    return result;
}

HOOK(uint32_t*, __fastcall, NextGenPhysics_ReadXmlData, 0xCE5FC0, uint32_t size, char* pData, void* a3, uint32_t* a4)
{
    if (!m_setdataLayer.empty())
    {
        // Move EnemyTaker3D at beginning of Crisis City Act 2 so 06 physics can reach it
        if (Common::GetCurrentStageID() == SMT_csc200)
        {
            char* pEnemyTaker3DPosX = strstr(pData, "<x>-1026</x>\n      <y>9</y>\n      <z>-1</z>");
            if (pEnemyTaker3DPosX)
            {
                pEnemyTaker3DPosX[6] = '3';
                pEnemyTaker3DPosX[7] = '3';
            }
        }
    }

    return originalNextGenPhysics_ReadXmlData(size, pData, a3, a4);
}

//---------------------------------------------------
// Main Apply Patches
//---------------------------------------------------
void NextGenPhysics::applyPatches()
{
    // Change character movement aniamtion speeds
    applyCharacterAnimationSpeed();

    // Always disable jump ball sfx
    WRITE_MEMORY(0x11BCC7E, int, -1);

    // Always disable lightdash voice
    WRITE_MEMORY(0x1231964, uint8_t, 0xEB);

    // Fix Super Form's JumpBoard animation, and fix trick animation
    INSTALL_HOOK(NextGenPhysics_MsgApplyImpulse);

    // Disable ef_ch_sps_yh1_spinattack on Super Form 
    WRITE_STRING(0x15F99DC, "");

    // Disable bobsleigh boost effect
    WRITE_STRING(0x164330C, "");

    // Maintain down speed when homing attack finished (for 06 physics)
    // Apply Motion Blur during Homing Attack
    INSTALL_HOOK(NextGenPhysics_CSonicStateHomingAttackBegin);
    INSTALL_HOOK(NextGenPhysics_CSonicStateHomingAttackEnd);

    // Handle MsgGetEnemyType
    INSTALL_HOOK(NextGenPhysics_CEnemyBaseProcessMessage);
    INSTALL_HOOK(NextGenPhysics_CRivalMetalSonicProcessMessage);
    INSTALL_HOOK(NextGenPhysics_CRivalShadowProcessMessage);
    INSTALL_HOOK(NextGenPhysics_CRivalSilverProcessMessage);
    INSTALL_HOOK(NextGenPhysics_CBossPerfectChaosProcessMessage);
    INSTALL_HOOK(NextGenPhysics_CBossEggDragoonTargetProcessMessage);

    // Gunner ignore slip damage
    WRITE_MEMORY(0xBAA40F, uint8_t, 0xEB);

    // Disable trick system
    if (Configuration::m_noTrick)
    {
        applyNoTrickPatches();
    }

    // 06 physics general code
    if (Configuration::m_physics)
    {
        // Increase turning rate
        INSTALL_HOOK(NextGenSonic_CSonicRotationAdvance);

        // No out of control for air dash
        WRITE_JUMP(0x123243C, noAirDashOutOfControl);

        // Disable jumpball collision and bounce on objects
        WRITE_MEMORY(0x1118FFA, uint8_t, 0xC2, 0xC5); // Fall state
        WRITE_MEMORY(0x1118B16, uint8_t, 0xEB); 
        WRITE_MEMORY(0x11BCC4B, uint8_t, 0x71); // JumpBall
        WRITE_MEMORY(0x11BCAD6, uint8_t, 0xEB);

        // Drop all rings when getting damaged
        WRITE_MEMORY(0xE6628E, uint8_t, 0xEB);
        WRITE_MEMORY(0xE6CCDE, uint8_t, 0xEB);

        // Make board speed slightly faster
        INSTALL_HOOK(NextGenPhysics_CSonicSetMaxSpeedBasis);
    }

    // CShockWave changes
    {
        // Set CShockWave to use DamageID_SonicMedium
        WRITE_MEMORY(0x123CE81, uint32_t, 0x1E0BE2C);

        // Prevent crashing if damage type is outside array
        WRITE_JUMP(0x4F8818, (void*)0x4F8837);

        // Fix CEnemyPawnSheild if it got hit by something other than Sonic
        INSTALL_HOOK(NextGenPhysics_CEnemyPawnSheildMsgHitEventCollision);
    }

    // Change all actions to X button, change boost to R2
    if (Configuration::m_characterMoveset)
    {
        // Check for light speed dash before stomp
        WRITE_JUMP(0xDFDDCB, lightDashHigherPriority);

        // X actions
        if (Configuration::m_model == Configuration::ModelType::Shadow && Configuration::Shadow::m_moveset == Configuration::ShadowMovesetType::Gens)
        {
            // change boost to R2 only
            WRITE_STRING(0x16A6AA4, "ui_sd_btn_guide");
        }
        else
        {
            WRITE_MEMORY(0xDFDDBD, uint32_t, 4);    // Stomping
            WRITE_MEMORY(0xDFDE7F, uint32_t, 4);    // Unknown B hold
            WRITE_MEMORY(0xDFDEBA, uint32_t, 4);    // GrindSquat start
            WRITE_MEMORY(0xDFF6E5, uint32_t, 4);    // Stomp, slide, squat start
            WRITE_MEMORY(0xDFFD5F, uint32_t, 4);    // LightSpeedDashReady
            WRITE_MEMORY(0xE4910E, uint8_t, 4);     // Board Squat
            WRITE_MEMORY(0x111761A, uint32_t, 4);   // LightSpeedDash
            WRITE_MEMORY(0x1118970, uint32_t, 4);   // GrindSquat end
            WRITE_MEMORY(0x11D6B03, uint32_t, 4);   // Sliding end
            WRITE_MEMORY(0x1230BB6, uint32_t, 4);   // Squat end

            // Change notification buttons
            WRITE_STRING(0x16A6AA4, "ui_06_btn_guide");
        }

        // R2 actions
        WRITE_MEMORY(0xDFF25B, uint32_t, 32);   // Begin Boost
        WRITE_MEMORY(0xDFDF4C, uint32_t, 32);   // Air Boost
        WRITE_MEMORY(0xE3D991, uint32_t, 32);   // Blast Off
        WRITE_MEMORY(0xE4776B, uint32_t, 32);   // Dummy Boost
        WRITE_MEMORY(0x11177EE, uint32_t, 32);  // Release Boost
        WRITE_MEMORY(0x1118CEE, uint32_t, 32);  // Fall->Water auto Boost
        WRITE_MEMORY(0x111BE61, uint32_t, 32);  // Null Boost release
        WRITE_MEMORY(0x111BEE8, uint32_t, 32);  // Dummy Boost release
        WRITE_MEMORY(0x111D801, uint32_t, 32);  // Board Fall->Water auto Boost
        WRITE_MEMORY(0x11A0716, uint32_t, 32);  // Dummy Boost External
        WRITE_MEMORY(0x11A07D7, uint32_t, 32);  // Speed external control
        WRITE_MEMORY(0x11A0DA8, uint32_t, 32);  // Speed external control
        WRITE_MEMORY(0x11BD057, uint32_t, 32);  // DivingDive start
        WRITE_MEMORY(0x124AF01, uint32_t, 32);  // DivingDive end
        WRITE_JUMP(0xF368BF, CObjPlaTramCarBoostButtonChange); // PlaTramCar

        // Map drift to B-button
        WRITE_MEMORY(0xDF2DFF, uint32_t, 1);
        WRITE_MEMORY(0xDFF62B, uint32_t, 1);
        WRITE_NOP(0xDFF80D, 2);
        WRITE_MEMORY(0xDFF810, uint8_t, 0xB3);
        WRITE_MEMORY(0xDFF816, uint32_t, 1);
        WRITE_MEMORY(0xDFF81B, uint8_t, 0x81);
        WRITE_MEMORY(0x1119549, uint32_t, 1);
        WRITE_MEMORY(0x119910D, uint32_t, 1);
    }

    // After light dash, force using mach speed animation
    INSTALL_HOOK(NextGenPhysics_CSonicStateLightSpeedDashAdvance);
    INSTALL_HOOK(NextGenPhysics_CSonicUpdate);

    // SpinFall
    if (Configuration::m_model != Configuration::ModelType::SonicElise)
    {
        // Transition to Fall immediately without checking down speed for CPlayerSpeedStateSpecialJump
        WRITE_JUMP(0x11DE320, (void*)0x11DE344);

        // Don't transition to FallLarge/Fall
        WRITE_MEMORY(0x1118DE5, uint8_t, 0xEB);
        WRITE_MEMORY(0x1118E94, uint8_t, 0xEB);

        // Change animation at CSonicStateFall base on current animation
        INSTALL_HOOK(NextGenPhysics_CSonicStateFallBegin);
        INSTALL_HOOK(NextGenPhysics_CSonicStateFallAdvance);
    }

    // Apply character specific patches
    switch (Configuration::m_model)
    {
    case Configuration::ModelType::Sonic:
    case Configuration::ModelType::SonicElise:
    {
        NextGenSonic::applyPatches();
        break;
    }
    case Configuration::ModelType::Blaze:
    {
        NextGenBlaze::applyPatches();
        break;
    }
    case Configuration::ModelType::Shadow:
    {
        NextGenShadow::applyPatches();
        break;
    }
    }

    // Fix Generations layout
    if (Configuration::m_physics)
    {
        INSTALL_HOOK(NextGenPhysics_ParseSetdata);
        INSTALL_HOOK(NextGenPhysics_ReadXmlData);
    }
}

void NextGenPhysics::applyPatchesPostInit()
{
    switch (Configuration::m_model)
    {
    case Configuration::ModelType::Sonic:
    {
        NextGenSonic::applyPatchesPostInit();
        break;
    }
    default: break;
    }
}

void NextGenPhysics::applyNoTrickPatches()
{
    // No trick rainbow ring, but keep rainbow ring animation
    WRITE_JUMP(0xE6D3FB, noTrickRainbowRing);

    // Make trick ramp use JumpBaord animation
    WRITE_MEMORY(0x1014866, uint32_t, ImpulseType::JumpBoard);
}

NextGenAnimation NextGenPhysics::m_animationData = NextGenAnimation();
void NextGenPhysics::applyCharacterAnimationSpeed()
{
    // Modifying movement animation speed
    switch (Configuration::m_model)
    {
        case Configuration::ModelType::Sonic:
        {
            NextGenSonic::setAnimationSpeed_Sonic(m_animationData);
            break;
        }
        case Configuration::ModelType::SonicElise:
        {
            NextGenSonic::setAnimationSpeed_Elise(m_animationData);
            break;
        }
        case Configuration::ModelType::Blaze:
        {
            NextGenBlaze::setAnimationSpeed_Blaze(m_animationData);
            break;
        }
        case Configuration::ModelType::Shadow:
        {
            NextGenShadow::setAnimationSpeed_Shadow(m_animationData);
            break;
        }
    }

    WRITE_MEMORY(0x12724AA, float*, &m_animationData.walk_playbackSpeed);
    WRITE_MEMORY(0x12724D7, float*, &m_animationData.walk_speedFactor);

    WRITE_MEMORY(0x127251B, float*, &m_animationData.walkFast_playbackSpeed);
    WRITE_MEMORY(0x1272546, float*, &m_animationData.walkFast_speedFactor);

    WRITE_MEMORY(0x127258A, float*, &m_animationData.jog_playbackSpeed);
    WRITE_MEMORY(0x12725F9, float*, &m_animationData.jog_playbackSpeed);
    WRITE_MEMORY(0x1272668, float*, &m_animationData.jog_playbackSpeed);
    WRITE_MEMORY(0x12725B5, float*, &m_animationData.jog_speedFactor);
    WRITE_MEMORY(0x1272624, float*, &m_animationData.jog_speedFactor);
    WRITE_MEMORY(0x1272693, float*, &m_animationData.jog_speedFactor);

    WRITE_MEMORY(0x12726D7, float*, &m_animationData.run_playbackSpeed);
    WRITE_MEMORY(0x1272746, float*, &m_animationData.run_playbackSpeed);
    WRITE_MEMORY(0x12727B5, float*, &m_animationData.run_playbackSpeed);
    WRITE_MEMORY(0x1272702, float*, &m_animationData.run_speedFactor);
    WRITE_MEMORY(0x1272771, float*, &m_animationData.run_speedFactor);
    WRITE_MEMORY(0x12727E0, float*, &m_animationData.run_speedFactor);

    WRITE_MEMORY(0x1272824, float*, &m_animationData.dash_playbackSpeed);
    WRITE_MEMORY(0x1272893, float*, &m_animationData.dash_playbackSpeed);
    WRITE_MEMORY(0x1272902, float*, &m_animationData.dash_playbackSpeed);
    WRITE_MEMORY(0x127284F, float*, &m_animationData.dash_speedFactor);
    WRITE_MEMORY(0x12728BE, float*, &m_animationData.dash_speedFactor);
    WRITE_MEMORY(0x127292D, float*, &m_animationData.dash_speedFactor);

    WRITE_MEMORY(0x1272971, float*, &m_animationData.jet_playbackSpeed);
    WRITE_MEMORY(0x12729E0, float*, &m_animationData.jet_playbackSpeed);
    WRITE_MEMORY(0x1272A4F, float*, &m_animationData.jet_playbackSpeed);
    WRITE_MEMORY(0x1272ABE, float*, &m_animationData.jetWall_playbackSpeed);
    WRITE_MEMORY(0x1272B2D, float*, &m_animationData.jetWall_playbackSpeed);
    WRITE_MEMORY(0x127299C, float*, &m_animationData.jet_speedFactor);
    WRITE_MEMORY(0x1272A0B, float*, &m_animationData.jet_speedFactor);
    WRITE_MEMORY(0x1272A7A, float*, &m_animationData.jet_speedFactor);
    WRITE_MEMORY(0x1272AE9, float*, &m_animationData.jetWall_speedFactor);
    WRITE_MEMORY(0x1272B58, float*, &m_animationData.jetWall_speedFactor);

    WRITE_MEMORY(0x1272B9C, float*, &m_animationData.boost_playbackSpeed);
    WRITE_MEMORY(0x1272C0B, float*, &m_animationData.boost_playbackSpeed);
    WRITE_MEMORY(0x1272C7A, float*, &m_animationData.boost_playbackSpeed);
    WRITE_MEMORY(0x1272CE9, float*, &m_animationData.boostWall_playbackSpeed);
    WRITE_MEMORY(0x1272D58, float*, &m_animationData.boostWall_playbackSpeed);
    WRITE_MEMORY(0x1272BC7, float*, &m_animationData.boost_speedFactor);
    WRITE_MEMORY(0x1272C36, float*, &m_animationData.boost_speedFactor);
    WRITE_MEMORY(0x1272CA5, float*, &m_animationData.boost_speedFactor);
    WRITE_MEMORY(0x1272D14, float*, &m_animationData.boostWall_speedFactor);
    WRITE_MEMORY(0x1272D83, float*, &m_animationData.boostWall_speedFactor);
}
