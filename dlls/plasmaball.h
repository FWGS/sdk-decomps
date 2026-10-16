//=========================================================
// plasmaball, plasmaballbig: the plasma gun's shots (the
// race fires them too). Needs effects.h (CBeam).
//=========================================================
#ifndef PLASMABALL_H
#define PLASMABALL_H

//=========================================================
// plasmaball: the plasma gun's primary shot, a sprite
// with a beam tail that falls slowly
//=========================================================
class CPlasmaBall : public CBaseEntity
{
public:
	int		Save( CSave &save );
	int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	void Spawn( void );
	void EXPORT Touch( CBaseEntity *pOther );
	void EXPORT Animate( void );

	static void Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecDir, float flSpeed, float flDamage );

	CBeam *m_pTail;
};


//=========================================================
// plasmaballbig: the charged shot, with four tails, which
// explodes when it fades out
//=========================================================
class CPlasmaBallBig : public CBaseEntity
{
public:
	int		Save( CSave &save );
	int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	void Spawn( void );
	void EXPORT Touch( CBaseEntity *pOther );
	void EXPORT Animate( void );

	static void Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecDir, float flSpeed, float flDamage );

	CBeam *m_pTail[4];
};

#endif // PLASMABALL_H
