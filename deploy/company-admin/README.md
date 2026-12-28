# Company admin on `almantiqhub.com/admin`

The private application catalog is served from the existing Caddy container. It does not require rebuilding the public company website. The live website image should stay in place. The catalog links to the separate ILMA and Slotify platform consoles and the partner program. Product admins still manage memberships, invitations and account recovery in their own consoles. The catalog contains public URLs only.

## Release order

1. Release the Slotify company-admin API and migration 010, after validating the five exact endpoints below. Existing platform administrators use Slotify Google or password sign-in. Slotify itself issues the short-lived grant, so Google's registered origin stays the existing Slotify root origin.
2. Copy `index.html` and `routes.inc` to `~/ilma/config/caddy/almantiq/company-admin/` on the AWS host. The existing Caddy container mounts that tree at `/etc/caddy`. Keep `routes.inc` outside the top-level glob of site definitions.
3. In `~/ilma/config/caddy/almantiq/site.caddy`, add one line inside the existing company site block. Keep the TLS block, public reverse proxy and existing headers:

   ```caddyfile
   import /etc/caddy/almantiq/company-admin/routes.inc
   ```

4. Run `docker exec ilma-caddy-1 caddy validate --config /etc/caddy/Caddyfile`. Reload only after validation succeeds, using `docker exec ilma-caddy-1 caddy reload --config /etc/caddy/Caddyfile`.
5. Check the homepage and both company hostnames. Unauthenticated `/admin` must redirect to the sign-in flow, direct requests for `/admin.html` and `/admin/index.html` must not serve the catalog, and a verified platform admin should see the catalog after the handoff. Sign out and confirm a fresh request requires authentication.

Company host browser endpoints are `/api/company-admin/begin`, `/complete`, `/logout`, and `/signed-out` under the same prefix. `/authorize` is used only as Caddy's upstream authorization check. The Slotify root-only `/api/company-admin/handoff` validates the authority of the originating platform session. Company cookies stay host-only, and removing the product platform administrator role or revoking the originating session cuts off company-console access.

To roll back, remove the single import and reload Caddy. The public website reverse proxy then handles the address again. Existing product accounts and session cookies are preserved.

## Installo

The catalog opens `/installo/#admin`. Caddy checks the current company-admin
session on every Installo request and forwards the verified email and name to
Installo Pages. Business workspaces continue to use their own sign-ins.

The Caddy route imports `company-admin/installo-proxy.inc`, kept outside git
with owner-only permissions. It contains the header directive for
`X-Installo-Proxy-Secret`. Set the matching `INSTALLO_COMPANY_PROXY_SECRET`
in the Installo Pages project before validating and reloading Caddy.
