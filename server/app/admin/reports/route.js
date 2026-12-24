import { adminReports } from "../../../lib/api.mjs";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

export async function GET(request) {
  return adminReports(request);
}
