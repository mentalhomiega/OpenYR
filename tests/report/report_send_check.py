# ******************************************************************************
#                                 O P E N  T S
# ******************************************************************************
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
#
# See LICENSE.md for applicable additional terms and warranty disclaimers.
# ******************************************************************************
"""Plays the report window against receivers on 127.0.0.1 and checks where each report ends up.

  python -I tests/report/report_send_check.py --runner <run_autotest.ps1> --bin-dir <copy of bin/Release> --build agentNN
      [--cert <pem>] [--node <node.exe>] [--only <text>] [--out <folder>]

It needs the game's data and is no part of ctest. The copy's Reports and Exceptions folders are emptied before each case.
--cert is a self-signed certificate with its key (openssl req -x509 -newkey rsa:2048 -nodes -subj /CN=127.0.0.1
-keyout key.pem -out cert.pem, then both in one file) for the case of a certificate Windows does not trust. --node runs
the case that sends to tools/report-worker.
"""

import argparse
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile
import zipfile

SOURCE = pathlib.Path(__file__).resolve().parents[2]
STANDIN = SOURCE / 'scripts' / 'report_receiver_standin.py'
WORKER = SOURCE / 'tools' / 'report-worker' / 'serve_local.mjs'
SCRIPTS = SOURCE / 'tests' / 'autotest'
WORDS = 'The tank got stuck'


