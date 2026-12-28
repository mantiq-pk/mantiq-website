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

## eBar at `ebar.almantiqhub.com`

eBar runs on its own domain, `https://ebar.almantiqhub.com`: a custom domain of the `ebar-legal` Cloudflare Pages project, with a DNS record `CNAME ebar -> ebar-legal.pages.dev` in the almantiqhub.com zone. The catalog's eBar card opens `https://ebar.almantiqhub.com/api/sso/start`. `almantiqhub.com/ebar` redirects there too.

eBar sends the administrator to `almantiqhub.com/ebar/sso` with a state value. Caddy checks the same company-admin session as `/admin` and forwards the request to eBar's `/api/sso/begin` with the administrator's email and name from Slotify's authorize response. eBar answers with a one-time code that only works in the browser that started, on eBar's own domain. eBar creates a platform **Admin** account for an administrator on their first visit. Accounts created this way have no password and work only through this gate. Removing someone's platform administrator access stops new eBar sign-ins immediately.

eBar trusts these headers only with a shared secret. Keep it in `~/ilma/config/caddy/almantiq/company-admin/ebar-proxy.inc` on the host, readable only by its owner, never in git:

```caddyfile
header_up X-Ebar-Proxy-Secret "<secret>"
```

The same value is the `EBAR_PROXY_SECRET` secret of the `ebar-legal` Pages project. To rotate it, run `npx wrangler pages secret put EBAR_PROXY_SECRET --project-name ebar-legal` and redeploy eBar. Then update the file, validate and reload Caddy.
