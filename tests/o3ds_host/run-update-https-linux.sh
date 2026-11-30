#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -O2 -I src/platform/ctr tests/o3ds_host/update_https.cc $(pkg-config --cflags --libs libcurl) -o "$tmp/test"
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -keyout "$tmp/key.pem" -out "$tmp/cert.pem" -subj '/CN=localhost' -addext 'subjectAltName=DNS:localhost' >/dev/null 2>&1
python3 - "$tmp" <<'PY'
import http.server, pathlib, ssl, subprocess, sys, threading
root=pathlib.Path(sys.argv[1]); cert=str(root/'cert.pem')
class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path in ('/redirect','/badredirect'):
            self.send_response(302)
            self.send_header('Location','/ok' if self.path=='/redirect' else 'https://example.invalid/')
            body=b'redirect body'
        elif self.path=='/missing':
            self.send_error(404);return
        else:
            self.send_response(200);body=b'hello'
        self.send_header('Content-Length',str(len(body)));self.end_headers();self.wfile.write(body)
    def log_message(self,*args):pass
class Server(http.server.ThreadingHTTPServer):
    def handle_error(self,*args):pass # Clients intentionally reject some handshakes.
server=Server(('127.0.0.1',0),Handler)
ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);ctx.load_cert_chain(cert,str(root/'key.pem'))
server.socket=ctx.wrap_socket(server.socket,server_side=True)
threading.Thread(target=server.serve_forever,daemon=True).start()
base='https://localhost:'+str(server.server_port)
try:
    for path,ca,mode,expect in [('/ok',cert,'ok','hello'),('/redirect',cert,'ok','hello'),('/badredirect',cert,'error','blocked redirect'),('/missing',cert,'error','HTTP 404'),('/ok',cert,'limit','Invalid response size'),('/ok',cert,'cancel','Cancelled'),('/ok','/etc/ssl/certs/ca-certificates.crt','error','certificate')]:
        subprocess.run([str(root/'test'),base,path,ca,mode,expect],check=True)
    subprocess.run([str(root/'test'),base.replace('localhost','127.0.0.1'),'/ok',cert,'error','certificate'],check=True)
finally:server.shutdown();server.server_close()
PY
