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
// monster_kingpin: the final boss of the Xen route, made
// from the nihilanth and the alien controller, with its
// energy balls, lightning, orbiting explosions and the
// spires and rocks it throws
//=========================================================

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "weapons.h"
#include "effects.h"
#include "game.h"

// util.cpp: UTIL_ScreenShake without its FL_ONGROUND test (shakes players in the air too)
extern void UTIL_ScreenShakeAir( const Vector &center, float amplitude, float frequency, float duration, float radius );

#define KINGPIN_MAX_MARKERS		16
#define KINGPIN_MAX_FRIENDS		4
#define KINGPIN_BEAMS			4

//=========================================================
// monster-specific tasks
//=========================================================
enum
{
	TASK_KINGPIN_BALL = LAST_COMMON_TASK + 1,
	TASK_KINGPIN_MEGABALL,
	TASK_KINGPIN_LIGHTNING,
	TASK_KINGPIN_EXPLOSION,
	TASK_KINGPIN_TELEPORT,
	TASK_KINGPIN_STRAFE,
	TASK_KINGPIN_SPIRE,
	TASK_KINGPIN_ROCK,
};

//=========================================================
// monster-specific schedule types
//=========================================================
enum
{
	SCHED_KINGPIN_BALL = LAST_COMMON_SCHEDULE + 1,
	SCHED_KINGPIN_MEGABALL,
	SCHED_KINGPIN_LIGHTNING,
	SCHED_KINGPIN_EXPLOSION,
	SCHED_KINGPIN_TELEPORT,
	SCHED_KINGPIN_STRAFE,
	SCHED_KINGPIN_SPIRE,
	SCHED_KINGPIN_ROCK,
};

//=========================================================
// func_kingpin_spire: a spire the kingpin topples onto
// the player
//=========================================================
class CKingpinSpire : public CBaseToggle
{
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	int  Save( CSave &save );
	int  Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];
	void Blocked( CBaseEntity *pOther );

	void EXPORT ToppleUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT ToppleThink( void );
	void EXPORT ImpactThink( void );
	void Explode( const Vector &vecPos );

	int m_iSpriteTexture;
	BOOL m_bTriggered;
	Vector m_vecTarget;
	Vector m_vecExplodePos;
	Vector m_vecImpactPos;
	int m_iExplodeCount;
};

//=========================================================
// func_kingpin_rock: a rock the kingpin throws at the
// player
//=========================================================
class CKingpinRock : public CBaseToggle
{
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	int  Save( CSave &save );
	int  Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];
	void Blocked( CBaseEntity *pOther );

	void EXPORT ThrowUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT AttackThink( void );
	void EXPORT FlyThink( void );
	void EXPORT ImpactThink( void );
	void Explode( const Vector &vecPos );

	int m_iSpriteTexture;
	BOOL m_bTriggered;
};

//=========================================================
// monster_kingpin
//=========================================================
class CKingpin : public CBaseMonster
{
public:
	int		Save( CSave &save );
	int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	void Spawn( void );
	void Precache( void );
	int  Classify( void ) { return CLASS_ALIEN_MILITARY; };
	int  BloodColor( void ) { return BLOOD_COLOR_YELLOW; }
	void SetObjectCollisionBox( void )
	{
		pev->absmin = pev->origin + Vector( -16, -16, -48 );
		pev->absmax = pev->origin + Vector( 16, 16, 28 );
	}

	void PainSound( void );
	void DeathSound( void );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	void SetYawSpeed( void );
	int  TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	void Killed( entvars_t *pevAttacker, int iGib );
	void EXPORT FadeThink( void );

	BOOL CheckRangeAttack1( float flDot, float flDist );
	BOOL CheckMeleeAttack1( float flDot, float flDist );
	Schedule_t *GetSchedule( void );
	Schedule_t *GetScheduleOfType( int Type );
	void StartTask( Task_t *pTask );
	void RunTask( Task_t *pTask );
	CUSTOM_SCHEDULES;

	void ShootBall( void );
	void ShootMegaBall( void );
	void ShootLightning( void );
	void ShootExplosion( void );
	void ShootSpire( CBaseEntity *pSpire );
	void ShootRock( CBaseEntity *pRock );
	void Teleport( void );
	void SummonFriend( void );
	void FindMarkers( void );
	BOOL CheckMarker( CBaseEntity *pMarker );
	CBaseEntity *RandomTeleportMarker( void );
	CBaseEntity *RandomAllyMarker( void );
	void SpireAttack( void );
	void RockAttack( void );
	void ShowText( char *pszText );
	void ShowMessage( char *pszMessage );
	void Speak( void );

	static const char *pAttackSounds[];
	static const char *pBallSounds[];
	static const char *pShootSounds[];
	static const char *pRechargeSounds[];
	static const char *pLaughSounds[];
	static const char *pPainSounds[];
	static const char *pDeathSounds[];

	float m_flTaskCompleteTime;
	float m_flNextCheckAttack;
	float m_flSpireAttack;
	float m_flRockAttack;
	BOOL m_bCanAttack;
	float m_flRecentDamage;

	CBaseEntity *m_pTeleportMarker[KINGPIN_MAX_MARKERS];
	CBaseEntity *m_pAllyMarker[KINGPIN_MAX_MARKERS];
	CKingpinSpire *m_pSpire[KINGPIN_MAX_MARKERS];
	CKingpinRock *m_pRock[KINGPIN_MAX_MARKERS];
	int m_iTeleportMarkers;
	int m_iAllyMarkers;
	int m_iSpires;
	int m_iRocks;

	int m_iTeleportEnter;
	int m_iTeleportExit;

	float m_flTeleportDelay;
	float m_flAllyDelay;
	float m_flFontTime;
	float m_flFloodTime;

	EHANDLE m_hFriend[KINGPIN_MAX_FRIENDS];
	CBeam *m_pBeam[KINGPIN_BEAMS];

	int m_iSpriteTexture;
};

//=========================================================
// kingpin_power_ball: a small energy ball that rises out
// of the kingpin's hand, then flies at the enemy
//=========================================================
class CKingpinPowerBall : public CBaseEntity
{
public:
	void Spawn( void );
	void Precache( void );
	int  Save( CSave &save );
	int  Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	EHANDLE m_hOwner;
	float m_flStartTime;
	BOOL m_bAttacking;
	int m_iSpriteTexture;
	EHANDLE m_hEnemy;

private:
	void Attack( void );
	void EXPORT AnimateThink( void );
	void EXPORT FadeThink( void );
	void EXPORT ExplodeTouch( CBaseEntity *pOther );
};

//=========================================================
// kingpin_mega_ball
//=========================================================
class CKingpinMegaBall : public CBaseEntity
{
public:
	void Spawn( void );
	void Precache( void );
	int  Save( CSave &save );
	int  Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	EHANDLE m_hOwner;
	float m_flStartTime;
	int m_iSpriteTexture;
	EHANDLE m_hEnemy;

private:
	void Launch( void );
	void EXPORT AnimateThink( void );
	void EXPORT FormThink( void );
	void EXPORT FadeThink( void );
	void EXPORT ExplodeTouch( CBaseEntity *pOther );
};

//=========================================================
// kingpin_lightning
//=========================================================
class CKingpinLightning : public CBaseEntity
{
public:
	void Spawn( void );
	void Precache( void );
	int  Save( CSave &save );
	int  Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	float m_flStartTime;
	CBeam *m_pBeam[4];
	int m_iSpriteTexture;
	Vector m_vecAim;
	EHANDLE m_hEnemy;

private:
	void Launch( void );
	void Zap( void );
	void CreateBeams( void );
	void ClearBeams( void );
	void EXPORT AnimateThink( void );
	void EXPORT FormThink( void );
};


//=========================================================
// kingpin_orbiter_twin: a glow that orbits the kingpin,
// spiralling in
//=========================================================
class CKingpinExplosionTwin : public CBaseEntity
{
public:
	void Spawn( void );
	void Precache( void );
	int  Save( CSave &save );
	int  Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	void SetOpposite( float flAngle );

protected:
	void EXPORT FormThink( void );
	virtual void EXPORT SpinThink( void );

	float m_flStartTime;
	float m_flAngle;
	float m_flDist;
	float m_flCosa;
	float m_flSina;
	float m_flCosb;
	float m_flSinb;
	Vector m_flOrigin;
};

//=========================================================
// kingpin_orbiter: an orbiter that brings its twin along
//=========================================================
class CKingpinOrbiter : public CKingpinExplosionTwin
{
public:
	void Spawn( void );
	void CreateTwin( void );
};

//=========================================================
// kingpin_explosion: the kingpin's shockwave, gathered by
// four orbiters
//=========================================================
class CKingpinExplosion : public CKingpinOrbiter
{
public:
	void Spawn( void );
	void Precache( void );

private:
	virtual void EXPORT SpinThink( void );
	void Explode( void );
	void EXPORT ExplodeThink( void );
	void EXPORT FadeThink( void );

	int m_iSpriteTexture;
};

//=========================================================
// kingpin_teleport_destination, kingpin_ally_destination:
// where the kingpin teleports to and its friends appear
//=========================================================
class CKingpinMarker : public CBaseEntity
{
public:
	void Spawn( void );
};


LINK_ENTITY_TO_CLASS( monster_kingpin, CKingpin );

TYPEDESCRIPTION	CKingpin::m_SaveData[] =
{
	DEFINE_FIELD( CKingpin, m_flTaskCompleteTime, FIELD_TIME ),
	DEFINE_FIELD( CKingpin, m_flNextCheckAttack, FIELD_TIME ),
	DEFINE_FIELD( CKingpin, m_flSpireAttack, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpin, m_flRockAttack, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpin, m_bCanAttack, FIELD_BOOLEAN ),
	DEFINE_FIELD( CKingpin, m_flRecentDamage, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpin, m_flTeleportDelay, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpin, m_flAllyDelay, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpin, m_flFontTime, FIELD_TIME ),
	DEFINE_FIELD( CKingpin, m_flFloodTime, FIELD_TIME ),
	DEFINE_ARRAY( CKingpin, m_hFriend, FIELD_EHANDLE, KINGPIN_MAX_FRIENDS ),
	DEFINE_ARRAY( CKingpin, m_pBeam, FIELD_CLASSPTR, KINGPIN_BEAMS ),
};

IMPLEMENT_SAVERESTORE( CKingpin, CBaseMonster );

const char *CKingpin::pAttackSounds[] =
{
	"X/x_attack1.wav",
	"X/x_attack2.wav",
	"X/x_attack3.wav",
};

const char *CKingpin::pBallSounds[] =
{
	"X/x_ballattack1.wav",
};

const char *CKingpin::pShootSounds[] =
{
	"X/x_shoot1.wav",
};

const char *CKingpin::pRechargeSounds[] =
{
	"X/x_recharge1.wav",
	"X/x_recharge2.wav",
	"X/x_recharge3.wav",
};

