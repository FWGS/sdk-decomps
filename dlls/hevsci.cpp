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
// monster_hevsci: a scientist in an HEV suit who carries a
// gun, made from barney, the scientist and the grunt
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"talkmonster.h"
#include	"schedule.h"
#include	"defaultai.h"
#include	"scripted.h"
#include	"animation.h"
#include	"weapons.h"
#include	"soundent.h"
#include	"gamerules.h"

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		HEVSCI_AE_SHOTGUN	( 1 )
#define		HEVSCI_AE_GAUSS		( 2 )
#define		HEVSCI_AE_MP5		( 3 )
#define		HEVSCI_AE_RPG		( 4 )
#define		HEVSCI_AE_PYTHON	( 5 )
#define		HEVSCI_AE_RELOAD	( 6 )
#define		HEVSCI_AE_DROP_GUN	( 7 )

// pev->weapons ("weapons" key)
#define		HEVSCI_UNARMED		( 1 << 0 )
#define		HEVSCI_SHOTGUN		( 1 << 1 )
#define		HEVSCI_GAUSS		( 1 << 2 )
#define		HEVSCI_9MMAR		( 1 << 3 )
#define		HEVSCI_RPG			( 1 << 4 )
#define		HEVSCI_PYTHON		( 1 << 5 )

// body groups
#define		HEAD_GROUP			1
#define		GUN_GROUP			2

#define		GUN_NONE			0
#define		GUN_SHOTGUN			1
#define		GUN_GAUSS			2
#define		GUN_MP5				3
#define		GUN_RPG				4
#define		GUN_PYTHON			5

// won't follow the player and takes no damage
#define		SF_HEVSCI_NOFOLLOW	8

enum
{
	SCHED_HEVSCI_COVER_AND_RELOAD = LAST_TALKMONSTER_SCHEDULE + 1,
	SCHED_HEVSCI_RELOAD,
};

enum
{
	TASK_HEVSCI_GET_HEALTHKIT = LAST_TALKMONSTER_TASK + 1,
};

class CHEVSci : public CTalkMonster
{
public:
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed( void );
	int  ISoundMask( void );
	void CheckHealthkit( void );
	BOOL HasAmmo( char cAmount );
	void UseAmmo( char cAmount );
	void Reload( void );
	void Shotgun( void );
	void Gauss( void );
	void Shoot( void );
	void FireRocket( void );
	void Python( void );
	void AlertSound( void );
	int  Classify ( void );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	void PrescheduleThink( void );
	void MonsterThink( void );

	void RunTask( Task_t *pTask );
	void StartTask( Task_t *pTask );
	virtual int	ObjectCaps( void ) { return CTalkMonster :: ObjectCaps() | FCAP_IMPULSE_USE; }
	int TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType);
	BOOL CheckRangeAttack1 ( float flDot, float flDist );
	void SetActivity ( Activity NewActivity );
	void Touch( CBaseEntity *pOther );

	void DeclineFollowing( void );
	void EXPORT IgnoreUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	// Override these to set behavior
	Schedule_t *GetScheduleOfType ( int Type );
	Schedule_t *GetSchedule ( void );
	MONSTERSTATE GetIdealState ( void );

	void DeathSound( void );
	void PainSound( void );

	void TalkInit( void );

	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	void Killed( entvars_t *pevAttacker, int iGib );

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	float	m_painTime;
	float	m_checkAttackTime;
	BOOL	m_lastAttackCheck;
	BOOL	m_canDuckAttack;
	char	m_cClipsize;
	BOOL	m_isDucking;
	float	m_flHealthkitCheckTime;
	CBaseEntity *m_pHealthkit;
	BOOL	m_fNoHealthkit;
	int		m_iBrassShell;
	int		m_iShotgunShell;
	int		m_iGlow;
	int		m_iSmoke;

	// UNDONE: What is this for?  It isn't used?
	float	m_flPlayerDamage;// how much pain has the player inflicted on me?

	CUSTOM_SCHEDULES;
};

LINK_ENTITY_TO_CLASS( monster_hevsci, CHEVSci );

TYPEDESCRIPTION	CHEVSci::m_SaveData[] =
{
	DEFINE_FIELD( CHEVSci, m_painTime, FIELD_TIME ),
	DEFINE_FIELD( CHEVSci, m_checkAttackTime, FIELD_TIME ),
	DEFINE_FIELD( CHEVSci, m_lastAttackCheck, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHEVSci, m_flPlayerDamage, FIELD_FLOAT ),
	DEFINE_FIELD( CHEVSci, m_cClipsize, FIELD_CHARACTER ),
	DEFINE_FIELD( CHEVSci, m_isDucking, FIELD_BOOLEAN ),
	DEFINE_FIELD( CHEVSci, m_canDuckAttack, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CHEVSci, CTalkMonster );

//=========================================================
// AI Schedules Specific to this monster
//=========================================================
Task_t	tlHEVSciFollow[] =
{
	{ TASK_MOVE_TO_TARGET_RANGE,(float)128		},	// Move within 128 of target ent (client)
	{ TASK_SET_SCHEDULE,		(float)SCHED_TARGET_FACE },
};

Schedule_t	slHEVSciFollow[] =
{
	{
		tlHEVSciFollow,
		ARRAYSIZE ( tlHEVSciFollow ),
		bits_COND_NEW_ENEMY		|
		bits_COND_LIGHT_DAMAGE	|
		bits_COND_HEAVY_DAMAGE	|
		bits_COND_HEAR_SOUND |
		bits_COND_PROVOKED,
		bits_SOUND_DANGER,
		"HEVSci Follow"
	},
};

Task_t	tlHEVSciFaceTarget[] =
{
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE },
	{ TASK_FACE_TARGET,			(float)0		},
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE },
	{ TASK_SET_SCHEDULE,		(float)SCHED_TARGET_CHASE },
};

