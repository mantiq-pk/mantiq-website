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

	# eBar Legal (mantiq-pk/eBar-legal on Cloudflare Pages) at almantiqhub.com/ebar/, behind the company-admin
	# gate. Slotify's authorize check returns the verified administrator's email and name, which eBar trusts only
	# with the shared secret from ebar-proxy.inc. That file stays on the host and is not in git.
	@ebar_alias {
		host www.almantiqhub.com
		path /ebar /ebar/*
	}
	redir @ebar_alias https://almantiqhub.com{uri} 308

	@ebar_root {
		host almantiqhub.com
		path /ebar
	}
	redir @ebar_root /ebar/ 308

	@ebar {
		host almantiqhub.com
		path /ebar/*
	}
	handle @ebar {
		route {
			# Never let a client supply the identity or proxy headers itself.
			request_header -X-Company-Admin-Email
			request_header -X-Company-Admin-Name
			request_header -X-Ebar-Proxy-Secret
			request_header -X-Ebar-Base
			forward_auth slotify-app:3000 {
				uri /api/company-admin/authorize
				copy_headers X-Company-Admin-Email X-Company-Admin-Name
			}
			header X-Robots-Tag "noindex, nofollow"
			uri strip_prefix /ebar
			reverse_proxy https://ebar-legal.pages.dev {
				header_up Host ebar-legal.pages.dev
				# Forward only eBar's own cookie, never the company-admin session.
				header_up Cookie "ebar={http.request.cookie.ebar}"
				header_up X-Ebar-Base /ebar
				import /etc/caddy/almantiq/company-admin/ebar-proxy.inc
				flush_interval -1
			}
		}
	}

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
