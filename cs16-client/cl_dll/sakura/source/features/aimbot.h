#ifndef _AIMBOT_
#define _AIMBOT_

typedef struct
{
	int StudioId; // original studio hitbox index (pre-shield-filter)
	float HitboxFOV;
	Vector Hitbox;
	float HitboxPointsFOV[8];
	Vector HitboxMulti[8];
} playeraimhitbox_t;

typedef struct
{
	int sequence;
	int index;
	char modelname[MAX_MODEL_NAME];
	Vector origin;
	std::deque<playeraimhitbox_t> PlayerAimHitbox;
} playeraim_t;
extern std::deque<playeraim_t> PlayerAim;

typedef struct
{
	int numhitbox;
	char displaymodel[MAX_QPATH];
	char checkmodel[MAX_QPATH];
	int m_iWeaponID;
} playeraimlegit_t;
extern std::deque<playeraimlegit_t> PlayerAimLegit;

namespace Sakura
{
	namespace Aimbot
	{
		extern float m_flCurrentFOV;

		void UTIL_TextureHit(Vector vecSrc, Vector vecEnd, Vector vecDir, int ignore, pmtrace_t& tr);
		int FireBullets(Vector start, Vector end, float flDistance, int iOriginalPenetration, int iBulletType, int iDamage, float flRangeModifier);
		float AngleBetween(const Vector& v1, const Vector& v2);
		bool IsBoxIntersectingRay(const Vector& boxMin, const Vector& boxMax, const Vector& origin, const Vector& delta);

		void Logic(usercmd_s* cmd);
		void Draws();

		// Map studio hitbox id (cvar) -> index in filtered PlayerAimHitbox deque.
		// Returns -1 if Aim has no hitboxes.
		int ResolveHitboxIndex(const playeraim_t& Aim, int studioHitboxId);
	};
};

static BYTE SkeletonHitboxMatrix[12][2] = { {0,1},{1,2},{2,3},{2,4},{4,5},{5,6},{6,7},{1,5},{0,6},{3,7},{7,4},{0,3}, };
extern DWORD dwReactionTime;

extern float m_flCurrentFOV;

void ContinueFire(usercmd_s* cmd);

#endif
