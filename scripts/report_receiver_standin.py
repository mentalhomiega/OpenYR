# ******************************************************************************
#                                 O P E N  T S
# ******************************************************************************
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
#
# See LICENSE.md for applicable additional terms and warranty disclaimers.
# ******************************************************************************
"""Takes the game's reports on 127.0.0.1 and answers each with one HTTP status, for tests of report sending.

  python -I scripts/report_receiver_standin.py [--port 16700] [--status 200]

Point the game at it with ReportURL=http://127.0.0.1:16700/report. Nothing is stored; each report prints one line.
"""

import argparse
from http.server import BaseHTTPRequestHandler, HTTPServer


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--port', type=int, default=16700)
    parser.add_argument('--status', type=int, default=200, help='200 takes the report, 400 refuses it, 503 asks for a later try')
    args = parser.parse_args()

    class Receiver(BaseHTTPRequestHandler):
        def do_POST(self):
            size = len(self.rfile.read(int(self.headers.get('Content-Length', 0))))
            print('report of %d bytes, note %s, answered %d' % (size, self.headers.get('X-OpenYR-Report'), args.status), flush=True)
            self.send_response(args.status)
            self.send_header('Content-Length', '0')
            self.end_headers()

        def log_message(self, *_):
            pass

    HTTPServer(('127.0.0.1', args.port), Receiver).serve_forever()


if __name__ == '__main__':
    main()
