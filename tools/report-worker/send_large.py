# ******************************************************************************
#                                 O P E N  T S
# ******************************************************************************
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
#
# See LICENSE.md for applicable additional terms and warranty disclaimers.
# ******************************************************************************
"""Sends one made-up report of nearly 4 MB, the largest the game sends, and prints the answer.

  python -I tools/report-worker/send_large.py https://reports.<subdomain>.workers.dev/report

It shows whether the Worker's processor time and Discord's upload limit are enough. 201 means the zip is in the channel.
"""

import io
import json
import os
import sys
import time
import urllib.error
import urllib.request
import zipfile

SIZE = 4_190_000


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    packed = io.BytesIO()
    with zipfile.ZipFile(packed, 'w', zipfile.ZIP_DEFLATED) as report:
        report.writestr('debug.log', os.urandom(SIZE))
    now = time.gmtime()
    note = {'format': 1, 'id': time.strftime('%Y%m%d-%H%M%S', now) + '-crash-1-1', 'kind': 'crash', 'commit': 'size-test',
            'time': time.strftime('%Y-%m-%dT%H:%M:%SZ', now)}
    request = urllib.request.Request(sys.argv[1], packed.getvalue(), {
        'Content-Type': 'application/zip', 'X-OpenYR-Report': json.dumps(note), 'User-Agent': 'OpenYR-report-test'})
    try:
        with urllib.request.urlopen(request, timeout=60) as answer:
            print(answer.status, answer.read(500).decode('utf-8', 'replace'))
    except urllib.error.HTTPError as error:
        sys.exit('%d %s' % (error.code, error.read(500).decode('utf-8', 'replace')))


if __name__ == '__main__':
    main()
