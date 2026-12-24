/** @type {import('next').NextConfig} */
const nextConfig = {
  serverExternalPackages: ["@electric-sql/pglite", "argon2", "pg"],
  async rewrites() {
    return [
      { source: "/", destination: "/index.html" },
      { source: "/privacy", destination: "/privacy.html" },
      { source: "/changelog", destination: "/changelog.html" },
      { source: "/ru", destination: "/ru/index.html" },
      { source: "/ru/", destination: "/ru/index.html" },
      { source: "/ru/privacy", destination: "/ru/privacy.html" },
      { source: "/ru/changelog", destination: "/ru/changelog.html" },
    ];
  },
};

export default nextConfig;