const char *CKingpin::pLaughSounds[] =
{
	"X/x_laugh1.wav",
	"X/x_laugh2.wav",
};

const char *CKingpin::pPainSounds[] =
{
	"Kingpin/kingpin1.wav",
	"Kingpin/kingpin2.wav",
};

const char *CKingpin::pDeathSounds[] =
{
	"Kingpin/kingpin3.wav",
};


void CKingpin :: Spawn( void )
{
	Precache( );

	SET_MODEL(ENT(pev), "models/kingpin2.mdl");
	UTIL_SetSize( pev, Vector( -32, -32, 0 ), Vector( 32, 32, 96 ) );

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_FLY;
	pev->view_ofs		= Vector( 0, 0, 72 );
	pev->health			= gSkillData.kingpinHealth;
	m_flFieldOfView		= -1;
	m_MonsterState		= MONSTERSTATE_NONE;

	m_flNextCheckAttack = gpGlobals->time;
	m_flTaskCompleteTime = gpGlobals->time;

	m_flTeleportDelay = RANDOM_FLOAT( 2, 3 );
	m_flAllyDelay = RANDOM_FLOAT( 2, 5 );
	m_flSpireAttack = RANDOM_FLOAT( 3, 6 );
	m_flRockAttack = RANDOM_FLOAT( 6, 10 );
	m_flFontTime = RANDOM_LONG( 24, 30 ) + gpGlobals->time;
	m_flFloodTime = RANDOM_LONG( 45, 75 ) + gpGlobals->time;

	for ( int i = 0; i < KINGPIN_MAX_FRIENDS; i++ )
		m_hFriend[i] = NULL;

	for ( i = 0; i < KINGPIN_BEAMS; i++ )
		m_pBeam[i] = NULL;

	MonsterInit();
}


void CKingpin :: Precache( void )
{
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/nhth1.spr" );
	PRECACHE_MODEL("models/kingpin2.mdl");
	PRECACHE_MODEL("sprites/lgtning.spr");
	m_iTeleportEnter = PRECACHE_MODEL( "sprites/enter1.spr" );
	m_iTeleportExit = PRECACHE_MODEL( "sprites/exit1.spr" );

	PRECACHE_SOUND_ARRAY( pAttackSounds );
	PRECACHE_SOUND_ARRAY( pBallSounds );
	PRECACHE_SOUND_ARRAY( pShootSounds );
	PRECACHE_SOUND_ARRAY( pRechargeSounds );
	PRECACHE_SOUND_ARRAY( pLaughSounds );
	PRECACHE_SOUND_ARRAY( pPainSounds );
	PRECACHE_SOUND_ARRAY( pDeathSounds );
	PRECACHE_SOUND("debris/beamstart7.wav");

	UTIL_PrecacheOther( "monster_alien_slave" );
	UTIL_PrecacheOther( "kingpin_power_ball" );
	UTIL_PrecacheOther( "kingpin_mega_ball" );
	UTIL_PrecacheOther( "kingpin_lightning" );
	UTIL_PrecacheOther( "kingpin_explosion" );
	UTIL_PrecacheOther( "kingpin_orbiter" );
	UTIL_PrecacheOther( "kingpin_orbiter_twin" );
}


void CKingpin :: PainSound( void )
{
	if (pev->health > gSkillData.nihilanthHealth / 2)	// sic: the nihilanth's health
	{
		EMIT_SOUND( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pLaughSounds ), 1.0, 0.2 ); 
	}
	else
	{
		EMIT_SOUND( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pPainSounds ), 1.0, 0.2 ); 
	}
}


void CKingpin :: DeathSound( void )
{
	EMIT_SOUND( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pDeathSounds ), 1.0, 0.1 );
}


void CKingpin :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
}


void CKingpin :: SetYawSpeed( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_IDLE:
		ys = 90;
		break;
	case ACT_RUN:
		ys = 90;
		break;
	case ACT_WALK:
		ys = 120;
		break;
	case ACT_RANGE_ATTACK1:
		ys = 180;
		break;
	default:
		ys = 90;
		break;
	}

	pev->yaw_speed = ys;
}


int CKingpin :: TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType )
{
	if (pevInflictor->owner == edict())
		return 0;

	if (pev->takedamage == DAMAGE_NO)
		flDamage = 0;

	m_flRecentDamage += flDamage;

	if (RANDOM_FLOAT( 0.5, 1.0 ) * m_flRecentDamage > 75)
	{
		m_bCanAttack = FALSE;
		m_flNextCheckAttack = gpGlobals->time + RANDOM_FLOAT( 7, 9 );
		m_flRecentDamage = 0;
		ChangeSchedule( GetScheduleOfType( SCHED_KINGPIN_EXPLOSION ) );
	}

	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}


void CKingpin :: TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{
	if (m_MonsterState != MONSTERSTATE_COMBAT)
	{
		pev->velocity = vecDir * -200;
	}

	Vector vecBlood = (ptr->vecEndPos - pev->origin).Normalize( );

	UTIL_BloodStream( ptr->vecEndPos, vecBlood, BloodColor(), flDamage + (100 - 100 * (pev->health / gSkillData.kingpinHealth)));

	AddMultiDamage( pevAttacker, this, flDamage, bitsDamageType );
}


void CKingpin :: Killed( entvars_t *pevAttacker, int iGib )
{
	for ( int i = 0; i < KINGPIN_MAX_FRIENDS; i++ )
	{
		if (m_hFriend[i] != NULL)
		{
			if (pev->rendermode == kRenderNormal)
				m_hFriend[i]->MyMonsterPointer()->FadeMonster();
			m_hFriend[i] = NULL;
		}
	}

	SetUse( NULL );
	SetThink( FadeThink );

	pev->rendermode = kRenderTransAlpha;
	pev->rendercolor.x = 0;
	pev->rendercolor.y = 0;
	pev->rendercolor.z = 96;

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "ambience/biggun3.wav", 0.9, 0.2, 0, RANDOM_LONG( 90, 99 ) );

	DeathSound( );

	pev->renderamt = 255;
	pev->takedamage = DAMAGE_NO;
	pev->velocity = Vector( 0, 0, 0 );

	Speak( );

	for ( i = 0; i < KINGPIN_BEAMS; i++ )
	{
		m_pBeam[i] = CBeam::BeamCreate( "sprites/lgtning.spr", RANDOM_LONG( 30, 40 ) );
		m_pBeam[i]->SetStartPos( pev->origin );
		m_pBeam[i]->SetEndPos( pev->origin + Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ) ).Normalize() * 4096 );
		m_pBeam[i]->SetBrightness( 128 );
		m_pBeam[i]->SetScrollRate( 35 );
		m_pBeam[i]->SetNoise( RANDOM_LONG( 50, 80 ) );
		m_pBeam[i]->SetColor( 64, 96, RANDOM_LONG( 128, 192 ) );
	}

	SUB_UseTargets( this, USE_ON, 0 );
}


void CKingpin :: FadeThink( void )
{
	for ( int i = 0; i < KINGPIN_BEAMS; i++ )
	{
		m_pBeam[i]->SetEndPos( pev->origin + Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ) ).Normalize() * 4096 );
	}

	pev->nextthink = gpGlobals->time + 0.1;
	pev->renderamt -= 3;
	pev->scale += 2.5;

	if (pev->renderamt <= 12)
	{
		for ( i = 0; i < KINGPIN_BEAMS; i++ )
		{
			if (m_pBeam[i])
			{
				UTIL_Remove( m_pBeam[i] );
				m_pBeam[i] = NULL;
			}
		}

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SPRAY );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_COORD( 1 );
			WRITE_SHORT( m_iSpriteTexture );
			WRITE_BYTE( 20 );
			WRITE_BYTE( 2047 );
			WRITE_BYTE( 200 );
			WRITE_BYTE( 5 );
		MESSAGE_END();

		UTIL_Remove( this );
	}
}

//=========================================================
// AI Schedules Specific to this monster
//=========================================================

Task_t	tlKingpinBallAttack[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_KINGPIN_BALL,		0				},
	{ TASK_KINGPIN_BALL,		0				},
	{ TASK_KINGPIN_BALL,		0				},
	{ TASK_KINGPIN_BALL,		0				},
	{ TASK_KINGPIN_BALL,		0				},
	{ TASK_KINGPIN_BALL,		0				},
};

Schedule_t	slKingpinBallAttack[] =
{
	{
		tlKingpinBallAttack,
		ARRAYSIZE ( tlKingpinBallAttack ),
		0,
		0,
		"BallAttack"
	},
};

Task_t	tlKingpinMegaBallAttack[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_KINGPIN_MEGABALL,	0				},
};

Schedule_t	slKingpinMegaBallAttack[] =
{
	{
		tlKingpinMegaBallAttack,
		ARRAYSIZE ( tlKingpinMegaBallAttack ),
		0,
		0,
		"MegaballAttack"
	},
};

Task_t	tlKingpinLightningAttack[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_KINGPIN_LIGHTNING,	0				},
};

Schedule_t	slKingpinLightningAttack[] =
{
	{
		tlKingpinLightningAttack,
		ARRAYSIZE ( tlKingpinLightningAttack ),
		0,
		0,
		"LightningAttack"
	},
};

Task_t	tlKingpinExplosionAttack[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_KINGPIN_EXPLOSION,	0				},
};

Schedule_t	slKingpinExplosionAttack[] =
{
	{
		tlKingpinExplosionAttack,
		ARRAYSIZE ( tlKingpinExplosionAttack ),
		0,
		0,
		"ExplosionAttack"
	},
};

Task_t	tlKingpinTeleport[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_KINGPIN_TELEPORT,	0				},
};

Schedule_t	slKingpinTeleport[] =
{
	{
		tlKingpinTeleport,
		ARRAYSIZE ( tlKingpinTeleport ),
		0,
		0,
		"KingpinStrafe"	// sic: the strafe schedule's name
	},
};

Task_t	tlKingpinChaseEnemy[] =
{
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_CHASE_ENEMY_FAILED	},
	{ TASK_GET_PATH_TO_ENEMY,	(float)0		},
	{ TASK_RUN_PATH,			(float)0		},
	{ TASK_WAIT,				(float)0.3		},
};

Schedule_t	slKingpinChaseEnemy[] =
{
	{
		tlKingpinChaseEnemy,
		ARRAYSIZE ( tlKingpinChaseEnemy ),
		bits_COND_NEW_ENEMY			|
		bits_COND_CAN_RANGE_ATTACK1	|
		bits_COND_CAN_MELEE_ATTACK1	|
		bits_COND_TASK_FAILED,
		0,
		"KingpinChaseEnemy"
	},
};

Task_t	tlKingpinStrafe[] =
{
	{ TASK_KINGPIN_STRAFE,		(float)0		},
	{ TASK_WAIT,				(float)0.1		},
};

Schedule_t	slKingpinStrafe[] =
{
	{
		tlKingpinStrafe,
		ARRAYSIZE ( tlKingpinStrafe ),
		bits_COND_ENEMY_OCCLUDED,
		0,
		"KingpinStrafe"
	},
};