Schedule_t	slHEVSciFaceTarget[] =
{
	{
		tlHEVSciFaceTarget,
		ARRAYSIZE ( tlHEVSciFaceTarget ),
		bits_COND_CLIENT_PUSH	|
		bits_COND_NEW_ENEMY		|
		bits_COND_LIGHT_DAMAGE	|
		bits_COND_HEAVY_DAMAGE	|
		bits_COND_HEAR_SOUND |
		bits_COND_PROVOKED,
		bits_SOUND_DANGER,
		"HEVSci FaceTarget"
	},
};


Task_t	tlIdleHEVSciStand[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE },
	{ TASK_WAIT,				(float)2		}, // repick IDLESTAND every two seconds.
	{ TASK_TLK_HEADRESET,		(float)0		}, // reset head position
};

Schedule_t	slIdleHEVSciStand[] =
{
	{
		tlIdleHEVSciStand,
		ARRAYSIZE ( tlIdleHEVSciStand ),
		bits_COND_NEW_ENEMY		|
		bits_COND_LIGHT_DAMAGE	|
		bits_COND_HEAVY_DAMAGE	|
		bits_COND_HEAR_SOUND	|
		bits_COND_SMELL			|
		bits_COND_PROVOKED,

		bits_SOUND_COMBAT		|// sound flags - change these, and you'll break the talking code.
		//bits_SOUND_PLAYER		|
		//bits_SOUND_WORLD		|

		bits_SOUND_DANGER		|
		bits_SOUND_MEAT			|// scents
		bits_SOUND_CARCASS		|
		bits_SOUND_GARBAGE,
		"IdleStand"
	},
};

//=========================================================
// run to cover and reload
//=========================================================
Task_t	tlHEVSciHideReload[] =
{
	{ TASK_STOP_MOVING,				(float)0					},
	{ TASK_SET_FAIL_SCHEDULE,		(float)SCHED_HEVSCI_RELOAD	},
	{ TASK_FIND_COVER_FROM_ENEMY,	(float)0					},
	{ TASK_RUN_PATH,				(float)0					},
	{ TASK_WAIT_FOR_MOVEMENT,		(float)0					},
	{ TASK_FACE_ENEMY,				(float)0					},
	{ TASK_PLAY_SEQUENCE,			(float)ACT_RELOAD			},
};

Schedule_t slHEVSciHideReload[] =
{
	{
		tlHEVSciHideReload,
		ARRAYSIZE ( tlHEVSciHideReload ),
		bits_COND_HEAVY_DAMAGE	|
		bits_COND_HEAR_SOUND,

		bits_SOUND_DANGER,
		"HEVSciReloadInCover"
	}
};

//=========================================================
// reload where he stands
//=========================================================
Task_t	tlHEVSciReload[] =
{
	{ TASK_STOP_MOVING,				(float)0					},
	{ TASK_WAIT_FOR_MOVEMENT,		(float)0					},
	{ TASK_FACE_ENEMY,				(float)0					},
	{ TASK_PLAY_SEQUENCE,			(float)ACT_RELOAD			},
};

Schedule_t slHEVSciReload[] =
{
	{
		tlHEVSciReload,
		ARRAYSIZE ( tlHEVSciReload ),
		bits_COND_HEAVY_DAMAGE	|
		bits_COND_HEAR_SOUND,

		bits_SOUND_DANGER,
		"HEVSciReload"
	}
};

DEFINE_CUSTOM_SCHEDULES( CHEVSci )
{
	slHEVSciFollow,
	slHEVSciFaceTarget,
	slIdleHEVSciStand,
	slHEVSciHideReload,
	slHEVSciReload,
};


IMPLEMENT_CUSTOM_SCHEDULES( CHEVSci, CTalkMonster );

void CHEVSci :: StartTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_HEVSCI_GET_HEALTHKIT:
		if ( !MoveToLocation( ACT_RUN, 0, m_pHealthkit->pev->origin ) )
		{
			TaskFail();
			RouteClear();
		}
		break;
	default:
		CTalkMonster::StartTask( pTask );
		break;
	}
}

void CHEVSci :: RunTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_HEVSCI_GET_HEALTHKIT:
		if ( ( m_vecMoveGoal - pev->origin ).Length2D() < 16 )
		{
			EMIT_SOUND( ENT(pev), CHAN_ITEM, "items/smallmedkit1.wav", 1, ATTN_NORM );
			pev->health = gSkillData.HEVscientistHealth;

			if ( g_pGameRules->ItemShouldRespawn( (CItem *)m_pHealthkit ) )
				m_pHealthkit->Respawn();
			else
				UTIL_Remove( m_pHealthkit );

			m_pHealthkit = NULL;
			RouteClear();
			TaskComplete();
		}
		FRefreshRoute();
		break;
	default:
		CTalkMonster::RunTask( pTask );
		break;
	}
}




//=========================================================
// ISoundMask - returns a bit mask indicating which types
// of sounds this monster regards.
//=========================================================
int CHEVSci :: ISoundMask ( void)
{
	return	bits_SOUND_WORLD	|
			bits_SOUND_COMBAT	|
			bits_SOUND_CARCASS	|
			bits_SOUND_MEAT		|
			bits_SOUND_GARBAGE	|
			bits_SOUND_DANGER	|
			bits_SOUND_PLAYER;
}

//=========================================================
// Classify - indicates this monster's place in the
// relationship table.
//=========================================================
int	CHEVSci :: Classify ( void )
{
	return	CLASS_PLAYER_ALLY;
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CHEVSci :: SetYawSpeed ( void )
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
	case ACT_RUN:
		ys = 90;
		break;
	default:
		ys = 70;
		break;
	}

	pev->yaw_speed = ys;
}


