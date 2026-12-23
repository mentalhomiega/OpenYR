// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors
//
// See LICENSE.md for applicable additional terms and warranty disclaimers.

// Checks worker.mjs over HTTP on 127.0.0.1 against a stand-in webhook. It needs Node 22 or later and nothing else:
//
//   node --test tools/report-worker/test_worker.mjs

import assert from 'node:assert/strict';
import { after, before, beforeEach, test } from 'node:test';
import zlib from 'node:zlib';

import worker, { checkZip, senderOf } from './worker.mjs';
import { serveWebhook, serveWorker } from './serve_local.mjs';

const WEBHOOK_PATH = '/api/webhooks/1/secret-token';
let webhook;
let local;
let webhookStatus;
let messages;
let env;
let sender = 0;

// Builds a zip as Report_Build_Zip in code/report/reportupload.cpp does.
function makeZip(files) {
  const entries = [];
  const central = [];
  let offset = 0;
  for (const [name, content] of files) {
    const data = Buffer.from(content);
    const deflated = zlib.deflateRawSync(data);
    const method = deflated.length < data.length ? 8 : 0;
    const body = method === 8 ? deflated : data;
    const fields = Buffer.alloc(22);
    fields.writeUInt16LE(method, 0);
    fields.writeUInt32LE(zlib.crc32(data), 6);
    fields.writeUInt32LE(body.length, 10);
    fields.writeUInt32LE(data.length, 14);
    fields.writeUInt16LE(Buffer.byteLength(name), 18);
    const localHead = Buffer.from([0x50, 0x4b, 3, 4, 20, 0, 0, 0]);
    const centralHead = Buffer.from([0x50, 0x4b, 1, 2, 20, 0, 20, 0, 0, 0]);
    const centralTail = Buffer.alloc(14);
    centralTail.writeUInt32LE(offset, 10);
    entries.push(localHead, fields, Buffer.from(name), body);
    central.push(centralHead, fields, centralTail, Buffer.from(name));
    offset += 30 + Buffer.byteLength(name) + body.length;
  }
  const directory = Buffer.concat(central);
  const end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0);
  end.writeUInt16LE(files.length, 8);
  end.writeUInt16LE(files.length, 10);
  end.writeUInt32LE(directory.length, 12);
  end.writeUInt32LE(offset, 16);
  return Buffer.concat([...entries, directory, end]);
}

const LOGS = [['DEBUG_1.LOG', 'a line of the log\n'.repeat(200)], ['except.txt', 'x']];

function noteFor(kind, extra = {}) {
  return { format: 1, id: '20261024-010203-' + kind + '-4242-1', kind, commit: '6d60b4a9c0ffee', time: '2026-10-24T01:02:03Z', ...extra };
}

// Sends one report, each from an address of its own unless one is given.
async function send({ note = noteFor('crash'), zip = makeZip(LOGS), method = 'POST', path = '/report', type = 'application/zip', address } = {}) {
  const response = await fetch('http://127.0.0.1:' + local.port + path, {
    method,
    headers: { 'Content-Type': type, 'X-OpenYR-Report': typeof note === 'string' ? note : JSON.stringify(note), 'X-Test-Address': address ?? '10.0.0.' + ++sender },
    body: method === 'POST' ? zip : undefined,
  });
  await response.text();
  return response.status;
}

before(async () => {
  webhook = await serveWebhook(() => webhookStatus, (message) => messages.push(message));
  env = { DISCORD_WEBHOOK: 'http://127.0.0.1:' + webhook.port + WEBHOOK_PATH };
  local = await serveWorker(env);
});

beforeEach(() => {
  webhookStatus = 200;
  messages = [];
  delete env.REPORT_COUNTS;
});

after(() => {
  webhook.server.close();
  local.server.close();
});

test('a good report of each kind is passed on unchanged', async () => {
  const titles = { crash: 'Crash report', hang: 'Freeze report', desync: 'Out-of-sync report', install: 'Install report' };
  for (const [kind, title] of Object.entries(titles)) {
    const zip = makeZip(LOGS);
    const extra = kind === 'desync' ? { session: '1a2b3c4d seed 00c0ffee' } : {};
    assert.equal(await send({ note: noteFor(kind, extra), zip }), 201);
    const message = messages.pop();
    assert.ok(message.payload.content.startsWith(title + ' `20261024-010203-' + kind + '-4242-1`\nBuild `6d60b4a9c0ffee`, 2 files, 1 KB'));
    assert.equal(message.payload.content.includes('\nMatch `1a2b3c4d seed 00c0ffee`'), kind === 'desync');
    assert.deepEqual(message.payload.allowed_mentions, { parse: [] });
    assert.equal(message.name, '20261024-010203-' + kind + '-4242-1.zip');
    assert.ok(message.zip.equals(zip));
    assert.equal(message.url, WEBHOOK_PATH + '?wait=true');
  }
});

