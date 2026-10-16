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
// plasmaball and plasmaballbig, the plasma gun's shots (the
// race fires them too). A second object after plasma.obj.
//=========================================================

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "nodes.h"
#include "player.h"
#include "soundent.h"
#include "effects.h"
#include "customentity.h"
#include "gamerules.h"
#include "plasmaball.h"


LINK_ENTITY_TO_CLASS( plasmaball, CPlasmaBall );

TYPEDESCRIPTION	CPlasmaBall::m_SaveData[] =
{
	DEFINE_FIELD( CPlasmaBall, m_pTail, FIELD_CLASSPTR ),
};
IMPLEMENT_SAVERESTORE( CPlasmaBall, CBaseEntity );

void CPlasmaBall::Spawn( void )
{
	pev->movetype = MOVETYPE_TOSS;
	pev->classname = MAKE_STRING("plasmaball");
	pev->solid = SOLID_BBOX;
	pev->rendermode = kRenderTransAdd;
	pev->renderamt = 255;

	SET_MODEL(ENT(pev), "sprites/plasma.spr");
	pev->frame = 0;
	pev->scale = RANDOM_FLOAT( 0.25, 0.4 );
	pev->gravity = RANDOM_FLOAT( 0.1, 0.15 );

	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0));

	m_pTail = CBeam::BeamCreate( "sprites/xbeam3.spr", 80 );
	m_pTail->PointEntInit( pev->origin, entindex() );
	m_pTail->SetBrightness( 255 );
	m_pTail->SetScrollRate( 30 );
	m_pTail->SetNoise( 0 );
	m_pTail->SetColor( 192, 176, 128 );
	m_pTail->SetFlags( BEAM_FSHADEIN );
}

void CPlasmaBall::Animate( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	pev->frame += 1;
	if (pev->frame > 2)
		pev->frame = 0;

	Vector vecSpray = ( pev->velocity + Vector( RANDOM_LONG(-256,256), RANDOM_LONG(-256,256), RANDOM_LONG(512,1536) ) ) * 0.125;

	if (!pev->sequence)
	{
		if ( RANDOM_LONG(0,2) == 0 )
		{
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
				WRITE_BYTE( TE_SPRAY );
				WRITE_COORD( pev->origin.x );
				WRITE_COORD( pev->origin.y );
				WRITE_COORD( pev->origin.z );
				WRITE_COORD( vecSpray.x );
				WRITE_COORD( vecSpray.y );
				WRITE_COORD( vecSpray.z );
				WRITE_SHORT( gpGlobals->plasmaSmallSprite );
				WRITE_BYTE( 1 );	// count
				WRITE_BYTE( 1 );	// speed
				WRITE_BYTE( 200 );	// noise
				WRITE_BYTE( kRenderTransAdd );
			MESSAGE_END();
		}

		m_pTail->SetStartPos( pev->origin - pev->velocity * 0.0625 );

		// fizzle out in water
		if (pev->waterlevel == 3)
		{
			pev->sequence = 1;
			pev->renderamt = 160;

			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
				WRITE_BYTE( TE_SPRAY );
				WRITE_COORD( pev->origin.x );
				WRITE_COORD( pev->origin.y );
				WRITE_COORD( pev->origin.z );
				WRITE_COORD( 0 );
				WRITE_COORD( 0 );
				WRITE_COORD( 1 );
				WRITE_SHORT( gpGlobals->plasmaSmallSprite );
				WRITE_BYTE( RANDOM_LONG(3,8) );
				WRITE_BYTE( RANDOM_LONG(100,250) );
				WRITE_BYTE( 80 );
				WRITE_BYTE( kRenderTransAdd );
			MESSAGE_END();

			EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "steam.wav", 1, ATTN_NORM, 0, RANDOM_LONG(90,110));

			UTIL_Remove( m_pTail );
			pev->velocity = g_vecZero;
			pev->movetype = MOVETYPE_FLY;
		}
	}
	else
	{
		// dead: grow and fade out
		pev->renderamt -= 25;
		pev->scale += 0.2;

		if (pev->renderamt < 30)
		{
			SetThink( SUB_Remove );
			pev->nextthink = gpGlobals->time;
		}
	}
}

void CPlasmaBall::Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecDir, float flSpeed, float flDamage )
{
	CPlasmaBall *pBall = GetClassPtr( (CPlasmaBall *)NULL );

	UTIL_SetOrigin( pBall->pev, vecStart );
	pBall->pev->angles = UTIL_VecToAngles( vecDir );
	pBall->pev->velocity = vecDir * flSpeed;
	pBall->pev->owner = ENT(pevOwner);
	pBall->pev->dmg = flDamage;
	pBall->Spawn();
	pBall->SetThink( Animate );
	pBall->pev->nextthink = gpGlobals->time + 0.1;

	if ( RANDOM_LONG(0,5) == 0 )
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, pBall->pev->origin, 1024, 3 );
}

