import { handle } from "../../../lib/api.mjs";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

async function go(request, context) {
  const params = await context.params;
  return handle(request, params.path || []);
}

export const GET = go;
export const POST = go;
export const PATCH = go;
export const PUT = go;
export const DELETE = go;
