#include "../../../client.h"

// Portable studio-model hooks for the internal build.
// Upstream used MSVC naked thiscall gates on a scanned vtable; here the host
// routes CStudioModelRenderer::StudioRenderModel through Sakura::Chams::Studio
// and provides oStudioRenderModel / oStudioRenderFinal callbacks.

StudioModelRenderer_d pThis = nullptr;

int (*pStudioDrawModel)(int flags) = nullptr;
int (*pStudioDrawPlayer)(int flags, entity_state_s* pplayer) = nullptr;

static int (*s_origStudioDrawModel)(int flags) = nullptr;
static int (*s_origStudioDrawPlayer)(int flags, entity_state_s* pplayer) = nullptr;

int StudioDrawModel(int flags)
{
	if (s_origStudioDrawModel)
		return s_origStudioDrawModel(flags);
	if (pStudioDrawModel)
		return pStudioDrawModel(flags);
	return 0;
}

int StudioDrawPlayer(int flags, entity_state_s* pplayer)
{
	if (s_origStudioDrawPlayer)
		return s_origStudioDrawPlayer(flags, pplayer);
	if (pStudioDrawPlayer)
		return pStudioDrawPlayer(flags, pplayer);
	return 0;
}

mstudioanim_t StudioGetAnim(model_t* m_pSubModel, mstudioseqdesc_t* pseqdesc)
{
	return oStudioGetAnim(m_pSubModel, pseqdesc);
}

void StudioSetUpTransform(int trivial_accept) { oStudioSetUpTransform(trivial_accept); }
void StudioSetupBones(void) { oStudioSetupBones(); }
void StudioCalcAttachments(void) { oStudioCalcAttachments(); }
void StudioSaveBones(void) { oStudioSaveBones(); }
void StudioMergeBones(model_t* m_pSubModel) { oStudioMergeBones(m_pSubModel); }
float StudioEstimateInterpolant(void) { return oStudioEstimateInterpolant(); }
float StudioEstimateFrame(mstudioseqdesc_t* pseqdesc) { return oStudioEstimateFrame(pseqdesc); }
void StudioFxTransform(cl_entity_t* ent, float transform[3][4]) { oStudioFxTransform(ent, transform); }
void StudioSlerpBones(vec4_t q1[], float pos1[][3], vec4_t q2[], float pos2[][3], float s) { oStudioSlerpBones(q1, pos1, q2, pos2, s); }
void StudioCalcBoneAdj(float dadt, float* adj, const byte* pcontroller1, const byte* pcontroller2, byte mouthopen) { oStudioCalcBoneAdj(dadt, adj, pcontroller1, pcontroller2, mouthopen); }
void StudioCalcBoneQuaterion(int frame, float s, mstudiobone_t* pbone, mstudioanim_t* panim, float* adj, float* q) { oStudioCalcBoneQuaterion(frame, s, pbone, panim, adj, q); }
void StudioCalcBonePosition(int frame, float s, mstudiobone_t* pbone, mstudioanim_t* panim, float* adj, float* pos) { oStudioCalcBonePosition(frame, s, pbone, panim, adj, pos); }
void StudioCalcRotations(float pos[][3], vec4_t* q, mstudioseqdesc_t* pseqdesc, mstudioanim_t* panim, float f) { oStudioCalcRotations(pos, q, pseqdesc, panim, f); }
void StudioRenderModel(void) { oStudioRenderModel(); }
void StudioRenderFinal(void) { oStudioRenderFinal(); }
void StudioRenderFinal_Software(void) { oStudioRenderFinal_Software(); }
void StudioRenderFinal_Hardware(void) { oStudioRenderFinal_Hardware(); }
void StudioPlayerBlend(mstudioseqdesc_t* pseqdesc, int* pBlend, float* pPitch) { oStudioPlayerBlend(pseqdesc, pBlend, pPitch); }
void StudioEstimateGait(entity_state_t* pplayer) { oStudioEstimateGait(pplayer); }
void StudioProcessGait(entity_state_t* pplayer) { oStudioProcessGait(pplayer); }

// Originals are provided by the host (GameStudioModelRenderer) when SAKURA_INTERNAL.
extern "C" void Sakura_Host_StudioRenderModel(void);
extern "C" void Sakura_Host_StudioRenderFinal(void);