void CPlasmaBall::Touch( CBaseEntity *pOther )
{
	if (pev->sequence)
		return;

	TraceResult tr;
	int iPitch = RANDOM_FLOAT( 90, 110 );

	switch ( RANDOM_LONG(0,1) )
	{
	case 0: EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "buttons/latchunlocked1.wav", 1, ATTN_NORM, 0, iPitch); break;
	case 1: EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "buttons/latchunlocked2.wav", 1, ATTN_NORM, 0, iPitch); break;
	}

	if (pOther->pev->takedamage == DAMAGE_NO)
	{
		UTIL_TraceLine( pev->origin, pev->origin + pev->velocity * 10, dont_ignore_monsters, ENT( pev ), &tr );

		if (!tr.fStartSolid)
		{
			MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, tr.vecEndPos );
				WRITE_BYTE( TE_GLOWSPRITE );
				WRITE_COORD( tr.vecEndPos.x );
				WRITE_COORD( tr.vecEndPos.y );
				WRITE_COORD( tr.vecEndPos.z );
				WRITE_SHORT( gpGlobals->plasmaSprite );
				WRITE_BYTE( 10 );	// life
				WRITE_BYTE( 10 );	// scale
				WRITE_BYTE( 192 );	// brightness
			MESSAGE_END();
		}

		// stick to the wall
		pev->origin = pev->origin - pev->velocity * 0.0625;
		pev->velocity = g_vecZero;
		pev->movetype = MOVETYPE_FLY;
	}
	else
	{
		entvars_t *pevOwner;

		if (pev->owner)
			pevOwner = VARS( pev->owner );
		else
			pevOwner = NULL;

		pev->owner = NULL;

		pOther->TakeDamage( pev, pevOwner, pev->dmg, DMG_GENERIC );

		pev->velocity = pev->velocity.Normalize() * 128;
		pev->movetype = MOVETYPE_FLY;
	}

	// tr is not set when a monster was hit (sic)
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
		WRITE_BYTE( TE_SPRAY );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 1 );
		WRITE_SHORT( gpGlobals->plasmaSmallSprite );
		WRITE_BYTE( RANDOM_LONG(1,3) );
		WRITE_BYTE( RANDOM_LONG(50,150) );
		WRITE_BYTE( 80 );
		WRITE_BYTE( kRenderTransAdd );
	MESSAGE_END();

	UTIL_Remove( m_pTail );
	pev->sequence = 1;
}



LINK_ENTITY_TO_CLASS( plasmaballbig, CPlasmaBallBig );

TYPEDESCRIPTION	CPlasmaBallBig::m_SaveData[] =
{
	DEFINE_ARRAY( CPlasmaBallBig, m_pTail, FIELD_CLASSPTR, 4 ),
};
IMPLEMENT_SAVERESTORE( CPlasmaBallBig, CBaseEntity );

void CPlasmaBallBig::Spawn( void )
{
	pev->movetype = MOVETYPE_TOSS;
	pev->classname = MAKE_STRING("plasmaballbig");
	pev->solid = SOLID_BBOX;
	pev->rendermode = kRenderTransAdd;
	pev->renderamt = 255;

	SET_MODEL(ENT(pev), "sprites/plasma.spr");
	pev->frame = 0;
	pev->scale = 2;
	pev->gravity = 0.5;
	pev->sequence = 0;

	UTIL_SetSize(pev, g_vecZero, g_vecZero);

	for (int i = 0; i < 4; i++)
	{
		m_pTail[i] = CBeam::BeamCreate( "sprites/xbeam3.spr", 100 );
		m_pTail[i]->PointEntInit( pev->origin, entindex() );
		m_pTail[i]->SetBrightness( 255 );
		m_pTail[i]->SetScrollRate( 30 );
		m_pTail[i]->SetNoise( 0 );
		m_pTail[i]->SetColor( 192, 176, 128 );
		m_pTail[i]->SetFlags( BEAM_FSHADEIN );
	}
}

