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
// monster_human_assault: a soldier with a minigun (Opposing
// Force's hassault sounds), made from barney.cpp
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"animation.h"
#include	"weapons.h"
#include	"soundent.h"
extern int __shl_unknown_hassault_1_1;	// placeholder: 1 unknown declaration(s), for VC 4.0's tie order (PLAN.md)

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		HASSAULT_AE_SHOOT1		( 1 )
#define		HASSAULT_AE_SHOOT2		( 4 )
#define		HASSAULT_AE_SHOOT3		( 7 )
#define		HASSAULT_AE_DROP_GUN	( 10 )

#define		HASSAULT_BODY_GUN		1	// bodygroup
#define		HASSAULT_BODY_GUNGONE	1

// gun states (m_chGunstate)
#define		HASSAULT_GUN_IDLE		0
#define		HASSAULT_GUN_SPINUP		1
#define		HASSAULT_GUN_SPIN		2
#define		HASSAULT_GUN_SPINDOWN	3

//=========================================================
// monster-specific schedule types
//=========================================================
enum
{
	SCHED_HASSAULT_ESTABLISH_LINE_OF_FIRE = LAST_COMMON_SCHEDULE + 1,
};

class CHAssault : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed( void );
	int  ISoundMask( void );
	void AlertSound( void );
	int  Classify ( void );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	void SetActivity ( Activity NewActivity );
	
	void RunTask( Task_t *pTask );
	void StartTask( Task_t *pTask );
	BOOL CheckRangeAttack1 ( float flDot, float flDist );

	BOOL GunSpinning( void );
	BOOL GunIdle( void );
	void GunThink( void );
	void SetGunState( int state );
	void Shoot( void );
	
	// Override these to set behavior
	Schedule_t *GetScheduleOfType ( int Type );
	Schedule_t *GetSchedule ( void );

	void DeathSound( void );
	void PainSound( void );
	
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	void Killed( entvars_t *pevAttacker, int iGib );
	
	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	float	m_painTime;
	float	m_checkAttackTime;
	BOOL	m_lastAttackCheck;
	float	m_nextSpinTime;
	char	m_chGunstate;
	float	m_flStatetime;

	Vector	m_vecSpread;	// current offset of the aim (names ours)
	Vector	m_vecSpreadVel;	// how fast it drifts

	CUSTOM_SCHEDULES;
};

LINK_ENTITY_TO_CLASS( monster_human_assault, CHAssault );

TYPEDESCRIPTION	CHAssault::m_SaveData[] = 
{
	DEFINE_FIELD( CHAssault, m_painTime, FIELD_TIME ),
	DEFINE_FIELD( CHAssault, m_checkAttackTime, FIELD_TIME ),
	DEFINE_FIELD( CHAssault, m_lastAttackCheck, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHAssault, m_chGunstate, FIELD_CHARACTER ),
	DEFINE_FIELD( CHAssault, m_flStatetime, FIELD_FLOAT ),
	DEFINE_FIELD( CHAssault, m_nextSpinTime, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CHAssault, CBaseMonster );

//=========================================================
// AI Schedules Specific to this monster
//=========================================================

//=========================================================
// Fail
//=========================================================
Task_t	tlHAssaultFail[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE },
	{ TASK_WAIT,				(float)2		},
	{ TASK_WAIT_PVS,			(float)0		},
};

Schedule_t	slHAssaultFail[] =
{
	{
		tlHAssaultFail,
		ARRAYSIZE ( tlHAssaultFail ),
		bits_COND_CAN_RANGE_ATTACK1,
		0,
		"HAssault Fail"
	},
};

//=========================================================
// Combat Fail
//=========================================================
Task_t	tlHAssaultCombatFail[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE },
	{ TASK_WAIT_FACE_ENEMY,		(float)2		},
	{ TASK_WAIT_PVS,			(float)0		},
};

Schedule_t	slHAssaultCombatFail[] =
{
	{
		tlHAssaultCombatFail,
		ARRAYSIZE ( tlHAssaultCombatFail ),
		bits_COND_CAN_RANGE_ATTACK1,
		0,
		"HAssault Combat Fail"
	},
};