Task_t	tlKingpinSpireAttack[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_KINGPIN_SPIRE,		0				},
};

Schedule_t	slKingpinSpireAttack[] =
{
	{
		tlKingpinSpireAttack,
		ARRAYSIZE ( tlKingpinSpireAttack ),
		0,
		0,
		"KingpinSpireAttack"
	},
};

Task_t	tlKingpinRockAttack[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_KINGPIN_ROCK,		0				},
};

Schedule_t	slKingpinRockAttack[] =
{
	{
		tlKingpinRockAttack,
		ARRAYSIZE ( tlKingpinRockAttack ),
		0,
		0,
		"KingpinRockAttack"
	},
};

DEFINE_CUSTOM_SCHEDULES( CKingpin )
{
	slKingpinBallAttack,
	slKingpinMegaBallAttack,
	slKingpinLightningAttack,
	slKingpinExplosionAttack,
	slKingpinTeleport,
	slKingpinChaseEnemy,
	slKingpinStrafe,
	slKingpinSpireAttack,
	slKingpinRockAttack,
};

IMPLEMENT_CUSTOM_SCHEDULES( CKingpin, CBaseMonster );


BOOL CKingpin :: CheckRangeAttack1( float flDot, float flDist )
{
	if (gpGlobals->time < m_flNextCheckAttack)
		return m_bCanAttack;

	m_flNextCheckAttack = gpGlobals->time + 3.0;

	if (flDist > 64 && flDist <= 1200)
	{
		m_bCanAttack = TRUE;
		m_flNextCheckAttack = gpGlobals->time + 1.0;

		if (m_hEnemy != NULL)
		{
			if (fabs( pev->origin.z - m_hEnemy->pev->origin.z ) > 256)
			{
				m_bCanAttack = FALSE;
			}
			else
			{
				TraceResult tr;

				UTIL_TraceLine( pev->origin + Vector( 0, 0, 96 ), m_hEnemy->BodyTarget( pev->origin ), dont_ignore_monsters, ENT(pev), &tr );

				if (tr.flFraction != 1.0 && tr.pHit != m_hEnemy->edict())
				{
					m_bCanAttack = FALSE;
				}
			}
		}
	}
	else
	{
		m_bCanAttack = FALSE;
	}

	return m_bCanAttack;
}


BOOL CKingpin :: CheckMeleeAttack1( float flDot, float flDist )
{
	if ((m_hEnemy->pev->origin - pev->origin).Length2D() < 1024)
		return TRUE;
	return FALSE;
}


Schedule_t *CKingpin :: GetSchedule( void )
{
	FindMarkers( );

	switch ( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:
		{
			if (HasConditions( bits_COND_ENEMY_DEAD ) || HasConditions( bits_COND_NEW_ENEMY ))
				Speak( );

			if (!HasConditions( bits_COND_SEE_ENEMY ))
				m_flFontTime -= 0.2;

			if ((!HasConditions( bits_COND_SEE_ENEMY ) && RANDOM_LONG( 0, 5 ) == 0) || m_flTeleportDelay < 0)
				return GetScheduleOfType( SCHED_KINGPIN_TELEPORT );

			if (HasConditions( bits_COND_ENEMY_DEAD ))
				return CBaseMonster::GetSchedule();

			if (m_flRockAttack <= 0 && RANDOM_LONG( 0, 5 ) == 0)
				return GetScheduleOfType( SCHED_KINGPIN_ROCK );

			if (m_flSpireAttack <= 0 && RANDOM_LONG( 0, 5 ) == 0)
				return GetScheduleOfType( SCHED_KINGPIN_SPIRE );

			if (HasConditions( bits_COND_HEAVY_DAMAGE ))
			{
				m_bCanAttack = FALSE;
				m_flNextCheckAttack = gpGlobals->time + RANDOM_FLOAT( 7, 9 );
				return GetScheduleOfType( SCHED_KINGPIN_EXPLOSION );
			}

			if (HasConditions( bits_COND_LIGHT_DAMAGE ) && RANDOM_LONG( 0, 10 ) == 0)
			{
				m_bCanAttack = FALSE;
				m_flNextCheckAttack = gpGlobals->time + RANDOM_FLOAT( 7, 9 );
				return GetScheduleOfType( SCHED_KINGPIN_EXPLOSION );
			}

			if (HasConditions( bits_COND_CAN_RANGE_ATTACK1 ))
			{
				switch ( RANDOM_LONG( 0, 2 ) )
				{
				case 0:
					m_bCanAttack = FALSE;
					m_flNextCheckAttack = gpGlobals->time + RANDOM_FLOAT( 0.75, 2 );
					return GetScheduleOfType( SCHED_KINGPIN_BALL );
				case 1:
					m_bCanAttack = FALSE;
					m_flNextCheckAttack = gpGlobals->time + RANDOM_FLOAT( 2, 3 );
					return GetScheduleOfType( SCHED_KINGPIN_MEGABALL );
				default:
					m_bCanAttack = FALSE;
					m_flNextCheckAttack = gpGlobals->time + RANDOM_FLOAT( 6, 7.5 );
					return GetScheduleOfType( SCHED_KINGPIN_LIGHTNING );
				}
			}

			if (HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
				return GetScheduleOfType( SCHED_KINGPIN_STRAFE );

			return GetScheduleOfType( SCHED_CHASE_ENEMY );
		}
		break;
	}

	return CBaseMonster::GetSchedule();
}


Schedule_t *CKingpin :: GetScheduleOfType( int Type )
{
	switch ( Type )
	{
	case SCHED_KINGPIN_BALL:
		return slKingpinBallAttack;
	case SCHED_KINGPIN_MEGABALL:
		return slKingpinMegaBallAttack;
	case SCHED_KINGPIN_LIGHTNING:
		return slKingpinLightningAttack;
	case SCHED_KINGPIN_EXPLOSION:
		return slKingpinExplosionAttack;
	case SCHED_KINGPIN_TELEPORT:
		return slKingpinTeleport;
	case SCHED_CHASE_ENEMY:
		return slKingpinChaseEnemy;
	case SCHED_KINGPIN_STRAFE:
		return slKingpinStrafe;
	case SCHED_KINGPIN_SPIRE:
		return slKingpinSpireAttack;
	case SCHED_KINGPIN_ROCK:
		return slKingpinRockAttack;
	}

	return CBaseMonster::GetScheduleOfType( Type );
}


void CKingpin :: StartTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_KINGPIN_BALL:
		ShootBall( );
		m_flTaskCompleteTime = gpGlobals->time + 0.05;
		TaskBegin( );
		break;
	case TASK_KINGPIN_MEGABALL:
		ShootMegaBall( );
		m_flTaskCompleteTime = gpGlobals->time + 1.5;
		TaskBegin( );
		break;
	case TASK_KINGPIN_LIGHTNING:
		ShootLightning( );
		m_flTaskCompleteTime = gpGlobals->time + 5.5;
		TaskBegin( );
		break;
	case TASK_KINGPIN_EXPLOSION:
		ShootExplosion( );
		m_flTaskCompleteTime = gpGlobals->time + 7.5;
		TaskBegin( );
		break;
	case TASK_KINGPIN_TELEPORT:
		Teleport( );
		TaskComplete( );
		break;
	case TASK_KINGPIN_STRAFE:
		{
			Vector vecVelocity;
			Vector vecToEnemy = m_hEnemy->pev->origin - pev->origin;

			vecVelocity.x = vecToEnemy.y;
			vecVelocity.y = -vecToEnemy.x;
			vecVelocity.Normalize( );
			vecVelocity = vecVelocity / 4;

			if (vecToEnemy.Length2D() < 320)
			{
				Vector vecAway = vecToEnemy;
				vecAway.Normalize( );
				vecVelocity = vecVelocity - vecAway;
			}

			vecVelocity.z = 0;
			if (vecToEnemy.z > -16)
				vecVelocity.z = 32;
			if (vecToEnemy.z < -32)
				vecVelocity.z = -32;

			pev->velocity = vecVelocity;
			TaskComplete( );
		}
		break;
	case TASK_KINGPIN_SPIRE:
		SpireAttack( );
		m_flTaskCompleteTime = gpGlobals->time + 1.5;
		TaskBegin( );
		break;
	case TASK_KINGPIN_ROCK:
		RockAttack( );
		m_flTaskCompleteTime = gpGlobals->time + 1.5;
		TaskBegin( );
		break;
	default:
		CBaseMonster::StartTask( pTask );
		break;
	}
}


void CKingpin :: RunTask( Task_t *pTask )
{
	for ( int i = 0; i < KINGPIN_MAX_FRIENDS; i++ )
	{
		if (m_hFriend[i] != NULL)
		{
			if (pev->origin.z - m_hFriend[i]->pev->origin.z > 1024 || !m_hFriend[i]->IsAlive())
			{
				if (pev->rendermode == kRenderNormal)
					m_hFriend[i]->MyMonsterPointer()->FadeMonster();
				m_hFriend[i] = NULL;
			}
		}
	}

	m_flRecentDamage -= 2;
	if (m_flRecentDamage < 0)
		m_flRecentDamage = 0;

	m_flTeleportDelay -= 0.1;
	m_flAllyDelay -= 0.1;
	m_flSpireAttack -= 0.1;
	m_flRockAttack -= 0.1;

	if (m_flFontTime < gpGlobals->time)
		Speak( );

	switch ( pTask->iTask )
	{
	case TASK_KINGPIN_EXPLOSION:
		if (gpGlobals->time >= m_flTaskCompleteTime)
			pev->takedamage = DAMAGE_AIM;
	case TASK_KINGPIN_BALL:
	case TASK_KINGPIN_MEGABALL:
	case TASK_KINGPIN_LIGHTNING:
	case TASK_KINGPIN_SPIRE:
	case TASK_KINGPIN_ROCK:
		if (gpGlobals->time >= m_flTaskCompleteTime)
			TaskComplete( );
		break;
	case TASK_KINGPIN_STRAFE:
		TaskComplete( );
		break;
	case TASK_WAIT:
	case TASK_WAIT_FOR_MOVEMENT:
		if (m_hEnemy != NULL)
		{
			Vector vecDir = m_hEnemy->pev->origin - pev->origin;

			pev->velocity.z = 0;
			if (vecDir.z > -16)
				pev->velocity.z = 96;
			if (vecDir.z < -32)
				pev->velocity.z = -96;
		}
	case TASK_WAIT_FACE_ENEMY:
	case TASK_WAIT_PVS:
		MakeIdealYaw( m_vecEnemyLKP );
		ChangeYaw( pev->yaw_speed );
	default:
		if (m_flAllyDelay < 0)
			SummonFriend( );
		CBaseMonster::RunTask( pTask );
		break;
	}
}