void CPlasmaBallBig::Animate( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	Vector vecSpray;

	if (pev->sequence)
		vecSpray = Vector( RANDOM_LONG(-256,256), RANDOM_LONG(-256,256), RANDOM_LONG(0,512) );
	else
		vecSpray = ( pev->velocity + Vector( RANDOM_LONG(-256,256), RANDOM_LONG(-256,256), RANDOM_LONG(0,512) ) ) * 0.25;

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRAY );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_COORD( vecSpray.x );
		WRITE_COORD( vecSpray.y );
		WRITE_COORD( vecSpray.z );
		WRITE_SHORT( gpGlobals->plasmaSmallSprite );
		WRITE_BYTE( pev->sequence * RANDOM_LONG(2,7) + 3 );	// count
		WRITE_BYTE( 1 );	// speed
		WRITE_BYTE( 200 );	// noise
		WRITE_BYTE( kRenderTransAdd );
	MESSAGE_END();

	// fizzle out in water
	if (pev->waterlevel == 3 && !pev->sequence)
	{
		pev->sequence = 1;
		pev->renderamt = 160;

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SPRAY );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_COORD( 1 );
			WRITE_SHORT( gpGlobals->plasmaSmallSprite );
			WRITE_BYTE( RANDOM_LONG(12,20) );
			WRITE_BYTE( RANDOM_LONG(150,250) );
			WRITE_BYTE( 80 );
			WRITE_BYTE( kRenderTransAdd );
		MESSAGE_END();

		EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "steam.wav", 1, ATTN_NORM, 0, RANDOM_LONG(90,110));
		EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "ambience/steamburst1.wav", 1, ATTN_NORM, 0, RANDOM_LONG(80,90));

		pev->velocity = g_vecZero;
		pev->movetype = MOVETYPE_FLY;
	}

	if (pev->sequence)
	{
		// dead: grow and fade out
		pev->renderamt -= 10;
		pev->scale += 0.2;
	}

	for (int i = 0; i < 4; i++)
		m_pTail[i]->SetStartPos( pev->origin + Vector( RANDOM_LONG(-128,128), RANDOM_LONG(-128,128), RANDOM_LONG(-128,128) ) );

	if (pev->renderamt < 30)
	{
		SetThink( SUB_Remove );
		for (int j = 0; j < 4; j++)
			UTIL_Remove( m_pTail[j] );
		pev->nextthink = gpGlobals->time;
	}

	// the fading ball burns what is near
	if (pev->renderamt < 230)
		::RadiusDamage( pev->origin, pev, VARS( pev->owner ), pev->dmg / 25, pev->dmg * pev->scale * 0.4, CLASS_NONE, DMG_BLAST );
}

void CPlasmaBallBig::Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecDir, float flSpeed, float flDamage )
{
	CPlasmaBallBig *pBall = GetClassPtr( (CPlasmaBallBig *)NULL );

	UTIL_SetOrigin( pBall->pev, vecStart );
	pBall->pev->angles = UTIL_VecToAngles( vecDir );
	pBall->pev->velocity = vecDir * flSpeed;
	pBall->pev->owner = ENT(pevOwner);
	pBall->pev->dmg = flDamage;
	pBall->Spawn();
	pBall->SetThink( Animate );
	pBall->pev->nextthink = gpGlobals->time + 0.1;

	CSoundEnt::InsertSound( bits_SOUND_COMBAT, pBall->pev->origin, 1024, 3 );
}

void CPlasmaBallBig::Touch( CBaseEntity *pOther )
{
	if (pev->sequence)
		return;

	TraceResult tr;
	int iPitch;	// not used (sic)
	entvars_t *pevOwner;

	if (pev->owner)
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	pev->owner = NULL;

	if (pOther->pev->takedamage == DAMAGE_NO)
	{
		UTIL_TraceLine( pev->origin, pev->origin + pev->velocity * 10, dont_ignore_monsters, ENT( pev ), &tr );

		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, tr.vecEndPos );
			WRITE_BYTE( TE_GLOWSPRITE );
			WRITE_COORD( tr.vecEndPos.x );
			WRITE_COORD( tr.vecEndPos.y );
			WRITE_COORD( tr.vecEndPos.z );
			WRITE_SHORT( gpGlobals->plasmaSprite );
			WRITE_BYTE( 120 );	// life
			WRITE_BYTE( 10 );	// scale
			WRITE_BYTE( 96 );	// brightness
		MESSAGE_END();

		// stop on the floor
		if ( DotProduct( tr.vecPlaneNormal, Vector( 0, 0, 1 ) ) > 0.5 )
		{
			pev->movetype = MOVETYPE_FLY;
			pev->velocity = g_vecZero;
		}
	}
	else
	{
		pOther->TakeDamage( pev, pevOwner, 25, DMG_BLAST );
	}

	// tr is not set when a monster was hit (sic)
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
		WRITE_BYTE( TE_SPRAY );
		WRITE_COORD( tr.vecEndPos.x );
		WRITE_COORD( tr.vecEndPos.y );
		WRITE_COORD( tr.vecEndPos.z );
		WRITE_COORD( tr.vecPlaneNormal.x );
		WRITE_COORD( tr.vecPlaneNormal.y );
		WRITE_COORD( tr.vecPlaneNormal.z );
		WRITE_SHORT( gpGlobals->plasmaSmallSprite );
		WRITE_BYTE( 10 );
		WRITE_BYTE( 200 );
		WRITE_BYTE( 80 );
		WRITE_BYTE( kRenderTransAdd );
	MESSAGE_END();

	CSoundEnt::InsertSound( bits_SOUND_DANGER, pev->origin, 512, 3 );
	EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "weapons/mortarhit.wav", 1, 0.5, 0, RANDOM_LONG(90,110));

	pev->sequence = 1;
}
