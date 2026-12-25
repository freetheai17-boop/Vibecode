#include "../../client.h"

// Use client/pm_shared implementations (avoid pulling com_weapons.h / weapontype conflicts).
float UTIL_SharedRandomFloat(unsigned int seed, float low, float high);
int UTIL_SharedRandomLong(unsigned int seed, int low, int high);
void NormalizeAngles(float *angles);
void VectorAngles(const float *forward, float *angles);

void GetSpreadXY(unsigned int seed, int future, float *vec, bool simulate)
{
	vec[0] = UTIL_SharedRandomFloat(seed + future, -0.5, 0.5) + UTIL_SharedRandomFloat(seed + 1 + future, -0.5, 0.5);
	vec[1] = UTIL_SharedRandomFloat(seed + 2 + future, -0.5, 0.5) + UTIL_SharedRandomFloat(seed + 3 + future, -0.5, 0.5);

	if (!simulate) {
		vec[0] *= g_Local.weapon.m_flSpread;
		vec[1] *= g_Local.weapon.m_flSpread;
	}
	else {
		float m_flAccuracy, m_flSpread;
		Simulate(m_flAccuracy, m_flSpread);
		vec[0] *= m_flSpread;
		vec[1] *= m_flSpread;
	}
}

void GetSpreadOffset(unsigned int seed, int future, float *inangles, float *outangles)
{
	if (cvar.rage_nospread_method == 0)
	{
		double PitchSine, PitchCosine;
		double CosineInput, CosinePitch, PitchInput;
		double ReciprocalYaw_1, ReciprocalYaw_2, UpVal, Yaw_1;

		QAngle QAdjusterAngles, QAngles, QInputAngles, QInputRoll, QNewAngles, QTestAngles, QOldAngles;

		Vector Dir, Forward, Right, Up;
		Vector ReciprocalVector, InputRight, InputRight2;

		Vector Spread;

		Vector UnRotatedPitch, RotatedPitch;

		GetSpreadXY(seed, future, Spread);

		QAngles = (QAngle)0;

		QAngles.AngleVectors(&Forward, &Right, &Up);

		Dir = Forward + (-Spread[0] * Right) + (-Spread[1] * Up);

		Dir.Normalize();

		QAngles.Init(inangles);

		QOldAngles = QAngles;

		QAngles = Dir.ToEulerAngles();

		QAngles.Normalize();

		QAngles.AngleVectors(&Forward, &Right, &Up);

		UpVal = Up[2];

		QAngles = QOldAngles;

		CosineInput = QAngles[0] * (M_PI * 2 / 360);

		CosinePitch = cos(CosineInput);

		if (CosinePitch != 0)
		{
			Yaw_1 = 1 / CosinePitch;
		}
		else
		{
			Yaw_1 = 0;
		}

		Yaw_1 *= Dir[1];

		InputRight[1] = Yaw_1;

		if (Yaw_1 >= 1 || Yaw_1 <= -1)
		{
			InputRight[1] = 1 / Yaw_1;

			InputRight[0] = 0;
		}
		else
		{
			InputRight[0] = sqrt((1 - (InputRight[1] * InputRight[1])));
		}

		InputRight[2] = 0;

		QAdjusterAngles[1] = (RAD2DEG(atan2(InputRight[1], InputRight[0])));

		QAdjusterAngles.Normalize();

		InputRight2[1] = Dir[1];

		if (Dir[1] >= 1 || Dir[1] <= -1)
		{
			InputRight2[1] = 1 / Dir[1];

			InputRight2[0] = 0;
		}
		else
		{
			InputRight2[0] = sqrt((1 - (InputRight2[1] * InputRight2[1])));
		}

		if (InputRight[0] != 0)
		{
			ReciprocalYaw_1 = InputRight[1] / InputRight[0];
		}
		else
		{
			ReciprocalYaw_1 = 0;
		}

		if (InputRight2[0] != 0)
		{
			ReciprocalYaw_2 = InputRight2[1] / InputRight2[0];
		}
		else
		{
			ReciprocalYaw_2 = 0;
		}

		PitchInput = 0;

		if (QAngles[0] != 0)
		{
			if (ReciprocalYaw_1 != 0 && ReciprocalYaw_2 != 0)
			{
				PitchInput = 1;

				if (abs(ReciprocalYaw_1) < abs(ReciprocalYaw_2))
				{
					PitchInput = ReciprocalYaw_1 / ReciprocalYaw_2;
				}
				else if (abs(ReciprocalYaw_2) < abs(ReciprocalYaw_1))
				{
					PitchInput = ReciprocalYaw_2 / ReciprocalYaw_1;
				}
			}
		}
		else
		{
			PitchInput = 1;
		}

		QInputAngles = (QAngle)0;

		if (PitchInput > 1 && PitchInput < -1)
		{
			PitchCosine = PitchInput;
			PitchSine = sqrt(1 - PitchInput * PitchInput);

			UnRotatedPitch[0] = PitchSine;
			UnRotatedPitch[1] = PitchCosine;
			UnRotatedPitch[2] = 0;

			double TempPitch = QAngles[0];

			if (TempPitch < 0)
			{
				TempPitch = -TempPitch;
			}

			TempPitch = ((45 - TempPitch) * 2);

			RotatedPitch.VectorRotate(UnRotatedPitch, QAngle(0, TempPitch, 0));

			if (QAngles[0] < 0)
			{
				QInputAngles[0] = RAD2DEG(atan2(RotatedPitch[1], RotatedPitch[0]));
			}
			else
			{
				QInputAngles[0] = RAD2DEG(atan2(-RotatedPitch[1], RotatedPitch[0]));
			}
		}

		QInputAngles.Normalize();

		QInputAngles.AngleVectors(&Forward, &Right, &Up);

		Dir = Forward + (Spread[0] * Right) + (Spread[1] * Up);

		Dir.Normalize();

		QAdjusterAngles[0] = QAngles[0] + (RAD2DEG(atan2(Dir[2], Dir[0])));

		QAdjusterAngles.Normalize();

		QNewAngles = QOldAngles;

		QNewAngles[0] = QAdjusterAngles[0];
		QNewAngles[1] += QAdjusterAngles[1];
		QNewAngles[2] = 0;

		QNewAngles.Normalize();

		for (unsigned int Iterator = 0; Iterator < 5; Iterator++)
		{
			QNewAngles.AngleVectors(&Forward, &Right, &Up);

			Dir = Forward + (Spread[0] * Right) + (Spread[1] * Up);

			Dir.Normalize();

			QTestAngles = Dir.ToEulerAngles();

			QTestAngles.Normalize();

			QNewAngles[0] += (QAngles[0] - QTestAngles[0]);
			QNewAngles[1] += (QAngles[1] - QTestAngles[1]);

			QNewAngles.Normalize();
		}

		outangles[0] = QNewAngles[0];
		outangles[1] = QNewAngles[1];
		outangles[2] = QNewAngles[2];
	}
	else
	{
		Vector vecForward, vecRight, vecUp, vecDir, vecRandom;

		QAngle QAngles, QNewAngles, QTempAngles;

		GetSpreadXY(seed, future, vecRandom);

		QAngles = inangles;

		QTempAngles = (QAngle)0;

		QTempAngles.AngleVectors(&vecForward, &vecRight, &vecUp);

		vecDir = vecForward + (vecRight * vecRandom[0]) + (vecUp * vecRandom[1]);

		vecDir.Normalize();

		QNewAngles = vecDir.ToEulerAngles();

		QNewAngles[0] -= QAngles[0];

		QNewAngles.Normalize();

		QNewAngles.AngleVectorsTranspose(&vecForward, &vecRight, &vecUp);

		vecDir = vecForward;

		QNewAngles = vecDir.ToEulerAngles(&vecUp);

		QNewAngles.Normalize();

		QNewAngles[1] += QAngles[1];

		QNewAngles.Normalize();

		outangles[0] = QNewAngles[0];
		outangles[1] = QNewAngles[1];
		outangles[2] = 0;
	}
}

