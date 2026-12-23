// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors
//
// See LICENSE.md for applicable additional terms and warranty disclaimers.

// Receives the reports the game and the launcher send, and passes each zip on to a private Discord channel. It runs as a
// Cloudflare Worker and takes the same requests as scripts/report_server/receiver.py. README.md has the steps to set it up.
//
// Settings of the Worker:
//   DISCORD_WEBHOOK  (secret) the webhook address of the channel
//   REPORT_COUNTS    (KV binding, optional) counts the reports of each address across all of Cloudflare's servers
//
// It stores no report and logs neither addresses nor contents. Add no logging of a request here.

const MAX_BODY_BYTES = 5 * 1024 * 1024;
const MAX_NOTE_LENGTH = 2048;
const MAX_FILES = 32;
const MAX_UNPACKED_BYTES = 64 * 1024 * 1024;
const REPORTS_PER_HOUR = 10;
const HOUR_SECONDS = 3600;
// The game waits 30 seconds for an answer, so the webhook gets less.
const WEBHOOK_TIMEOUT_MS = 20000;

const KIND_TITLES = { crash: 'Crash report', hang: 'Freeze report', desync: 'Out-of-sync report', install: 'Install report' };
const ID_PATTERN = /^[0-9]{8}-[0-9]{6}-(crash|hang|desync|install)-[0-9]{1,10}-[0-9]{1,10}$/;
const TIME_PATTERN = /^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$/;
// The files a report can hold (Report_Wanted_File in code/report/reportupload.cpp), with plain names only.
const FILE_PATTERN = /^(minidump\.dmp|[a-z0-9_ -][a-z0-9._ -]{0,123}\.(txt|log|rep))$/i;

// A request that is turned down, with the HTTP status to answer. The game keeps and repeats a report only after a 5xx.
class ReportError extends Error {
  constructor(status, reason) {
    super(reason);
    this.status = status;
  }
}

function answer(status, text, headers = {}) {
  return new Response(text + '\n', { status, headers: { 'Content-Type': 'text/plain; charset=utf-8', ...headers } });
}

// Leaves only characters that cannot format, link or mention anything in Discord.
function plain(text, length) {
  return text.replace(/[^A-Za-z0-9 .:+-]/g, '').slice(0, length);
}

function parseNote(text) {
  if (!text || text.length > MAX_NOTE_LENGTH) {
    throw new ReportError(400, 'no report note, or one that is too long');
  }
  let note;
  try {
    note = JSON.parse(text);
  } catch {
    throw new ReportError(400, 'the report note is not JSON');
  }
  if (note === null || typeof note !== 'object' || note.format !== 1) {
    throw new ReportError(400, 'the report note is not format 1');
  }
  for (const key of ['id', 'kind', 'commit', 'time']) {
    if (typeof note[key] !== 'string') {
      throw new ReportError(400, 'the report note has no ' + key);
    }
  }
  if (!Object.hasOwn(KIND_TITLES, note.kind)) {
    throw new ReportError(400, 'unknown report kind');
  }
  const id = ID_PATTERN.exec(note.id);
  if (id === null || id[1] !== note.kind) {
    throw new ReportError(400, 'bad report id');
  }
  if (!TIME_PATTERN.test(note.time) || note.commit.length > 64) {
    throw new ReportError(400, 'bad time or build in the report note');
  }
  if (note.session !== undefined && (typeof note.session !== 'string' || note.session.length > 256)) {
    throw new ReportError(400, 'bad match in the report note');
  }
  return note;
}

// Reads the body and stops as soon as it passes the limit, whatever length the request named.
async function readBody(request) {
  const chunks = [];
  let size = 0;
  if (request.body !== null) {
    const reader = request.body.getReader();
    for (;;) {
      const { done, value } = await reader.read();
      if (done) {
        break;
      }
      size += value.length;
      if (size > MAX_BODY_BYTES) {
        await reader.cancel();
        throw new ReportError(413, 'too big');
      }
      chunks.push(value);
    }
  }
  const body = new Uint8Array(size);
  let at = 0;
  for (const chunk of chunks) {
    body.set(chunk, at);
    at += chunk.length;
  }
  return body;
}