void CKingpin :: ShootBall( void )
{
	pev->velocity.z = 0;
	UTIL_MakeVectors( pev->angles );

	CKingpinPowerBall *pBall = (CKingpinPowerBall *)Create( "kingpin_power_ball", pev->origin + gpGlobals->v_forward * 16 + gpGlobals->v_up * 48, pev->angles, edict() );
	pBall->m_hEnemy = m_hEnemy;

	m_flTeleportDelay += 0.2;
}


void CKingpin :: ShootMegaBall( void )
{
	pev->velocity.z = 0;
	UTIL_MakeVectors( pev->angles );

	CKingpinMegaBall *pBall = (CKingpinMegaBall *)Create( "kingpin_mega_ball", pev->origin + gpGlobals->v_forward * 16 + gpGlobals->v_up * 48, pev->angles, edict() );
	pBall->m_hEnemy = m_hEnemy;

	m_flTeleportDelay += 0.3;
}


void CKingpin :: ShootLightning( void )
{
	pev->velocity.z = 0;
	UTIL_MakeVectors( pev->angles );

	CKingpinLightning *pLightning = (CKingpinLightning *)Create( "kingpin_lightning", pev->origin + gpGlobals->v_forward * 24 + gpGlobals->v_up * 72, pev->angles, edict() );
	pLightning->m_hEnemy = m_hEnemy;

	m_flTeleportDelay += 0.6;
}


void CKingpin :: ShootExplosion( void )
{
	pev->takedamage = DAMAGE_NO;
	pev->velocity.z = 0;
	UTIL_MakeVectors( pev->angles );

	Create( "kingpin_explosion", pev->origin, pev->angles, edict() );

	m_flTeleportDelay += 1.2;
}


void CKingpin :: ShootSpire( CBaseEntity *pSpire )
{
	pev->velocity = Vector( 0, 0, 0 );

	CKingpinMegaBall *pBall = (CKingpinMegaBall *)Create( "kingpin_mega_ball", pev->origin + gpGlobals->v_forward * 16 + gpGlobals->v_up * 48, pev->angles, edict() );
	pBall->m_hEnemy = pSpire;

	m_flTeleportDelay += 0.5;
}


void CKingpin :: ShootRock( CBaseEntity *pRock )
{
	pev->velocity = Vector( 0, 0, 0 );

	CKingpinMegaBall *pBall = (CKingpinMegaBall *)Create( "kingpin_mega_ball", pev->origin + gpGlobals->v_forward * 16 + gpGlobals->v_up * 48, pev->angles, edict() );
	pBall->m_hEnemy = pRock;

	m_flTeleportDelay += 0.5;
}


void CKingpin :: Teleport( void )
{
	float flDelay;
	CBaseEntity *pDest = NULL;

	pDest = RandomTeleportMarker( );
	if (pDest)
	{
		UTIL_EmitAmbientSound( ENT(pev), pev->origin + pev->view_ofs, "debris/beamstart7.wav", 1.0, 0.2, 0, RANDOM_LONG( 90, 110 ) );

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SPRITE );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z + 64 );
			WRITE_SHORT( m_iTeleportEnter );
			WRITE_BYTE( 10 );
			WRITE_BYTE( 160 );
		MESSAGE_END();

		pev->flags &= ~FL_ONGROUND;

		Vector vecDest = pDest->pev->origin;
		vecDest.z += 1;
		UTIL_SetOrigin( pev, vecDest );
		DROP_TO_FLOOR( ENT(pev) );

		pev->velocity = pev->basevelocity = g_vecZero;

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SPRITE );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z + 64 );
			WRITE_SHORT( m_iTeleportExit );
			WRITE_BYTE( 10 );
			WRITE_BYTE( 160 );
		MESSAGE_END();
	}

	flDelay = RANDOM_FLOAT( 0.25, 0.5 );
	if (flDelay > 0.35)
		flDelay = RANDOM_FLOAT( 8, 12 );
	m_flTeleportDelay = flDelay;
}


void CKingpin :: SummonFriend( void )
{
	if (m_hEnemy == NULL)
		return;

	CBaseEntity *pDest = NULL;
	int i = 0;

	while (i < KINGPIN_MAX_FRIENDS && m_hFriend[i] != NULL)
		i++;

	if (i == KINGPIN_MAX_FRIENDS)
		return;

	pDest = RandomAllyMarker( );
	if (pDest)
	{
		Vector vecDest = pDest->pev->origin;
		vecDest.z += 1;

		m_hFriend[i] = Create( "monster_alien_slave", vecDest, pev->angles, NULL );
		if (m_hFriend[i] != NULL)
		{
			entvars_t *pevFriend = m_hFriend[i]->pev;

			EMIT_SOUND( ENT(pevFriend), CHAN_WEAPON, "debris/beamstart7.wav", 1.0, 0.2 );

			pevFriend->flags &= ~FL_ONGROUND;
			UTIL_SetOrigin( pevFriend, vecDest );
			pevFriend->health = 10;
			pevFriend->spawnflags |= SF_MONSTER_FALL_TO_GROUND;
			pevFriend->ideal_yaw = UTIL_VecToYaw( pevFriend->origin - pev->origin );
			pevFriend->velocity = pevFriend->basevelocity = g_vecZero;

			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pevFriend->origin );
				WRITE_BYTE( TE_SPRITE );
				WRITE_COORD( pevFriend->origin.x );
				WRITE_COORD( pevFriend->origin.y );
				WRITE_COORD( pevFriend->origin.z + 64 );
				WRITE_SHORT( m_iTeleportExit );
				WRITE_BYTE( 10 );
				WRITE_BYTE( 160 );
			MESSAGE_END();
		}
	}

	m_flAllyDelay = RANDOM_FLOAT( 4, 12 );
}


void CKingpin :: FindMarkers( void )
{
	CBaseEntity *pEntity = NULL;

	m_iTeleportMarkers = 0;
	m_iAllyMarkers = 0;
	m_iSpires = 0;
	m_iRocks = 0;

	while ((pEntity = UTIL_FindEntityByClassname( pEntity, "kingpin_teleport_destination" )) != NULL && m_iTeleportMarkers < KINGPIN_MAX_MARKERS)
	{
		m_pTeleportMarker[m_iTeleportMarkers] = pEntity;
		m_iTeleportMarkers++;
	}

	if (m_iTeleportMarkers == 0)
		ALERT( at_aiconsole, "No kingpin_teleport_destination markers in level! \n" );
	else
		ALERT( at_aiconsole, "%d kingpin_teleport_destination markers found \n", m_iTeleportMarkers );

	pEntity = NULL;
	while ((pEntity = UTIL_FindEntityByClassname( pEntity, "kingpin_ally_destination" )) != NULL && m_iAllyMarkers < KINGPIN_MAX_MARKERS)
	{
		m_pAllyMarker[m_iAllyMarkers] = pEntity;
		m_iAllyMarkers++;
	}

	if (m_iAllyMarkers == 0)
		ALERT( at_aiconsole, "No kingpin_ally_destination markers in level! \n" );
	else
		ALERT( at_aiconsole, "%d kingpin_ally_destination markers found \n", m_iAllyMarkers );

	pEntity = NULL;
	while ((pEntity = UTIL_FindEntityByClassname( pEntity, "func_kingpin_spire" )) != NULL && m_iSpires < KINGPIN_MAX_MARKERS)
	{
		m_pSpire[m_iSpires] = (CKingpinSpire *)pEntity;
		m_iSpires++;
	}

	if (m_iSpires == 0)
		ALERT( at_aiconsole, "No func_kingpin_spire ents in level! \n" );
	else
		ALERT( at_aiconsole, "%d func_kingpin_spire ents found \n", m_iSpires );

	pEntity = NULL;
	while ((pEntity = UTIL_FindEntityByClassname( pEntity, "func_kingpin_rock" )) != NULL && m_iRocks < KINGPIN_MAX_MARKERS)
	{
		m_pRock[m_iRocks] = (CKingpinRock *)pEntity;
		m_iRocks++;
	}

	if (m_iRocks == 0)
		ALERT( at_aiconsole, "No func_kingpin_rock ents in level! \n" );
	else
		ALERT( at_aiconsole, "%d func_kingpin_rock ents found \n", m_iRocks );
}


BOOL CKingpin :: CheckMarker( CBaseEntity *pMarker )
{
	TraceResult tr;

	UTIL_TraceHull( pMarker->pev->origin + Vector( 0, 0, -64 ), pMarker->pev->origin + Vector( 0, 0, 32 ), dont_ignore_monsters, large_hull, pMarker->edict(), &tr );

	return !tr.fStartSolid || tr.pHit;
}


CBaseEntity *CKingpin :: RandomTeleportMarker( void )
{
	int iCount;
	int i;

	if (m_iTeleportMarkers == 0)
		return NULL;

	i = RANDOM_LONG( 0, m_iTeleportMarkers - 1 );
	iCount = 0;

	while (CheckMarker( m_pTeleportMarker[i] ) != TRUE && iCount < m_iTeleportMarkers)
	{
		iCount++;
		i++;
		if (i >= m_iTeleportMarkers)
			i = 0;
	}

	if (!CheckMarker( m_pTeleportMarker[i] ))
		return NULL;

	return m_pTeleportMarker[i];
}


CBaseEntity *CKingpin :: RandomAllyMarker( void )
{
	int iCount;
	int i;

	if (m_iAllyMarkers == 0)
		return NULL;

	i = RANDOM_LONG( 0, m_iAllyMarkers - 1 );
	iCount = 0;

	while (CheckMarker( m_pAllyMarker[i] ) != TRUE && iCount < m_iAllyMarkers)
	{
		iCount++;
		i++;
		if (i >= m_iAllyMarkers)
			i = 0;
	}

	if (!CheckMarker( m_pAllyMarker[i] ))
		return NULL;

	return m_pAllyMarker[i];
}


void CKingpin :: SpireAttack( void )
{
	if (m_hEnemy == NULL)
		return;

	if (m_iSpires == 0)
		return;

	int iSpire = 0;

	// find an untriggered spire the enemy stands next to
	while (iSpire < m_iSpires && (m_pSpire[iSpire]->m_bTriggered || (m_pSpire[iSpire]->pev->origin - m_hEnemy->pev->origin).Length2D() > m_pSpire[iSpire]->m_flHeight))
		iSpire++;

	m_flSpireAttack = RANDOM_FLOAT( 6, 12 );

	if (iSpire == m_iSpires)
		return;

	TraceResult tr;

	UTIL_TraceLine( pev->origin, m_pSpire[iSpire]->pev->origin, dont_ignore_monsters, edict(), &tr );

	if ((tr.vecEndPos - m_pSpire[iSpire]->pev->origin).Length() < 192 && !(m_pSpire[iSpire]->pev->flags & FL_KILLME))
	{
		ShootSpire( m_pSpire[iSpire] );
		ALERT( at_aiconsole, "Found: %s, firing...\n", STRING( m_pSpire[iSpire]->pev->classname ) );
		m_pSpire[iSpire]->Use( this, this, USE_ON, 0 );
	}
}