class Check:
    def __init__(self, args):
        self.args = args
        self.bin = pathlib.Path(args.bin_dir).resolve()
        self.reports = self.bin / 'user' / 'Reports'
        self.pending = self.reports / 'pending'
        self.work = pathlib.Path(tempfile.mkdtemp(prefix='report-check-'))
        self.first, self.second = args.port, args.port + 1
        self.failures = 0

    def expect(self, passed, what):
        print(('  ok    ' if passed else '  FAILED  ') + what, flush=True)
        self.failures += not passed

    def clear(self):
        for folder in (self.reports, self.bin / 'Exceptions', self.work / 'first', self.work / 'second'):
            shutil.rmtree(folder, ignore_errors=True)

    def receiver(self, port, status=200, *extra):
        """A stand-in on one of the two ports, whose zips land in the work folder. It waits, so that Sending can be seen."""
        save = self.work / ('first' if port == self.first else 'second')
        return [sys.executable, '-I', str(STANDIN), '--port', str(port), '--status', str(status), '--save', str(save), '--delay', '1.5', *extra]

    def play(self, name, script, servers=(), menus=False, scheme='http'):
        """Plays one script while the servers run. Returns the game's log lines and what each server printed."""
        running = [subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) for command in servers]
        settings = '[Options]\nReportUpload=ask\nReportURL=%s://127.0.0.1:%d/report,http://127.0.0.1:%d/report' % (scheme, self.first, self.second)
        command = ['powershell.exe', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', self.args.runner, '-Build', self.args.build,
                   '-BinDir', str(self.bin), '-Script', str(script), '-Width', '1280', '-Height', '720', '-Seconds', '100',
                   '-Settings', settings, '-Filter', 'AUTOTEST (text|shown)|UISCRIPT|Report:|Exception']
        if menus:
            command.append('-Menus')
        try:
            result = subprocess.run(command, capture_output=True, text=True, errors='replace')
        finally:
            for server in running:
                server.terminate()
            printed = [server.communicate()[0] for server in running]
        if self.args.out:
            out = pathlib.Path(self.args.out)
            out.mkdir(parents=True, exist_ok=True)
            (out / (name + '.log')).write_text(result.stdout + '\n'.join(printed), encoding='utf-8')
            for shot in (self.bin / 'user' / 'Screenshots').glob('report-*.tga'):
                shutil.move(shot, out / (name + '-' + shot.name))
        return result.stdout, printed

    def texts(self, log, selector):
        """What each "ui text <selector>" step read."""
        mark = 'AUTOTEST text ' + selector + ' '
        return [line.split(mark, 1)[1].strip() for line in log.splitlines() if mark in line]

    def waiting(self):
        return sorted(path.name for path in self.pending.glob('*')) if self.pending.is_dir() else []

    def check_zip(self, folder, words=True):
        zips = sorted((self.work / folder).glob('*.zip'))
        self.expect(len(zips) == 1, 'one zip arrived')
        for path in zips:
            with zipfile.ZipFile(path) as archive:
                names = archive.namelist()
                self.expect(archive.testzip() is None and any(name.lower().endswith(('.log', '.txt')) for name in names), 'the zip is whole: ' + ', '.join(names))
                if words:
                    self.expect(archive.read('what-went-wrong.txt').decode() == WORDS + '\n', "the zip has the player's words")

    def make_crash(self):
        folder = self.bin / 'Exceptions' / 'exception-20261221-120000-1'
        folder.mkdir(parents=True)
        (folder / 'except.txt').write_text('a made-up crash\n')

    def sent(self, log):
        self.expect(self.texts(log, '#status') == ['Sending', 'Sent'], 'the window says Sending, then Sent')
        self.expect(self.waiting() == [], 'nothing waits')

    # The cases.

    def case_first_answers_503(self):
        log, _ = self.play('first-503', SCRIPTS / 'report-problem-send.txt', [self.receiver(self.first, 503), self.receiver(self.second)])
        self.sent(log)
        self.check_zip('second')

    def case_first_is_down(self):
        log, _ = self.play('first-down', SCRIPTS / 'report-problem-send.txt', [self.receiver(self.second)])
        self.sent(log)
        self.check_zip('second')

    def case_first_has_a_bad_certificate(self):
        if not self.args.cert:
            print('  skipped, no --cert')
            return
        log, printed = self.play('first-certificate', SCRIPTS / 'report-problem-send.txt',
                                 [self.receiver(self.first, 200, '--cert', self.args.cert), self.receiver(self.second)], scheme='https')
        self.sent(log)
        self.expect('error 12175' in log, 'the first address failed on its certificate')
        self.expect('report of' not in printed[0], 'the first receiver got no report')
        self.check_zip('second')

    def case_first_refuses(self):
        log, printed = self.play('first-400', SCRIPTS / 'report-problem-send.txt', [self.receiver(self.first, 400), self.receiver(self.second)])
        self.expect(self.texts(log, '#status')[-1:] == ['Could not be sent'], 'the window says it could not be sent')
        self.expect('report of' not in printed[1], 'a refusal is not taken to the second receiver')
        self.expect(self.waiting() == [] and len(list(self.reports.glob('*.zip'))) == 1, 'the zip is kept in Reports and does not wait')

    def case_first_host_is_over_its_limit(self):
        log, _ = self.play('first-429', SCRIPTS / 'report-problem-send.txt',
                           [self.receiver(self.first, 429, '--text', 'error code: 1027'), self.receiver(self.second)])
        self.sent(log)
        self.check_zip('second')

    def case_first_has_too_many(self):
        log, printed = self.play('first-too-many', SCRIPTS / 'report-problem-send.txt',
                                 [self.receiver(self.first, 429, '--text', 'too many reports, try later'), self.receiver(self.second)])
        self.expect(self.texts(log, '#status')[-1:] == ['Could not be sent'], 'the window says it could not be sent')
        self.expect('report of' not in printed[1], "the receiver's own limit is not taken to the second receiver")

    def case_both_fail_and_the_next_start_sends(self):
        log, _ = self.play('both-fail', SCRIPTS / 'report-problem-send.txt', [self.receiver(self.first, 503)])
        self.expect(self.texts(log, '#status') == ['Sending', 'Could not be sent'], 'the window says Sending, then Could not be sent')
        self.expect('AUTOTEST shown copy 1' in log and 'AUTOTEST shown folder 1' in log, 'it offers Copy and Open Folder')
        self.expect([name.rsplit('.', 1)[1] for name in self.waiting()] == ['json', 'tries', 'zip'], 'the report waits')
        shutil.rmtree(self.work / 'first', ignore_errors=True)
        idle = self.work / 'idle.txt'
        idle.write_text('ui waitbutton Multiplayer 60\nui wait 5000\nui quit\n')
        self.play('next-start', idle, [self.receiver(self.second)], menus=True)
        self.expect(self.waiting() == [], 'the next start sent it')
        self.check_zip('second')

    def case_crash_window_closed_while_sending(self):
        self.make_crash()
        log, _ = self.play('crash-sent', SCRIPTS / 'report-send-result.txt', [self.receiver(self.first, 200, '--delay', '5')], menus=True)
        self.expect(self.texts(log, '#status') == ['Sending', 'Sent'], 'the title menu says later that it was sent')
        self.expect('AUTOTEST shown copy 0' in log, 'with nothing left to copy')
        self.check_zip('first', words=False)

    def case_crash_window_closed_and_not_sent(self):
        self.make_crash()
        log, _ = self.play('crash-unsent', SCRIPTS / 'report-send-result.txt', [self.receiver(self.first, 503, '--delay', '5')], menus=True)
        self.expect(self.texts(log, '#status') == ['Sending', 'Could not be sent'], 'the title menu says later that it could not be sent')
        self.expect('AUTOTEST shown copy 1' in log, 'and offers Copy')

    def case_worker_takes_what_the_first_could_not(self):
        if not self.args.node:
            print('  skipped, no --node')
            return
        log, printed = self.play('worker', SCRIPTS / 'report-problem-send.txt', [self.receiver(self.first, 503),
                                 [self.args.node, str(WORKER), '--port', str(self.second), '--save', str(self.work / 'second')]])
        self.sent(log)
        messages = [json.loads(line) for line in printed[1].splitlines() if line.startswith('{')]
        self.expect(len(messages) == 1 and messages[0]['content'].startswith('Problem report `'), 'the webhook got one message')
        self.check_zip('second')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--runner', required=True)
    parser.add_argument('--bin-dir', required=True)
    parser.add_argument('--build', required=True)
    parser.add_argument('--cert')
    parser.add_argument('--node')
    parser.add_argument('--only', default='')
    parser.add_argument('--out')
    parser.add_argument('--port', type=int, default=16700, help='the first of the two ports the receivers use')
    check = Check(parser.parse_args())
    for name in [name for name in dir(check) if name.startswith('case_') and check.args.only in name]:
        print(name[5:].replace('_', ' '), flush=True)
        check.clear()
        getattr(check, name)()
    shutil.rmtree(check.work, ignore_errors=True)
    print('%d check(s) FAILED' % check.failures if check.failures else 'all checks passed')
    return 1 if check.failures else 0


if __name__ == '__main__':
    sys.exit(main())