//=========================================================
// CheckRangeAttack1
//=========================================================
BOOL CHEVSci :: CheckRangeAttack1 ( float flDot, float flDist )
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
			{
				m_lastAttackCheck = TRUE;

				// can he shoot crouching?
				shootOrigin = pev->origin + Vector( 0, 0, 35 );
				Vector shootTarget2 = ( (pEnemy->BodyTarget( shootOrigin ) - pEnemy->pev->origin) + m_vecEnemyLKP );
				UTIL_TraceLine( shootOrigin, shootTarget2, dont_ignore_monsters, ENT(pev), &tr );
				m_checkAttackTime = gpGlobals->time + 1;
				if ( tr.flFraction == 1.0 || (tr.pHit != NULL && CBaseEntity::Instance(tr.pHit) == pEnemy) )
					m_canDuckAttack = TRUE;
			}
			else
			{
				m_lastAttackCheck = FALSE;
				m_canDuckAttack = FALSE;
			}
			m_checkAttackTime = gpGlobals->time + 1.5;
		}
		return m_lastAttackCheck;
	}
	return FALSE;
}


//=========================================================
// CheckHealthkit - looks for a health kit within 512 units
// when hurt (nothing calls it)
//=========================================================
void CHEVSci :: CheckHealthkit( void )
{
	if ( m_flHealthkitCheckTime > gpGlobals->time )
		return;

	if ( pev->health > gSkillData.HEVscientistHealth - 15 )
	{
		m_flHealthkitCheckTime = gpGlobals->time + 5;
		m_pHealthkit = NULL;
		return;
	}

	float flDistance;
	float flMaxDist = 512 * 512;
	float flTemp;
	CBaseEntity *pHealthkit = UTIL_FindEntityByString( NULL, "classname", "item_healthkit" );

	while ( pHealthkit )
	{
		if ( pHealthkit->pev->effects & EF_NODRAW )
		{
			pHealthkit = UTIL_FindEntityByString( pHealthkit, "classname", "item_healthkit" );
			continue;
		}

		flTemp = pev->origin.x - pHealthkit->pev->origin.x;
		flTemp *= flTemp;
		if ( flTemp > flMaxDist )
		{
			pHealthkit = UTIL_FindEntityByString( pHealthkit, "classname", "item_healthkit" );
			continue;
		}
		flDistance = flTemp;

		flTemp = pev->origin.y - pHealthkit->pev->origin.y;
		flTemp *= flTemp;
		flDistance += flTemp;
		if ( flDistance > flMaxDist )
		{
			pHealthkit = UTIL_FindEntityByString( pHealthkit, "classname", "item_healthkit" );
			continue;
		}

		flTemp = pev->origin.z - pHealthkit->pev->origin.z;
		flTemp *= flTemp;
		flDistance += flTemp;
		if ( flDistance > flMaxDist )
		{
			pHealthkit = UTIL_FindEntityByString( pHealthkit, "classname", "item_healthkit" );
			continue;
		}

		break;
	}

	if ( m_fNoHealthkit && pHealthkit == NULL )
		PlaySentence( "HEVSCI_NOHEAL", 4, VOL_NORM, ATTN_NORM );	// not in sentences.txt

	m_fNoHealthkit = FALSE;
	m_flHealthkitCheckTime = gpGlobals->time + RANDOM_FLOAT( 1, 3 );
	m_pHealthkit = pHealthkit;
}


//=========================================================
// ammo
//=========================================================
BOOL CHEVSci :: HasAmmo( char cAmount )
{
	return ( m_cClipsize == -1 || m_cAmmoLoaded >= cAmount );
}

void CHEVSci :: UseAmmo( char cAmount )
{
	if ( m_cClipsize != -1 )
		m_cAmmoLoaded -= cAmount;
}

void CHEVSci :: Reload( void )
{
	if ( m_cClipsize != -1 )
		m_cAmmoLoaded = m_cClipsize;
}


//=========================================================
// Shotgun
//=========================================================
void CHEVSci :: Shotgun ( void )
{
	if ( !HasAmmo( 1 ) )
		return;

	Vector vecShootOrigin;
	Vector vecShootDir;

	UTIL_MakeVectors( pev->angles );
	GetAttachment( 3, vecShootOrigin, vecShootDir );
	vecShootDir = ShootAtEnemy( vecShootOrigin );

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );
	pev->effects = EF_MUZZLEFLASH;

	Vector	vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT(40,90) + gpGlobals->v_up * RANDOM_FLOAT(75,200) + gpGlobals->v_forward * RANDOM_FLOAT(-40,40);
	EjectBrass ( vecShootOrigin - vecShootDir * 24, vecShellVelocity, pev->angles.y, m_iShotgunShell, TE_BOUNCE_SHOTSHELL);
	FireBullets(gSkillData.hgruntShotgunPellets, vecShootOrigin, vecShootDir, VECTOR_CONE_15DEGREES, 2048, BULLET_PLAYER_BUCKSHOT, 0 ); // shoot +-7.5 degrees

	UseAmmo( 1 );

	EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/sbarrel1.wav", 1, ATTN_NORM );
	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
}

