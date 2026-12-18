# A local release server for launcher_net_e2e.ps1. It serves one 3 MB file under several names, each
# with a fault: a disconnect part-way, a stall, a redirect to another host name, a refusal, a busy
# server. Every request is appended to a log file as "METHOD path range-or-dash", so the test can see
# the retries and the range requests.
#
# Usage: py -3 -I launcher_net_server.py <port> <request log> <stall seconds> <file for the served bytes>

import http.server
import socketserver
import sys
import threading
import time

PORT = int(sys.argv[1])
LOG = sys.argv[2]
STALL = float(sys.argv[3])
SIZE = 3 * 1024 * 1024
BODY = bytes((index * 7 + (index >> 8)) & 0xFF for index in range(SIZE))
with open(sys.argv[4], "wb") as expected:
	expected.write(BODY)
COUNTS = {}
LOCK = threading.Lock()


def count(path):
	with LOCK:
		COUNTS[path] = COUNTS.get(path, 0) + 1
		return COUNTS[path]


class Handler(http.server.BaseHTTPRequestHandler):
	protocol_version = "HTTP/1.1"

	def log_message(self, *args):
		pass

	def send_whole(self, honour_range=True, cut_at=None, stall_at=None):
		start = 0
		status = 200
		range_header = self.headers.get("Range")
		if honour_range and range_header and range_header.startswith("bytes="):
			start = int(range_header[6:].split("-")[0])
			if start >= SIZE:
				self.send_response(416)
				self.send_header("Content-Range", "bytes */%d" % SIZE)
				self.send_header("Content-Length", "0")
				self.end_headers()
				return
			status = 206
		body = BODY[start:]
		self.send_response(status)
		self.send_header("Content-Type", "application/octet-stream")
		self.send_header("Content-Length", str(len(body)))
		if status == 206:
			self.send_header("Content-Range", "bytes %d-%d/%d" % (start, SIZE - 1, SIZE))
		self.end_headers()
		if cut_at is not None:
			self.wfile.write(body[:cut_at])
			self.wfile.flush()
			self.close_connection = True
			return
		if stall_at is not None:
			self.wfile.write(body[:stall_at])
			self.wfile.flush()
			time.sleep(STALL)
			self.close_connection = True
			return
		self.wfile.write(body)

	def refuse(self, status, text="no"):
		data = text.encode()
		self.send_response(status)
		self.send_header("Content-Length", str(len(data)))
		self.end_headers()
		self.wfile.write(data)

	def do_GET(self):
		path = self.path
		number = count(path.split("?")[0])
		with open(LOG, "a") as log:
			log.write("GET %s %s\n" % (path, self.headers.get("Range", "-")))

		path = path.split("?")[0]
		if path == "/ok.bin":
			self.send_whole()
		elif path == "/feed.json":
			data = b'[{"tag_name":"beta99","draft":false,"prerelease":false,"assets":[]}]'
			self.send_response(200)
			self.send_header("Content-Length", str(len(data)))
			self.end_headers()
			self.wfile.write(data)
		elif path == "/redirect.bin":
			# Another name for the same machine: the failure after it must name this host, not the first.
			self.send_response(302)
			self.send_header("Location", "http://localhost:%d/ok.bin" % PORT)
			self.send_header("Content-Length", "0")
			self.end_headers()
		elif path == "/redirect-dead.bin":
			self.send_response(302)
			self.send_header("Location", "http://localhost:%d/gone.bin" % PORT)
			self.send_header("Content-Length", "0")
			self.end_headers()
		elif path == "/redirect-http.bin":
			self.send_response(302)
			self.send_header("Location", "http://example.invalid/x.bin")
			self.send_header("Content-Length", "0")
			self.end_headers()
		elif path in ("/drop.bin", "/drop2.bin"):
			# The first try is cut after 1 MB; later tries get the rest by range.
			self.send_whole(cut_at=1024 * 1024) if number == 1 else self.send_whole()
		elif path == "/drop-norange.bin":
			# Cut once, then a server that ignores Range and sends the whole file.
			self.send_whole(cut_at=700 * 1024) if number == 1 else self.send_whole(honour_range=False)
		elif path == "/stallcancel.bin":
			# Stalls on every try, so only a cancel ends the download early.
			self.send_whole(stall_at=900 * 1024)
		elif path == "/stall.bin":
			self.send_whole(stall_at=900 * 1024) if number == 1 else self.send_whole()
		elif path == "/reset.bin":
			# The first two tries are closed without an answer.
			if number <= 2:
				self.close_connection = True
				self.connection.close()
			else:
				self.send_whole()
		elif path == "/busy.bin":
			self.refuse(503) if number <= 2 else self.send_whole()
		elif path == "/always503.bin":
			self.refuse(503)
		elif path == "/limit.bin":
			self.refuse(403, "API rate limit exceeded")
		elif path == "/missing.bin":
			self.refuse(404)
		elif path == "/short.bin":
			# Always ends 1 MB short of what it announced.
			self.send_whole(honour_range=False, cut_at=2 * 1024 * 1024)
		else:
			self.refuse(404)


class Server(socketserver.ThreadingMixIn, http.server.HTTPServer):
	daemon_threads = True
	allow_reuse_address = True
	request_queue_size = 32


Server(("127.0.0.1", PORT), Handler).serve_forever()
