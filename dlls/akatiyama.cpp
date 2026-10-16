/***
*
*	Copyright (c) 1999, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//=========================================================
// akatiyama_rocket: the probe boss's homing missile, made
// from the RPG rocket
//=========================================================

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "nodes.h"
#include "player.h"
#include "gamerules.h"
#include "akatiyama.h"


LINK_ENTITY_TO_CLASS( akatiyama_rocket, CAkatiyama );

TYPEDESCRIPTION	CAkatiyama::m_SaveData[] = 
{
	DEFINE_FIELD( CAkatiyama, m_vecStart, FIELD_VECTOR ),
	DEFINE_FIELD( CAkatiyama, m_vecDir, FIELD_VECTOR ),
	DEFINE_FIELD( CAkatiyama, m_pTarget, FIELD_EHANDLE ),
};
IMPLEMENT_SAVERESTORE( CAkatiyama, CGrenade );

CAkatiyama *CAkatiyama::CreateAkatiyama( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner, CBaseEntity *pTarget )
{
	CAkatiyama *pRocket = GetClassPtr( (CAkatiyama *)NULL );

	UTIL_SetOrigin( pRocket->pev, vecOrigin );
	pRocket->pev->angles = vecAngles;
	pRocket->Spawn();
	pRocket->m_pTarget = pTarget;
	pRocket->pev->owner = pOwner->edict();

	return pRocket;
}

//=========================================================
//=========================================================
void CAkatiyama :: Spawn( void )
{
	Precache( );
	// motor
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;

	SET_MODEL(ENT(pev), "models/rpgrocket.mdl");
	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0));
	UTIL_SetOrigin( pev, pev->origin );

	pev->classname = MAKE_STRING("akatiyama_rocket");

	SetThink( FollowThink );
	SetTouch( RocketTouch );

	UTIL_MakeVectors( pev->angles );
	gpGlobals->v_forward.z *= -1;

	pev->velocity = gpGlobals->v_forward * 200;

	pev->nextthink = gpGlobals->time + 0.2;

	pev->dmg = 5;

	m_vecStart = pev->origin;
	m_vecDir = pev->velocity.Normalize();

	// make rocket sound
	EMIT_SOUND( ENT(pev), CHAN_VOICE, "weapons/rocket1.wav", 1, 0.5 );

	// rocket trail
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );

		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(entindex());	// entity
		WRITE_SHORT(m_iTrail );	// model
		WRITE_BYTE( 40 ); // life
		WRITE_BYTE( 5 );  // width
		WRITE_BYTE( 224 );   // r, g, b
		WRITE_BYTE( 224 );   // r, g, b
		WRITE_BYTE( 255 );   // r, g, b
		WRITE_BYTE( 255 );	// brightness

	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)
}

//=========================================================
//=========================================================
void CAkatiyama :: RocketTouch ( CBaseEntity *pOther )
{
	// don't blow up on another rocket of the volley
	if ( FClassnameIs( pOther->pev, "akatiyama_rocket" ) )
		return;

	STOP_SOUND( edict(), CHAN_VOICE, "weapons/rocket1.wav" );
	ExplodeTouch( pOther );
}

//=========================================================
//=========================================================
void CAkatiyama :: Precache( void )
{
	PRECACHE_MODEL("models/rpgrocket.mdl");
	m_iTrail = PRECACHE_MODEL("sprites/smoke.spr");
	PRECACHE_SOUND ("weapons/rocket1.wav");
}


void CAkatiyama :: FollowThink( void  )
{
	CBaseEntity *pOther = NULL;
	Vector vecTarget;
	Vector vecDir;
	float flDist, flMax, flDot;
	TraceResult tr;

	if ( m_pTarget )
	{
		m_vecDir = (m_pTarget->pev->origin - pev->origin).Normalize() * 0.1 + m_vecDir * 0.9;
		vecTarget = m_vecDir;
	}
	else
	{
		vecTarget = m_vecDir;
	}

	pev->velocity = vecTarget * 1000 + Vector( RANDOM_LONG( -384, 384 ), RANDOM_LONG( -384, 384 ), RANDOM_LONG( -384, 384 ) );

	if (pev->waterlevel == 3)
	{
		// go slow underwater
		if (pev->velocity.Length() > 300)
		{
			pev->velocity = pev->velocity.Normalize() * 300;
		}
		UTIL_BubbleTrail( pev->origin - pev->velocity * 0.1, pev->origin, 4 );
	}

	pev->nextthink = gpGlobals->time + 0.1;
}