//=========================================================
// Gauss
//=========================================================
void CHEVSci :: Gauss ( void )
{
	if ( !HasAmmo( 1 ) )
		return;

	Vector vecSrc;
	Vector vecDir;

	UTIL_MakeVectors( pev->angles );
	GetAttachment( 3, vecSrc, vecDir );
	vecDir = ShootAtEnemy( vecSrc ) + Vector( RANDOM_FLOAT( -0.05, 0.05 ), RANDOM_FLOAT( -0.05, 0.05 ), RANDOM_FLOAT( -0.05, 0.05 ) );

	Vector vecDest = vecSrc + vecDir * 8192;
	edict_t *pentIgnore;
	TraceResult tr;
	float flMaxFrac = 1.0;
	pentIgnore = ENT( pev );

	UTIL_MakeVectors( pev->angles );
	Vector angDir = UTIL_VecToAngles( vecDir );
	SetBlending( 0, angDir.x );
	pev->effects = EF_MUZZLEFLASH;

	UTIL_TraceLine( vecSrc, vecDest, dont_ignore_monsters, pentIgnore, &tr );

	CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );

	if ( pEntity && pEntity->pev->takedamage )
	{
		ClearMultiDamage();
		pEntity->TraceAttack( pev, gSkillData.plrDmgGauss, vecDir, &tr, DMG_BULLET );
		ApplyMultiDamage( pev, pev );
	}
	else
	{
		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, tr.vecEndPos );
			WRITE_BYTE( TE_GLOWSPRITE );
			WRITE_COORD( tr.vecEndPos.x );	// pos
			WRITE_COORD( tr.vecEndPos.y );
			WRITE_COORD( tr.vecEndPos.z );
			WRITE_SHORT( m_iGlow );			// model
			WRITE_BYTE( 20 );				// life * 10
			WRITE_BYTE( 3 );				// size * 10
			WRITE_BYTE( 200 );				// brightness
		MESSAGE_END();

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
			WRITE_BYTE( TE_SPRITETRAIL );// TE_RAILTRAIL);
			WRITE_COORD( tr.vecEndPos.x );
			WRITE_COORD( tr.vecEndPos.y );
			WRITE_COORD( tr.vecEndPos.z );
			WRITE_COORD( tr.vecEndPos.x + tr.vecPlaneNormal.x );
			WRITE_COORD( tr.vecEndPos.y + tr.vecPlaneNormal.y );
			WRITE_COORD( tr.vecEndPos.z + tr.vecPlaneNormal.z );
			WRITE_SHORT( m_iGlow );		// model
			WRITE_BYTE( 8 );				// count
			WRITE_BYTE( 6 );				// life * 10
			WRITE_BYTE( RANDOM_LONG( 1, 2 ) );				// size * 10
			WRITE_BYTE( 10 );				// amplitude * 0.1
			WRITE_BYTE( 20 );				// speed * 100
		MESSAGE_END();
	}

	UseAmmo( 1 );

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, tr.vecEndPos );
		WRITE_BYTE( TE_BEAMENTPOINT );
		WRITE_SHORT( entindex() + 0x1000 );
		WRITE_COORD( tr.vecEndPos.x );
		WRITE_COORD( tr.vecEndPos.y );
		WRITE_COORD( tr.vecEndPos.z );
		WRITE_SHORT( m_iSmoke );	// model
		WRITE_BYTE( 0 ); // framestart?
		WRITE_BYTE( 0 ); // framerate?
		WRITE_BYTE( 1 ); // life
		WRITE_BYTE( 10 );  // width
		WRITE_BYTE( 0 );   // noise
		WRITE_BYTE( 255 );   // r, g, b
		WRITE_BYTE( 128 );   // r, g, b
		WRITE_BYTE( 0 );   // r, g, b
		WRITE_BYTE( 128 );	// brightness
		WRITE_BYTE( 0 );		// speed
	MESSAGE_END();

	int pitchShift = RANDOM_LONG( 0, 20 );

	// Only shift about half the time
	if ( pitchShift > 10 )
		pitchShift = 0;
	else
		pitchShift -= 5;

	EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "weapons/gauss2.wav", 1, ATTN_NORM, 0, 85 + RANDOM_LONG( 0, 0x1f ) );
	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
}

//=========================================================
// Shoot - the MP5
//=========================================================
void CHEVSci :: Shoot ( void )
{
	if ( !HasAmmo( 1 ) )
		return;

	Vector vecShootOrigin;
	Vector vecShootDir;

	UTIL_MakeVectors( pev->angles );
	GetAttachment( 1, vecShootOrigin, vecShootDir );
	vecShootDir = ShootAtEnemy( vecShootOrigin );

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );
	pev->effects = EF_MUZZLEFLASH;

	Vector	vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT(40,90) + gpGlobals->v_up * RANDOM_FLOAT(75,200) + gpGlobals->v_forward * RANDOM_FLOAT(-40,40);
	EjectBrass ( vecShootOrigin - vecShootDir * 24, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL);
	FireBullets(1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5 ); // shoot +-5 degrees

	UseAmmo( 1 );

	int pitchShift = RANDOM_LONG( 0, 10 ) - 5;

	switch ( RANDOM_LONG( 0, 2 ) )
	{
	case 0:
		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "weapons/hks1.wav", 1, ATTN_NORM, 0, 100 + pitchShift );
		break;
	case 1:
		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "weapons/hks2.wav", 1, ATTN_NORM, 0, 100 + pitchShift );
		break;
	default:
		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "weapons/hks3.wav", 1, ATTN_NORM, 0, 100 + pitchShift );
		break;
	}

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
}

//=========================================================
// FireRocket
//=========================================================
void CHEVSci :: FireRocket ( void )
{
	if ( !HasAmmo( 1 ) )
		return;

	Vector vecShootOrigin;
	Vector vecShootDir;

	UTIL_MakeVectors( pev->angles );
	GetAttachment( 1, vecShootOrigin, vecShootDir );

	if ( m_hEnemy != NULL && m_hEnemy->pev->velocity.Length() > 64 )
	{
		// lead the target
		vecShootDir = ( ShootAtEnemy( vecShootOrigin ) + ( m_hEnemy->pev->velocity * ( ( m_vecEnemyLKP - vecShootOrigin ).Length() / 2000 + 0.4 ) ).Normalize() ) / 2;
	}
	else
	{
		vecShootDir = ShootAtEnemy( vecShootOrigin );
	}

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	angDir.x *= -1;
	SetBlending( 0, angDir.x );

	CBaseEntity *pRocket = CBaseEntity::Create( "rpg_rocket", vecShootOrigin, angDir, edict() );

	UseAmmo( 1 );

	EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/rocketfire1.wav", 0.9, ATTN_NORM );
	EMIT_SOUND( ENT(pev), CHAN_ITEM, "weapons/glauncher.wav", 0.7, ATTN_NORM );
	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
}

