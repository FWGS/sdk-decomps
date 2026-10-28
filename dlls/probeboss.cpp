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
// monster_probeboss: the big flying probe at the end of
// Sweet Half-Life, made from the headcrab. It flies between
// the info_bossnode_high and info_bossnode_low points and
// attacks with akatiyama missiles, two lasers, a beam and a
// tractor beam, chosen by weights.
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"effects.h"
#include	"weapons.h"
#include	"akatiyama.h"

extern DLL_GLOBAL int		g_iSkillLevel;

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		PBOSS_AE_MISSILES		( 1 )
#define		PBOSS_AE_MISSILES2		( 2 )
#define		PBOSS_AE_LASER_LEFT		( 3 )
#define		PBOSS_AE_LASER_RIGHT	( 4 )
#define		PBOSS_AE_BEAM			( 5 )
#define		PBOSS_AE_TRACTOR		( 8 )

Task_t	tlPBossRangeAttack1[] =
{
	{ TASK_STOP_MOVING,			(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
	{ TASK_RANGE_ATTACK1,		(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
};

Schedule_t	slPBossRangeAttack1[] =
{
	{
		tlPBossRangeAttack1,
		ARRAYSIZE ( tlPBossRangeAttack1 ),
		0,
		0,
		"PBossRangeAttack1"
	},
};

Task_t	tlPBossRangeAttack2[] =
{
	{ TASK_STOP_MOVING,			(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
	{ TASK_RANGE_ATTACK2,		(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
};

Schedule_t	slPBossRangeAttack2[] =
{
	{
		tlPBossRangeAttack2,
		ARRAYSIZE ( tlPBossRangeAttack2 ),
		0,
		0,
		"PBossRangeAttack2"
	},
};

Task_t	tlPBossSpecialAttack1[] =
{
	{ TASK_STOP_MOVING,			(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
	{ TASK_SPECIAL_ATTACK1,		(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
};

Schedule_t	slPBossSpecialAttack1[] =
{
	{
		tlPBossSpecialAttack1,
		ARRAYSIZE ( tlPBossSpecialAttack1 ),
		0,
		0,
		"PBossSpecialAttack1"
	},
};

Task_t	tlPBossSpecialAttack2[] =
{
	{ TASK_FACE_ENEMY,			(float)0		},
	{ TASK_SPECIAL_ATTACK2,		(float)0		},
	{ TASK_FACE_ENEMY,			(float)0		},
};

Schedule_t	slPBossSpecialAttack2[] =
{
	{
		tlPBossSpecialAttack2,
		ARRAYSIZE ( tlPBossSpecialAttack2 ),
		0,
		0,
		"PBossSpecialAttack2"
	},
};

Task_t	tlPBossCombatFace[] =
{
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE	},
	{ TASK_FACE_ENEMY,			(float)0		},
};

Schedule_t	slPBossCombatFace[] =
{
	{
		tlPBossCombatFace,
		ARRAYSIZE ( tlPBossCombatFace ),
		bits_COND_CAN_RANGE_ATTACK1		|
		bits_COND_CAN_RANGE_ATTACK2		|
		bits_COND_CAN_MELEE_ATTACK1		|
		bits_COND_CAN_MELEE_ATTACK2		|
		bits_COND_NEW_ENEMY				|
		bits_COND_ENEMY_DEAD,
		0,
		"Probeboss Combat Face"
	},
};

class CProbeBoss : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	void RunTask ( Task_t *pTask );
	void StartTask ( Task_t *pTask );
	void SetYawSpeed ( void );
	void PainSound( void );
	void DeathSound( void );
	void IdleSound( void );
	void AlertSound( void );
	void PrescheduleThink( void );
	void RunAI( void );
	int  Classify ( void );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	BOOL CheckRangeAttack1 ( float flDot, float flDist );
	BOOL CheckRangeAttack2 ( float flDot, float flDist );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void Killed( entvars_t *pevAttacker, int iGib );
	void GibMonster( void );
	void SetActivity ( Activity NewActivity );
	void EXPORT ExplodeThink( void );

	virtual float GetDamageAmount( void ) { return gSkillData.headcrabDmgBite; }
	virtual int GetVoicePitch( void ) { return 100; }
	virtual float GetSoundVolue( void ) { return 1.0; }
	Schedule_t *GetSchedule( void );
	Schedule_t* GetScheduleOfType ( int Type );

	CUSTOM_SCHEDULES;

	int	Save( CSave &save );
	int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	void UpdateLasers( void );
	void StartLaser( int iLaser );
	void LaserTrace( int iLaser );
	TraceResult Trace( Vector vecStart, Vector vecEnd );
	void StopLasers( void );
	Vector FindMoveTarget( void );
	void TractorBeam( void );
	void Sparks( Vector vecSrc, int iLevel );
	Schedule_t *ChooseAttack( void );
	BOOL CanMissile( void );
	BOOL CanLaser( void );
	BOOL CanBeam( void );
	BOOL CanTractor( void );

	CBeam *m_pBeam[7];
	CBeam *m_pTractor[4];
	CSprite *m_pEyeGlow;
	Vector m_vecLeftLaserVelocity;
	Vector m_vecRightLaserVelocity;
	Vector m_vecLeftLaserAim;
	Vector m_vecRightLaserAim;
	Vector m_vecBeamTarget;
	int m_iMissileWeight;
	int m_iLaserWeight;
	int m_iBeamWeight;
	int m_iTractorWeight;
	Vector m_vecTargetPos;
	Vector m_vecPrevPos;
	int m_iMissileLHP;
	int m_iMissileRHP;
	int m_iLaserLHP;
	int m_iLaserRHP;
	int m_iBeamHP;
	BOOL m_bHigh;
	BOOL m_bPowered;
	BOOL m_bProtect;
	BOOL m_bTractor;
	float m_flVVelocity;
	float m_flMovetime;
	float m_flDieTime;
	float m_flRecentDamage;

	int m_iBodyGibs;
	int m_iSpriteTexture;
	int m_iTeleSprite;

	static const char *pIdleSounds[];
	static const char *pAlertSounds[];
	static const char *pPainSounds[];
	static const char *pAttackSounds[];
	static const char *pDeathSounds[];
	static const char *pBiteSounds[];
};

LINK_ENTITY_TO_CLASS( info_bossnode_high, CPointEntity );
LINK_ENTITY_TO_CLASS( info_bossnode_low, CPointEntity );
LINK_ENTITY_TO_CLASS( monster_probeboss, CProbeBoss );

TYPEDESCRIPTION	CProbeBoss::m_SaveData[] =
{
	DEFINE_ARRAY( CProbeBoss, m_pBeam, FIELD_CLASSPTR, 7 ),
	DEFINE_ARRAY( CProbeBoss, m_pTractor, FIELD_CLASSPTR, 4 ),
	DEFINE_FIELD( CProbeBoss, m_pEyeGlow, FIELD_CLASSPTR ),
	DEFINE_FIELD( CProbeBoss, m_vecLeftLaserVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( CProbeBoss, m_vecRightLaserVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( CProbeBoss, m_vecLeftLaserAim, FIELD_VECTOR ),
	DEFINE_FIELD( CProbeBoss, m_vecRightLaserAim, FIELD_VECTOR ),
	DEFINE_FIELD( CProbeBoss, m_vecBeamTarget, FIELD_VECTOR ),
	DEFINE_FIELD( CProbeBoss, m_iMissileWeight, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_iLaserWeight, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_iBeamWeight, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_iTractorWeight, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_vecTargetPos, FIELD_VECTOR ),
	DEFINE_FIELD( CProbeBoss, m_vecPrevPos, FIELD_VECTOR ),
	DEFINE_FIELD( CProbeBoss, m_iMissileLHP, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_iMissileRHP, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_iLaserLHP, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_iLaserRHP, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_iBeamHP, FIELD_INTEGER ),
	DEFINE_FIELD( CProbeBoss, m_bHigh, FIELD_BOOLEAN ),
	DEFINE_FIELD( CProbeBoss, m_bPowered, FIELD_BOOLEAN ),
	DEFINE_FIELD( CProbeBoss, m_bProtect, FIELD_BOOLEAN ),
	DEFINE_FIELD( CProbeBoss, m_bTractor, FIELD_BOOLEAN ),
	DEFINE_FIELD( CProbeBoss, m_flVVelocity, FIELD_FLOAT ),
	DEFINE_FIELD( CProbeBoss, m_flMovetime, FIELD_FLOAT ),
	DEFINE_FIELD( CProbeBoss, m_flDieTime, FIELD_FLOAT ),
	DEFINE_FIELD( CProbeBoss, m_flRecentDamage, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CProbeBoss, CBaseMonster );

DEFINE_CUSTOM_SCHEDULES( CProbeBoss )
{
	slPBossRangeAttack1,
	slPBossRangeAttack2,
	slPBossSpecialAttack1,
	slPBossSpecialAttack2,
	slPBossCombatFace,
};

IMPLEMENT_CUSTOM_SCHEDULES( CProbeBoss, CBaseMonster );

const char *CProbeBoss::pIdleSounds[] =
{
	"headcrab/hc_idle1.wav",
	"headcrab/hc_idle2.wav",
	"headcrab/hc_idle3.wav",
};
const char *CProbeBoss::pAlertSounds[] =
{
	"headcrab/hc_alert1.wav",
};
const char *CProbeBoss::pPainSounds[] =
{
	"headcrab/hc_pain1.wav",
	"headcrab/hc_pain2.wav",
	"headcrab/hc_pain3.wav",
};
const char *CProbeBoss::pAttackSounds[] =
{
	"headcrab/hc_attack1.wav",
	"headcrab/hc_attack2.wav",
	"headcrab/hc_attack3.wav",
};

const char *CProbeBoss::pDeathSounds[] =
{
	"headcrab/hc_die1.wav",
	"headcrab/hc_die2.wav",
};

const char *CProbeBoss::pBiteSounds[] =
{
	"headcrab/hc_headbite.wav",
};

//=========================================================
// IdleSound
//=========================================================
void CProbeBoss :: IdleSound ( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY(pIdleSounds), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

//=========================================================
// AlertSound
//=========================================================
void CProbeBoss :: AlertSound ( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY(pAlertSounds), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

//=========================================================
// PainSound
//=========================================================
void CProbeBoss :: PainSound ( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY(pPainSounds), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

//=========================================================
// DeathSound
//=========================================================
void CProbeBoss :: DeathSound ( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY(pDeathSounds), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

//=========================================================
// Classify - indicates this monster's place in the
// relationship table.
//=========================================================
int	CProbeBoss :: Classify ( void )
{
	return	14;	// Sweet Half-Life's fifteenth class
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CProbeBoss :: SetYawSpeed ( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_IDLE:
		ys = 30;
		break;
	case ACT_RUN:
	case ACT_WALK:
		ys = 20;
		break;
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		ys = 60;
		break;
	case ACT_RANGE_ATTACK1:
		ys = 30;
		break;
	case ACT_SPECIAL_ATTACK1:
		ys = 5;
		break;
	default:
		ys = 30;
		break;
	}

	pev->yaw_speed = ys;
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//=========================================================
void CProbeBoss :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	int i;

	UTIL_MakeVectors( pev->angles );

	Vector vecMissileAngles = pev->angles;
	Vector vecOrigin;
	TraceResult trace;

	switch( pEvent->event )
	{
		case PBOSS_AE_MISSILES:
		{
			m_iMissileWeight = -21;

			if ( m_iMissileLHP > 0 )
				CAkatiyama::CreateAkatiyama( pev->origin + 120 * gpGlobals->v_right + 90 * gpGlobals->v_forward, vecMissileAngles, this, NULL );
			if ( m_iMissileRHP > 0 )
				CAkatiyama::CreateAkatiyama( pev->origin - 120 * gpGlobals->v_right + 90 * gpGlobals->v_forward, vecMissileAngles, this, NULL );
		}
		break;

		case PBOSS_AE_MISSILES2:
		{
			m_iMissileWeight = -35;

			if ( m_iMissileLHP > 0 )
				CAkatiyama::CreateAkatiyama( pev->origin - 120 * gpGlobals->v_right + 90 * gpGlobals->v_forward, vecMissileAngles + Vector( 20, -30, 0 ), this, m_hEnemy );
			if ( m_iMissileRHP > 0 )
				CAkatiyama::CreateAkatiyama( pev->origin + 120 * gpGlobals->v_right + 90 * gpGlobals->v_forward, vecMissileAngles + Vector( 20, 30, 0 ), this, m_hEnemy );
		}
		break;

		case PBOSS_AE_LASER_LEFT:
		{
			if ( m_iLaserLHP > 0 )
			{
				m_iLaserWeight = -50;
				StartLaser( 0 );
			}
		}
		break;

		case PBOSS_AE_LASER_RIGHT:
		{
			if ( m_iLaserRHP > 0 )
			{
				m_iLaserWeight = -50;
				StartLaser( 1 );
			}
		}
		break;

		case PBOSS_AE_BEAM:
		{
			GetAttachment( 4, vecOrigin, vecMissileAngles );

			MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecOrigin );
				WRITE_BYTE( TE_SPRITE );
				WRITE_COORD( vecOrigin.x );
				WRITE_COORD( vecOrigin.y );
				WRITE_COORD( vecOrigin.z );
				WRITE_SHORT( m_iTeleSprite );
				WRITE_BYTE( 20 ); // scale * 10
				WRITE_BYTE( 224 ); // brightness
			MESSAGE_END();

			if ( m_iBeamHP > 0 )
			{
				m_iBeamWeight = -150;
				StartLaser( 2 );
			}
		}
		break;

		case PBOSS_AE_TRACTOR:
		{
			m_bTractor = TRUE;

			vecOrigin = m_hEnemy->pev->origin - pev->origin;
			vecOrigin.z = 0;
			vecOrigin = pev->origin + vecOrigin.Normalize() * 4096;

			trace = Trace( pev->origin, vecOrigin );

			vecOrigin = trace.vecEndPos - (trace.vecEndPos - pev->origin).Normalize() * 512;
			m_vecTargetPos = vecOrigin;
			pev->velocity = (vecOrigin - pev->origin) / 2;
			m_flMovetime = gpGlobals->time + 2;

			for ( i = 0; i < 7; i++ )
			{
				m_pBeam[i] = CBeam::BeamCreate( "sprites/zbeam4.spr", 30 );
				m_pBeam[i]->PointEntInit( pev->origin, entindex( ) );
				m_pBeam[i]->SetEndEntity( entindex( ) );
				m_pBeam[i]->SetBrightness( 255 );
				m_pBeam[i]->SetScrollRate( 40 );
				m_pBeam[i]->SetNoise( 10 );
				m_pBeam[i]->SetColor( 255, 224, 224 );
				m_pBeam[i]->SetFlags( SF_BEAM_SHADEOUT );
			}

			for ( i = 0; i < 4; i++ )
			{
				m_pTractor[i] = CBeam::BeamCreate( "sprites/zbeam4.spr", 240 );
				m_pTractor[i]->PointEntInit( pev->origin, entindex( ) );
				m_pTractor[i]->SetEndEntity( entindex( ) );
				m_pTractor[i]->SetBrightness( 224 );
				m_pTractor[i]->SetScrollRate( 40 );
				m_pTractor[i]->SetNoise( 0 );
				m_pTractor[i]->SetColor( 255, 0, 64 );
				m_pTractor[i]->SetFlags( SF_BEAM_SHADEOUT );
			}

			TractorBeam( );

			m_iTractorWeight = -120;
		}
		break;

		default:
			CBaseMonster::HandleAnimEvent( pEvent );
			break;
	}
}

//=========================================================
// Spawn
//=========================================================
void CProbeBoss :: Spawn()
{
	int i;

	Precache( );

	SET_MODEL(ENT(pev), "models/probeboss.mdl");
	UTIL_SetSize(pev, Vector(-224, -224, 0), Vector(224, 224, 256));

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_FLY;
	m_bloodColor		= BLOOD_COLOR_YELLOW;
	pev->effects		= 0;
	pev->health			= 2000;
	pev->view_ofs		= Vector ( 0, 0, 20 );// position of the eyes relative to monster's origin.
	m_flFieldOfView		= -1;
	m_MonsterState		= MONSTERSTATE_NONE;

	m_vecPrevPos = pev->origin;
	m_vecTargetPos = pev->origin + Vector( 512, 256, 256 );

	m_iMissileLHP = pev->health * 0.1;
	m_iMissileRHP = pev->health * 0.1;
	m_iLaserLHP = pev->health * 0.075;
	m_iLaserRHP = pev->health * 0.075;
	m_iBeamHP = pev->health * 0.3;

	for ( i = 0; i < 7; i++ )
		m_pBeam[i] = NULL;
	for ( i = 0; i < 4; i++ )
		m_pTractor[i] = NULL;

	m_iMissileWeight = -20;
	m_iLaserWeight = -10;
	m_iBeamWeight = -60;
	m_iTractorWeight = -50;

	m_bHigh = TRUE;
	m_bPowered = TRUE;
	m_bProtect = FALSE;
	m_bTractor = FALSE;
	m_flVVelocity = 128;

	Vector vecPos, vecDir;
	GetAttachment( 1, vecPos, vecDir );

	m_pEyeGlow = CSprite::SpriteCreate( "sprites/glow04.spr", vecPos, TRUE );
	m_pEyeGlow->SetTransparency( kRenderGlow, 64, 0, 255, 128, kRenderFxNoDissipation );
	m_pEyeGlow->pev->renderamt = 255;
	m_pEyeGlow->pev->effects |= EF_NODRAW;
	m_pEyeGlow->pev->scale = 1.5;
	UTIL_SetOrigin( m_pEyeGlow->pev, pev->origin );

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probe/active.wav", 0.8, 0.5, SND_SPAWNING, 60 );

	MonsterInit();
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CProbeBoss :: Precache()
{
	PRECACHE_SOUND_ARRAY(pIdleSounds);
	PRECACHE_SOUND_ARRAY(pAlertSounds);
	PRECACHE_SOUND_ARRAY(pPainSounds);
	PRECACHE_SOUND_ARRAY(pAttackSounds);
	PRECACHE_SOUND_ARRAY(pDeathSounds);
	PRECACHE_SOUND_ARRAY(pBiteSounds);

	m_iBodyGibs = PRECACHE_MODEL( "models/metalplategibs.mdl" );
	PRECACHE_MODEL("models/probeboss.mdl");
	PRECACHE_MODEL("sprites/zbeam4.spr");
	PRECACHE_MODEL("sprites/glow03.spr");
	m_iSpriteTexture = PRECACHE_MODEL( "sprites/glow04.spr" );
	m_iTeleSprite = PRECACHE_MODEL( "sprites/c-tele1.spr" );

	PRECACHE_SOUND("probeboss/laserstart.wav");
	PRECACHE_SOUND("probeboss/laser.wav");
	PRECACHE_SOUND("probe/active.wav");
}


void CProbeBoss :: StartTask ( Task_t *pTask )
{
	m_iTaskStatus = TASKSTATUS_RUNNING;

	switch ( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
		{
			EMIT_SOUND_DYN( edict(), CHAN_WEAPON, pAttackSounds[0], GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
			m_IdealActivity = ACT_RANGE_ATTACK1;
			break;
		}
	case TASK_STOP_MOVING:
		{
			m_flVVelocity = 0;
			CBaseMonster :: StartTask( pTask );
		}
	default:
		{
			CBaseMonster :: StartTask( pTask );
		}
	}
}


//=========================================================
// RunTask
//=========================================================
void CProbeBoss :: RunTask ( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_RANGE_ATTACK2:
		{
			UpdateLasers( );

			MakeIdealYaw( m_vecEnemyLKP );
			ChangeYaw( pev->yaw_speed );

			Vector vecDir = m_vecEnemyLKP - Center( );
			pev->angles.x = atan( vecDir.z / vecDir.Length2D() ) / M_PI * 180;

			if ( m_fSequenceFinished )
			{
				StopLasers( );
				TaskComplete();
				m_IdealActivity = ACT_IDLE;
			}
			break;
		}
	case TASK_SPECIAL_ATTACK2:
		{
			if ( m_bTractor )
				TractorBeam( );

			if ( m_fSequenceFinished )
			{
				StopLasers( );
				TaskComplete();
				m_IdealActivity = ACT_IDLE;
				m_bTractor = FALSE;
				pev->velocity = g_vecZero;
			}
			break;
		}
	case TASK_SPECIAL_ATTACK1:
		{
			pev->velocity = g_vecZero;

			UpdateLasers( );

			if ( m_pBeam[2] )
			{
				Vector vecBeam = m_pBeam[2]->GetStartPos() - Center( );
				MakeIdealYaw( vecBeam );
				ChangeYaw( pev->yaw_speed );
				pev->angles.x = atan( vecBeam.z / vecBeam.Length2D() ) / M_PI * 180;
			}

			if ( m_fSequenceFinished )
			{
				StopLasers( );
				TaskComplete();
				m_IdealActivity = ACT_IDLE;
			}
			break;
		}
	case TASK_FACE_ENEMY:
		{
			Vector vecEnemy = m_vecEnemyLKP - Center( );
			pev->angles.x = atan( vecEnemy.z / vecEnemy.Length2D() ) / M_PI * 180;

			CBaseMonster :: RunTask( pTask );
			break;
		}
	default:
		{
			CBaseMonster :: RunTask( pTask );
		}
	}
}

//=========================================================
// PrescheduleThink
//=========================================================
void CProbeBoss :: PrescheduleThink ( void )
{
	// make the crab coo a little bit in combat state
	if ( m_MonsterState == MONSTERSTATE_COMBAT && RANDOM_FLOAT( 0, 5 ) < 0.1 )
	{
		IdleSound();
	}
}

//=========================================================
// RunAI
//=========================================================
void CProbeBoss :: RunAI( void )
{
	UTIL_MakeVectors( pev->angles );

	Vector vecSrc, vecAttachAngles;

	if ( m_iMissileLHP < 0 )
		Sparks( pev->origin - 120 * gpGlobals->v_right, 3 );
	if ( m_iMissileRHP < 0 )
		Sparks( pev->origin + 120 * gpGlobals->v_right, 3 );
	if ( m_iLaserLHP < 0 )
	{
		GetAttachment( 3, vecSrc, vecAttachAngles );
		Sparks( vecSrc, 2 );
	}
	if ( m_iLaserRHP < 0 )
	{
		GetAttachment( 2, vecSrc, vecAttachAngles );
		Sparks( vecSrc, 2 );
	}
	if ( m_iBeamHP < 0 )
	{
		GetAttachment( 4, vecSrc, vecAttachAngles );
		Sparks( vecSrc, 4 );
	}

	if ( !pev->rendermode )
	{
		if ( !HasConditions( bits_COND_ENEMY_OCCLUDED ) )
		{
			m_iMissileWeight++;
			m_iLaserWeight++;
		}
		m_iBeamWeight++;
		m_iTractorWeight++;
	}

	if ( m_flRecentDamage > 0 )
		m_flRecentDamage -= 2;

	if ( !m_bTractor && !pev->rendermode )
	{
		if ( m_bPowered )
		{
			if ( m_flMovetime < gpGlobals->time || (m_vecTargetPos - pev->origin).Length2D() < 128 || pev->velocity.Length() < 64 )
				m_vecTargetPos = FindMoveTarget( );

			pev->velocity = (pev->velocity.Normalize() * 0.8 + (m_vecTargetPos - pev->origin).Normalize() * 0.2) * 256;

			Vector vecPath = m_vecTargetPos - m_vecPrevPos;
			Vector vecLeft = m_vecTargetPos - pev->origin;
			float flHeight = vecLeft.Length() / vecPath.Length() * vecPath.z;

			if ( pev->origin.z < flHeight + m_vecPrevPos.z )
			{
				if ( m_flVVelocity < 128 )
					m_flVVelocity += CVAR_GET_FLOAT( "sv_gravity" ) * 0.05;
			}
			else
			{
				if ( m_flVVelocity > -128 )
					m_flVVelocity -= CVAR_GET_FLOAT( "sv_gravity" ) * 0.04;
			}

			if ( !m_pBeam[2] )
				pev->velocity.z += m_flVVelocity;
		}
		else
		{
			pev->velocity.z -= CVAR_GET_FLOAT( "sv_gravity" ) * 0.05;
		}
	}

	Vector vecSrc2, vecEyePos;

	if ( m_bPowered && !pev->rendermode )
	{
		m_pEyeGlow->pev->effects &= ~EF_NODRAW;

		GetAttachment( 0, vecSrc2, vecEyePos );
		Vector vecEyeDir = (vecSrc2 - pev->origin).Normalize() * 112;
		vecEyePos = vecSrc2;

		float flPhase = ( (int)gpGlobals->time % 2 ? gpGlobals->time - (int)gpGlobals->time : 1 - gpGlobals->time + (int)gpGlobals->time ) + -0.5;
		vecEyePos.x = vecEyePos.x - vecEyeDir.y * flPhase;
		vecEyePos.y = vecEyeDir.x * flPhase + vecEyePos.y;

		m_pEyeGlow->pev->origin = vecEyePos;
		m_pEyeGlow->pev->velocity = pev->velocity;
	}
	else
	{
		m_pEyeGlow->pev->effects |= EF_NODRAW;
	}

	CBaseMonster::RunAI();
}

void CProbeBoss::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{
	float flSparkChance = 0;

	if ( pev->takedamage )
	{
		m_LastHitGroup = ptr->iHitgroup;

		switch ( ptr->iHitgroup )
		{
		case 0:
			flSparkChance = 0.15;
			break;
		case 1:
			m_iMissileLHP -= flDamage;
			if ( m_iMissileLHP < 0 )
				SetBodygroup( 2, 1 );
			else
				flDamage = 0;
			flSparkChance = 0.5;
			break;
		case 2:
			m_iMissileRHP -= flDamage;
			if ( m_iMissileRHP < 0 )
				SetBodygroup( 1, 1 );
			else
				flDamage = 0;
			flSparkChance = 0.5;
			break;
		case 3:
			m_iLaserLHP -= flDamage;
			if ( m_iLaserLHP < 0 )
				SetBodygroup( 4, 1 );
			else
				flDamage = 0;
			flSparkChance = 0.25;
			break;
		case 4:
			m_iLaserRHP -= flDamage;
			if ( m_iLaserRHP < 0 )
				SetBodygroup( 3, 1 );
			else
				flDamage = 0;
			flSparkChance = 0.25;
			break;
		case 5:
			m_iBeamHP -= flDamage;
			if ( m_iBeamHP < 0 )
				SetBodygroup( 5, 1 );
			else
				flDamage = 0;
			flSparkChance = 0.15;
			break;
		}

		if ( (bitsDamageType & DMG_BULLET) && RANDOM_FLOAT( 0, 1 ) < flSparkChance )
		{
			Vector vecSpark;
			vecSpark.x = RANDOM_FLOAT( -0.5, 0.5 );
			vecSpark.y = RANDOM_FLOAT( -0.5, 0.5 );
			vecSpark.z = RANDOM_FLOAT( -0.5, 0.5 );
			vecSpark = vecSpark * 512;

			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, ptr->vecEndPos );
				WRITE_BYTE( TE_TRACER );
				WRITE_COORD( ptr->vecEndPos.x );
				WRITE_COORD( ptr->vecEndPos.y );
				WRITE_COORD( ptr->vecEndPos.z );
				WRITE_COORD( vecSpark.x );
				WRITE_COORD( vecSpark.y );
				WRITE_COORD( vecSpark.z );
			MESSAGE_END();
		}

		UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 0.5, 1.5 ) );

		AddMultiDamage( pevAttacker, this, flDamage, bitsDamageType );
	}
}


void CProbeBoss :: Killed( entvars_t *pevAttacker, int iGib )
{
	GibMonster();
}


void CProbeBoss :: GibMonster( void )
{
	if ( HasMemory( bits_MEMORY_KILLED ) )
		return;

	Remember( bits_MEMORY_KILLED );

	// clear the deceased's sound channels.(may have been firing or reloading when killed)
	EMIT_SOUND(ENT(pev), CHAN_WEAPON, "common/null.wav", 1, ATTN_NORM);
	StopLasers( );
	SetConditions( bits_COND_LIGHT_DAMAGE );

	// tell owner ( if any ) that we're dead.This is mostly for MonsterMaker functionality.
	CBaseEntity *pOwner = CBaseEntity::Instance(pev->owner);
	if ( pOwner )
	{
		pOwner->DeathNotice( pev );
	}

	SetTouch( NULL );
	BecomeDead();
	m_IdealMonsterState = MONSTERSTATE_DEAD;
	m_bPowered = FALSE;

	UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probe/active.wav", 0, 0, SND_STOP, 0 );

	SetThink( ExplodeThink );
	m_flDieTime = gpGlobals->time + 3.0;
	pev->nextthink = gpGlobals->time;
	pev->velocity = Vector( 0, 0, 256 );
	pev->movetype = MOVETYPE_FLY;

	FireTargets( STRING( m_iszTriggerTarget ), this, this, USE_TOGGLE, 0 );
}


void CProbeBoss :: ExplodeThink( void )
{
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
		WRITE_COORD( RANDOM_LONG( -128, 128 ) );
		WRITE_COORD( RANDOM_LONG( -128, 128 ) );
		WRITE_COORD( RANDOM_LONG( -32, 192 ) );

		// randomization
		WRITE_BYTE( 10 );

		// Model
		WRITE_SHORT( m_iBodyGibs );	//model id#

		// # of shards
		WRITE_BYTE( 5 );

		// duration
		WRITE_BYTE( 40 );// 4 seconds

		// flags
		WRITE_BYTE( BREAK_METAL );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION);
		WRITE_COORD( pev->origin.x + RANDOM_LONG( -128, 128 ) );
		WRITE_COORD( pev->origin.y + RANDOM_LONG( -128, 128 ) );
		WRITE_COORD( pev->origin.z + RANDOM_LONG( -128, 128 ) );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( 20 ); // scale * 10
		WRITE_BYTE( 12  ); // framerate
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	if ( gpGlobals->time > m_flDieTime )
	{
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
			WRITE_COORD( RANDOM_LONG( -192, 192 ) );
			WRITE_COORD( RANDOM_LONG( -192, 192 ) );
			WRITE_COORD( RANDOM_LONG( -32, 256 ) );

			// randomization
			WRITE_BYTE( 10 );

			// Model
			WRITE_SHORT( m_iBodyGibs );	//model id#

			// # of shards
			WRITE_BYTE( 24 );

			// duration
			WRITE_BYTE( 160 );// 16 seconds

			// flags
			WRITE_BYTE( BREAK_METAL );
		MESSAGE_END();

		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_EXPLOSION);
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_SHORT( g_sModelIndexFireball );
			WRITE_BYTE( 80 ); // scale * 10
			WRITE_BYTE( 8  ); // framerate
			WRITE_BYTE( TE_EXPLFLAG_NONE );
		MESSAGE_END();

		SetThink( SUB_Remove );
	}

	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 0.1, 0.3 );
}


//=========================================================
// CheckRangeAttack1 - missiles
//=========================================================
BOOL CProbeBoss :: CheckRangeAttack1 ( float flDot, float flDist )
{
	if ( flDist <= 2048 )
		return TRUE;

	return FALSE;
}

//=========================================================
// CheckRangeAttack2 - lasers
//=========================================================
BOOL CProbeBoss :: CheckRangeAttack2 ( float flDot, float flDist )
{
	if ( flDist > 64 && flDist <= 2048 && flDot >= 0.5 )
	{
		return TRUE;
	}
	return FALSE;
}

int CProbeBoss :: TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	m_flRecentDamage += flDamage;

	if ( RANDOM_FLOAT( 0.5, 1.0 ) * m_flRecentDamage > 75 )
		m_flRecentDamage = 0;

	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

Schedule_t* CProbeBoss :: GetScheduleOfType ( int Type )
{
	switch	( Type )
	{
		case SCHED_RANGE_ATTACK1:
		{
			return &slPBossRangeAttack1[ 0 ];
		}
		break;
		case SCHED_RANGE_ATTACK2:
		{
			return &slPBossRangeAttack2[ 0 ];
		}
		break;
		case SCHED_SPECIAL_ATTACK1:
		{
			return &slPBossSpecialAttack1[ 0 ];
		}
		break;
		case SCHED_SPECIAL_ATTACK2:
		{
			return &slPBossSpecialAttack2[ 0 ];
		}
		break;
		case SCHED_COMBAT_FACE:
		{
			return &slPBossCombatFace[ 0 ];
		}
		break;
	}

	return CBaseMonster::GetScheduleOfType( Type );
}

Schedule_t *CProbeBoss :: GetSchedule( void )
{
	Schedule_t *pSchedule;

	ALERT( at_aiconsole, "Weights: M:%d, L:%d, B:%d, T:%d\n", m_iMissileWeight, m_iLaserWeight, m_iBeamWeight, m_iTractorWeight );

	StopLasers( );
	m_bTractor = FALSE;

	switch ( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:
		{
			// dead enemy
			if ( HasConditions( bits_COND_ENEMY_DEAD ) )
			{
				// call base class, all code to handle dead enemies is centralized there.
				return CBaseMonster :: GetSchedule();
			}

			if ( !HasConditions( bits_COND_SEE_ENEMY ) )
				return GetScheduleOfType( SCHED_COMBAT_FACE );

			pSchedule = ChooseAttack( );
			if ( pSchedule )
				return pSchedule;

			return GetScheduleOfType( SCHED_COMBAT_FACE );
		}
		break;
	}

	return CBaseMonster :: GetSchedule();
}

//=========================================================
// SetActivity
//=========================================================
void CProbeBoss :: SetActivity ( Activity NewActivity )
{
	int	iSequence = -1;
	void *pmodel = GET_MODEL_PTR( ENT(pev) );

	switch ( NewActivity)
	{
	default:
		iSequence = LookupActivity ( NewActivity );
		break;
	}

	m_Activity = NewActivity; // Go ahead and set this so it doesn't keep trying when the anim is not present

	// Set to the desired anim, or default anim if the desired is not present
	if ( iSequence > -1 )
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
// UpdateLasers - swing the lasers towards the enemy and
// tilt the beam down
//=========================================================
void CProbeBoss :: UpdateLasers( void )
{
	float flAccuracy = 0.99 - g_iSkillLevel * 0.03;
	float flScale;

	if ( m_pBeam[0] )
	{
		m_vecLeftLaserVelocity = m_vecLeftLaserVelocity * flAccuracy + (m_hEnemy->pev->origin - m_vecLeftLaserAim) * (1.0 - flAccuracy);
		m_vecLeftLaserAim = m_vecLeftLaserAim + m_vecLeftLaserVelocity;
		LaserTrace( 0 );
	}

	if ( m_pBeam[1] )
	{
		m_vecRightLaserVelocity = m_vecRightLaserVelocity * flAccuracy + (m_hEnemy->pev->origin - m_vecRightLaserAim) * (1.0 - flAccuracy);
		m_vecRightLaserAim = m_vecRightLaserAim + m_vecRightLaserVelocity;
		LaserTrace( 1 );
	}

	if ( m_pBeam[2] )
	{
		Vector vecBeam = m_vecBeamTarget;
		flScale = (vecBeam.Length2D() * 0.9969173 + vecBeam.z * 0.0784591) / vecBeam.Length2D();
		m_vecBeamTarget.x = flScale * vecBeam.x;
		m_vecBeamTarget.y = flScale * vecBeam.y;
		m_vecBeamTarget.z = vecBeam.Length2D() * -0.0784591 + vecBeam.z * 0.9969173;
		LaserTrace( 2 );
	}

	if ( m_pBeam[5] )
	{
		if ( m_pBeam[5]->GetWidth() < 200 )
			m_pBeam[5]->SetWidth( m_pBeam[5]->GetWidth() + 16 );
	}

	if ( m_pBeam[6] )
	{
		if ( m_pBeam[6]->GetWidth() < 250 )
			m_pBeam[6]->SetWidth( m_pBeam[6]->GetWidth() + 20 );
	}
}

//=========================================================
// StartLaser - fire the left (0) or right (1) laser or the
// beam (2)
//=========================================================
void CProbeBoss :: StartLaser( int iLaser )
{
	Vector vecStart, vecEnd, vecTarget, vecDirection, vecSource, vecAngles;

	switch ( iLaser )
	{
	case 0:
		GetAttachment( 2, vecSource, vecAngles );
		vecDirection = (m_hEnemy->Center() - vecSource).Normalize() * 128;
		vecEnd = m_hEnemy->Center();
		vecEnd.x += -vecDirection.y + RANDOM_FLOAT( -0.5, 0.5 ) * vecDirection.x;
		vecEnd.y += vecDirection.x + RANDOM_FLOAT( -0.5, 0.5 ) * vecDirection.y;
		m_vecLeftLaserAim = vecEnd;
		vecTarget = m_hEnemy->Center() + RANDOM_LONG( 1, 3 ) * 0.1 * m_hEnemy->pev->velocity;
		m_vecLeftLaserVelocity = (vecTarget - vecEnd) / RANDOM_LONG( 4, 8 );
		break;
	case 1:
		GetAttachment( 3, vecSource, vecAngles );
		vecDirection = (m_hEnemy->Center() - vecSource).Normalize() * 128;
		vecEnd = m_hEnemy->Center();
		vecEnd.x += vecDirection.y + RANDOM_FLOAT( -0.5, 0.5 ) * vecDirection.x;
		vecEnd.y += -vecDirection.x + RANDOM_FLOAT( -0.5, 0.5 ) * vecDirection.y;
		m_vecRightLaserAim = vecEnd;
		vecTarget = m_hEnemy->Center() + RANDOM_LONG( 5, 15 ) * 0.1 * m_hEnemy->pev->velocity;
		m_vecRightLaserVelocity = (vecTarget - vecEnd) / RANDOM_LONG( 4, 8 );
		break;
	case 2:
		GetAttachment( 4, vecSource, vecAngles );
		m_vecBeamTarget = m_hEnemy->pev->origin - vecSource;
		m_vecBeamTarget.z = 0;
		m_vecBeamTarget = m_vecBeamTarget.Normalize();
		vecEnd = vecSource + m_vecBeamTarget * 4096;
		UTIL_ScreenFadeAll( Vector( 64, 128, 255 ), 2, 4, 224, 2 );	// FFADE_MODULATE
		break;
	default:
		return;
	}

	switch ( iLaser )
	{
	case 0:
		m_pBeam[iLaser] = CBeam::BeamCreate( "sprites/zbeam4.spr", 20 );
		m_pBeam[iLaser]->PointEntInit( vecEnd, entindex( ) );
		m_pBeam[iLaser]->SetEndAttachment( 2 );
		m_pBeam[iLaser]->SetBrightness( 200 );
		m_pBeam[iLaser]->SetScrollRate( 40 );
		m_pBeam[iLaser]->SetNoise( 0 );
		m_pBeam[iLaser]->SetColor( 224, 224, 255 );

		m_pBeam[3] = CBeam::BeamCreate( "sprites/zbeam4.spr", 50 );
		m_pBeam[3]->PointEntInit( vecEnd, entindex( ) );
		m_pBeam[3]->SetEndAttachment( 2 );
		m_pBeam[3]->SetBrightness( 160 );
		m_pBeam[3]->SetScrollRate( 0 );
		m_pBeam[3]->SetNoise( 2 );
		m_pBeam[3]->SetColor( 96, 64, 255 );

		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "probeboss/laserstart.wav", 1.0, 0.5, 0, 100 );
		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probeboss/laser.wav", 1.0, 0.5, 0, 100 );
		break;
	case 1:
		m_pBeam[iLaser] = CBeam::BeamCreate( "sprites/zbeam4.spr", 20 );
		m_pBeam[iLaser]->PointEntInit( vecEnd, entindex( ) );
		m_pBeam[iLaser]->SetEndAttachment( 3 );
		m_pBeam[iLaser]->SetBrightness( 200 );
		m_pBeam[iLaser]->SetScrollRate( 40 );
		m_pBeam[iLaser]->SetNoise( 0 );
		m_pBeam[iLaser]->SetColor( 224, 224, 255 );

		m_pBeam[4] = CBeam::BeamCreate( "sprites/zbeam4.spr", 50 );
		m_pBeam[4]->PointEntInit( vecEnd, entindex( ) );
		m_pBeam[4]->SetEndAttachment( 3 );
		m_pBeam[4]->SetBrightness( 160 );
		m_pBeam[4]->SetScrollRate( 0 );
		m_pBeam[4]->SetNoise( 2 );
		m_pBeam[4]->SetColor( 96, 64, 255 );

		EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "probeboss/laserstart.wav", 1.0, 0.5, 0, 100 );
		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probeboss/laser.wav", 1.0, 0.5, 0, 100 );
		break;
	case 2:
		m_pBeam[iLaser] = CBeam::BeamCreate( "sprites/zbeam4.spr", 80 );
		m_pBeam[iLaser]->PointEntInit( vecEnd, entindex( ) );
		m_pBeam[iLaser]->SetEndAttachment( 4 );
		m_pBeam[iLaser]->SetBrightness( 255 );
		m_pBeam[iLaser]->SetScrollRate( 40 );
		m_pBeam[iLaser]->SetNoise( 0 );
		m_pBeam[iLaser]->SetColor( 32, 64, 255 );

		m_pBeam[5] = CBeam::BeamCreate( "sprites/zbeam4.spr", 100 );
		m_pBeam[5]->PointEntInit( vecEnd, entindex( ) );
		m_pBeam[5]->SetEndAttachment( 4 );
		m_pBeam[5]->SetBrightness( 160 );
		m_pBeam[5]->SetScrollRate( 0 );
		m_pBeam[5]->SetNoise( 0 );
		m_pBeam[5]->SetColor( 160, 160, 255 );

		m_pBeam[6] = CBeam::BeamCreate( "sprites/zbeam4.spr", 100 );
		m_pBeam[6]->PointEntInit( vecEnd, entindex( ) );
		m_pBeam[6]->SetEndAttachment( 4 );
		m_pBeam[6]->SetBrightness( 128 );
		m_pBeam[6]->SetScrollRate( 0 );
		m_pBeam[6]->SetNoise( 0 );
		m_pBeam[6]->SetColor( 96, 96, 255 );
		break;
	}

	LaserTrace( iLaser );
}

//=========================================================
// LaserTrace - aim a laser and hurt what it hits
//=========================================================
void CProbeBoss :: LaserTrace( int iLaser )
{
	int iDmg;

	if ( iLaser < 0 || iLaser > 2 || !m_pBeam[iLaser] )
		return;

	Vector vecStart, vecEnd;
	GetAttachment( iLaser + 2, vecStart, vecEnd );

	switch ( iLaser )
	{
	case 0:
		vecEnd = vecStart + (m_vecLeftLaserAim - vecStart).Normalize() * 4096;
		break;
	case 1:
		vecEnd = vecStart + (m_vecRightLaserAim - vecStart).Normalize() * 4096;
		break;
	case 2:
		vecEnd = vecStart + m_vecBeamTarget * 4096;
		break;
	}

	TraceResult tr = Trace( vecStart, vecEnd );

	switch ( iLaser )
	{
	case 0:
		m_pBeam[0]->SetStartPos( tr.vecEndPos );
		m_pBeam[3]->SetStartPos( tr.vecEndPos );
		break;
	case 1:
		m_pBeam[1]->SetStartPos( tr.vecEndPos );
		m_pBeam[4]->SetStartPos( tr.vecEndPos );
		break;
	case 2:
		m_pBeam[2]->SetStartPos( tr.vecEndPos );
		m_pBeam[5]->SetStartPos( tr.vecEndPos );
		m_pBeam[6]->SetStartPos( tr.vecEndPos );
		break;
	}

	CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
	if ( pEntity != NULL && pEntity->pev->takedamage )
	{
		ClearMultiDamage();

		switch ( iLaser )
		{
		case 0:
		case 1:
			iDmg = RANDOM_LONG( g_iSkillLevel * 2, g_iSkillLevel * 3 );
			break;
		case 2:
			iDmg = RANDOM_LONG( g_iSkillLevel * 5, g_iSkillLevel * 10 );
			break;
		default:
			iDmg = 0;
			break;
		}

		pEntity->TraceAttack( pev, iDmg, m_pBeam[iLaser]->GetStartPos() - m_pBeam[iLaser]->GetEndPos(), &tr, DMG_ENERGYBEAM );
		ApplyMultiDamage( pev, pev );
	}
	else
	{
		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, tr.vecEndPos );
			WRITE_BYTE( TE_GLOWSPRITE );
			WRITE_COORD( tr.vecEndPos.x );
			WRITE_COORD( tr.vecEndPos.y );
			WRITE_COORD( tr.vecEndPos.z );
			WRITE_SHORT( m_iSpriteTexture );
			WRITE_BYTE( 20 );
			WRITE_BYTE( iLaser == 2 ? 15 : 4 );
			WRITE_BYTE( 160 );
		MESSAGE_END();
	}
}

//=========================================================
// Trace - a line from the boss that doesn't hit it
//=========================================================
TraceResult CProbeBoss :: Trace( Vector vecStart, Vector vecEnd )
{
	TraceResult tr;
	edict_t *pentIgnore = ENT( pev );

	UTIL_TraceLine( vecStart, vecEnd, dont_ignore_monsters, pentIgnore, &tr );

	return tr;
}

//=========================================================
// StopLasers - remove every laser and beam
//=========================================================
void CProbeBoss :: StopLasers( void )
{
	int i;

	if ( m_pBeam[0] )
	{
		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probeboss/laser.wav", 0, 0, SND_STOP, 0 );
		UTIL_Remove( m_pBeam[0] );
		m_pBeam[0] = NULL;
	}
	if ( m_pBeam[1] )
	{
		UTIL_EmitAmbientSound( ENT(pev), pev->origin, "probeboss/laser.wav", 0, 0, SND_STOP, 0 );
		UTIL_Remove( m_pBeam[1] );
		m_pBeam[1] = NULL;
	}
	if ( m_pBeam[2] )
	{
		UTIL_Remove( m_pBeam[2] );
		m_pBeam[2] = NULL;
	}
	if ( m_pBeam[3] )
	{
		UTIL_Remove( m_pBeam[3] );
		m_pBeam[3] = NULL;
	}
	if ( m_pBeam[4] )
	{
		UTIL_Remove( m_pBeam[4] );
		m_pBeam[4] = NULL;
	}
	if ( m_pBeam[5] )
	{
		UTIL_Remove( m_pBeam[5] );
		m_pBeam[5] = NULL;
	}
	if ( m_pBeam[6] )
	{
		UTIL_Remove( m_pBeam[6] );
		m_pBeam[6] = NULL;
	}

	for ( i = 0; i < 4; i++ )
	{
		if ( m_pTractor[i] )
		{
			UTIL_Remove( m_pTractor[i] );
			m_pTractor[i] = NULL;
		}
	}
}

//=========================================================
// FindMoveTarget - pick one of the nearest boss nodes, high
// or low
//=========================================================
Vector CProbeBoss :: FindMoveTarget( void )
{
	int nCount = 0;
	Vector vecPoints[4];
	CBaseEntity *pLowSpot;
	CBaseEntity *pHighSpot;
	int i, j;
	float flDist;
	int iRand;

	if ( m_bHigh )
	{
		if ( RANDOM_LONG( 0, 4 ) == 0 )
			m_bHigh = FALSE;

		if ( RANDOM_LONG( 0, 5 ) == 0 )
			return m_vecPrevPos;

		for ( i = 0; i < 4; i++ )
			vecPoints[i] = Vector( 16383, 16383, 16383 );

		pHighSpot = NULL;
		while ( (pHighSpot = UTIL_FindEntityByClassname( pHighSpot, "info_bossnode_high" )) != NULL )
		{
			if ( !(pHighSpot->pev->origin == m_vecTargetPos) && !(pHighSpot->pev->origin == m_vecPrevPos) )
			{
				if ( nCount < 4 )
					nCount++;

				flDist = (pHighSpot->pev->origin - pev->origin).Length2D();

				for ( i = nCount - 1; i > -1 && flDist < (vecPoints[i] - pev->origin).Length2D(); i-- )
					;
				i++;

				if ( i <= nCount - 1 )
				{
					for ( j = nCount - 1; j > i; j-- )
						vecPoints[j] = vecPoints[j - 1];
					vecPoints[i] = pHighSpot->pev->origin;
				}
			}
		}
	}
	else
	{
		if ( RANDOM_LONG( 0, 2 ) == 0 )
			m_bHigh = TRUE;

		if ( RANDOM_LONG( 0, 3 ) == 0 )
			return m_vecPrevPos;

		pLowSpot = NULL;
		while ( (pLowSpot = UTIL_FindEntityByClassname( pLowSpot, "info_bossnode_low" )) != NULL )
		{
			if ( !(pLowSpot->pev->origin == m_vecTargetPos) && !(pLowSpot->pev->origin == m_vecPrevPos) )
			{
				if ( nCount < 4 )
					nCount++;

				flDist = (pLowSpot->pev->origin - pev->origin).Length2D();

				for ( i = nCount - 1; i > -1 && flDist < (vecPoints[i] - pev->origin).Length2D(); i-- )
					;
				i++;

				if ( i <= nCount - 1 )
				{
					for ( j = nCount - 1; j > i; j-- )
						vecPoints[j] = vecPoints[j - 1];
					vecPoints[i] = pLowSpot->pev->origin;
				}
			}
		}
	}

	if ( nCount > 0 )
	{
		for ( i = 0; i < 5; i++ )
		{
			iRand = RANDOM_LONG( 0, nCount - 1 );
			if ( Trace( pev->origin, vecPoints[iRand] ).flFraction == 1.0 )
			{
				m_flMovetime = (vecPoints[iRand] - pev->origin).Length() / 256 + gpGlobals->time;
				return vecPoints[iRand];
			}
		}
	}

	ALERT( at_aiconsole, "Probeboss: Can't find good move target! ^.^" );
	m_flMovetime = (vecPoints[0] - pev->origin).Length() / 256 + gpGlobals->time;
	return vecPoints[1];
}

//=========================================================
// TractorBeam - lift everything below the boss and sweep
// the beams around
//=========================================================
void CProbeBoss :: TractorBeam( void )
{
	CBaseEntity *pEntity = NULL;
	Vector vecDelta, vecSpot;
	TraceResult tr;

	vecSpot = pev->origin;
	vecSpot.z -= 512;

	while ( (pEntity = UTIL_FindEntityInSphere( pEntity, vecSpot, 512 )) != NULL )
	{
		if ( pEntity == this )
			continue;

		vecDelta = pEntity->pev->origin - pev->origin;
		if ( vecDelta.Length2D() * 2 > -vecDelta.z )
			continue;

		TraceResult trEnt = Trace( pev->origin, pEntity->pev->origin );
		if ( trEnt.flFraction == 1.0 || trEnt.pHit == pEntity->edict() )
		{
			pEntity->pev->punchangle.x = RANDOM_LONG( -16, 16 );
			pEntity->pev->punchangle.z = RANDOM_LONG( -8, 8 );

			switch ( pev->movetype )
			{
			case MOVETYPE_NONE:
			case MOVETYPE_PUSH:
			case MOVETYPE_NOCLIP:
			case MOVETYPE_FOLLOW:
				continue;
			}

			pEntity->pev->velocity.z = CVAR_GET_FLOAT( "sv_gravity" ) * 0.1 + 128 + g_iSkillLevel * 64;
			pEntity->pev->velocity = (pEntity->pev->velocity + Vector( RANDOM_LONG( -128, 128 ), RANDOM_LONG( -128, 128 ), 0 )) * 1.125;
		}
	}

	Vector vecEnd, vecSinCos;
	int i;

	for ( i = 0; i < 7; i++ )
	{
		vecSinCos.x = sin( ( i + ( gpGlobals->time - (int)gpGlobals->time + (int)gpGlobals->time % 4 ) ) / 7.0 * 2 * M_PI );
		vecSinCos.y = cos( ( i + ( gpGlobals->time - (int)gpGlobals->time + (int)gpGlobals->time % 4 ) ) / 7.0 * 2 * M_PI );
		vecEnd.x = pev->origin.x + 2048 * vecSinCos.y - 2048 * vecSinCos.x;
		vecEnd.y = pev->origin.y + 2048 * vecSinCos.x + 2048 * vecSinCos.y;
		vecEnd.z = pev->origin.z - 4096;
		tr = Trace( pev->origin, vecEnd );
		m_pBeam[i]->SetStartPos( tr.vecEndPos );
	}

	for ( i = 0; i < 4; i++ )
	{
		vecSinCos.x = sin( -( i + ( gpGlobals->time - (int)gpGlobals->time + (int)gpGlobals->time % 6 ) ) / 4.0 * 2 * M_PI );
		vecSinCos.y = cos( -( i + ( gpGlobals->time - (int)gpGlobals->time + (int)gpGlobals->time % 6 ) ) / 4.0 * 2 * M_PI );
		vecEnd.x = pev->origin.x + 2048 * vecSinCos.y - 2048 * vecSinCos.x;
		vecEnd.y = pev->origin.y + 2048 * vecSinCos.x + 2048 * vecSinCos.y;
		vecEnd.z = pev->origin.z - 4096;
		tr = Trace( pev->origin, vecEnd );
		m_pTractor[i]->SetStartPos( tr.vecEndPos );
	}
}

//=========================================================
// Sparks - a broken part smokes and sparks
//=========================================================
void CProbeBoss :: Sparks( Vector vecSrc, int iLevel )
{
	if ( iLevel > 4 )
		iLevel = 4;

	if ( RANDOM_LONG( 0, iLevel ) )
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSrc );
			WRITE_BYTE( TE_SPARKS );
			WRITE_COORD( vecSrc.x + RANDOM_LONG( -32, 32 ) );
			WRITE_COORD( vecSrc.y + RANDOM_LONG( -32, 32 ) );
			WRITE_COORD( vecSrc.z + RANDOM_LONG( -32, 32 ) );
		MESSAGE_END();
	}
	else
	{
		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( vecSrc.x + RANDOM_LONG( -32, 32 ) );
			WRITE_COORD( vecSrc.y + RANDOM_LONG( -32, 32 ) );
			WRITE_COORD( vecSrc.z + RANDOM_LONG( -32, 32 ) );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( RANDOM_LONG( iLevel * 8, iLevel * 24 ) ); // scale * 10
			WRITE_BYTE( RANDOM_LONG( 8, 16 ) ); // framerate
		MESSAGE_END();
	}
}

//=========================================================
// ChooseAttack - the attack with the highest weight that
// can be used
//=========================================================
Schedule_t *CProbeBoss :: ChooseAttack( void )
{
	Schedule_t *pSchedule = NULL;
	int iMax = 0;

	if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
	{
		if ( CanMissile() && m_iMissileWeight > iMax )
		{
			pSchedule = GetScheduleOfType( SCHED_RANGE_ATTACK1 );
			iMax = m_iMissileWeight;
			ALERT( at_aiconsole, "Missile" );
		}
		if ( CanLaser() && m_iLaserWeight > iMax )
		{
			pSchedule = GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			iMax = m_iLaserWeight;
			ALERT( at_aiconsole, "Laser" );
		}
		if ( CanBeam() && m_iBeamWeight > iMax )
		{
			pSchedule = GetScheduleOfType( SCHED_SPECIAL_ATTACK1 );
			iMax = m_iBeamWeight;
			ALERT( at_aiconsole, "Beam" );
		}
		if ( CanTractor() && m_iTractorWeight > iMax )
		{
			pSchedule = GetScheduleOfType( SCHED_SPECIAL_ATTACK2 );
			iMax = m_iTractorWeight;
			ALERT( at_aiconsole, "Tractor beam" );
			m_vecTargetPos = m_hEnemy->pev->origin + Vector( 0, 0, 512 );
			pev->velocity = Vector( 0, 0, m_hEnemy->pev->origin.z - pev->origin.z + 512 ) * 16;
			pev->angles.x = 0;
			UTIL_ScreenFadeAll( Vector( 255, 0, 32 ), 4, 2, 128, 0 );
		}
	}
	else
	{
		if ( CanBeam() && m_iBeamWeight > iMax )
		{
			pSchedule = GetScheduleOfType( SCHED_SPECIAL_ATTACK1 );
			iMax = m_iBeamWeight;
			ALERT( at_aiconsole, "Beam" );
		}
		if ( CanTractor() && m_iTractorWeight > iMax )
		{
			pSchedule = GetScheduleOfType( SCHED_SPECIAL_ATTACK2 );
			iMax = m_iTractorWeight;
			ALERT( at_aiconsole, "Tractor beam" );
			m_vecTargetPos = m_hEnemy->pev->origin + Vector( 0, 0, 512 );
			pev->velocity = Vector( 0, 0, m_hEnemy->pev->origin.z - pev->origin.z + 512 ) * 16;
			pev->angles.x = 0;
			UTIL_ScreenFadeAll( Vector( 255, 0, 32 ), 4, 2, 128, 0 );
		}
	}

	return pSchedule;
}

BOOL CProbeBoss :: CanMissile( void )
{
	return (m_iMissileLHP > 0 || m_iMissileRHP > 0) && !m_bProtect;
}

BOOL CProbeBoss :: CanLaser( void )
{
	return m_iLaserLHP > 0 || m_iLaserRHP > 0;
}

BOOL CProbeBoss :: CanBeam( void )
{
	return m_iBeamHP > 0;
}

BOOL CProbeBoss :: CanTractor( void )
{
	return TRUE;
}