void CKingpin :: RockAttack( void )
{
	if (m_hEnemy == NULL)
		return;

	if (m_iRocks == 0)
		return;

	int iIndex = 0;
	int iBestRock = -1;
	float flClosestDist = 1024 * 1024;
	float flDist;
	TraceResult tr;

	while (iIndex < m_iRocks)
	{
		flDist = (m_pRock[iIndex]->pev->origin - m_hEnemy->pev->origin).Length();
		if (flDist < flClosestDist && flDist < 1536 && flDist > 512 && !m_pRock[iIndex]->m_bTriggered)
		{
			UTIL_TraceLine( pev->origin, m_pRock[iIndex]->pev->origin, ignore_monsters, edict(), &tr );
			if ((tr.vecEndPos - m_pRock[iIndex]->pev->origin).Length() < m_pRock[iIndex]->m_flHeight * 2 && !(m_pRock[iIndex]->pev->flags & FL_KILLME))
			{
				iBestRock = iIndex;
				flClosestDist = flDist;
			}
		}
		iIndex++;
	}

	m_flRockAttack = RANDOM_FLOAT( 12, 18 );

	if (iBestRock == -1)
		return;

	ShootRock( m_pRock[iBestRock] );
	ALERT( at_aiconsole, "Found: %s, firing...\n", STRING( m_pRock[iBestRock]->pev->classname ) );
	m_pRock[iBestRock]->Use( this, this, USE_ON, 0 );
}


// unused
void CKingpin :: ShowText( char *pszText )
{
	edict_t *pPlayer = FIND_ENTITY_BY_CLASSNAME( NULL, "player" );

	if (pPlayer)
	{
		MESSAGE_BEGIN( MSG_ONE, SVC_TEMPENTITY, NULL, pPlayer );
			WRITE_BYTE( TE_TEXTMESSAGE );
			WRITE_BYTE( 0 );
			WRITE_SHORT( -8192 );
			WRITE_SHORT( -8192 );
			WRITE_BYTE( 0 );
			WRITE_BYTE( 255 );
			WRITE_BYTE( 64 );
			WRITE_BYTE( 80 );
			WRITE_BYTE( 32 );
			WRITE_BYTE( 0 );
			WRITE_BYTE( 0 );
			WRITE_BYTE( 255 );
			WRITE_BYTE( 64 );
			WRITE_SHORT( 128 );
			WRITE_SHORT( 128 );
			WRITE_SHORT( 256 );
			WRITE_STRING( pszText );
		MESSAGE_END();
	}
}


void CKingpin :: ShowMessage( char *pszMessage )
{
	UTIL_ShowMessageAll( pszMessage );
}


void CKingpin :: Speak( void )
{
	if (pev->takedamage == DAMAGE_NO)
	{
		ShowMessage( "Kingpin_die" );
		return;
	}

	if (HasConditions( bits_COND_ENEMY_DEAD ))
	{
		ShowMessage( "Kingpin_killplayer" );
		ShowMessage( "Kingpin_win1" );
		ShowMessage( "Kingpin_win2" );
		ClearConditions( bits_COND_ENEMY_DEAD );
		return;
	}

	if (m_MonsterState != MONSTERSTATE_COMBAT)
		return;

	if (HasConditions( bits_COND_NEW_ENEMY ))
	{
		ShowMessage( "Kingpin_seeplayer" );
		ShowMessage( "Kingpin_see" );
		m_flFontTime = RANDOM_LONG( 25, 40 ) + gpGlobals->time;
		m_flFloodTime = RANDOM_LONG( 45, 75 ) + gpGlobals->time;
	}
	else if (!HasConditions( bits_COND_SEE_ENEMY ))
	{
		ShowMessage( "Kingpin_canthide" );
		if (m_flFloodTime < gpGlobals->time)
		{
			ShowMessage( "Kingpin_hide1" );
			ShowMessage( "Kingpin_hide2" );
			ShowMessage( "Kingpin_hide3" );
			m_flFloodTime = RANDOM_LONG( 45, 75 ) + gpGlobals->time;
		}
		m_flFontTime = RANDOM_LONG( 35, 40 ) + gpGlobals->time;
	}
	else
	{
		if (RANDOM_LONG( 0, 1 ) == 0)
			ShowMessage( "Kingpin_talk1" );
		else
			ShowMessage( "Kingpin_talk2" );
		m_flFontTime = RANDOM_LONG( 35, 40 ) + gpGlobals->time;
	}
}

//=========================================================
// kingpin_power_ball
//=========================================================
LINK_ENTITY_TO_CLASS( kingpin_power_ball, CKingpinPowerBall );

TYPEDESCRIPTION	CKingpinPowerBall::m_SaveData[] = 
{
	DEFINE_FIELD( CKingpinPowerBall, m_hOwner, FIELD_EHANDLE ),
	DEFINE_FIELD( CKingpinPowerBall, m_flStartTime, FIELD_TIME ),
	DEFINE_FIELD( CKingpinPowerBall, m_bAttacking, FIELD_BOOLEAN ),
	DEFINE_FIELD( CKingpinPowerBall, m_hEnemy, FIELD_EHANDLE ),
};

IMPLEMENT_SAVERESTORE( CKingpinPowerBall, CBaseEntity );


void CKingpinPowerBall :: Spawn( void )
{
	Precache( );

	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_SLIDEBOX;
	pev->takedamage = DAMAGE_NO;

	SET_MODEL(ENT(pev), "sprites/enter1.spr");
	pev->rendermode = kRenderTransAdd;
	pev->rendercolor.x = 255;
	pev->rendercolor.y = 255;
	pev->rendercolor.z = 255;
	pev->renderamt = 192;
	pev->renderfx = kRenderFxSolidFast;
	pev->scale = 0.5;

	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0));
	UTIL_SetOrigin( pev, pev->origin );

	SetThink( AnimateThink );
	SetTouch( ExplodeTouch );

	m_hOwner = Instance( pev->owner );
	pev->dmgtime = gpGlobals->time;
	pev->nextthink = gpGlobals->time + 0.1;

	pev->velocity = Vector( RANDOM_LONG( -24, 24 ), RANDOM_LONG( -24, 24 ), 160 );
	m_flStartTime = gpGlobals->time;
	m_bAttacking = FALSE;

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "debris/wood4.wav", 0.3, 0.2, 0, RANDOM_LONG( 90, 99 ) );
}


void CKingpinPowerBall :: Precache( void )
{
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/nhth1.spr" );
	PRECACHE_MODEL("sprites/enter1.spr");
	PRECACHE_SOUND("debris/wood4.wav");
}


void CKingpinPowerBall :: Attack( void )
{
	m_bAttacking = TRUE;

	if (m_hEnemy != NULL)
	{
		pev->velocity = ((m_hEnemy->pev->origin - pev->origin + Vector( 0, 0, -16 )).Normalize() + Vector( RANDOM_FLOAT( -0.025, 0.025 ), RANDOM_FLOAT( -0.05, 0.05 ), 0 )) * (g_iSkillLevel * 333 + 1000);
	}
}


void CKingpinPowerBall :: AnimateThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	if (!m_bAttacking && gpGlobals->time - m_flStartTime > 1.5)
		Attack( );

	if (m_bAttacking)
	{
		Vector vecDir = (pev->velocity + Vector( 0, 0, RANDOM_LONG( 320, 640 ) )).Normalize();

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SPRAY );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( vecDir.x );
			WRITE_COORD( vecDir.y );
			WRITE_COORD( vecDir.z );
			WRITE_SHORT( m_iSpriteTexture );
			WRITE_BYTE( 1 );
			WRITE_BYTE( RANDOM_LONG( 640, 1024 ) );
			WRITE_BYTE( 100 );
			WRITE_BYTE( 5 );
		MESSAGE_END();
	}

	pev->frame = ((int)pev->frame + 1) % 25;

	if (gpGlobals->time - pev->dmgtime > 5 || pev->velocity.Length() < 10)
	{
		SetTouch( NULL );
		UTIL_Remove( this );
	}
}


void CKingpinPowerBall :: FadeThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	pev->frame = ((int)pev->frame + 1) % 25;
	pev->renderamt -= 16;
	pev->scale += 0.25;

	if (pev->renderamt <= 16)
		UTIL_Remove( this );
}


void CKingpinPowerBall :: ExplodeTouch( CBaseEntity *pOther )
{
	TraceResult tr = UTIL_GetGlobalTrace( );

	entvars_t	*pevOwner;
	if (m_hOwner != NULL)
	{
		pevOwner = m_hOwner->pev;
	}
	else
	{
		pevOwner = pev;
	}

	if (pOther->pev->takedamage)
	{
		ClearMultiDamage( );
		pOther->TraceAttack( pevOwner, gSkillData.controllerDmgBall, pev->velocity.Normalize(), &tr, DMG_ENERGYBEAM ); 
		ApplyMultiDamage( pevOwner, pevOwner );
	}

	::RadiusDamage( pev->origin, pevOwner, pevOwner, 10, 80, CLASS_ALIEN_MILITARY, DMG_BLAST );

	UTIL_EmitAmbientSound( ENT(pev), tr.vecEndPos, "weapons/electro4.wav", 0.3, 0.2, 0, RANDOM_LONG( 90, 99 ) );

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
		WRITE_BYTE( TE_PARTICLEBURST );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_SHORT( 128 );
		WRITE_BYTE( 111 );
		WRITE_BYTE( 10 );
	MESSAGE_END();

	SetThink( FadeThink );
	SetTouch( NULL );
	pev->renderfx = kRenderFxExplode;
	pev->velocity = Vector( 0, 0, 0 );
	pev->solid = SOLID_NOT;
}

//=========================================================
// kingpin_mega_ball
//=========================================================
LINK_ENTITY_TO_CLASS( kingpin_mega_ball, CKingpinMegaBall );

TYPEDESCRIPTION	CKingpinMegaBall::m_SaveData[] = 
{
	DEFINE_FIELD( CKingpinMegaBall, m_hOwner, FIELD_EHANDLE ),
	DEFINE_FIELD( CKingpinMegaBall, m_flStartTime, FIELD_TIME ),
	DEFINE_FIELD( CKingpinMegaBall, m_hEnemy, FIELD_EHANDLE ),
};

IMPLEMENT_SAVERESTORE( CKingpinMegaBall, CBaseEntity );


void CKingpinMegaBall :: Spawn( void )
{
	Precache( );

	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_SLIDEBOX;
	pev->takedamage = DAMAGE_NO;

	SET_MODEL(ENT(pev), "sprites/gwave1.spr");
	pev->rendermode = kRenderTransAdd;
	pev->rendercolor.x = 255;
	pev->rendercolor.y = 255;
	pev->rendercolor.z = 255;
	pev->renderamt = 0;
	pev->scale = 0.05;

	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0));
	UTIL_SetOrigin( pev, pev->origin );
	pev->velocity = Vector( 0, 0, 0 );

	SetThink( FormThink );
	SetTouch( ExplodeTouch );

	m_hOwner = Instance( pev->owner );
	pev->dmgtime = gpGlobals->time;
	pev->nextthink = gpGlobals->time + 0.1;
	m_flStartTime = gpGlobals->time;

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "ambience/particle_suck1.wav", 0.8, 0.2, 0, RANDOM_LONG( 90, 99 ) );
}


