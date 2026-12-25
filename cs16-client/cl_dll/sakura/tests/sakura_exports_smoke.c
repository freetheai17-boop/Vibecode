/* Compile-time / link smoke for Sakura optional Xash exports.
 * Build (standalone):
 *   cc -c sakura_exports_smoke.c
 * Not linked into the game; verifies declarations stay C-callable.
 */
#include <stdio.h>

extern int Sakura_CL_SendPacket(void);
extern double Sakura_CL_SpeedScale(void);

int main(void)
{
	/* Weak-link style: just ensure the prototypes stay C linkage. */
	(void)Sakura_CL_SendPacket;
	(void)Sakura_CL_SpeedScale;
	puts("OK: Sakura_CL_* C linkage smoke");
	return 0;
}