float forwardmove, sidemove, upmove;//backup for fixmove
Vector vViewForward, vViewRight, vViewUp, vAimForward, vAimRight, vAimUp;//backup for fixmove

void FixMoveStart(struct usercmd_s *cmd)
{
	forwardmove = cmd->forwardmove;
	sidemove = cmd->sidemove;
	upmove = cmd->upmove;

	if (pmove->movetype == MOVETYPE_WALK)
		g_Engine.pfnAngleVectors(Vector(0.0f, cmd->viewangles.y, 0.0f), vViewForward, vViewRight, vViewUp);
	else
		g_Engine.pfnAngleVectors(cmd->viewangles, vViewForward, vViewRight, vViewUp);
}


void FixMoveEnd(struct usercmd_s *cmd)
{
	NormalizeAngles(cmd->viewangles);

	if (pmove->movetype == MOVETYPE_WALK)
		g_Engine.pfnAngleVectors(Vector(0.0f, cmd->viewangles.y, 0.0f), vAimForward, vAimRight, vAimUp);
	else
		g_Engine.pfnAngleVectors(cmd->viewangles, vAimForward, vAimRight, vAimUp);

	Vector forwardmove_normalized = forwardmove * vViewForward;
	Vector sidemove_normalized = sidemove * vViewRight;
	Vector upmove_normalized = upmove * vViewUp;

	cmd->forwardmove = forwardmove_normalized.Dot(vAimForward) + sidemove_normalized.Dot(vAimForward) + upmove_normalized.Dot(vAimForward);
	cmd->sidemove = forwardmove_normalized.Dot(vAimRight) + sidemove_normalized.Dot(vAimRight) + upmove_normalized.Dot(vAimRight);
	cmd->upmove = forwardmove_normalized.Dot(vAimUp) + sidemove_normalized.Dot(vAimUp) + upmove_normalized.Dot(vAimUp);

	Vector vMove(cmd->forwardmove, cmd->sidemove, cmd->upmove);
	float flSpeed = sqrt(vMove.x * vMove.x + vMove.y * vMove.y), flYaw;
	Vector vecMove, vecRealView(cmd->viewangles);
	VectorAngles(vMove, vecMove);
	flYaw = (cmd->viewangles.y - vecRealView.y + vecMove.y) * M_PI / 180.0;

	cmd->forwardmove = cos(flYaw) * flSpeed;

	if (cmd->viewangles.x >= 90 || cmd->viewangles.x <= -90)
		cmd->forwardmove *= -1;

	cmd->sidemove = sin(flYaw) * flSpeed;
}

void MakeAngle(float *angles, struct usercmd_s *cmd)
{
	FixMoveStart(cmd);

	cmd->viewangles[0] = angles[0];
	cmd->viewangles[1] = angles[1];
	cmd->viewangles[2] = angles[2];

	FixMoveEnd(cmd);
}

void NoSpread(usercmd_s *cmd)
{
	if (IsCurWeaponGun() && cmd->buttons & IN_ATTACK && CanAttack())
	{
		Vector vAngles;
		GetSpreadOffset(g_Local.weapon.random_seed, 1, cmd->viewangles, vAngles);
		g_Local.vNoSpreadAngle = cmd->viewangles - vAngles;

		if (cvar.rage_active && cvar.rage_no_spread)
			MakeAngle(vAngles, cmd);
	}
}