// Checks the zip's listing and returns the number of files in it. Nothing is unpacked, so a damaged entry with a sound
// listing passes. The game writes entries without gaps, extra fields or comments, so anything else in the file is refused.
export function checkZip(bytes) {
  const damaged = new ReportError(400, 'not a report zip');
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const end = bytes.length - 22;
  if (end < 0 || view.getUint32(end, true) !== 0x06054b50 || view.getUint32(end + 4, true) !== 0 || view.getUint16(end + 20, true) !== 0) {
    throw damaged;
  }
  const count = view.getUint16(end + 10, true);
  const directory = view.getUint32(end + 16, true);
  if (count < 1 || count > MAX_FILES || view.getUint16(end + 8, true) !== count || directory + view.getUint32(end + 12, true) !== end) {
    throw damaged;
  }

  const text = new TextDecoder('latin1');
  const names = new Set();
  let unpacked = 0;
  let at = directory;
  let entry = 0;	// Where the local header of the next file must be.
  for (let index = 0; index < count; index++) {
    if (at + 46 > end || view.getUint32(at, true) !== 0x02014b50) {
      throw damaged;
    }
    const flags = view.getUint16(at + 8, true);
    const method = view.getUint16(at + 10, true);
    const packed = view.getUint32(at + 20, true);
    const size = view.getUint32(at + 24, true);
    const nameLength = view.getUint16(at + 28, true);
    const extras = view.getUint16(at + 30, true) + view.getUint16(at + 32, true);
    if (flags !== 0 || (method !== 0 && method !== 8) || extras !== 0 || view.getUint32(at + 42, true) !== entry || at + 46 + nameLength > end) {
      throw damaged;
    }
    const name = text.decode(bytes.subarray(at + 46, at + 46 + nameLength));
    if (!FILE_PATTERN.test(name) || names.has(name.toLowerCase())) {
      throw new ReportError(400, 'a file that a report does not hold');
    }
    names.add(name.toLowerCase());
    unpacked += size;

    // The local header repeats the method, sizes and name.
    const data = entry + 30 + nameLength;
    if (data + packed > directory || view.getUint32(entry, true) !== 0x04034b50 || view.getUint16(entry + 6, true) !== flags
      || view.getUint16(entry + 8, true) !== method || view.getUint32(entry + 18, true) !== packed || view.getUint32(entry + 22, true) !== size
      || view.getUint16(entry + 26, true) !== nameLength || view.getUint16(entry + 28, true) !== 0
      || text.decode(bytes.subarray(entry + 30, data)) !== name) {
      throw damaged;
    }
    entry = data + packed;
    at += 46 + nameLength;
  }
  if (at !== end || entry !== directory) {
    throw damaged;
  }
  if (unpacked > MAX_UNPACKED_BYTES) {
    throw new ReportError(400, 'unpacks too big');
  }
  return count;
}

// The part of an address that stands for one sender: an IPv6 home line has a whole /64 of addresses.
export function senderOf(address) {
  if (!address.includes(':')) {
    return address;
  }
  const [head, tail] = address.toLowerCase().split('::');
  const groups = head === '' ? [] : head.split(':');
  if (tail !== undefined) {
    const rest = tail === '' ? [] : tail.split(':');
    while (groups.length + rest.length < 8) {
      groups.push('0');
    }
    groups.push(...rest);
  }
  return groups.slice(0, 4).map((group) => group.replace(/^0+(?=.)/, '')).join(':');
}

// This server's own counts of the hour, for a Worker without REPORT_COUNTS. Cloudflare can run several copies and end
// one at any time, so alone it holds back a loop but not a determined sender.
let localHour = 0;
let localCounts = new Map();