//=========================================================
// primary range attack
//=========================================================
Task_t	tlHAssaultRangeAttack1[] =
{
	{ TASK_STOP_MOVING,			(float)0		},
	{ TASK_FACE_IDEAL,			(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
	{ TASK_RANGE_ATTACK1,		(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
	{ TASK_RANGE_ATTACK1,		(float)0		},
};

Schedule_t	slHAssaultRangeAttack1[] =
{
	{ 
		tlHAssaultRangeAttack1,
		ARRAYSIZE ( tlHAssaultRangeAttack1 ), 
		bits_COND_NEW_ENEMY			|
		bits_COND_ENEMY_DEAD		|
		bits_COND_HEAVY_DAMAGE		|
		bits_COND_HEAR_SOUND,
		
		bits_SOUND_DANGER,
		"HAssaultEstablishLineOfFire"
	},
};

//=========================================================
// Establish line of fire - move to a position that allows
// the grunt to attack.
//=========================================================
Task_t tlHAssaultEstablishLineOfFire[] = 
{
	{ TASK_GET_PATH_TO_ENEMY,	(float)0		},
	{ TASK_RUN_PATH,			(float)0		},
	{ TASK_WAIT_FOR_MOVEMENT,	(float)0		},
};

Schedule_t slHAssaultEstablishLineOfFire[] =
{
	{ 
		tlHAssaultEstablishLineOfFire,
		ARRAYSIZE ( tlHAssaultEstablishLineOfFire ),
		bits_COND_NEW_ENEMY			|
		bits_COND_ENEMY_DEAD		|
		bits_COND_CAN_RANGE_ATTACK1	|
		bits_COND_HEAR_SOUND,
		
		bits_SOUND_DANGER,
		"HAssaultEstablishLineOfFire"
	},
};

DEFINE_CUSTOM_SCHEDULES( CHAssault )
{
	slHAssaultFail,
	slHAssaultCombatFail,
	slHAssaultRangeAttack1,
	slHAssaultEstablishLineOfFire,
};

IMPLEMENT_CUSTOM_SCHEDULES( CHAssault, CBaseMonster );

void CHAssault :: StartTask( Task_t *pTask )
{
	CBaseMonster::StartTask( pTask );	
}

void CHAssault :: RunTask( Task_t *pTask )
{
	if ( gpGlobals->time > m_nextSpinTime )
	{
		GunThink();
		m_nextSpinTime = gpGlobals->time + 0.1;
	}

	CBaseMonster::RunTask( pTask );
}

//=========================================================
// ISoundMask - returns a bit mask indicating which types
// of sounds this monster regards. 
//=========================================================
int CHAssault :: ISoundMask ( void) 
{
	return	bits_SOUND_WORLD	|
			bits_SOUND_COMBAT	|
			bits_SOUND_DANGER	|
			bits_SOUND_PLAYER;
}

//=========================================================
// Classify - indicates this monster's place in the 
// relationship table.
//=========================================================
int	CHAssault :: Classify ( void )
{
	return	CLASS_HUMAN_MILITARY;
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CHAssault :: SetYawSpeed ( void )
{
	int ys;

	ys = 0;

	switch ( m_Activity )
	{
	case ACT_IDLE:		
		ys = 70;
		break;
	case ACT_WALK:
		ys = 70;
		break;
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		ys = 110;
		break;
	case ACT_RANGE_ATTACK1:
		ys = 40;
	default:
		ys = 70;
		break;
	}

	pev->yaw_speed = ys;
}

//=========================================================
// CheckRangeAttack1
//=========================================================
BOOL CHAssault :: CheckRangeAttack1 ( float flDot, float flDist )
{
	if ( flDist <= 1024 && flDot >= 0.5 )
	{
		if ( gpGlobals->time > m_checkAttackTime )
		{
			TraceResult tr;
			
			Vector shootOrigin = pev->origin + Vector( 0, 0, 55 );
			CBaseEntity *pEnemy = m_hEnemy;
			Vector shootTarget = ( (pEnemy->BodyTarget( shootOrigin ) - pEnemy->pev->origin) + m_vecEnemyLKP );
			UTIL_TraceLine( shootOrigin, shootTarget, dont_ignore_monsters, ENT(pev), &tr );
			m_checkAttackTime = gpGlobals->time + 1;
			if ( tr.flFraction == 1.0 || (tr.pHit != NULL && CBaseEntity::Instance(tr.pHit) == pEnemy) )
				m_lastAttackCheck = TRUE;
			else
				m_lastAttackCheck = FALSE;
			m_checkAttackTime = gpGlobals->time + 0.3;
		}
		return m_lastAttackCheck;
	}
	return FALSE;
}

//=========================================================
// GunSpinning - the barrel is spinning up or turning
//=========================================================
BOOL CHAssault :: GunSpinning( void )
{
	return m_chGunstate == HASSAULT_GUN_SPIN || m_chGunstate == HASSAULT_GUN_SPINUP;
}

//=========================================================
// GunIdle - the barrel is at rest
//=========================================================
BOOL CHAssault :: GunIdle( void )
{
	return m_chGunstate == HASSAULT_GUN_IDLE;
}

//=========================================================
// GunThink - spin sounds and gun state changes, every
// tenth of a second
//=========================================================
void CHAssault :: GunThink( void )
{
	m_flStatetime += 0.1;

	switch ( m_chGunstate )
	{
	case HASSAULT_GUN_IDLE:
		break;

	case HASSAULT_GUN_SPINUP:
		if ( m_flStatetime < 0.15 )
			EMIT_SOUND( ENT(pev), CHAN_WEAPON, "hassault/hw_spinup.wav", 1, 0.4 );
		if ( m_flStatetime >= 0.7 )
			SetGunState( HASSAULT_GUN_SPIN );
		break;

	case HASSAULT_GUN_SPIN:
		EMIT_SOUND( ENT(pev), CHAN_WEAPON, "hassault/hw_spin.wav", 1, 0.4 );
		if ( m_flStatetime > 7.5 )
			SetGunState( HASSAULT_GUN_SPINDOWN );
		break;

	case HASSAULT_GUN_SPINDOWN:
		if ( m_flStatetime < 0.15 )
			EMIT_SOUND( ENT(pev), CHAN_WEAPON, "hassault/hw_spindown.wav", 1, 0.4 );
		if ( m_flStatetime >= 0.8 )
			SetGunState( HASSAULT_GUN_IDLE );
		break;
	}
}

//=========================================================
// SetGunState
//=========================================================
void CHAssault :: SetGunState( int state )
{
	switch ( state )
	{
	case HASSAULT_GUN_IDLE:
		m_chGunstate = HASSAULT_GUN_IDLE;
		m_flStatetime = 0;
		break;

	case HASSAULT_GUN_SPINUP:
		if ( GunIdle() )
		{
			m_chGunstate = HASSAULT_GUN_SPINUP;
			m_flStatetime = 0;
			pev->framerate = 0.1;
		}
		break;

	case HASSAULT_GUN_SPIN:
		if ( m_chGunstate == HASSAULT_GUN_SPINUP )
		{
			m_chGunstate = HASSAULT_GUN_SPIN;
			m_flStatetime = 0;
		}
		break;

	case HASSAULT_GUN_SPINDOWN:
		if ( m_chGunstate == HASSAULT_GUN_SPIN )
		{
			m_chGunstate = HASSAULT_GUN_SPINDOWN;
			m_flStatetime = 0;
		}
		break;
	}
}

//=========================================================
// Shoot - one round from the minigun, with an aim that
// wanders around the enemy
//=========================================================
void CHAssault :: Shoot ( void )
{
	if ( !GunSpinning() )
	{
		SetGunState( HASSAULT_GUN_SPINUP );
		return;
	}

	if ( pev->framerate < 2.0 )
		pev->framerate += 0.1;

	if ( m_chGunstate == HASSAULT_GUN_SPIN )
		m_flStatetime = 0;

	Vector vecShootOrigin;
	Vector vecShootDir;

	GetAttachment( 0, vecShootOrigin, vecShootDir );
	vecShootDir = ShootAtEnemy( vecShootOrigin );

	if ( m_vecSpread.Length() < 0.015625 && m_vecSpreadVel.Length() < 0.015625 )
	{
		m_vecSpreadVel = Vector( RANDOM_FLOAT( -0.075, 0.075 ), RANDOM_FLOAT( -0.075, 0.075 ), RANDOM_FLOAT( -0.015, 0.015 ) );
	}

	m_vecSpreadVel = m_vecSpreadVel - m_vecSpread * 0.125 + Vector( RANDOM_FLOAT( -0.00125, 0.00125 ), RANDOM_FLOAT( -0.00125, 0.00125 ), RANDOM_FLOAT( -0.00125, 0.00125 ) );
	if ( m_vecSpreadVel.Length() > 0.125 )
		m_vecSpreadVel = m_vecSpreadVel.Normalize() * 0.125;
	m_vecSpread = m_vecSpread + m_vecSpreadVel;
	vecShootDir = vecShootDir + m_vecSpread;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );
	pev->effects |= EF_MUZZLEFLASH;

	FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_1DEGREES, 1024, BULLET_MONSTER_VULCAN, 3 );

	switch ( RANDOM_LONG( 0, 8 ) )
	{
	case 0: EMIT_SOUND( ENT(pev), CHAN_WEAPON, "hassault/hw_shoot1.wav", 1, 0.8 ); break;
	case 1: EMIT_SOUND( ENT(pev), CHAN_WEAPON, "hassault/hw_shoot2.wav", 1, 0.8 ); break;
	case 2: EMIT_SOUND( ENT(pev), CHAN_WEAPON, "hassault/hw_shoot3.wav", 1, 0.8 ); break;
	}

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
}
		
//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//
// Returns number of events handled, 0 if none.
//=========================================================
void CHAssault :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case HASSAULT_AE_SHOOT1:
	case HASSAULT_AE_SHOOT2:
	case HASSAULT_AE_SHOOT3:
		Shoot();
		break;

	case HASSAULT_AE_DROP_GUN:
		{
		// drop the gun!
		Vector vecGunPos = pev->origin + Vector( 0, 0, 36 );
		Vector vecGunAngles( 0, RANDOM_LONG( 0, 360 ), 0 );

		CBaseEntity *pGun = DropItem( "weapon_vulcan", vecGunPos, vecGunAngles );
		pGun->pev->velocity = Vector( RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( 200, 300 ) );
		pGun->pev->avelocity = Vector( 0, RANDOM_FLOAT( 10, 30 ), 20 );

		SetBodygroup( HASSAULT_BODY_GUN, HASSAULT_BODY_GUNGONE );
		}
		break;

	default:
		CBaseMonster::HandleAnimEvent( pEvent );
	}
}

//=========================================================
// Spawn
//=========================================================
void CHAssault :: Spawn()
{
	Precache( );

	SET_MODEL(ENT(pev), "models/hassault.mdl");
	UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	m_bloodColor		= BLOOD_COLOR_RED;
	pev->health			= gSkillData.hassaultHealth;
	pev->view_ofs		= Vector ( 0, 0, 50 );// position of the eyes relative to monster's origin.
	m_flFieldOfView		= 0.2;
	m_MonsterState		= MONSTERSTATE_NONE;
	m_vecSpread			= Vector ( 0, 0, 0 );
	m_nextSpinTime		= gpGlobals->time;

	pev->body			= 0;

	m_afCapability		= bits_CAP_HEAR | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP;

	SetBodygroup( HASSAULT_BODY_GUN, 0 );
	SetGunState( HASSAULT_GUN_IDLE );

	MonsterInit();
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CHAssault :: Precache()
{
	PRECACHE_MODEL("models/hassault.mdl");

	PRECACHE_SOUND("hassault/hw_shoot1.wav");
	PRECACHE_SOUND("hassault/hw_shoot2.wav");
	PRECACHE_SOUND("hassault/hw_shoot3.wav");
	PRECACHE_SOUND("hassault/hw_spinup.wav");
	PRECACHE_SOUND("hassault/hw_spin.wav");
	PRECACHE_SOUND("hassault/hw_spindown.wav");

	PRECACHE_SOUND("hassault/assault_die1.wav");
	PRECACHE_SOUND("hassault/assault_die2.wav");
	PRECACHE_SOUND("hassault/assault_die3.wav");

	PRECACHE_SOUND("hassault/assault_pain1.wav");
	PRECACHE_SOUND("hassault/assault_pain2.wav");
	PRECACHE_SOUND("hassault/assault_pain3.wav");

	PRECACHE_SOUND("hassault/assault_alert1.wav");
	PRECACHE_SOUND("hassault/assault_alert2.wav");

	CBaseMonster::Precache();
}	

//=========================================================
// AlertSound
//=========================================================
void CHAssault :: AlertSound( void )
{
	switch (RANDOM_LONG(0,1))
	{
	case 0: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_alert1.wav", 1, ATTN_NORM, 0, 100); break;
	case 1: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_alert2.wav", 1, ATTN_NORM, 0, 100); break;
	}
}

//=========================================================
// PainSound
//=========================================================
void CHAssault :: PainSound ( void )
{
	if (gpGlobals->time < m_painTime)
		return;
	
	m_painTime = gpGlobals->time + RANDOM_FLOAT(0.5, 0.75);

	switch (RANDOM_LONG(0,2))
	{
	case 0: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_pain1.wav", 1, ATTN_NORM, 0, 100); break;
	case 1: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_pain2.wav", 1, ATTN_NORM, 0, 100); break;
	case 2: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_pain3.wav", 1, ATTN_NORM, 0, 100); break;
	}
}

//=========================================================
// DeathSound 
//=========================================================
void CHAssault :: DeathSound ( void )
{
	switch (RANDOM_LONG(0,2))
	{
	case 0: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_die1.wav", 1, ATTN_NORM, 0, 100); break;
	case 1: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_die2.wav", 1, ATTN_NORM, 0, 100); break;
	case 2: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "hassault/assault_die3.wav", 1, ATTN_NORM, 0, 100); break;
	}
}


void CHAssault::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{
	switch( ptr->iHitgroup)
	{
	case HITGROUP_CHEST:
	case HITGROUP_STOMACH:
		if (bitsDamageType & (DMG_BULLET | DMG_SLASH | DMG_BLAST))
		{
			flDamage = flDamage / 2;
		}
		break;
	case 10:
		if (bitsDamageType & (DMG_BULLET | DMG_SLASH | DMG_CLUB))
		{
			flDamage -= 20;
			if (flDamage <= 0)
			{
				UTIL_Ricochet( ptr->vecEndPos, 1.0 );
				flDamage = 0.01;
			}
		}
		// always a head shot
		ptr->iHitgroup = HITGROUP_HEAD;
		break;
	}

	CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}


void CHAssault::Killed( entvars_t *pevAttacker, int iGib )
{
	m_chGunstate = HASSAULT_GUN_SPINDOWN;
	m_flStatetime = 0;
	DeathSound();

	CBaseMonster::Killed( pevAttacker, iGib );
}

//=========================================================
// SetActivity 
//=========================================================
void CHAssault :: SetActivity ( Activity NewActivity )
{
	int	iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT(pev) );

	switch ( NewActivity)
	{
	case ACT_RANGE_ATTACK1:
		iSequence = LookupSequence( "attack" );
		break;
	default:
		iSequence = LookupActivity ( NewActivity );
		break;
	}
	
	m_Activity = NewActivity; // Go ahead and set this so it doesn't keep trying when the anim is not present

	// Set to the desired anim, or default anim if the desired is not present
	if ( iSequence > ACTIVITY_NOT_AVAILABLE )
	{
		if ( pev->sequence != iSequence || !m_fSequenceLoops )
		{
			pev->frame = 0;
		}

		pev->sequence		= iSequence;	// Set to the reset anim (if it's there)
		ResetSequenceInfo( );
		SetYawSpeed();
	}
	else
	{
		// Not available try to get default anim
		ALERT ( at_console, "%s has no sequence for act:%d\n", STRING(pev->classname), NewActivity );
		pev->sequence		= 0;	// Set to the reset anim (if it's there)
	}
}