test('a report from Report Problem says so', async () => {
  assert.equal(await send({ note: noteFor('crash', { source: 'player' }), zip: makeZip([['what-went-wrong.txt', '@everyone **hi**'], ...LOGS]) }), 201);
  assert.ok(messages[0].payload.content.startsWith('Problem report `'));
  assert.ok(!messages[0].payload.content.includes('everyone'));
});

test('text in the note cannot ping or format', async () => {
  const note = noteFor('desync', { commit: '`@everyone` <@123> **b** _i_', session: '@here `x` [a](http://b.example) ||s||\n# big' });
  assert.equal(await send({ note }), 201);
  const { content } = messages[0].payload;
  assert.equal(content.split('\n').length, 3);
  assert.equal(content.split('`').length, 7);
  assert.doesNotMatch(content.replaceAll('`', ''), /[@<>*_~|[\]()#\\/]/);
});

test('a wrong method, path or type is refused', async () => {
  assert.equal(await send({ method: 'GET' }), 405);
  assert.equal(await send({ method: 'PUT' }), 405);
  assert.equal(await send({ path: '/' }), 404);
  assert.equal(await send({ type: 'text/plain' }), 415);
  assert.equal(messages.length, 0);
});

test('a bad note is refused', async () => {
  const bad = [
    '', '{', 'null', '[]', 'x'.repeat(3000),
    noteFor('crash', { format: 2 }),
    noteFor('virus'),
    noteFor('toString'),
    noteFor('crash', { kind: 'hang' }),
    noteFor('crash', { id: '../../etc' }),
    noteFor('crash', { id: 5 }),
    noteFor('crash', { time: 'now' }),
    noteFor('crash', { commit: 'x'.repeat(65) }),
    noteFor('crash', { session: 7 }),
    noteFor('crash', { session: 'x'.repeat(257) }),
  ];
  for (const note of bad) {
    assert.equal(await send({ note }), 400, JSON.stringify(note));
  }
  assert.equal(messages.length, 0);
});

test('a report over 5 MB is refused, whatever length it names', async () => {
  const limit = 5 * 1024 * 1024;
  assert.equal(await send({ zip: Buffer.alloc(limit + 1) }), 413);

  let pulled = 0;
  const stream = new ReadableStream({
    pull(controller) {
      pulled++;
      controller.enqueue(new Uint8Array(1024 * 1024));
    },
  });
  const request = new Request('http://127.0.0.1/report', {
    method: 'POST', body: stream, duplex: 'half',
    headers: { 'Content-Type': 'application/zip', 'X-OpenYR-Report': JSON.stringify(noteFor('crash')), 'CF-Connecting-IP': '10.9.9.9' },
  });
  assert.equal((await worker.fetch(request, env)).status, 413);
  assert.ok(pulled < 10, 'the rest of the body is not read');
  assert.equal(messages.length, 0);
});

test('a report of nearly 5 MB is taken', async () => {
  const noise = Buffer.from(Array.from({ length: 1024 * 1024 }, () => Math.random() * 256));
  const zip = makeZip([1, 2, 3, 4].map((number) => ['part' + number + '.log', noise]));
  assert.ok(zip.length > 4 * 1024 * 1024 && zip.length < 5 * 1024 * 1024);
  assert.equal(await send({ zip }), 201);
  assert.ok(messages[0].zip.equals(zip));
});

test('a file that is not a report zip is refused', async () => {
  const good = makeZip(LOGS);
  const change = (at, value) => {
    const zip = Buffer.from(good);
    zip[at < 0 ? zip.length + at : at] = value;
    return zip;
  };
  const directory = good.readUInt32LE(good.length - 6);
  const bad = {
    'empty': Buffer.alloc(0),
    'no zip': Buffer.from('MZ this is a program, not a zip file at all'),
    'cut short': good.subarray(0, good.length - 30),
    'bytes in front': Buffer.concat([Buffer.from('MZ'), good]),
    'bytes behind': Buffer.concat([good, Buffer.from('x')]),
    'no files': makeZip([]),
    'too many files': makeZip(Array.from({ length: 33 }, (_, index) => [index + '.log', 'x'])),
    'a wrong count': change(-14, 1),
    'a damaged listing': change(directory, 0),
    'a damaged local header': change(0, 0),
    'a name that differs': change(30, 88),
    'encrypted': change(directory + 8, 1),
    'another method': change(directory + 10, 12),
    'a path': makeZip([['../a.log', 'x']]),
    'a folder': makeZip([['a/b.log', 'x']]),
    'a hidden file': makeZip([['.log', 'x']]),
    'a program': makeZip([['run.exe', 'x']]),
    'a full dump': makeZip([['fulldump.dmp', 'x']]),
    'the same name twice': makeZip([['a.log', 'x'], ['A.LOG', 'y']]),
    'unpacks too big': makeZip([['a.log', Buffer.alloc(33 << 20)], ['b.log', Buffer.alloc(33 << 20)]]),
  };
  for (const [name, zip] of Object.entries(bad)) {
    assert.equal(await send({ zip }), 400, name);
  }
  assert.equal(messages.length, 0);
});

test('no damaged zip makes the check fail with anything but a refusal', () => {
  const good = makeZip(LOGS);
  for (let at = 0; at < good.length; at++) {
    for (const value of [0, 0xff]) {
      const zip = Buffer.from(good);
      zip[at] = value;
      try {
        checkZip(zip);
      } catch (error) {
        assert.equal(error.status, 400, 'byte ' + at);
      }
    }
  }
});

test('an address can send ten reports an hour', async () => {
  for (let index = 0; index < 10; index++) {
    assert.equal(await send({ address: '10.1.1.1' }), 201);
  }
  assert.equal(await send({ address: '10.1.1.1' }), 429);
  assert.equal(await send({ address: '10.1.1.2' }), 201, 'another address is not held back');
});

test('the shared count holds across servers and stores no address', async () => {
  const stored = new Map();
  env.REPORT_COUNTS = {
    get: async (key) => stored.get(key)?.value ?? null,
    put: async (key, value, options) => stored.set(key, { value, options }),
  };
  assert.equal(await send({ address: '10.2.2.2' }), 201);
  const [[key, entry]] = stored;
  assert.match(key, /^[0-9a-f]{32}$/);
  assert.deepEqual(entry, { value: '1', options: { expirationTtl: 3600 } });
  stored.set(key, { value: '10' });
  assert.equal(await send({ address: '10.2.2.2' }), 429, 'ten reports that another server took count here');

  env.REPORT_COUNTS = { get: async () => { throw new Error('down'); }, put: async () => {} };
  assert.equal(await send({ address: '10.2.2.3' }), 201, 'a store that fails does not stop reports');
});

test('an IPv6 line counts as one sender', () => {
  assert.equal(senderOf('192.0.2.7'), '192.0.2.7');
  assert.equal(senderOf('2001:db8:1:2:3:4:5:6'), '2001:db8:1:2');
  assert.equal(senderOf('2001:0DB8:1:2::9'), '2001:db8:1:2');
  assert.equal(senderOf('2001:db8::1'), '2001:db8:0:0');
  assert.equal(senderOf('::1'), '0:0:0:0');
});

test('a webhook that fails or is missing answers 5xx, so the game keeps the report', async () => {
  for (const status of [400, 404, 413, 429, 500, 302]) {
    webhookStatus = status;
    assert.equal(await send(), 503, 'webhook status ' + status);
  }
  const address = env.DISCORD_WEBHOOK;
  env.DISCORD_WEBHOOK = 'http://127.0.0.1:1/hook';
  assert.equal(await send(), 503, 'no webhook server');
  env.DISCORD_WEBHOOK = 'not an address';
  assert.equal(await send(), 503, 'a webhook address that is none');
  delete env.DISCORD_WEBHOOK;
  assert.equal(await send(), 503, 'no webhook set');
  env.DISCORD_WEBHOOK = address;
});

test('nothing about a sender or a report is logged', async () => {
  const lines = [];
  const kept = {};
  for (const name of ['log', 'info', 'warn', 'error', 'debug']) {
    kept[name] = console[name];
    console[name] = (...words) => lines.push(words.join(' '));
  }
  try {
    await send({ address: '10.3.3.3' });
    await send({ zip: Buffer.from('broken'), address: '10.3.3.3' });
    webhookStatus = 500;
    await send({ address: '10.3.3.3' });
  } finally {
    Object.assign(console, kept);
  }
  assert.deepEqual(lines, ['the webhook answered 500']);
});