//=========================================================
// Python
//=========================================================
void CHEVSci :: Python ( void )
{
	if ( !HasAmmo( 1 ) )
		return;

	Vector vecShootOrigin;
	Vector vecShootDir;

	UTIL_MakeVectors( pev->angles );
	GetAttachment( 2, vecShootOrigin, vecShootDir );
	vecShootDir = ShootAtEnemy( vecShootOrigin );

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );
	pev->effects = EF_MUZZLEFLASH;

	Vector	vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT(150,240) + gpGlobals->v_up * RANDOM_FLOAT(120,300) + gpGlobals->v_forward * RANDOM_FLOAT(-40,40);
	EjectBrass ( vecShootOrigin - vecShootDir * 24, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL);
	FireBullets(1, vecShootOrigin, vecShootDir, VECTOR_CONE_5DEGREES, 4096, BULLET_PLAYER_357 );

	UseAmmo( 1 );

	if ( RANDOM_LONG( 0, 1 ) )
		EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/357_shot1.wav", 0.9, ATTN_NORM );
	else
		EMIT_SOUND( ENT(pev), CHAN_WEAPON, "weapons/357_shot2.wav", 0.9, ATTN_NORM );

	CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//
// Returns number of events handled, 0 if none.
//=========================================================
void CHEVSci :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	Vector	vecGunPos;
	Vector	vecGunAngles;

	switch( pEvent->event )
	{
	case HEVSCI_AE_SHOTGUN:
		Shotgun();
		break;

	case HEVSCI_AE_GAUSS:
		Gauss();
		break;

	case HEVSCI_AE_MP5:
		Shoot();
		break;

	case HEVSCI_AE_RPG:
		FireRocket();
		break;

	case HEVSCI_AE_PYTHON:
		Python();
		break;

	case HEVSCI_AE_RELOAD:
		Reload();
		break;

	case HEVSCI_AE_DROP_GUN:
		GetAttachment( 0, vecGunPos, vecGunAngles );

		switch ( pev->weapons )
		{
		case HEVSCI_SHOTGUN:
			DropItem( "weapon_shotgun", vecGunPos, vecGunAngles );
			break;
		case HEVSCI_GAUSS:
			DropItem( "weapon_gauss", vecGunPos, vecGunAngles );
			break;
		case HEVSCI_9MMAR:
			DropItem( "weapon_mp5", vecGunPos, vecGunAngles );
			break;
		case HEVSCI_RPG:
			DropItem( "weapon_rpg", vecGunPos, vecGunAngles );
			break;
		case HEVSCI_PYTHON:
			DropItem( "weapon_357", vecGunPos, vecGunAngles );
			break;
		}

		SetBodygroup( GUN_GROUP, GUN_NONE );
		break;

	default:
		CTalkMonster::HandleAnimEvent( pEvent );
	}
}

//=========================================================
// PrescheduleThink - blinks
//=========================================================
void CHEVSci :: PrescheduleThink ( void )
{
	if ( pev->skin )
		pev->skin = 0;

	if ( RANDOM_LONG( 0, 36 ) == 0 )
		pev->skin = 1;

	CTalkMonster::PrescheduleThink();
}

