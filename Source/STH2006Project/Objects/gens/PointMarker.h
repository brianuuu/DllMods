/*----------------------------------------------------------*/
///	Author: brianuuuSonic https://github.com/brianuuu
///	Year: 2027
///	Description: Add IsInvisible param to PointMarker
/*----------------------------------------------------------*/

#pragma once
class PointMarker : public Sonic::CObjectBase
{
public:
	static uint32_t const c_size = 0x1F8;
	INSERT_PADDING(0xF8);
	bool m_isInvisible = false;

public:
	static void applyPatches();
};

BB_ASSERT_OFFSETOF(PointMarker, m_isInvisible, PointMarker::c_size);