// Counts one report of the sender and tells whether it is within the hour's limit. The key is a keyed hash that changes
// each hour, so neither store holds an address.
async function withinLimit(env, address) {
  const hour = Math.floor(Date.now() / 1000 / HOUR_SECONDS);
  const encoder = new TextEncoder();
  const secret = await crypto.subtle.importKey('raw', encoder.encode(env.DISCORD_WEBHOOK), { name: 'HMAC', hash: 'SHA-256' }, false, ['sign']);
  const hash = new Uint8Array(await crypto.subtle.sign('HMAC', secret, encoder.encode(hour + ' ' + senderOf(address))));
  const key = Array.from(hash.subarray(0, 16), (byte) => byte.toString(16).padStart(2, '0')).join('');

  if (hour !== localHour) {
    localHour = hour;
    localCounts = new Map();
  }
  let count = localCounts.get(key) ?? 0;
  if (env.REPORT_COUNTS) {
    try {
      count = Math.max(count, Number(await env.REPORT_COUNTS.get(key)) || 0);
      if (count < REPORTS_PER_HOUR) {
        await env.REPORT_COUNTS.put(key, String(count + 1), { expirationTtl: HOUR_SECONDS });
      }
    } catch {
      // Without the shared count, such as past the day's free writes, this server's own count still holds.
    }
  }
  if (count >= REPORTS_PER_HOUR) {
    return false;
  }
  localCounts.set(key, count + 1);
  return true;
}

function messageFor(note, files, bytes) {
  const title = note.source === 'player' ? 'Problem report' : KIND_TITLES[note.kind];
  const lines = [
    title + ' `' + note.id + '`',
    'Build `' + (plain(note.commit, 64) || 'unknown') + '`, ' + files + (files === 1 ? ' file, ' : ' files, ') + Math.ceil(bytes / 1024) + ' KB',
  ];
  const match = plain(note.session ?? '', 80);
  if (match !== '') {
    lines.push('Match `' + match + '`');
  }
  return lines.join('\n');
}

// Posts the zip to the channel. Any failure is a 503, so that the game keeps the report and tries again later.
async function passOn(env, note, files, body) {
  const form = new FormData();
  form.append('payload_json', JSON.stringify({ content: messageFor(note, files, body.length), allowed_mentions: { parse: [] } }));
  form.append('files[0]', new Blob([body], { type: 'application/zip' }), note.id + '.zip');
  let status = 0;
  try {
    const address = new URL(env.DISCORD_WEBHOOK);
    address.searchParams.set('wait', 'true');	// Discord then answers only once the message is posted.
    const response = await fetch(address, { method: 'POST', body: form, redirect: 'manual', signal: AbortSignal.timeout(WEBHOOK_TIMEOUT_MS) });
    status = response.status;
    await response.body?.cancel();
  } catch {
    // No answer: status stays 0.
  }
  if (status < 200 || status > 299) {
    console.error('the webhook answered ' + status);
    throw new ReportError(503, 'the report could not be passed on, try later');
  }
}

async function receive(request, env) {
  if (new URL(request.url).pathname !== '/report') {
    throw new ReportError(404, 'no such page');
  }
  if (request.method !== 'POST') {
    throw new ReportError(405, 'send a report with POST');
  }
  if (request.headers.get('Content-Type') !== 'application/zip') {
    throw new ReportError(415, 'send application/zip');
  }
  const named = request.headers.get('Content-Length');
  if (named !== null && Number(named) > MAX_BODY_BYTES) {
    throw new ReportError(413, 'too big');
  }
  const note = parseNote(request.headers.get('X-OpenYR-Report'));
  if (!env.DISCORD_WEBHOOK) {
    throw new ReportError(503, 'not set up yet, try later');
  }
  if (!await withinLimit(env, request.headers.get('CF-Connecting-IP') ?? '')) {
    throw new ReportError(429, 'too many reports, try later');
  }
  const body = await readBody(request);
  const files = checkZip(body);
  await passOn(env, note, files, body);
  return answer(201, 'thank you');
}

export default {
  async fetch(request, env) {
    try {
      return await receive(request, env);
    } catch (error) {
      if (error instanceof ReportError) {
        return answer(error.status, error.message, error.status === 405 ? { Allow: 'POST' } : {});
      }
      console.error('the report could not be handled');
      return answer(500, 'something went wrong, try later');
    }
  },
};
