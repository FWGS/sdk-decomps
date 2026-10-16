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
// weapon_vulcan: the 7.68mm minigun. The barrels spin up
// while either attack button is held (flSpin, 0-100) and
// it only fires at speed; the faster they spin, the faster
// it fires. Shares the 7.68mm rounds with the M16.
//=========================================================

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "nodes.h"
#include "player.h"
#include "soundent.h"
#include "gamerules.h"

enum vulcan_e
{
	VULCAN_DRAW = 0,
	VULCAN_HOLSTER,
	VULCAN_SHOOT,
	VULCAN_SPINSLOW,
	VULCAN_SPINMED,
	VULCAN_SPINFAST,
	VULCAN_STOPPED,
};


class CVulcan : public CBasePlayerWeapon
{
public:
	int		Save( CSave &save );
	int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 3; }
	int GetItemInfo(ItemInfo *p);
	int AddToPlayer( CBasePlayer *pPlayer );

	void PrimaryAttack( void );
	void SecondaryAttack( void );
	BOOL Deploy( void );
	BOOL CanHolster( void );
	void Holster( int skiplocal = 0 );
	void WeaponIdle( void );

	void SpinUpdate( void );
	BOOL IsSpinning( void );

	float m_flNextAnimTime;
	int m_iShell;
	float flSpin;			// barrel speed, 0-100
	float m_flSpinTime;		// next SpinUpdate
	float m_flSoundTime;	// next spin sound
};
LINK_ENTITY_TO_CLASS( weapon_vulcan, CVulcan );


TYPEDESCRIPTION	CVulcan::m_SaveData[] =
{
	DEFINE_FIELD( CVulcan, flSpin, FIELD_FLOAT ),
	DEFINE_FIELD( CVulcan, m_flSpinTime, FIELD_TIME ),
	DEFINE_FIELD( CVulcan, m_flSoundTime, FIELD_TIME ),
};
IMPLEMENT_SAVERESTORE( CVulcan, CBasePlayerWeapon );


void CVulcan::Spawn( )
{
	pev->classname = MAKE_STRING("weapon_vulcan");
	Precache( );
	SET_MODEL(ENT(pev), "models/w_768mmVulcan.mdl");
	m_iId = WEAPON_VULCAN;

	m_iDefaultAmmo = VULCAN_DEFAULT_GIVE;

	FallInit();// get ready to fall down.
}


void CVulcan::Precache( void )
{
	PRECACHE_MODEL("models/v_768mmVulcan.mdl");
	PRECACHE_MODEL("models/w_768mmVulcan.mdl");
	PRECACHE_MODEL("models/p_768mmVulcan.mdl");

	m_iShell = PRECACHE_MODEL ("models/shell.mdl");// brass shellTE_MODEL

	PRECACHE_SOUND("items/9mmclip1.wav");

	PRECACHE_SOUND("hassault/hw_spin.wav");
	PRECACHE_SOUND("buttons/button8.wav");

	PRECACHE_SOUND("hassault/hw_shoot1.wav");
	PRECACHE_SOUND("hassault/hw_shoot2.wav");
	PRECACHE_SOUND("hassault/hw_shoot3.wav");
}

int CVulcan::GetItemInfo(ItemInfo *p)
{
	p->pszName = STRING(pev->classname);
	p->pszAmmo1 = "7.68mm";
	p->iMaxAmmo1 = _768MM_MAX_CARRY;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = VULCAN_MAX_CLIP;
	p->iSlot = 2;
	p->iPosition = 4;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_VULCAN;
	p->iWeight = VULCAN_WEIGHT;

	return 1;
}

int CVulcan::AddToPlayer( CBasePlayer *pPlayer )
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

BOOL CVulcan::Deploy( )
{
	flSpin = 0;
	m_flSpinTime = gpGlobals->time;
	m_flSoundTime = gpGlobals->time;
	return DefaultDeploy( "models/v_768mmVulcan.mdl", "models/p_768mmVulcan.mdl", VULCAN_DRAW, "mp5" );
}

BOOL CVulcan::CanHolster( void )
{
	if (flSpin)
		return FALSE;

	return TRUE;
}

void CVulcan::Holster( int skiplocal )
{
	EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "buttons/button8.wav", 1, ATTN_NORM, 0, 200);

	CBasePlayerWeapon::Holster( skiplocal );
}


