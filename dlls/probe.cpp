/***
*
*	Copyright (c) 1999, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// monster_probe: a small flying probe that shoots a
// lightning beam and blows up next to its enemy, made from
// the alien slave
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"effects.h"
#include	"weapons.h"
#include	"soundent.h"

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		PROBE_AE_SHOOT			( 1 )
#define		PROBE_AE_EXPLODE		( 2 )
#define		PROBE_AE_EYES_RED		( 3 )
#define		PROBE_AE_EYES_BLUE		( 4 )

class CProbe : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed( void );
	int	 ISoundMask( void );
	int  Classify ( void );
	int  IRelationship( CBaseEntity *pTarget );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	BOOL CheckRangeAttack1 ( float flDot, float flDist );
	BOOL CheckMeleeAttack1 ( float flDot, float flDist );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	int TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType);

	void PainSound( void );
	void AlertSound( void );

	void Killed( entvars_t *pevAttacker, int iGib );
	void GibMonster( void );
	void EXPORT ExplodeThink( void );

	void StartTask ( Task_t *pTask );
	void RunTask ( Task_t *pTask );
	Schedule_t *GetSchedule( void );
	Schedule_t *GetScheduleOfType ( int Type );
	CUSTOM_SCHEDULES;

	int	Save( CSave &save );
	int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	void ArmBeam( const Vector &vecEnd );
	void ClearBeam( void );

	CSprite *m_pEyeGlow[2];
	CBeam *m_pBeam;
	float m_flNextAttack;
	float m_flExplodeTime;

	int m_iBodyGibs;

	static const char *pAlertSounds[];
	static const char *pPainSounds[];
};
LINK_ENTITY_TO_CLASS( monster_probe, CProbe );


TYPEDESCRIPTION	CProbe::m_SaveData[] =
{
	DEFINE_FIELD( CProbe, m_pBeam, FIELD_CLASSPTR ),
	DEFINE_ARRAY( CProbe, m_pEyeGlow, FIELD_CLASSPTR, 2 ),
	DEFINE_FIELD( CProbe, m_flNextAttack, FIELD_TIME ),
	DEFINE_FIELD( CProbe, m_flExplodeTime, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CProbe, CBaseMonster );


const char *CProbe::pAlertSounds[] =
{
	"probe/activate1.wav",
	"probe/activate2.wav",
	"probe/activate3.wav",
};

const char *CProbe::pPainSounds[] =
{
	"weapons/ric1.wav",
	"weapons/ric2.wav",
	"weapons/ric3.wav",
	"weapons/ric4.wav",
	"weapons/ric5.wav",
};

//=========================================================
// Classify - indicates this monster's place in the
// relationship table.
//=========================================================
int	CProbe :: Classify ( void )
{
	return	14;	// Sweet Half-Life's fifteenth class
}


int CProbe::IRelationship( CBaseEntity *pTarget )
{
	if ( (pTarget->IsPlayer()) )
		if ( (pev->spawnflags & SF_MONSTER_WAIT_UNTIL_PROVOKED ) && ! (m_afMemory & bits_MEMORY_PROVOKED ))
			return R_NO;
	return CBaseMonster::IRelationship( pTarget );
}


//=========================================================
// AlertSound
//=========================================================
void CProbe :: AlertSound( void )
{
	if ( m_hEnemy )
	{
		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, pAlertSounds[ RANDOM_LONG(0,ARRAYSIZE(pAlertSounds)-1) ], 1.0, ATTN_NORM, 0, PITCH_NORM );
	}
}

//=========================================================
// PainSound
//=========================================================
void CProbe :: PainSound( void )
{
	if (RANDOM_LONG(0,2) == 0)
	{
		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, pPainSounds[ RANDOM_LONG(0,ARRAYSIZE(pPainSounds)-1) ], 1.0, ATTN_NORM, 0, PITCH_NORM );
	}
}

//=========================================================
// ISoundMask - returns a bit mask indicating which types
// of sounds this monster regards.
//=========================================================
int CProbe :: ISoundMask ( void)
{
	return	bits_SOUND_WORLD	|
			bits_SOUND_COMBAT	|
			bits_SOUND_DANGER	|
			bits_SOUND_PLAYER;
}


void CProbe::Killed( entvars_t *pevAttacker, int iGib )
{
	GibMonster();
}


void CProbe::GibMonster( void )
{
	UTIL_Remove( m_pEyeGlow[0] );
	UTIL_Remove( m_pEyeGlow[1] );

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probe/active.wav", 0, 0, SND_STOP, 0 );
	EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "probe/blowup.wav", 1.0, ATTN_NORM, 0, PITCH_NORM );

	if ( m_pBeam )
		ClearBeam();

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_BREAKMODEL);

		// position
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );

		// size
		WRITE_COORD( pev->size.x );
		WRITE_COORD( pev->size.y );
		WRITE_COORD( pev->size.z );

		// velocity
		WRITE_COORD( pev->velocity.x );
		WRITE_COORD( pev->velocity.y );
		WRITE_COORD( pev->velocity.z );

		// randomization
		WRITE_BYTE( 10 );

		// Model
		WRITE_SHORT( m_iBodyGibs );	//model id#

		// # of shards
		WRITE_BYTE( 0 );	// let client decide

		// duration
		WRITE_BYTE( 80 );// 8 seconds

		// flags
		WRITE_BYTE( BREAK_METAL );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION);
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( 20 ); // scale * 10
		WRITE_BYTE( 12  ); // framerate
		WRITE_BYTE( TE_EXPLFLAG_NOSOUND );
	MESSAGE_END();

	::RadiusDamage( pev->origin, pev, pev, gSkillData.probeDmgExpl, 320, 14, DMG_BLAST );

	SetThink( SUB_Remove );
	pev->nextthink = gpGlobals->time;
}


void CProbe::ExplodeThink( void )
{
	Vector vecDir = (m_hEnemy->pev->origin - pev->origin).Normalize() * 480;

	pev->velocity = vecDir;
	pev->velocity.z = 0;

	pev->nextthink = gpGlobals->time + 0.2;

	if ( m_flExplodeTime < gpGlobals->time )
		GibMonster();
}


//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CProbe :: SetYawSpeed ( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_WALK:		
		ys = 50;	
		break;
	case ACT_IDLE:		
		ys = 20;
		break;
	default:
		ys = 40;
		break;
	}

	pev->yaw_speed = ys;
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//=========================================================
void CProbe :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	Vector vecPos, vecEnd;
	TraceResult tr;
	CBaseEntity *pEntity;

	switch( pEvent->event )
	{
		case PROBE_AE_SHOOT:
		{
			EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "ufobeam2.wav", 1.0, ATTN_NORM, 0, 94 + RANDOM_LONG(0,15) );

			GetAttachment( 2, vecPos, vecEnd );
			vecEnd = vecPos + ((m_hEnemy->BodyTarget( pev->origin ) - vecPos) + Vector( RANDOM_LONG(-16,16), RANDOM_LONG(-16,16), RANDOM_LONG(-16,16) )).Normalize() * 2048;
			UTIL_TraceLine( vecPos, vecEnd, dont_ignore_monsters, ENT( pev ), &tr );

			pEntity = CBaseEntity::Instance( tr.pHit );
			ArmBeam( tr.vecEndPos );

			if ( pEntity != NULL && pEntity->pev->takedamage )
			{
				ClearMultiDamage();
				pEntity->TraceAttack( pev, RANDOM_LONG( gSkillData.probeDmgShoot - 2, gSkillData.probeDmgShoot + 2 ), vecEnd, &tr, DMG_BULLET );
				ApplyMultiDamage( pev, pev );
			}

			m_flNextAttack = gpGlobals->time + RANDOM_FLOAT( 0.5, 1.25 ) + RANDOM_FLOAT( 0.5, 1.25 );
		}
		break;

		case PROBE_AE_EXPLODE:
		{
			SetThink( ExplodeThink );
			pev->nextthink = gpGlobals->time + 0.2;
			m_flExplodeTime = gpGlobals->time + 1.0;
			pev->movetype = MOVETYPE_FLY;
		}
		break;

		case PROBE_AE_EYES_RED:
		{
			m_pEyeGlow[0]->pev->rendercolor.x = 255;
			m_pEyeGlow[0]->pev->rendercolor.y = 0;
			m_pEyeGlow[0]->pev->rendercolor.z = 0;
			m_pEyeGlow[1]->pev->rendercolor.x = 255;
			m_pEyeGlow[1]->pev->rendercolor.y = 0;
			m_pEyeGlow[1]->pev->rendercolor.z = 0;
		}
		break;

		case PROBE_AE_EYES_BLUE:
		{
			m_pEyeGlow[0]->pev->rendercolor.x = 0;
			m_pEyeGlow[0]->pev->rendercolor.y = 0;
			m_pEyeGlow[0]->pev->rendercolor.z = 255;
			m_pEyeGlow[1]->pev->rendercolor.x = 0;
			m_pEyeGlow[1]->pev->rendercolor.y = 0;
			m_pEyeGlow[1]->pev->rendercolor.z = 255;
		}
		break;
	}
}

//=========================================================
// CheckRangeAttack1 - normal beam attack
//=========================================================
BOOL CProbe :: CheckRangeAttack1 ( float flDot, float flDist )
{
	if (m_flNextAttack > gpGlobals->time)
	{
		return FALSE;
	}

	return HasConditions( bits_COND_SEE_ENEMY );
}

//=========================================================
// CheckMeleeAttack1 - fly at the enemy and blow up
//=========================================================
BOOL CProbe :: CheckMeleeAttack1 ( float flDot, float flDist )
{
	if ( flDist < 256 )
		return TRUE;

	return FALSE;
}

//=========================================================
// StartTask
//=========================================================
void CProbe :: StartTask ( Task_t *pTask )
{
	if ( m_pBeam )
	{
		// ClearBeam( );	// the alien slave's, switched off
	}

	CBaseMonster :: StartTask ( pTask );
}

//=========================================================
// RunTask
//=========================================================
void CProbe :: RunTask ( Task_t *pTask )
{
	if ( m_pBeam )
	{
		// ClearBeam( );	// the alien slave's, switched off
	}

	CBaseMonster :: RunTask ( pTask );
}

//=========================================================
// Spawn
//=========================================================
void CProbe :: Spawn()
{
	Precache( );

	SET_MODEL(ENT(pev), "models/probe.mdl");
	UTIL_SetSize(pev, Vector(-16, -16, 0), Vector(16, 16, 72));

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	pev->effects		= 0;
	pev->health			= gSkillData.probeHealth;
	pev->view_ofs		= Vector ( 0, 0, 48 );// position of the eyes relative to monster's origin.
	pev->takedamage		= DAMAGE_AIM;
	m_flFieldOfView		= -1;
	m_MonsterState		= MONSTERSTATE_NONE;
	m_afCapability		= bits_CAP_HEAR | bits_CAP_DOORS_GROUP;

	m_pEyeGlow[0] = CSprite::SpriteCreate( "sprites/glow04.spr", pev->origin, TRUE );
	m_pEyeGlow[0]->SetTransparency( kRenderGlow, 0, 0, 255, 128, kRenderFxNoDissipation );
	m_pEyeGlow[0]->SetAttachment( edict(), 1 );
	m_pEyeGlow[0]->pev->renderamt = 255;
	m_pEyeGlow[0]->pev->effects &= ~EF_NODRAW;
	m_pEyeGlow[0]->pev->scale = 0.25;
	UTIL_SetOrigin( m_pEyeGlow[0]->pev, pev->origin );

	m_pEyeGlow[1] = CSprite::SpriteCreate( "sprites/glow04.spr", pev->origin, TRUE );
	m_pEyeGlow[1]->SetTransparency( kRenderGlow, 0, 0, 255, 128, kRenderFxNoDissipation );
	m_pEyeGlow[1]->SetAttachment( edict(), 2 );
	m_pEyeGlow[1]->pev->renderamt = 255;
	m_pEyeGlow[1]->pev->effects &= ~EF_NODRAW;
	m_pEyeGlow[1]->pev->scale = 0.25;
	UTIL_SetOrigin( m_pEyeGlow[1]->pev, pev->origin );

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probe/active.wav", 0.6, 1.25, SND_SPAWNING, PITCH_NORM );

	m_pBeam = NULL;
	m_flExplodeTime = 0;

	MonsterInit();
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CProbe :: Precache()
{
	int i;

	PRECACHE_MODEL("models/probe.mdl");
	PRECACHE_MODEL("sprites/lgtning.spr");
	PRECACHE_MODEL("sprites/glow04.spr");
	m_iBodyGibs = PRECACHE_MODEL( "models/metalplategibs.mdl" );
	PRECACHE_SOUND("ufobeam2.wav");
	PRECACHE_SOUND("probe/active.wav");
	PRECACHE_SOUND("probe/shriek.wav");
	PRECACHE_SOUND("probe/blowup.wav");

	for ( i = 0; i < ARRAYSIZE( pAlertSounds ); i++ )
		PRECACHE_SOUND((char *)pAlertSounds[i]);

	for ( i = 0; i < ARRAYSIZE( pPainSounds ); i++ )
		PRECACHE_SOUND((char *)pPainSounds[i]);
}


//=========================================================
// TakeDamage - get provoked when injured
//=========================================================
int CProbe :: TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType)
{
	m_afMemory |= bits_MEMORY_PROVOKED;
	return CBaseMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
}


void CProbe::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{
	if (bitsDamageType & DMG_SHOCK)
		return;

	if ( pev->dmgtime != gpGlobals->time || (RANDOM_LONG(0,10) < 1) )
	{
		UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 1, 2) );
		pev->dmgtime = gpGlobals->time;
	}

	if ( !pev->takedamage )
		return;

	AddMultiDamage( pevAttacker, this, flDamage, bitsDamageType );
}


//=========================================================
// AI Schedules Specific to this monster
//=========================================================

// primary range attack
Task_t	tlProbeRangeAttack1[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_FACE_IDEAL,			(float)0		},
	{ TASK_RANGE_ATTACK1,		(float)0		},
};

Schedule_t	slProbeRangeAttack1[] =
{
	{
		tlProbeRangeAttack1,
		ARRAYSIZE ( tlProbeRangeAttack1 ),
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_HEAVY_DAMAGE,
		bits_SOUND_DANGER,
		"Probe Range Attack1"
	},
};

// fly at the enemy and blow up
Task_t	tlProbeMeleeAttack1[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_FACE_ENEMY,			(float)0		},
	{ TASK_SET_ACTIVITY,		(float)ACT_MELEE_ATTACK1 },
	{ TASK_MELEE_ATTACK1,		(float)0		},
};

Schedule_t	slProbeMeleeAttack1[] =
{
	{
		tlProbeMeleeAttack1,
		ARRAYSIZE ( tlProbeMeleeAttack1 ),
		bits_COND_ENEMY_OCCLUDED |
		bits_COND_HEAVY_DAMAGE,
		0,
		"Probe Melee Attack1"
	},
};

DEFINE_CUSTOM_SCHEDULES( CProbe )
{
	slProbeRangeAttack1,
	slProbeMeleeAttack1,
};

IMPLEMENT_CUSTOM_SCHEDULES( CProbe, CBaseMonster );


//=========================================================
//=========================================================
Schedule_t *CProbe :: GetSchedule( void )
{
	if ( m_pBeam )
		ClearBeam( );

	if ( HasConditions( bits_COND_HEAR_SOUND ) )
	{
		CSound *pSound;
		pSound = PBestSound();

		ASSERT( pSound != NULL );

		if ( pSound && (pSound->m_iType & bits_SOUND_DANGER) )
			return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
		if ( pSound->m_iType & bits_SOUND_COMBAT )
			m_afMemory |= bits_MEMORY_PROVOKED;
	}

	switch (m_MonsterState)
	{
	case MONSTERSTATE_COMBAT:
		if ( HasConditions( bits_COND_NEW_ENEMY ) )
		{
			AlertSound();
			return GetScheduleOfType( SCHED_WAKE_ANGRY );
		}

		// dead enemy
		if ( HasConditions( bits_COND_ENEMY_DEAD ) )
		{
			// call base class, all code to handle dead enemies is centralized there.
			return CBaseMonster :: GetSchedule();
		}

		if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
		{
			EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "probe/shriek.wav", 1.0, ATTN_NORM, 0, PITCH_NORM );
			return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
		}

		if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
			return GetScheduleOfType( SCHED_RANGE_ATTACK1 );

		return GetScheduleOfType( SCHED_CHASE_ENEMY );
	}
	return CBaseMonster::GetSchedule( );
}


Schedule_t *CProbe :: GetScheduleOfType ( int Type )
{
	switch	( Type )
	{
	case SCHED_RANGE_ATTACK1:
		return slProbeRangeAttack1;
	case SCHED_MELEE_ATTACK1:
		return slProbeMeleeAttack1;
	}

	return CBaseMonster :: GetScheduleOfType( Type );
}


//=========================================================
// ArmBeam - the lightning bolt from the probe's eye to
// where its shot hit
//=========================================================
void CProbe :: ArmBeam( const Vector &vecEnd )
{
	if ( m_pBeam )
		ClearBeam( );

	m_pBeam = CBeam::BeamCreate( "sprites/lgtning.spr", 40 );
	m_pBeam->PointEntInit( pev->origin, entindex( ) );
	m_pBeam->SetStartPos( vecEnd );
	m_pBeam->SetEndAttachment( 3 );
	m_pBeam->SetBrightness( 160 );
	m_pBeam->SetScrollRate( 48 );
	m_pBeam->SetNoise( 4 );
	m_pBeam->SetColor( 192, 192, 64 );
}


//=========================================================
// ClearBeam - remove the beam
//=========================================================
void CProbe :: ClearBeam( void )
{
	UTIL_Remove( m_pBeam );
	m_pBeam = NULL;
}