void CKingpinMegaBall :: Precache( void )
{
	PRECACHE_MODEL("sprites/gwave1.spr");
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/d-tele1.spr" );
	PRECACHE_SOUND("ambience/particle_suck1.wav");
	PRECACHE_SOUND("houndeye/he_blast1.wav");
}


void CKingpinMegaBall :: Launch( void )
{
	if (m_hEnemy != NULL)
	{
		if (FClassnameIs( m_hEnemy->pev, "func_kingpin_spire" ) || FClassnameIs( m_hEnemy->pev, "func_kingpin_rock" ))
		{
			pev->velocity = (m_hEnemy->pev->origin - pev->origin + Vector( 0, 0, 64 )).Normalize() * 2000;
		}
		else
		{
			pev->velocity = ((m_hEnemy->pev->origin - pev->origin).Normalize() + Vector( RANDOM_FLOAT( -0.025, 0.025 ), RANDOM_FLOAT( -0.05, 0.05 ), 0 )) * 2000;
		}

		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "houndeye/he_blast1.wav", 1.0, 0.2, 0, RANDOM_LONG( 90, 110 ) );
	}
}


void CKingpinMegaBall :: AnimateThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	pev->frame = ((int)pev->frame + 1) % 25;

	Vector vecDir = (pev->velocity + Vector( 0, 0, RANDOM_LONG( 320, 640 ) )).Normalize();

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRAY );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_COORD( vecDir.x );
		WRITE_COORD( vecDir.y );
		WRITE_COORD( vecDir.z );
		WRITE_SHORT( m_iSpriteTexture );
		WRITE_BYTE( RANDOM_LONG( 3, 5 ) );
		WRITE_BYTE( RANDOM_LONG( 1024, 2048 ) );
		WRITE_BYTE( 200 );
		WRITE_BYTE( 5 );
	MESSAGE_END();

	if (gpGlobals->time - pev->dmgtime > 5 || pev->velocity.Length() < 10)
	{
		SetTouch( NULL );
		UTIL_Remove( this );
	}
}


void CKingpinMegaBall :: FormThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	// follow the kingpin's hand, unless it's thrown at a spire or a rock
	if (!FClassnameIs( m_hEnemy->pev, "func_kingpin_spire" ) && !FClassnameIs( m_hEnemy->pev, "func_kingpin_rock" ))
		pev->velocity = VARS( pev->owner )->velocity;

	pev->renderamt += 12;
	pev->scale += 0.125;

	if (pev->renderamt >= 192)
	{
		Launch( );
		SetThink( AnimateThink );
	}
}


void CKingpinMegaBall :: FadeThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	pev->frame = ((int)pev->frame + 1) % 25;
	pev->renderamt -= 12;
	pev->scale += 0.5;

	if (pev->renderamt <= 12)
		UTIL_Remove( this );
}


void CKingpinMegaBall :: ExplodeTouch( CBaseEntity *pOther )
{
	TraceResult tr = UTIL_GetGlobalTrace( );

	entvars_t	*pevOwner;
	if (m_hOwner != NULL)
	{
		pevOwner = m_hOwner->pev;
	}
	else
	{
		pevOwner = pev;
	}

	if (pOther->pev->takedamage)
	{
		pOther->pev->velocity.x += pev->velocity.x / 2;
		pOther->pev->velocity.y += pev->velocity.y / 2;
		pOther->pev->velocity.z += 32;
	}

	::RadiusDamage( pev->origin, pevOwner, pevOwner, 40, 120, CLASS_ALIEN_MILITARY, DMG_BLAST );

	UTIL_EmitAmbientSound( ENT(pev), tr.vecEndPos, "weapons/electro4.wav", 1.0, 0.8, 0, RANDOM_LONG( 90, 99 ) );

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
		WRITE_BYTE( TE_PARTICLEBURST );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_SHORT( 128 );
		WRITE_BYTE( 251 );
		WRITE_BYTE( 10 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_SPRAY );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_COORD( 1 );
		WRITE_SHORT( m_iSpriteTexture );
		WRITE_BYTE( RANDOM_LONG( 8, 20 ) );
		WRITE_BYTE( RANDOM_LONG( 1024, 2048 ) );
		WRITE_BYTE( 800 );
		WRITE_BYTE( 5 );
	MESSAGE_END();

	SetThink( FadeThink );
	SetTouch( NULL );
	pev->renderfx = kRenderFxExplode;
	pev->velocity = Vector( 0, 0, 0 );
	pev->solid = SOLID_NOT;
}

//=========================================================
// kingpin_lightning
//=========================================================
LINK_ENTITY_TO_CLASS( kingpin_lightning, CKingpinLightning );

TYPEDESCRIPTION	CKingpinLightning::m_SaveData[] = 
{
	DEFINE_FIELD( CKingpinLightning, m_flStartTime, FIELD_TIME ),
	DEFINE_ARRAY( CKingpinLightning, m_pBeam, FIELD_CLASSPTR, 4 ),
	DEFINE_FIELD( CKingpinLightning, m_vecAim, FIELD_VECTOR ),
	DEFINE_FIELD( CKingpinLightning, m_hEnemy, FIELD_EHANDLE ),
};

IMPLEMENT_SAVERESTORE( CKingpinLightning, CBaseEntity );


void CKingpinLightning :: Spawn( void )
{
	Precache( );

	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;

	SET_MODEL(ENT(pev), "sprites/b-tele1.spr");
	pev->rendermode = kRenderTransAdd;
	pev->rendercolor.x = 255;
	pev->rendercolor.y = 255;
	pev->rendercolor.z = 255;
	pev->renderamt = 255;
	pev->scale = 0.5;

	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0));
	UTIL_SetOrigin( pev, pev->origin );
	pev->velocity = Vector( 0, 0, 0 );

	SetThink( FormThink );

	pev->dmgtime = gpGlobals->time;
	pev->nextthink = gpGlobals->time + 0.1;
	m_flStartTime = gpGlobals->time;

	for ( int i = 0; i < 4; i++ )
		m_pBeam[i] = NULL;

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "ambience/alien_hollow.wav", 0.8, 0.2, 0, RANDOM_LONG( 90, 99 ) );
}


void CKingpinLightning :: Precache( void )
{
	PRECACHE_MODEL("sprites/b-tele1.spr");
	PRECACHE_MODEL("sprites/flare6.spr");
	PRECACHE_MODEL("sprites/laserbeam.spr");
	PRECACHE_MODEL("sprites/lgtning.spr");
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/d-tele1.spr" );
	PRECACHE_SOUND("ambience/alien_hollow.wav");
	PRECACHE_SOUND("ambience/labgear.wav");
}


void CKingpinLightning :: Launch( void )
{
	SET_MODEL(ENT(pev), "sprites/flare6.spr");
	pev->frame = 0;

	if (m_hEnemy != NULL)
	{
		// aim 30 degrees to one side of the enemy, then sweep onto it
		Vector vecDir = m_hEnemy->pev->origin + m_hEnemy->pev->view_ofs - pev->origin;
		vecDir.Normalize( );
		vecDir = vecDir * 1536;

		float flTheta = M_PI / 6;
		if (RANDOM_LONG( 0, 1 ) == 0)
			flTheta *= -1;

		float flCos = cos( flTheta );
		float flSine = sin( flTheta );

		m_vecAim.x = flCos * vecDir.x - flSine * vecDir.y;
		m_vecAim.y = flSine * vecDir.x + flCos * vecDir.y;
		m_vecAim.z = vecDir.z - 320;

		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "ambience/labgear.wav", 1.0, 0.2, 0, RANDOM_LONG( 90, 110 ) );
	}

	SetThink( AnimateThink );
	CreateBeams( );
}


void CKingpinLightning :: Zap( void )
{
	Vector vecDir;

	vecDir = m_hEnemy->pev->origin - pev->origin;
	vecDir = vecDir.Normalize( );

	float flLerp = g_iSkillLevel * 0.05 + 0.3;
	m_vecAim = m_vecAim * (1.0 - flLerp) + vecDir * flLerp * 1536;

	Vector vecDest = pev->origin + m_vecAim;

	TraceResult tr;
	UTIL_TraceLine( pev->origin, vecDest, dont_ignore_monsters, edict(), &tr );

	CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
	if (pEntity == NULL)
		return;

	if (!pEntity->pev->takedamage)
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
			WRITE_BYTE( TE_SPRAY );
			WRITE_COORD( tr.vecEndPos.x );
			WRITE_COORD( tr.vecEndPos.y );
			WRITE_COORD( tr.vecEndPos.z );
			WRITE_COORD( tr.vecPlaneNormal.x );
			WRITE_COORD( tr.vecPlaneNormal.y );
			WRITE_COORD( tr.vecPlaneNormal.z );
			WRITE_SHORT( m_iSpriteTexture );
			WRITE_BYTE( 1 );
			WRITE_BYTE( 100 );
			WRITE_BYTE( 80 );
			WRITE_BYTE( 5 );
		MESSAGE_END();
	}
	else
	{
		ClearMultiDamage( );
		if (pEntity->pev->takedamage)
			pEntity->TraceAttack( VARS( pev->owner ), 8, pev->origin, &tr, DMG_ENERGYBEAM );	// sic: a position as the direction
		ApplyMultiDamage( VARS( pev->owner ), VARS( pev->owner ) );
	}

	for ( int i = 0; i < 4; i++ )
	{
		m_pBeam[i]->SetStartPos( pev->origin );
		m_pBeam[i]->SetEndPos( tr.vecEndPos );
	}
}


void CKingpinLightning :: AnimateThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	pev->frame = ((int)pev->frame + 1) % 20;

	Zap( );

	pev->velocity = VARS( pev->owner )->velocity;

	if (gpGlobals->time - m_flStartTime > 5.0)
	{
		ClearBeams( );
		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "ambience/labgear.wav", 0, 0, SND_STOP, 0 );
		UTIL_Remove( this );
	}
}


void CKingpinLightning :: FormThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	pev->frame = (int)pev->frame + 1;
	pev->velocity = VARS( pev->owner )->velocity;

	if (pev->frame >= 25)
		Launch( );
}