void CVulcan::PrimaryAttack()
{
	m_flTimeWeaponIdle = gpGlobals->time;

	// don't fire underwater
	if (m_pPlayer->pev->waterlevel == 3)
	{
		m_flNextPrimaryAttack = gpGlobals->time + 0.15;
		return;
	}

	SpinUpdate( );

	if ( IsSpinning( ) )
	{
		if (m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		{
			m_flNextPrimaryAttack = gpGlobals->time + 0.15;
			return;
		}

		m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
		m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;

		// player "shoot" animation
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		SendWeaponAnim( VULCAN_SHOOT );

		Vector vecSrc	 = m_pPlayer->GetGunPosition( );
		Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

		m_pPlayer->FireBullets( 1, vecSrc, vecAiming, VECTOR_CONE_2DEGREES, 8192, BULLET_PLAYER_VULCAN, 2 );

		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] -= 1;

		switch( RANDOM_LONG(0,2) )
		{
		case 0: EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "hassault/hw_shoot1.wav", 1, ATTN_NORM, 0, 90 + RANDOM_LONG(0,20)); break;
		case 1: EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "hassault/hw_shoot2.wav", 1, ATTN_NORM, 0, 90 + RANDOM_LONG(0,20)); break;
		default: EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "hassault/hw_shoot3.wav", 1, ATTN_NORM, 0, 90 + RANDOM_LONG(0,20)); break;
		}

		if (!m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
			// HEV suit - indicate out of ammo condition
			m_pPlayer->SetSuitUpdate("!HEV_AMO0", FALSE, 0);

		m_pPlayer->pev->punchangle.x = m_pPlayer->pev->punchangle.x + RANDOM_FLOAT( -1.25, 1.25 );
		m_pPlayer->pev->punchangle.y = m_pPlayer->pev->punchangle.y + RANDOM_FLOAT( -1, 1 );
	}

	m_flNextPrimaryAttack = m_flNextPrimaryAttack + 0.033 + ( 100 - flSpin ) / 1000.0;
	if (m_flNextPrimaryAttack < gpGlobals->time)
		m_flNextPrimaryAttack = gpGlobals->time + 0.033 + ( 100 - flSpin ) / 1000.0;
}


// spin the barrels without firing
void CVulcan::SecondaryAttack( void )
{
	m_flTimeWeaponIdle = gpGlobals->time;

	// don't fire underwater
	if (m_pPlayer->pev->waterlevel == 3)
	{
		m_flNextPrimaryAttack = gpGlobals->time + 0.15;
		return;
	}

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = gpGlobals->time + 0.033 + ( 100 - flSpin ) / 1000.0;
	if (m_flNextPrimaryAttack < gpGlobals->time)
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = gpGlobals->time + 0.033 + ( 100 - flSpin ) / 1000.0;

	SpinUpdate( );
}


void CVulcan::WeaponIdle( void )
{
	ResetEmptySound( );

	SpinUpdate( );

	if (m_flTimeWeaponIdle > gpGlobals->time)
		return;

	m_flTimeWeaponIdle = gpGlobals->time + RANDOM_FLOAT ( 10, 15 );// how long till we do this again.
}


// every 0.1 seconds: spin up while an attack button is held,
// spin down otherwise, and play the matching animation and sound
void CVulcan::SpinUpdate( void )
{
	if (m_flSpinTime > gpGlobals->time)
		return;

	if (m_flNextPrimaryAttack + 0.25 > gpGlobals->time)
	{
		if (flSpin < 100)
			flSpin += 100.0 / 12;
		if (flSpin > 100)
			flSpin = 100;
	}
	else
	{
		if (flSpin > 0)
		{
			flSpin -= 5.0;
			if (flSpin <= 0)
				EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "buttons/button8.wav", 1, ATTN_NORM, 0, 95);
		}
		if (flSpin < 0)
			flSpin = 0;
	}

	if (flSpin > 95)
		SendWeaponAnim( VULCAN_SPINFAST );
	else if (flSpin > 50)
		SendWeaponAnim( VULCAN_SPINMED );
	else if (flSpin > 0)
		SendWeaponAnim( VULCAN_SPINSLOW );
	else
		SendWeaponAnim( VULCAN_STOPPED );

	if (m_flSoundTime < gpGlobals->time)
	{
		if (flSpin > 0)
			EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON, "hassault/hw_spin.wav", 1, ATTN_NORM, 0, flSpin * 2);
		m_flSoundTime = gpGlobals->time + 0.1;
	}

	m_flSpinTime = m_flSpinTime + 0.1;
	if (m_flSpinTime < gpGlobals->time)
		m_flSpinTime = gpGlobals->time + 0.1;
}


BOOL CVulcan::IsSpinning( void )
{
	return flSpin > 0 ? TRUE : FALSE;
}
