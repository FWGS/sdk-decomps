//=========================================================
// akatiyama_rocket: the probe boss's homing missile
//=========================================================
#ifndef AKATIYAMA_H
#define AKATIYAMA_H

class CAkatiyama : public CGrenade
{
public:
	int		Save( CSave &save );
	int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];
	void Spawn( void );
	void Precache( void );
	void EXPORT FollowThink( void );
	void EXPORT RocketTouch( CBaseEntity *pOther );
	static CAkatiyama *CreateAkatiyama( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner, CBaseEntity *pTarget );

	int m_iTrail;
	Vector m_vecStart;
	Vector m_vecDir;
	CBaseEntity *m_pTarget;	// saved as an EHANDLE (sic)
};

#endif // AKATIYAMA_H