//=========================================================
// AI Schedules Specific to this monster
//=========================================================

Schedule_t* CHAssault :: GetScheduleOfType ( int Type )
{
	switch( Type )
	{
	case SCHED_FAIL:
		if ( m_hEnemy != NULL )
			return slHAssaultCombatFail;
		return slHAssaultFail;

	case SCHED_RANGE_ATTACK1:
		return slHAssaultRangeAttack1;

	case SCHED_HASSAULT_ESTABLISH_LINE_OF_FIRE:
		return slHAssaultEstablishLineOfFire;

	default:
		return CBaseMonster::GetScheduleOfType( Type );
	}
}

//=========================================================
// GetSchedule - Decides which type of schedule best suits
// the monster's current state and conditions. Then calls
// monster's member function to get a pointer to a schedule
// of the proper type.
//=========================================================
Schedule_t *CHAssault :: GetSchedule ( void )
{
	switch( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:
		{
			if ( HasConditions( bits_COND_NEW_ENEMY ) )
				AlertSound();

// dead enemy
			if ( HasConditions( bits_COND_ENEMY_DEAD ) )
			{
				// call base class, all code to handle dead enemies is centralized there.
				return CBaseMonster :: GetSchedule();
			}

			if ( ( HasConditions( bits_COND_LIGHT_DAMAGE ) || HasConditions( bits_COND_HEAVY_DAMAGE ) ) && !HasMemory( bits_MEMORY_FLINCHED ) && RANDOM_LONG( 0, 5 ) == 0 )
				return GetScheduleOfType( SCHED_SMALL_FLINCH );

			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
				return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
			else
				return GetScheduleOfType( SCHED_HASSAULT_ESTABLISH_LINE_OF_FIRE );
		}
		break;
	}

	return CBaseMonster :: GetSchedule();
}
