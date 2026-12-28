# Import inside the existing almantiqhub.com, www.almantiqhub.com site block.
route {
	# Leads CRM (mantiq-pk/leads) at almantiqhub.com/leads/. The app strips the prefix itself and has
	# its own sign-in. assetlinks.json lets its Android app open these pages without a browser bar.
	@leads_alias {
		host www.almantiqhub.com
		path /leads /leads/*
	}
	redir @leads_alias https://almantiqhub.com{uri} 308

	@leads path /leads /leads/* /.well-known/assetlinks.json
	handle @leads {
		reverse_proxy leads-app:3050
	}

	# eBar Legal (mantiq-pk/eBar-legal on Cloudflare Pages) runs at https://ebar.almantiqhub.com. This host only
	# vouches for company administrators: eBar sends them to /ebar/sso with a state value, the company-admin
	# session is checked here, and eBar's /api/sso/begin returns a one-time code to eBar's own domain. eBar trusts
	# the identity headers only with the shared secret from ebar-proxy.inc, which stays on the host, not in git.
	@ebar_alias {
		host www.almantiqhub.com
		path /ebar /ebar/*
	}
	redir @ebar_alias https://almantiqhub.com{uri} 308

	# The admin card and old links: start eBar's sign-in on its own domain.
	@ebar_open {
		host almantiqhub.com
		path /ebar /ebar/
	}
	redir @ebar_open https://ebar.almantiqhub.com/api/sso/start 302

	@ebar_sso {
		host almantiqhub.com
		method GET
		path /ebar/sso
	}
	handle @ebar_sso {
		route {
			# Never let a client supply the identity or proxy headers itself.
			request_header -X-Company-Admin-Email
			request_header -X-Company-Admin-Name
			request_header -X-Ebar-Proxy-Secret
			forward_auth slotify-app:3000 {
				uri /api/company-admin/authorize
				copy_headers X-Company-Admin-Email X-Company-Admin-Name
			}
			header Cache-Control "no-store"
			header X-Robots-Tag "noindex, nofollow"
			rewrite * /api/sso/begin?{query}
			reverse_proxy https://ebar-legal.pages.dev {
				header_up Host ebar-legal.pages.dev
				# eBar needs no cookies here; never forward the company-admin session.
				header_up -Cookie
				import /etc/caddy/almantiq/company-admin/ebar-proxy.inc
			}
		}
	}

	# Anything else under /ebar/ now lives on eBar's domain.
	@ebar_rest {
		host almantiqhub.com
		path /ebar/*
	}
	redir @ebar_rest https://ebar.almantiqhub.com/ 308

	@company_admin_alias {
		host www.almantiqhub.com
		path /admin /admin/ /admin/login /admin/login/
	}
	redir @company_admin_alias https://almantiqhub.com{uri} 308

	@company_admin_login {
		host almantiqhub.com
		path /admin/login /admin/login/
	}
	handle @company_admin_login {
		rewrite * /api/company-admin/login-page
		reverse_proxy slotify-app:3000
	}

	@company_admin_api {
		host almantiqhub.com
		path /api/company-admin/begin /api/company-admin/complete /api/company-admin/login /api/company-admin/google /api/company-admin/logout /api/company-admin/signed-out
	}
	handle @company_admin_api {
		reverse_proxy slotify-app:3000
	}

	@company_admin {
		host almantiqhub.com
		path /admin /admin/
	}
	handle @company_admin {
		header Cache-Control "private, no-store"
		header X-Robots-Tag "noindex, nofollow"
		header Referrer-Policy "same-origin"
		header Content-Security-Policy "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; base-uri 'none'; frame-ancestors 'none'"

		forward_auth slotify-app:3000 {
			uri /api/company-admin/authorize
		}
		rewrite * /index.html
		root * /etc/caddy/almantiq/company-admin
		file_server
	}
}