void CKingpinLightning :: CreateBeams( void )
{
	m_pBeam[0] = CBeam::BeamCreate( "sprites/laserbeam.spr", 50 );
	m_pBeam[0]->SetStartPos( pev->origin );
	m_pBeam[0]->SetEndPos( pev->origin );
	m_pBeam[0]->SetBrightness( 100 );
	m_pBeam[0]->SetScrollRate( 40 );
	m_pBeam[0]->SetNoise( 30 );
	m_pBeam[0]->SetColor( 63, 95, 255 );

	for ( int i = 1; i < 4; i++ )
	{
		m_pBeam[i] = CBeam::BeamCreate( "sprites/lgtning.spr", 30 );
		m_pBeam[i]->SetStartPos( pev->origin );
		m_pBeam[i]->SetEndPos( pev->origin );
		m_pBeam[i]->SetBrightness( 64 );
		m_pBeam[i]->SetScrollRate( 60 );
		m_pBeam[i]->SetNoise( 50 );
		m_pBeam[i]->SetColor( 95, 95, RANDOM_LONG( 127, 159 ) );
	}
}


void CKingpinLightning :: ClearBeams( void )
{
	for ( int i = 0; i < 4; i++ )
	{
		if (m_pBeam[i])
		{
			UTIL_Remove( m_pBeam[i] );
			m_pBeam[i] = NULL;
		}
	}
}

//=========================================================
// kingpin_orbiter_twin
//=========================================================
LINK_ENTITY_TO_CLASS( kingpin_orbiter_twin, CKingpinExplosionTwin );

TYPEDESCRIPTION	CKingpinExplosionTwin::m_SaveData[] = 
{
	DEFINE_FIELD( CKingpinExplosionTwin, m_flStartTime, FIELD_TIME ),
	DEFINE_FIELD( CKingpinExplosionTwin, m_flAngle, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpinExplosionTwin, m_flDist, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpinExplosionTwin, m_flCosa, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpinExplosionTwin, m_flSina, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpinExplosionTwin, m_flCosb, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpinExplosionTwin, m_flSinb, FIELD_FLOAT ),
	DEFINE_FIELD( CKingpinExplosionTwin, m_flOrigin, FIELD_VECTOR ),
};

IMPLEMENT_SAVERESTORE( CKingpinExplosionTwin, CBaseEntity );


void CKingpinExplosionTwin :: Spawn( void )
{
	Precache( );

	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;

	SET_MODEL(ENT(pev), "sprites/glow02.spr");
	pev->rendermode = kRenderTransAdd;
	pev->rendercolor.x = 192;
	pev->rendercolor.y = 96;
	pev->rendercolor.z = 64;
	pev->renderamt = 0;
	pev->scale = 0.5;

	// a random orbit plane
	m_flAngle = RANDOM_FLOAT( 0, 2 * M_PI );
	m_flCosa = cos( m_flAngle );
	m_flSina = sin( m_flAngle );
	m_flAngle = RANDOM_FLOAT( 0, 2 * M_PI );
	m_flCosb = cos( m_flAngle );
	m_flSinb = sin( m_flAngle );
	m_flAngle = RANDOM_FLOAT( 0, 2 * M_PI );
	m_flDist = 192;

	UTIL_SetSize(pev, Vector( 0, 0, 0), Vector(0, 0, 0));
	UTIL_SetOrigin( pev, pev->origin );
	m_flOrigin = pev->origin;

	Vector vecLocal;
	Vector vecWorld;

	vecLocal.x = m_flDist * cos( m_flAngle );
	vecLocal.y = m_flDist * sin( m_flAngle );

	pev->origin.x = m_flCosa * m_flCosb * vecLocal.x + m_flOrigin.x + vecLocal.y * m_flSina;
	pev->origin.y = -m_flSina * m_flCosb * vecLocal.x + m_flOrigin.y + vecLocal.y * m_flCosa;
	pev->origin.z = vecLocal.x * m_flSinb + m_flOrigin.z;

	pev->velocity = Vector( 0, 0, 0 );

	SetThink( FormThink );

	pev->dmgtime = gpGlobals->time;
	pev->nextthink = gpGlobals->time + 0.1;
	m_flStartTime = gpGlobals->time;
}


void CKingpinExplosionTwin :: Precache( void )
{
	PRECACHE_MODEL("sprites/glow02.spr");
	PRECACHE_SOUND("ambience/biggun3.wav");
	PRECACHE_SOUND("weapons/mine_charge.wav");
}


void CKingpinExplosionTwin :: SetOpposite( float flAngle )
{
	m_flAngle = flAngle + M_PI;
	pev->origin.x = m_flOrigin.x + m_flDist * cos( m_flAngle );
	pev->origin.y = m_flOrigin.y + m_flDist * sin( m_flAngle );
}


void CKingpinExplosionTwin :: FormThink( void )
{
	pev->velocity = VARS( pev->owner )->velocity;
	pev->nextthink = gpGlobals->time + 0.1;
	pev->renderamt += 16;

	if (RANDOM_LONG( 0, 24 ) == 0)
		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "weapons/mine_charge.wav", 0.8, 0.2, 0, RANDOM_LONG( 90, 110 ) );

	if (pev->renderamt == 192)
		SetThink( SpinThink );
}


void CKingpinExplosionTwin :: SpinThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05;
	pev->scale *= 0.99;

	m_flOrigin = VARS( pev->owner )->origin + Vector( 0, 0, 48 );

	m_flAngle = m_flAngle + (gpGlobals->time - m_flStartTime) * (M_PI / 4) / 6.4;
	m_flDist = m_flDist - (gpGlobals->time - m_flStartTime) * (gpGlobals->time - m_flStartTime) * (gpGlobals->time - m_flStartTime) / 12;

	Vector vecLocal;
	Vector vecWorld;

	vecLocal.x = m_flDist * cos( m_flAngle );
	vecLocal.y = m_flDist * sin( m_flAngle );

	vecWorld.x = m_flCosa * m_flCosb * vecLocal.x + m_flOrigin.x + vecLocal.y * m_flSina;
	vecWorld.y = -m_flSina * m_flCosb * vecLocal.x + m_flOrigin.y + vecLocal.y * m_flCosa;
	vecWorld.z = vecLocal.x * m_flSinb + m_flOrigin.z;

	pev->velocity = (vecWorld - pev->origin) * 5;

	if (m_flDist <= 16)
		UTIL_Remove( this );
}

//=========================================================
// kingpin_orbiter
//=========================================================
LINK_ENTITY_TO_CLASS( kingpin_orbiter, CKingpinOrbiter );

void CKingpinOrbiter :: Spawn( void )
{
	CKingpinExplosionTwin::Spawn( );
	CreateTwin( );
}


void CKingpinOrbiter :: CreateTwin( void )
{
	CKingpinExplosionTwin *pTwin = (CKingpinExplosionTwin *)Create( "kingpin_orbiter_twin", m_flOrigin, pev->angles, pev->owner );
	pTwin->SetOpposite( m_flAngle );
}

//=========================================================
// kingpin_explosion
//=========================================================
LINK_ENTITY_TO_CLASS( kingpin_explosion, CKingpinExplosion );

void CKingpinExplosion :: Spawn( void )
{
	CKingpinOrbiter::Spawn( );
	m_flDist = 192;

	Create( "kingpin_orbiter", m_flOrigin, pev->angles, pev->owner );
	Create( "kingpin_orbiter", m_flOrigin, pev->angles, pev->owner );
	Create( "kingpin_orbiter", m_flOrigin, pev->angles, pev->owner );
	Create( "kingpin_orbiter", m_flOrigin, pev->angles, pev->owner );
}


void CKingpinExplosion :: Precache( void )
{
	CKingpinExplosionTwin::Precache( );
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/white.spr" );
}


void CKingpinExplosion :: Explode( void )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_BEAMCYLINDER );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z + 2000 );
		WRITE_SHORT( m_iSpriteTexture );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 4 );
		WRITE_BYTE( 32 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 192 );
		WRITE_BYTE( 128 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "ambience/biggun3.wav", 0.9, 0.2, 0, RANDOM_LONG( 90, 99 ) );

	CBaseEntity *pEntity = NULL;
	while ((pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 1536 )) != NULL)
	{
		TraceResult tr;
		UTIL_TraceLine( pev->origin, pEntity->pev->origin, ignore_monsters, pev->owner, &tr );

		if (pEntity != this && pEntity != Instance( pev->owner ) && tr.flFraction == 1.0)
		{
			if (pEntity->pev->takedamage)
			{
				ClearMultiDamage( );
				if (pEntity->pev->takedamage)
					pEntity->TraceAttack( VARS( pev->owner ), 32000 / ((pev->origin - pEntity->pev->origin).Length() + 256), pev->origin, &tr, DMG_BLAST );
				ApplyMultiDamage( VARS( pev->owner ), VARS( pev->owner ) );
			}

			pEntity->pev->punchangle.x -= ((pev->origin - pEntity->pev->origin).Length() + 1) / 32 + 16;

			switch ( pev->movetype )	// sic: the explosion's, not pEntity's
			{
			case MOVETYPE_NONE:
			case MOVETYPE_PUSH:
			case MOVETYPE_NOCLIP:
			case MOVETYPE_FOLLOW:
				continue;
			default:
				pEntity->pev->velocity = pEntity->pev->velocity + (pEntity->pev->origin - pev->origin);
				pEntity->pev->velocity.z = 61440 / (pev->origin - pEntity->pev->origin).Length() + 384;
				break;
			}
		}
	}
}


void CKingpinExplosion :: SpinThink( void )
{
	if (m_flDist <= 32)
	{
		// arrived: stop at the centre and explode
		pev->nextthink = gpGlobals->time + 0.1;
		m_flStartTime = gpGlobals->time;
		pev->velocity = Vector( 0, 0, 0 );
		pev->origin = m_flOrigin;
		SetThink( ExplodeThink );
	}
	else
	{
		CKingpinExplosionTwin::SpinThink( );
	}
}


void CKingpinExplosion :: ExplodeThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	pev->scale += 0.5;

	if (gpGlobals->time - m_flStartTime < 0.2)
	{
		m_flStartTime = gpGlobals->time - 20.0;
		Explode( );
	}

	if (pev->scale >= 8)
	{
		m_flStartTime = gpGlobals->time;
		SetThink( FadeThink );
	}
}


void CKingpinExplosion :: FadeThink( void )
{
	if (gpGlobals->time - m_flStartTime > 0.2)
	{
		pev->scale -= 0.75;
		pev->renderamt -= 20;
		if (pev->scale <= 2.0)
			UTIL_Remove( this );
	}

	pev->nextthink = gpGlobals->time + 0.1;
}

//=========================================================
// kingpin_teleport_destination, kingpin_ally_destination
//=========================================================
LINK_ENTITY_TO_CLASS( kingpin_teleport_destination, CBaseEntity );	// sic: not CKingpinMarker
LINK_ENTITY_TO_CLASS( kingpin_ally_destination, CBaseEntity );

// never called: no entity is a CKingpinMarker
void CKingpinMarker :: Spawn( void )
{
	CBaseEntity::Spawn( );
	DROP_TO_FLOOR( ENT(pev) );
}

//=========================================================
// func_kingpin_spire
//=========================================================
LINK_ENTITY_TO_CLASS( func_kingpin_spire, CKingpinSpire );