//=========================================================
// Spawn
//=========================================================
void CHEVSci :: Spawn()
{
	Precache( );

	SET_MODEL(ENT(pev), "models/HEVsci.mdl");
	UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	m_bloodColor		= BLOOD_COLOR_RED;
	pev->health			= gSkillData.HEVscientistHealth;
	pev->view_ofs		= Vector ( 0, 0, 73 );// position of the eyes relative to monster's origin.
	m_flFieldOfView		= VIEW_FIELD_FULL;
	m_MonsterState		= MONSTERSTATE_NONE;

	if ( pev->weapons != HEVSCI_UNARMED && pev->weapons != HEVSCI_SHOTGUN && pev->weapons != HEVSCI_GAUSS &&
		pev->weapons != HEVSCI_9MMAR && pev->weapons != HEVSCI_RPG && pev->weapons != HEVSCI_PYTHON )
		pev->weapons = HEVSCI_UNARMED;

	SetBlending( 0, RANDOM_LONG( -20, 0 ) );

	if ( pev->body < 1 || pev->body > 5 )
		pev->body = 0;
	SetBodygroup( HEAD_GROUP, pev->body );

	switch ( pev->weapons )
	{
	case HEVSCI_UNARMED:
		m_cClipsize = -1;
		break;
	case HEVSCI_SHOTGUN:
		m_cClipsize = 8;
		m_cAmmoLoaded = 8;
		SetBodygroup( GUN_GROUP, GUN_SHOTGUN );
		break;
	case HEVSCI_GAUSS:
		m_cClipsize = -1;
		m_cAmmoLoaded = 1;
		SetBodygroup( GUN_GROUP, GUN_GAUSS );
		break;
	case HEVSCI_9MMAR:
		m_cClipsize = 36;
		m_cAmmoLoaded = 36;
		SetBodygroup( GUN_GROUP, GUN_MP5 );
		break;
	case HEVSCI_RPG:
		m_cClipsize = 1;
		m_cAmmoLoaded = 1;
		SetBodygroup( GUN_GROUP, GUN_RPG );
		break;
	case HEVSCI_PYTHON:
		m_cClipsize = 6;
		m_cAmmoLoaded = 6;
		SetBodygroup( GUN_GROUP, GUN_PYTHON );
		break;
	}

	m_afCapability		= bits_CAP_HEAR | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP;

	m_isDucking = FALSE;
	m_pHealthkit = NULL;
	m_flHealthkitCheckTime = gpGlobals->time;
	m_fNoHealthkit = FALSE;

	MonsterInit();

	if ( pev->spawnflags & SF_HEVSCI_NOFOLLOW )
		SetUse( IgnoreUse );
	else
		SetUse( FollowerUse );
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CHEVSci :: Precache()
{
	PRECACHE_MODEL("models/HEVsci.mdl");

	PRECACHE_SOUND("scientist/sci_pain1.wav");
	PRECACHE_SOUND("scientist/sci_pain2.wav");
	PRECACHE_SOUND("scientist/sci_pain3.wav");
	PRECACHE_SOUND("scientist/sci_pain4.wav");
	PRECACHE_SOUND("scientist/sci_pain5.wav");

	PRECACHE_SOUND("scientist/scream21.wav");
	PRECACHE_SOUND("scientist/sci_pain7.wav");
	PRECACHE_SOUND("scientist/sci_dragoff.wav");

	PRECACHE_SOUND("weapons/sbarrel1.wav");

	PRECACHE_SOUND("weapons/gauss2.wav");
	m_iGlow = PRECACHE_MODEL( "sprites/hotglow.spr" );
	m_iSmoke = PRECACHE_MODEL( "sprites/smoke.spr" );

	PRECACHE_SOUND("weapons/hks1.wav");
	PRECACHE_SOUND("weapons/hks2.wav");
	PRECACHE_SOUND("weapons/hks3.wav");

	PRECACHE_SOUND("weapons/glauncher.wav");
	PRECACHE_SOUND("weapons/rocketfire1.wav");
	UTIL_PrecacheOther( "rpg_rocket" );

	PRECACHE_SOUND("weapons/357_shot1.wav");
	PRECACHE_SOUND("weapons/357_shot2.wav");

	m_iBrassShell = PRECACHE_MODEL ("models/shell.mdl");// brass shell
	m_iShotgunShell = PRECACHE_MODEL ("models/shotgunshell.mdl");

	// every new scientist must call this, otherwise
	// when a level is loaded, nobody will talk (time is reset to 0)
	TalkInit();
	CTalkMonster::Precache();
}

// Init talk data
void CHEVSci :: TalkInit()
{

	CTalkMonster::TalkInit();

	// scientist will try to talk to friends in this order:

	m_szFriends[0] = "monster_scientist";
	m_szFriends[1] = "monster_sitting_scientist";
	m_szFriends[2] = "monster_barney";
	m_szFriends[3] = "monster_hevsci";

	// scientists speach group names (group names are in sentences.txt)

	m_szGrp[TLK_ANSWER]  =	"SC_ANSWER";
	m_szGrp[TLK_QUESTION] =	"SC_QUESTION";
	m_szGrp[TLK_IDLE] =		"SC_IDLE";
	m_szGrp[TLK_STARE] =	"SC_STARE";
	m_szGrp[TLK_USE] =		"SC_OK";
	m_szGrp[TLK_UNUSE] =	"SC_WAIT";
	m_szGrp[TLK_STOP] =		"SC_STOP";
	m_szGrp[TLK_NOSHOOT] =	"SC_SCARED";
	m_szGrp[TLK_HELLO] =	"SC_HELLO";

	m_szGrp[TLK_PLHURT1] =	"!SC_CUREA";
	m_szGrp[TLK_PLHURT2] =	"!SC_CUREB";
	m_szGrp[TLK_PLHURT3] =	"!SC_CUREC";

	m_szGrp[TLK_PHELLO] =	"SC_PHELLO";
	m_szGrp[TLK_PIDLE] =	"SC_PIDLE";
	m_szGrp[TLK_PQUESTION] = "SC_PQUEST";
	m_szGrp[TLK_SMELL] =	"SC_SMELL";

	m_szGrp[TLK_WOUND] =	"SC_WOUND";
	m_szGrp[TLK_MORTAL] =	"SC_MORTAL";

	// get voice for head
	switch ( pev->body )
	{
	case 3:		m_voicePitch = 105; break;
	case 1:		m_voicePitch = 100; break;
	case 2:		m_voicePitch = 95; break;
	case 4:		m_voicePitch = 100; break;
	case 5:		m_voicePitch = 125; break;
	default:	m_voicePitch = 90; break;
	}
}


static BOOL IsFacing( entvars_t *pevTest, const Vector &reference );

int CHEVSci :: TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType)
{
	if ( pev->spawnflags & SF_HEVSCI_NOFOLLOW )
		flDamage = 0;

	// make sure friends talk about it if player hurts talkmonsters...
	int ret = CTalkMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
	if ( !IsAlive() || pev->deadflag == DEAD_DYING )
		return ret;

	if ( m_MonsterState != MONSTERSTATE_PRONE && (pevAttacker->flags & FL_CLIENT) )
	{
		m_flPlayerDamage += flDamage;

		// This is a heurstic to determine if the player intended to harm me
		// If I have an enemy, we can't establish intent (may just be crossfire)
		if ( m_hEnemy == NULL )
		{
			// If the player was facing directly at me, or I'm already suspicious, get mad
			if ( (m_afMemory & bits_MEMORY_SUSPICIOUS) || IsFacing( pevAttacker, pev->origin ) )
			{
				// Alright, now I'm pissed!
				PlaySentence( "SC_MAD", 4, VOL_NORM, ATTN_NORM );

				Remember( bits_MEMORY_PROVOKED );
				StopFollowing( TRUE );
			}
			else
			{
				// Hey, be careful with that
				PlaySentence( m_szGrp[TLK_NOSHOOT], 4, VOL_NORM, ATTN_NORM );
				Remember( bits_MEMORY_SUSPICIOUS );
			}
		}
		else if ( !(m_hEnemy->IsPlayer()) && pev->deadflag == DEAD_NO && !(pev->spawnflags & SF_HEVSCI_NOFOLLOW) )
		{
			PlaySentence( m_szGrp[TLK_NOSHOOT], 4, VOL_NORM, ATTN_NORM );
		}
	}

	return ret;
}


static BOOL IsFacing( entvars_t *pevTest, const Vector &reference )
{
	Vector vecDir = (reference - pevTest->origin);
	vecDir.z = 0;
	vecDir = vecDir.Normalize();
	Vector forward, angle;
	angle = pevTest->v_angle;
	angle.x = 0;
	UTIL_MakeVectorsPrivate( angle, forward, NULL, NULL );
	// He's facing me, he meant it
	if ( DotProduct( forward, vecDir ) > 0.96 )	// +/- 15 degrees or so
	{
		return TRUE;
	}
	return FALSE;
}


//=========================================================
// PainSound
//=========================================================
void CHEVSci :: PainSound ( void )
{
	if ( pev->spawnflags & SF_HEVSCI_NOFOLLOW )
		return;

	if (gpGlobals->time < m_painTime)
		return;

	m_painTime = gpGlobals->time + RANDOM_FLOAT(0.5, 0.75);

	switch (RANDOM_LONG(0,4))
	{
	case 0: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/sci_pain1.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	case 1: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/sci_pain2.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	case 2: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/sci_pain3.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	case 3: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/sci_pain4.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	case 4: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/sci_pain5.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	}
}

