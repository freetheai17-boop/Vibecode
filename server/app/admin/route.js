import { adminOk } from "../../lib/api.mjs";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

export async function GET(request) {
  if (!adminOk(request)) {
    return new Response("<p>Admin password required.</p>", {
      status: 401,
      headers: { "content-type": "text/html; charset=utf-8" },
    });
  }
  return new Response(
    "<!doctype html><meta charset=\"utf-8\"><title>Reports</title><body><h1>Reports</h1><p>Request /admin/reports with the admin password in the Authorization header.</p></body>",
    { headers: { "content-type": "text/html; charset=utf-8" } },
  );
}
