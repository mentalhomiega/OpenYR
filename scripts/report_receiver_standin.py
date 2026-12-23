# ******************************************************************************
#                                 O P E N  T S
# ******************************************************************************
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
#
# See LICENSE.md for applicable additional terms and warranty disclaimers.
# ******************************************************************************
"""Takes the game's reports on 127.0.0.1 and answers each with one HTTP status, for tests of report sending.

  python -I scripts/report_receiver_standin.py [--port 16700] [--status 200] [--text <answer>] [--delay 0] [--save <folder>] [--cert <file>]

Point the game at it with ReportURL=http://127.0.0.1:16700/report, or at two of them with a comma between the addresses.
Each report prints one line. --save keeps the zips. --cert serves HTTPS with a PEM file that holds a certificate and its
key; a self-signed one shows what the game does with a certificate it cannot trust.
"""

import argparse
import json
import pathlib
import ssl
import time
from http.server import BaseHTTPRequestHandler, HTTPServer


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--port', type=int, default=16700)
    parser.add_argument('--status', type=int, default=200, help='200 takes the report, 400 refuses it, 503 asks for a later try')
    parser.add_argument('--text', default='', help='the text of the answer')
    parser.add_argument('--delay', type=float, default=0, help='seconds to wait before the answer')
    parser.add_argument('--save', help='a folder for the zips, each named by its report id')
    parser.add_argument('--cert', help='a PEM file with a certificate and its key: serve HTTPS')
    args = parser.parse_args()

    class Receiver(BaseHTTPRequestHandler):
        def do_POST(self):
            body = self.rfile.read(int(self.headers.get('Content-Length', 0)))
            note = self.headers.get('X-OpenYR-Report')
            if args.save:
                folder = pathlib.Path(args.save)
                folder.mkdir(parents=True, exist_ok=True)
                (folder / (pathlib.PurePath(json.loads(note)['id']).name + '.zip')).write_bytes(body)
            print('report of %d bytes, note %s, answered %d' % (len(body), note, args.status), flush=True)
            time.sleep(args.delay)
            self.send_response(args.status)
            self.send_header('Content-Length', str(len(args.text.encode())))
            self.end_headers()
            self.wfile.write(args.text.encode())

        def log_message(self, *_):
            pass

    server = HTTPServer(('127.0.0.1', args.port), Receiver)
    if args.cert:
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(args.cert)
        server.socket = context.wrap_socket(server.socket, server_side=True, do_handshake_on_connect=False)
    server.serve_forever()


if __name__ == '__main__':
    main()