void oInit(void) {}
int oStudioDrawModel(int flags) { (void)flags; return 0; }
int oStudioDrawPlayer(int flags, struct entity_state_s* pplayer) { (void)flags; (void)pplayer; return 0; }
mstudioanim_t oStudioGetAnim(model_t* m_pSubModel, mstudioseqdesc_t* pseqdesc)
{
	(void)m_pSubModel;
	(void)pseqdesc;
	mstudioanim_t empty = {};
	return empty;
}
void oStudioSetUpTransform(int trivial_accept) { (void)trivial_accept; }
void oStudioSetupBones(void) {}
void oStudioCalcAttachments(void) {}
void oStudioSaveBones(void) {}
void oStudioMergeBones(model_t* m_pSubModel) { (void)m_pSubModel; }
float oStudioEstimateInterpolant(void) { return 0.f; }
float oStudioEstimateFrame(mstudioseqdesc_t* pseqdesc) { (void)pseqdesc; return 0.f; }
void oStudioFxTransform(cl_entity_t* ent, float transform[3][4]) { (void)ent; (void)transform; }
void oStudioSlerpBones(vec4_t q1[], float pos1[][3], vec4_t q2[], float pos2[][3], float s) { (void)q1; (void)pos1; (void)q2; (void)pos2; (void)s; }
void oStudioCalcBoneAdj(float dadt, float* adj, const byte* pcontroller1, const byte* pcontroller2, byte mouthopen)
{
	(void)dadt; (void)adj; (void)pcontroller1; (void)pcontroller2; (void)mouthopen;
}
void oStudioCalcBoneQuaterion(int frame, float s, mstudiobone_t* pbone, mstudioanim_t* panim, float* adj, float* q)
{
	(void)frame; (void)s; (void)pbone; (void)panim; (void)adj; (void)q;
}
void oStudioCalcBonePosition(int frame, float s, mstudiobone_t* pbone, mstudioanim_t* panim, float* adj, float* pos)
{
	(void)frame; (void)s; (void)pbone; (void)panim; (void)adj; (void)pos;
}
void oStudioCalcRotations(float pos[][3], vec4_t* q, mstudioseqdesc_t* pseqdesc, mstudioanim_t* panim, float f)
{
	(void)pos; (void)q; (void)pseqdesc; (void)panim; (void)f;
}
void oStudioRenderModel(void) { Sakura_Host_StudioRenderModel(); }
void oStudioRenderFinal(void) { Sakura_Host_StudioRenderFinal(); }
void oStudioRenderFinal_Software(void) { Sakura_Host_StudioRenderFinal(); }
void oStudioRenderFinal_Hardware(void) { Sakura_Host_StudioRenderFinal(); }
void oStudioPlayerBlend(mstudioseqdesc_t* pseqdesc, int* pBlend, float* pPitch) { (void)pseqdesc; (void)pBlend; (void)pPitch; }
void oStudioEstimateGait(entity_state_t* pplayer) { (void)pplayer; }
void oStudioProcessGait(entity_state_t* pplayer) { (void)pplayer; }

void Init_Gate(void) {}
void StudioDrawModel_Gate(void) {}
void StudioDrawPlayer_Gate(void) {}
void StudioGetAnim_Gate(void) {}
void StudioSetUpTransform_Gate(void) {}
void StudioSetupBones_Gate(void) {}
void StudioCalcAttachments_Gate(void) {}
void StudioSaveBones_Gate(void) {}
void StudioMergeBones_Gate(void) {}
void StudioEstimateInterpolant_Gate(void) {}
void StudioEstimateFrame_Gate(void) {}
void StudioFxTransform_Gate(void) {}
void StudioSlerpBones_Gate(void) {}
void StudioCalcBoneAdj_Gate(void) {}
void StudioCalcBoneQuaterion_Gate(void) {}
void StudioCalcBonePosition_Gate(void) {}
void StudioCalcRotations_Gate(void) {}
void StudioRenderModel_Gate(void) {}
void StudioRenderFinal_Gate(void) {}
void StudioRenderFinal_Software_Gate(void) {}
void StudioRenderFinal_Hardware_Gate(void) {}
void StudioPlayerBlend_Gate(void) {}
void StudioEstimateGait_Gate(void) {}
void StudioProcessGait_Gate(void) {}

void HookStudiModelRendererFunctions()
{
	if (!g_pInterface)
		return;

	// Wrap the public r_studio_interface entry points (no vtable poke needed).
	if (!s_origStudioDrawModel)
		s_origStudioDrawModel = g_pInterface->StudioDrawModel;
	if (!s_origStudioDrawPlayer)
		s_origStudioDrawPlayer = g_pInterface->StudioDrawPlayer;

	pStudioDrawModel = s_origStudioDrawModel;
	pStudioDrawPlayer = s_origStudioDrawPlayer;
	g_pInterface->StudioDrawModel = StudioDrawModel;
	g_pInterface->StudioDrawPlayer = StudioDrawPlayer;
}
