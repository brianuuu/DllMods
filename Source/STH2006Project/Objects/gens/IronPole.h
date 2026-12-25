/*----------------------------------------------------------*/
///	Author: brianuuuSonic https://github.com/brianuuu
///	Year: 2026
///	Description: Add IsInvisible param to IronPole3D
/*----------------------------------------------------------*/

#pragma once
class IronPole3D : public Sonic::CGameObject3D
{
public:
	static uint32_t const c_size = 0x210;
	INSERT_PADDING(0x11C);
	bool m_isInvisible = false;

public:
	static void applyPatches();
};

BB_ASSERT_OFFSETOF(IronPole3D, m_isInvisible, IronPole3D::c_size);

