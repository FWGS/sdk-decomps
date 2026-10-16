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
// weapon_plasma: the plasma gun, made from the MP5. The
// primary attack fires plasmaballs; the secondary charges
// for 0.75 seconds and fires a plasmaballbig, which costs
// 10 cells. Ammo: "Plasma cell" (ammo_plasma_cell).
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

enum plasma_e
{
	PLASMA_SHOOT1 = 0,
	PLASMA_SHOOT2,
	PLASMA_DEPLOY,
	PLASMA_HOLSTER,
	PLASMA_RELOAD,
	PLASMA_LONGIDLE,
	PLASMA_IDLE1,
};


class CPlasmaGun : public CBasePlayerWeapon
{
public:
	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 4; }
	int GetItemInfo(ItemInfo *p);
	int AddToPlayer( CBasePlayer *pPlayer );

	void PrimaryAttack( void );
	void SecondaryAttack( void );
	BOOL Deploy( void );
	BOOL CanHolster( void );
	void Reload( void );
	void WeaponIdle( void );
	float m_flNextAnimTime;
	int m_iShell;
	float m_flUnused080;	// never used
	float m_flUnused084;
	float m_flUnused088;
	int m_fCharging;		// the secondary attack is charging a big ball
};
LINK_ENTITY_TO_CLASS( weapon_plasma, CPlasmaGun );


void CPlasmaGun::Spawn( )
{
	pev->classname = MAKE_STRING("weapon_plasma");
	Precache( );
	SET_MODEL(ENT(pev), "models/w_plasmagun.mdl");
	m_iId = WEAPON_PLASMA;

	m_iDefaultAmmo = PLASMA_DEFAULT_GIVE;

	FallInit();// get ready to fall down.
}


void CPlasmaGun::Precache( void )
{
	PRECACHE_MODEL("models/v_plasmagun.mdl");
	PRECACHE_MODEL("models/w_plasmagun.mdl");
	PRECACHE_MODEL("models/p_plasmagun.mdl");

	PRECACHE_SOUND("items/9mmclip1.wav");

	PRECACHE_SOUND("buttons/latchunlocked1.wav");
	PRECACHE_SOUND("buttons/latchunlocked2.wav");

	PRECACHE_SOUND("weapons/plasma1.wav");
	PRECACHE_SOUND("weapons/plasma2.wav");
	PRECACHE_SOUND("ambience/particle_suck1.wav");
	PRECACHE_SOUND("ambience/steamburst1.wav");
	PRECACHE_SOUND("steam.wav");
	PRECACHE_SOUND("weapons/plasma_re.wav");

	gpGlobals->plasmaSmallSprite = PRECACHE_MODEL("sprites/plasmasmall.spr");
	gpGlobals->plasmaSprite = PRECACHE_MODEL("sprites/plasma.spr");
	PRECACHE_MODEL("sprites/xbeam3.spr");
	PRECACHE_SOUND("weapons/mortarhit.wav");
}

int CPlasmaGun::GetItemInfo(ItemInfo *p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "Plasma cell";
	p->iMaxAmmo1 = PLASMA_MAX_CARRY;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = PLASMA_MAX_CLIP;
	p->iSlot = 3;
	p->iPosition = 4;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_PLASMA;
	p->iWeight = PLASMA_WEIGHT;

	return 1;
}

int CPlasmaGun::AddToPlayer( CBasePlayer *pPlayer )
{
	if ( CBasePlayerWeapon::AddToPlayer( pPlayer ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgWeapPickup, NULL, pPlayer->pev );
			WRITE_BYTE( m_iId );
		MESSAGE_END();
		return TRUE;
	}
	return FALSE;
}

BOOL CPlasmaGun::Deploy( )
{
	m_fCharging = 0;
	return DefaultDeploy( "models/v_plasmagun.mdl", "models/p_plasmagun.mdl", PLASMA_DEPLOY, "mp5" );
}

BOOL CPlasmaGun::CanHolster( void )
{
	if (m_fCharging)
		return FALSE;

	return TRUE;
}