TYPEDESCRIPTION	CKingpinSpire::m_SaveData[] = 
{
	DEFINE_FIELD( CKingpinSpire, m_bTriggered, FIELD_BOOLEAN ),
	DEFINE_FIELD( CKingpinSpire, m_vecTarget, FIELD_VECTOR ),
	DEFINE_FIELD( CKingpinSpire, m_vecExplodePos, FIELD_VECTOR ),
	DEFINE_FIELD( CKingpinSpire, m_vecImpactPos, FIELD_VECTOR ),
	DEFINE_FIELD( CKingpinSpire, m_iExplodeCount, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CKingpinSpire, CBaseToggle );


void CKingpinSpire :: Spawn( void )
{
	CBaseToggle::Spawn( );
	Precache( );

	pev->solid = SOLID_BSP;
	pev->movetype = MOVETYPE_PUSH;

	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize( pev, pev->mins, pev->maxs );
	SET_MODEL( ENT(pev), STRING(pev->model) );

	SetUse( ToppleUse );
	m_bTriggered = FALSE;
}


void CKingpinSpire :: Precache( void )
{
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/white.spr" );
}


void CKingpinSpire :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "height"))
	{
		m_flHeight = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseToggle::KeyValue( pkvd );
}


void CKingpinSpire :: ToppleUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (pCaller == NULL)
		return;

	m_vecExplodePos = pev->origin + (pCaller->pev->origin - pev->origin).Normalize() * 128 + Vector( 0, 0, 96 );

	if (!FClassnameIs( pCaller->pev, "monster_kingpin" ))
	{
		m_vecTarget = pev->angles + Vector( 95, 0, 0 );
		pev->nextthink = pev->ltime + 0.1;
	}
	else
	{
		entvars_t *pevPlayer = VARS( FIND_ENTITY_BY_CLASSNAME( NULL, "player" ) );

		if (pevPlayer != NULL)
		{
			// fall towards the player, far enough to land on the ground
			Vector vecDir2D = pevPlayer->origin - pev->origin;
			vecDir2D.z = 0;
			vecDir2D = vecDir2D.Normalize( );

			float yAngle = acos( DotProduct( vecDir2D, Vector( 1, 0, 0 ) ) ) * 180 / M_PI;
			if (vecDir2D.y < 0)
				yAngle *= -1;

			TraceResult tr;
			UTIL_TraceLine( pev->origin + vecDir2D * m_flHeight + Vector( 0, 0, m_flHeight ), pev->origin + vecDir2D * m_flHeight + Vector( 0, 0, -1024 ), ignore_monsters, edict(), &tr );

			float flAngle;
			if (tr.flFraction != 1.0)
				flAngle = asin( (pev->origin.z - tr.vecEndPos.z) / (pev->origin - tr.vecEndPos).Length() ) * 180 / M_PI + 90;
			else
				flAngle = 95;

			if (yAngle > 135)
				m_vecTarget = Vector( -flAngle, yAngle - 180, 0 );
			else if (yAngle > 45)
				m_vecTarget = Vector( 0, yAngle - 90, -flAngle );
			else if (yAngle > -45)
				m_vecTarget = Vector( flAngle, yAngle, 0 );
			else if (yAngle > -135)
				m_vecTarget = Vector( 0, yAngle + 90, flAngle );
			else
				m_vecTarget = Vector( -flAngle, yAngle + 180, 0 );

			ALERT( at_aiconsole, "Spire toppling: flAngle: %f, yAngle : %f\n", flAngle, yAngle );

			pev->nextthink = pev->ltime + 1.6 + (pCaller->pev->origin - pev->origin).Length() / 2000;
			m_vecImpactPos = tr.vecEndPos;
		}
		else
		{
			m_vecTarget = pev->angles + Vector( 95, 0, 0 );
			pev->nextthink = pev->ltime + 0.1;
		}
	}

	SetThink( ToppleThink );
	m_iExplodeCount = 0;
	m_bTriggered = TRUE;
}


void CKingpinSpire :: ToppleThink( void )
{
	m_iExplodeCount++;
	pev->nextthink = pev->ltime + RANDOM_FLOAT( 0.2, 0.5 );

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, m_vecExplodePos );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( m_vecExplodePos.x + RANDOM_FLOAT( -16, 16 ) );
		WRITE_COORD( m_vecExplodePos.y + RANDOM_FLOAT( -16, 16 ) );
		WRITE_COORD( m_vecExplodePos.z + RANDOM_FLOAT( -16, 48 ) );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( 50 );
		WRITE_BYTE( 12 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	UTIL_ScreenShakeAir( pev->origin, 16, 128, 0.4, m_flHeight );

	if (m_iExplodeCount > 3)
	{
		AngularMove( m_vecTarget, 120 );
		SetThink( ImpactThink );
	}
}


void CKingpinSpire :: ImpactThink( void )
{
	Explode( m_vecImpactPos );
	AngularMoveDone( );
}


void CKingpinSpire :: Blocked( CBaseEntity *pOther )
{
	ALERT( at_aiconsole, "%s Blocked by %s\n", STRING(pev->classname), STRING(pOther->pev->classname) );

	if (!FClassnameIs( pOther->pev, "monster_kingpin" ))
		pOther->TakeDamage( pev, pev, 2000, DMG_CRUSH );
	else
		pOther->pev->velocity = (pOther->pev->origin - pev->origin).Normalize() * 2000;
}


void CKingpinSpire :: Explode( const Vector &vecPos )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_BEAMCYLINDER );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z + 2000 );
		WRITE_SHORT( m_iSpriteTexture );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 4 );
		WRITE_BYTE( 32 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 192 );
		WRITE_BYTE( 128 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	UTIL_EmitAmbientSound( ENT(pev), vecPos, "ambience/biggun3.wav", 0.9, 0.2, 0, RANDOM_LONG( 90, 99 ) );
	UTIL_ScreenShakeAir( pev->origin, 16, 1, 1, 0 );
	::RadiusDamage( vecPos, pev, pev, 50, 300, CLASS_ALIEN_MILITARY, DMG_BLAST );
}

//=========================================================
// func_kingpin_rock
//=========================================================
LINK_ENTITY_TO_CLASS( func_kingpin_rock, CKingpinRock );

TYPEDESCRIPTION	CKingpinRock::m_SaveData[] = 
{
	DEFINE_FIELD( CKingpinRock, m_bTriggered, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CKingpinRock, CBaseToggle );


void CKingpinRock :: Spawn( void )
{
	CBaseToggle::Spawn( );
	Precache( );

	pev->solid = SOLID_BSP;
	pev->movetype = MOVETYPE_PUSH;

	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize( pev, pev->mins, pev->maxs );
	SET_MODEL( ENT(pev), STRING(pev->model) );

	SetUse( ThrowUse );
}


void CKingpinRock :: Precache( void )
{
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/white.spr" );
	PRECACHE_SOUND("debris/bustconcrete2.wav");	// never played
	PRECACHE_SOUND("weapons/mortar.wav");
}


void CKingpinRock :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "radius"))
	{
		m_flHeight = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseToggle::KeyValue( pkvd );
}


void CKingpinRock :: ThrowUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (pCaller == NULL)
		return;

	if (FClassnameIs( pCaller->pev, "monster_kingpin" ))
	{
		// wait for the kingpin's ball to arrive
		pev->nextthink = pev->ltime + 1.6 + (pCaller->pev->origin - pev->origin).Length() / 2000;
		SetThink( AttackThink );
	}
	else
	{
		AttackThink( );
	}
}


void CKingpinRock :: AttackThink( void )
{
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( 50 );
		WRITE_BYTE( 12 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "weapons/mortar.wav", 1.0, 0, 0, RANDOM_LONG( 90, 99 ) );

	pev->avelocity.x = RANDOM_LONG( 30, 150 );
	pev->avelocity.y = 180 - pev->avelocity.x;

	entvars_t *pevPlayer = VARS( FIND_ENTITY_BY_CLASSNAME( NULL, "player" ) );

	if (pevPlayer != NULL)
	{
		Vector vecDir2D = pevPlayer->origin - pev->origin;
		vecDir2D.z = 0;
		pev->velocity = vecDir2D / 1.5;
		pev->velocity.z = g_psv_gravity->value * 1.5;
		pev->nextthink = pev->ltime + 0.1;
	}
	else
	{
		pev->velocity = Vector( 0, 0, 512 );
		pev->nextthink = pev->ltime + 0.1;
	}

	SetThink( FlyThink );
	m_bTriggered = TRUE;
}


void CKingpinRock :: FlyThink( void )
{
	TraceResult tr;

	UTIL_TraceLine( pev->origin, pev->origin + pev->velocity * 0.15, ignore_monsters, edict(), &tr );

	pev->velocity.z -= g_psv_gravity->value / 5;

	if (tr.flFraction != 1.0)
	{
		if (tr.vecPlaneNormal.z == 1.0 || DotProduct( Vector( tr.vecPlaneNormal.x, tr.vecPlaneNormal.y, tr.vecPlaneNormal.z ), Vector( tr.vecPlaneNormal.x, tr.vecPlaneNormal.y, 0 ).Normalize() ) < 0.7)
		{
			// landed: stop just short of the ground
			pev->velocity = tr.vecEndPos - pev->origin + (pev->origin - tr.vecEndPos).Normalize() * m_flHeight;
			pev->nextthink = pev->ltime + 0.1;
			SetThink( ImpactThink );
		}
		else
		{
			// bounce off a steep wall
			pev->velocity.x *= -1.25;
			pev->velocity.y *= -1.25;
			pev->nextthink = pev->ltime + 0.1;
		}
	}
	else
	{
		pev->nextthink = pev->ltime + 0.1;
	}
}


void CKingpinRock :: ImpactThink( void )
{
	Explode( pev->origin );
	m_bTriggered = FALSE;
	pev->velocity = Vector( 0, 0, 0 );
	pev->avelocity = Vector( 0, 0, 0 );
}


void CKingpinRock :: Blocked( CBaseEntity *pOther )
{
	ALERT( at_aiconsole, "%s Blocked by %s\n", STRING(pev->classname), STRING(pOther->pev->classname) );

	if (!FClassnameIs( pOther->pev, "monster_kingpin" ))
		pOther->TakeDamage( pev, pev, 2000, DMG_CRUSH );
	else
		pOther->pev->velocity = (pOther->pev->origin - pev->origin).Normalize() * 1000;
}


void CKingpinRock :: Explode( const Vector &vecPos )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_BEAMCYLINDER );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z + 2000 );
		WRITE_SHORT( m_iSpriteTexture );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 4 );
		WRITE_BYTE( 32 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 192 );
		WRITE_BYTE( 128 );
		WRITE_BYTE( 0 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( 50 );
		WRITE_BYTE( 12 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	UTIL_ScreenShakeAir( pev->origin, 16, 16, 1.5, 512 );
	::RadiusDamage( vecPos, pev, pev, 50, 200, CLASS_ALIEN_MILITARY, DMG_BLAST );
}
