#ifndef _USERMSG_
#define _USERMSG_

namespace Sakura
{
	namespace Message
	{
		namespace User
		{
			extern pfnUserMsgHook pResetHUD;
			extern pfnUserMsgHook pTeamInfo;
			extern pfnUserMsgHook pDeathMsg;
			extern pfnUserMsgHook pScoreAttrib;
			extern pfnUserMsgHook pServerName;
			extern pfnUserMsgHook pSetFOV;
			extern pfnUserMsgHook pMOTD;
			extern pfnUserMsgHook pDamage;

			void UnHook();
			void Hook();
		};
	};
};

#endif
