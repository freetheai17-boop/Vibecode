#ifndef SAKURA_COMPAT_MATHLIB_H
#define SAKURA_COMPAT_MATHLIB_H

// Sakura-internal mathlib: vec3_t is the Vector class (GoldSrc cheat layout),
// not float[3]. Placed ahead of common/mathlib.h on the include path.

#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef float vec_t;

#include "../vectors/Vector.h"
#include "../vectors/QAngle.h"

typedef Vector vec3_t;
typedef vec_t vec4_t[4];
typedef vec_t vec5_t[5];

typedef short vec_s_t;
typedef vec_s_t vec3s_t[3];
typedef vec_s_t vec4s_t[4];
typedef vec_s_t vec5s_t[5];

typedef int fixed4_t;
typedef int fixed8_t;
typedef int fixed16_t;

struct mplane_s;

extern float vec3_origin[3];
extern int nanmask;

#define IS_NAN(x) (((*(int *)&(x)) & nanmask) == nanmask)

#ifndef VECTOR_H
#define VECTOR_H
#endif

#define DotProduct(x,y) ((x)[0]*(y)[0]+(x)[1]*(y)[1]+(x)[2]*(y)[2])
#define VectorSubtract(a,b,c) {(c)[0]=(a)[0]-(b)[0];(c)[1]=(a)[1]-(b)[1];(c)[2]=(a)[2]-(b)[2];}
#define VectorAdd(a,b,c) {(c)[0]=(a)[0]+(b)[0];(c)[1]=(a)[1]+(b)[1];(c)[2]=(a)[2]+(b)[2];}
#define VectorCopy(a,b) {(b)[0]=(a)[0];(b)[1]=(a)[1];(b)[2]=(a)[2];}
#define VectorClear(a) {(a)[0]=0.0f;(a)[1]=0.0f;(a)[2]=0.0f;}

inline void VectorMA(const vec3_t &veca, float scale, const vec3_t &vecb, vec3_t &vecc)
{
	vecc[0] = veca[0] + scale * vecb[0];
	vecc[1] = veca[1] + scale * vecb[1];
	vecc[2] = veca[2] + scale * vecb[2];
}

inline int VectorCompare(const vec_t *v1, const vec_t *v2)
{
	return v1[0] == v2[0] && v1[1] == v2[1] && v1[2] == v2[2];
}

inline float Length(const vec_t *v)
{
	return (float)sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

inline void CrossProduct(const vec_t *v1, const vec_t *v2, vec_t *cross)
{
	cross[0] = v1[1] * v2[2] - v1[2] * v2[1];
	cross[1] = v1[2] * v2[0] - v1[0] * v2[2];
	cross[2] = v1[0] * v2[1] - v1[1] * v2[0];
}

inline float VectorNormalize(vec_t *v)
{
	float len = Length(v);
	if (len)
	{
		float il = 1.0f / len;
		v[0] *= il; v[1] *= il; v[2] *= il;
	}
	return len;
}

inline void VectorInverse(vec3_t &v)
{
	v[0] = -v[0]; v[1] = -v[1]; v[2] = -v[2];
}

inline void VectorScale(const vec3_t &in, vec_t scale, vec3_t &out)
{
	out[0] = in[0] * scale;
	out[1] = in[1] * scale;
	out[2] = in[2] * scale;
}

inline int Q_log2(int val)
{
	int answer = 0;
	while (val >>= 1)
		answer++;
	return answer;
}

#endif // SAKURA_COMPAT_MATHLIB_H
