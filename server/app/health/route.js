import { handle } from "../../lib/api.mjs";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

export async function GET(request) {
  return handle(request, ["health"]);
}