void CPlasmaGun::PrimaryAttack()
{
	// don't fire underwater
	if (m_pPlayer->pev->waterlevel == 3)
	{
		PlayEmptySound( );
		m_flNextPrimaryAttack = gpGlobals->time + 0.15;
		return;
	}

	if (m_iClip <= 0)
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = gpGlobals->time + 0.15;
		return;
	}

	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;

	m_iClip--;

	// player "shoot" animation
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	SendWeaponAnim( PLASMA_SHOOT1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );

	Vector vecSrc	 = m_pPlayer->GetGunPosition( ) + gpGlobals->v_forward * 21.5 + gpGlobals->v_right * 0.2 + gpGlobals->v_up * -5;
	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "weapons/plasma2.wav", 1, ATTN_NORM, 0, 94 + RANDOM_LONG(0,0xf));

	CPlasmaBall::Shoot( m_pPlayer->pev, vecSrc, vecAiming, RANDOM_LONG(1100,1300), gSkillData.plrDmgPlasma );

	if (!m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		// HEV suit - indicate out of ammo condition
		m_pPlayer->SetSuitUpdate("!HEV_AMO0", FALSE, 0);

	m_flNextPrimaryAttack = m_flNextPrimaryAttack + 0.06;
	if (m_flNextPrimaryAttack < gpGlobals->time)
		m_flNextPrimaryAttack = gpGlobals->time + 0.06;

	m_flTimeWeaponIdle = gpGlobals->time + RANDOM_FLOAT ( 10, 15 );
}


// start charging a big ball; WeaponIdle fires it
void CPlasmaGun::SecondaryAttack( void )
{
	// don't fire underwater
	if (m_pPlayer->pev->waterlevel == 3)
	{
		PlayEmptySound( );
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = gpGlobals->time + 0.15;
		return;
	}

	if (m_iClip < 10)
	{
		PlayEmptySound( );
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = gpGlobals->time + 0.15;
		return;
	}

	EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "ambience/particle_suck1.wav", 1, ATTN_NORM, 0, 94 + RANDOM_LONG(0,0xf));

	m_fCharging = 1;

	m_flNextPrimaryAttack = gpGlobals->time + 0.75 + 1;
	m_flNextSecondaryAttack = gpGlobals->time + 0.75 + 1;
	m_flTimeWeaponIdle = gpGlobals->time + 0.75;

	SendWeaponAnim( PLASMA_SHOOT2 );
}

void CPlasmaGun::Reload( void )
{
	DefaultReload( PLASMA_MAX_CLIP, PLASMA_RELOAD, 1.5 );
}


void CPlasmaGun::WeaponIdle( void )
{
	ResetEmptySound( );

	m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	if (m_flTimeWeaponIdle > gpGlobals->time)
		return;

	if (m_fCharging)
	{
		// fire the big ball
		m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
		m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;

		m_iClip -= 10;

		// player "shoot" animation
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		UTIL_MakeVectors( m_pPlayer->pev->v_angle );

		Vector vecSrc	 = m_pPlayer->GetGunPosition( ) + gpGlobals->v_forward * 5.5 + gpGlobals->v_right * 0 + gpGlobals->v_up * -4;
		Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

		EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "weapons/plasma2.wav", 1, ATTN_NORM, 0, 64 + RANDOM_LONG(0,0xf));

		CPlasmaBallBig::Shoot( m_pPlayer->pev, vecSrc, vecAiming, RANDOM_LONG(1400,1600), gSkillData.plrDmgPlasmaBig );

		if (!m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
			// HEV suit - indicate out of ammo condition
			m_pPlayer->SetSuitUpdate("!HEV_AMO0", FALSE, 0);

		m_fCharging = 0;
	}
	else
	{
		int iAnim;
		switch ( RANDOM_LONG( 0, 1 ) )
		{
		case 0:
			iAnim = PLASMA_LONGIDLE;
			break;

		default:
		case 1:
			iAnim = PLASMA_IDLE1;
			break;
		}

		SendWeaponAnim( iAnim );
	}

	m_flTimeWeaponIdle = gpGlobals->time + RANDOM_FLOAT ( 10, 15 );// how long till we do this again.
}



class CPlasmaCell : public CBasePlayerAmmo
{
	void Spawn( void )
	{
		Precache( );
		SET_MODEL(ENT(pev), "models/w_plasmaclip.mdl");
		CBasePlayerAmmo::Spawn( );
	}
	void Precache( void )
	{
		PRECACHE_MODEL ("models/w_plasmaclip.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	BOOL AddAmmo( CBaseEntity *pOther )
	{
		int bResult = (pOther->GiveAmmo( AMMO_PLASMACELL_GIVE, "Plasma cell", PLASMA_MAX_CARRY) != -1);
		if (bResult)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
		}
		return bResult;
	}
};
LINK_ENTITY_TO_CLASS( ammo_plasma_cell, CPlasmaCell );
