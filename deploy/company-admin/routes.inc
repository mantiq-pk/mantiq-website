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

	@installo_alias {
		host www.almantiqhub.com
		path /installo /installo/*
	}
	redir @installo_alias https://almantiqhub.com{uri} 308

	@installo_open {
		host almantiqhub.com
		path /installo
	}
	redir @installo_open "/installo/#admin" 302

	@installo_console {
		host almantiqhub.com
		path /installo/*
	}
	handle @installo_console {
		route {
			request_header -X-Company-Admin-Email
			request_header -X-Company-Admin-Name
			request_header -X-Installo-Proxy-Secret
			forward_auth slotify-app:3000 {
				uri /api/company-admin/authorize
				copy_headers X-Company-Admin-Email X-Company-Admin-Name
			}
			header Cache-Control "private, no-store"
			header X-Robots-Tag "noindex, nofollow"
			uri strip_prefix /installo
			reverse_proxy https://installo-f1x.pages.dev {
				header_up Host installo-f1x.pages.dev
				header_up -Cookie
				header_up -Authorization
				header_down -Set-Cookie
				import /etc/caddy/almantiq/company-admin/installo-proxy.inc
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