//=========================================================
// DeathSound
//=========================================================
void CHEVSci :: DeathSound ( void )
{
	switch (RANDOM_LONG(0,2))
	{
	case 0: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/scream21.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	case 1: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/sci_pain7.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	case 2: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "scientist/sci_dragoff.wav", 1, ATTN_NORM, 0, GetVoicePitch()); break;
	}
}

//=========================================================
// ALertSound - "Freeze!"
//=========================================================
void CHEVSci :: AlertSound( void )
{
	if ( m_hEnemy != NULL )
	{
		if ( FOkToSpeak() )
		{
			PlaySentence( "SC_ATTACK", RANDOM_FLOAT(2.8, 3.2), VOL_NORM, ATTN_IDLE );
		}
	}

}


void CHEVSci::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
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

	CTalkMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}


void CHEVSci::Killed( entvars_t *pevAttacker, int iGib )
{
	SetUse( NULL );
	CTalkMonster::Killed( pevAttacker, iGib );
}

//=========================================================
// SetActivity
//=========================================================
void CHEVSci :: SetActivity ( Activity NewActivity )
{
	int	iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel = GET_MODEL_PTR( ENT(pev) );
	TraceResult tr;

	if ( m_isDucking )
	{
		// room to stand up?
		UTIL_TraceHull( pev->origin + Vector( -16, -16, 37 ), pev->origin + Vector( 16, 16, 71 ), dont_ignore_monsters, head_hull, edict(), &tr );

		if ( tr.pHit == NULL || tr.pHit == edict() || FClassnameIs( CBaseEntity::Instance( tr.pHit )->pev, "worldspawn" ) )
		{
			m_isDucking = FALSE;
		}
		else
		{
			CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
			if ( pHit )
				ALERT( at_aiconsole, " HEVSci hit %s\n", STRING( pHit->pev->classname ) );
		}
	}

	switch ( NewActivity )
	{
	case ACT_RANGE_ATTACK1:
		if ( pev->weapons & HEVSCI_SHOTGUN )
		{
			if ( m_canDuckAttack )
			{
				iSequence = LookupSequence( "crouch_shoot_shotgun" );
				m_isDucking = TRUE;
			}
			else
				iSequence = LookupSequence( "ref_shoot_shotgun" );
		}
		if ( pev->weapons & HEVSCI_GAUSS )
		{
			if ( m_canDuckAttack )
			{
				iSequence = LookupSequence( "crouch_shoot_gauss" );
				m_isDucking = TRUE;
			}
			else
				iSequence = LookupSequence( "ref_shoot_gauss" );
		}
		if ( pev->weapons & HEVSCI_9MMAR )
		{
			if ( m_canDuckAttack )
			{
				iSequence = LookupSequence( "crouch_shoot_MP5" );
				m_isDucking = TRUE;
			}
			else
				iSequence = LookupSequence( "ref_shoot_MP5" );
		}
		if ( pev->weapons & HEVSCI_RPG )
		{
			if ( m_canDuckAttack )
			{
				iSequence = LookupSequence( "crouch_shoot_RPG" );
				m_isDucking = TRUE;
			}
			else
				iSequence = LookupSequence( "ref_shoot_RPG" );
		}
		if ( pev->weapons & HEVSCI_PYTHON )
		{
			pev->framerate = RANDOM_FLOAT( 0.8, 1.5 );
			if ( m_canDuckAttack )
			{
				iSequence = LookupSequence( "crouch_shoot_python" );
				m_isDucking = TRUE;
			}
			else
				iSequence = LookupSequence( "ref_shoot_python" );
		}
		break;
	case ACT_IDLE:
	case ACT_SIGNAL3:
		SetBlending( 0, RANDOM_LONG( -20, 0 ) );
		if ( m_isDucking )
		{
			iSequence = LookupSequence( "crouch_aim_gauss" );
			break;
		}
		if ( pev->weapons & HEVSCI_UNARMED )
			iSequence = LookupSequence( "look_idle" );
		if ( pev->weapons & HEVSCI_SHOTGUN )
			iSequence = LookupSequence( "ref_aim_shotgun" );
		if ( pev->weapons & HEVSCI_GAUSS )
			iSequence = LookupSequence( "ref_aim_gauss" );
		if ( pev->weapons & HEVSCI_9MMAR )
			iSequence = LookupSequence( "ref_aim_mp5" );
		if ( pev->weapons & HEVSCI_RPG )
			iSequence = LookupSequence( "ref_aim_rpg" );
		if ( pev->weapons & HEVSCI_PYTHON )
			iSequence = LookupSequence( "ref_aim_python" );

		switch ( RANDOM_LONG( 0, 3 ) )
		{
		case 0:
			iSequence = LookupSequence( "look_idle" );
			break;
		case 1:
			iSequence = LookupSequence( "deep_idle" );
			break;
		}
		break;
	case ACT_WALK:
	case ACT_RUN:
		if ( m_isDucking )
			iSequence = LookupSequence( "crouch_aim_gauss" );
		else
			iSequence = LookupActivity ( NewActivity );
		break;
	case ACT_RELOAD:
		m_isDucking = TRUE;
		iSequence = LookupActivity ( NewActivity );
		break;
	default:
		iSequence = LookupActivity ( NewActivity );
		break;
	}

	if ( m_isDucking )
		UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 36 ) );
	else
		UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );

	if ( NewActivity == ACT_RANGE_ATTACK1 || NewActivity == ACT_RELOAD || NewActivity == ACT_DIESIMPLE ||
		NewActivity == ACT_DIEBACKWARD || NewActivity == ACT_DIEFORWARD || NewActivity == ACT_DIEVIOLENT || !m_isDucking )
		m_Activity = NewActivity;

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
// MonsterThink, with the idle fidgets done by SetActivity
//=========================================================
void CHEVSci :: MonsterThink ( void )
{
	pev->nextthink = gpGlobals->time + 0.1;// keep monster thinking.

	RunAI();

	float flInterval = StudioFrameAdvance( ); // animate
	// start or end a fidget
	// This needs a better home -- switching animations over time should be encapsulated on a per-activity basis
	// perhaps MonsterUse() or something.
	if ( m_MonsterState != MONSTERSTATE_SCRIPT && m_MonsterState != MONSTERSTATE_DEAD && m_Activity == ACT_IDLE && m_fSequenceFinished )
	{
		int iSequence = ACTIVITY_NOT_AVAILABLE;

		if ( m_fSequenceLoops )
		{
			// animation does loop, which means we're playing subtle idle. Might need to fidget.
			// (SetActivity picks the idles itself)
			if ( m_Activity == ACT_IDLE )
				SetActivity( ACT_IDLE );
			else
				iSequence = LookupActivity ( m_Activity );
		}
		else
		{
			// animation that just ended doesn't loop! That means we just finished a fidget
			// and should return to our heaviest weighted idle (the subtle one)
			iSequence = LookupActivityHeaviest ( m_Activity );
		}

		if ( iSequence != ACTIVITY_NOT_AVAILABLE )
		{
			pev->sequence = iSequence;	// Set to new anim (if it's there)
			ResetSequenceInfo( );
		}
	}

	DispatchAnimEvents( flInterval );

	if ( !MovementIsComplete() )
	{
		Move( flInterval );
	}
}

//=========================================================
// AI Schedules Specific to this monster
//=========================================================

Schedule_t* CHEVSci :: GetScheduleOfType ( int Type )
{
	Schedule_t *psched;

	switch( Type )
	{
	case SCHED_HEVSCI_COVER_AND_RELOAD:
		return slHEVSciHideReload;

	case SCHED_HEVSCI_RELOAD:
		return slHEVSciReload;

	case SCHED_RANGE_ATTACK1:
		// no gun, hide
		if ( pev->weapons & HEVSCI_UNARMED )
			return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
		else
			return CTalkMonster::GetScheduleOfType( Type );

	// Hook these to make a looping schedule
	case SCHED_TARGET_FACE:
		// call base class default so that barney will talk
		// when 'used'
		psched = CTalkMonster::GetScheduleOfType(Type);

		if (psched == slIdleStand)
			return slHEVSciFaceTarget;	// override this for different target face behavior
		else
			return psched;

	case SCHED_TARGET_CHASE:
		return slHEVSciFollow;

	case SCHED_IDLE_STAND:
		// call base class default so that scientist will talk
		// when standing during idle
		psched = CTalkMonster::GetScheduleOfType(Type);

		if (psched == slIdleStand)
		{
			// just look straight ahead.
			return slIdleHEVSciStand;
		}
		else
			return psched;

	}

	return CTalkMonster::GetScheduleOfType( Type );
}

//=========================================================
// GetSchedule - Decides which type of schedule best suits
// the monster's current state and conditions. Then calls
// monster's member function to get a pointer to a schedule
// of the proper type.
//=========================================================
Schedule_t *CHEVSci :: GetSchedule ( void )
{
	if ( HasConditions( bits_COND_HEAR_SOUND ) )
	{
		CSound *pSound;
		pSound = PBestSound();

		ASSERT( pSound != NULL );
		if ( pSound && (pSound->m_iType & bits_SOUND_DANGER) )
			return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
	}
	if ( HasConditions( bits_COND_ENEMY_DEAD ) && FOkToSpeak() )
	{
		PlaySentence( "SC_KILL", 4, VOL_NORM, ATTN_NORM );
	}

	if ( !HasAmmo( 1 ) )
		return GetScheduleOfType( SCHED_HEVSCI_COVER_AND_RELOAD );

	switch( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:
		{
			ClearConditions( bits_COND_LIGHT_DAMAGE );

// dead enemy
			if ( HasConditions( bits_COND_ENEMY_DEAD ) )
			{
				// call base class, all code to handle dead enemies is centralized there.
				return CBaseMonster :: GetSchedule();
			}

			if ( HasConditions( bits_COND_HEAVY_DAMAGE ) )
				return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );

			if ( HasConditions( bits_COND_ENEMY_OCCLUDED ) )
				return GetScheduleOfType( SCHED_CHASE_ENEMY );
		}
		break;

	case MONSTERSTATE_ALERT:
	case MONSTERSTATE_IDLE:
		if ( HasConditions( bits_COND_HEAVY_DAMAGE ) )
		{
			// flinch if hurt
			return GetScheduleOfType( SCHED_SMALL_FLINCH );
		}

		if ( m_hEnemy == NULL && IsFollowing() )
		{
			if ( !m_hTargetEnt->IsAlive() )
			{
				// UNDONE: Comment about the recently dead player here?
				StopFollowing( FALSE );
				break;
			}
			else
			{
				if ( HasConditions( bits_COND_CLIENT_PUSH ) )
				{
					return GetScheduleOfType( SCHED_MOVE_AWAY_FOLLOW );
				}
				return GetScheduleOfType( SCHED_TARGET_FACE );
			}
		}

		if ( HasConditions( bits_COND_CLIENT_PUSH ) )
		{
			return GetScheduleOfType( SCHED_MOVE_AWAY );
		}

		if ( !HasAmmo( m_cClipsize ) )
			return GetScheduleOfType( SCHED_HEVSCI_RELOAD );

		// try to say something about smells
		TrySmellTalk();
		break;
	}

	return CTalkMonster::GetSchedule();
}

MONSTERSTATE CHEVSci :: GetIdealState ( void )
{
	return CTalkMonster::GetIdealState();
}



void CHEVSci::DeclineFollowing( void )
{
	PlaySentence( "SC_POK", 2, VOL_NORM, ATTN_NORM );
}

void CHEVSci :: IgnoreUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	DeclineFollowing();
}

void CHEVSci :: Touch( CBaseEntity *pOther )
{
	if ( pev->spawnflags & SF_HEVSCI_NOFOLLOW )
	{
		if ( FOkToSpeak() )
			DeclineFollowing();
	}
	else
		CTalkMonster::Touch( pOther );
}
