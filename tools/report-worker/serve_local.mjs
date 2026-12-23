// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors
//
// See LICENSE.md for applicable additional terms and warranty disclaimers.

// Runs worker.mjs under plain Node on 127.0.0.1, with a stand-in for the Discord webhook, so that a game can send to it:
//
//   node tools/report-worker/serve_local.mjs [--port 16710] [--webhook-status 200] [--save <folder>]
//
// Set ReportURL=http://127.0.0.1:16710/report in the game. Each message the webhook gets prints as one line, and --save
// keeps its zip. Nothing leaves this computer.

import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';

import worker from './worker.mjs';

const HOST = '127.0.0.1';

async function readAll(stream) {
  const chunks = [];
  for await (const chunk of stream) {
    chunks.push(chunk);
  }
  return Buffer.concat(chunks);
}

function listen(server, port) {
  return new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen(port, HOST, () => resolve(server.address().port));
  });
}

// Serves the worker over HTTP. X-Test-Address stands in for the sender's address, which Cloudflare fills in.
export async function serveWorker(env, port = 0) {
  const server = http.createServer(async (request, response) => {
    const headers = new Headers();
    for (const [name, value] of Object.entries(request.headers)) {
      headers.set(name, String(value));
    }
    headers.set('CF-Connecting-IP', request.headers['x-test-address'] ?? request.socket.remoteAddress);
    const body = await readAll(request);
    const answer = await worker.fetch(new Request('http://' + HOST + request.url,
      { method: request.method, headers, body: body.length > 0 ? body : undefined }), env);
    response.writeHead(answer.status, Object.fromEntries(answer.headers));
    response.end(Buffer.from(await answer.arrayBuffer()));
  });
  return { server, port: await listen(server, port) };
}

// Stands in for the Discord webhook: hands each message, its attachment and the query to onMessage and answers with the
// status that status() gives.
export async function serveWebhook(status, onMessage, port = 0) {
  const server = http.createServer(async (request, response) => {
    const body = await readAll(request);
    const code = status();
    if (code >= 200 && code <= 299) {
      const form = await new Response(body, { headers: { 'Content-Type': request.headers['content-type'] } }).formData();
      const file = form.get('files[0]');
      onMessage({
        url: request.url,
        payload: JSON.parse(form.get('payload_json')),
        name: file.name,
        zip: Buffer.from(await file.arrayBuffer()),
      });
    }
    response.writeHead(code, { 'Content-Type': 'application/json' });
    response.end('{}');
  });
  return { server, port: await listen(server, port) };
}

async function main() {
  const option = (name, fallback) => {
    const at = process.argv.indexOf(name);
    return at > 0 ? process.argv[at + 1] : fallback;
  };
  const save = option('--save', '');
  const webhook = await serveWebhook(() => Number(option('--webhook-status', '200')), (message) => {
    console.log(JSON.stringify({ ...message.payload, attachment: message.name, bytes: message.zip.length }));
    if (save !== '') {
      fs.mkdirSync(save, { recursive: true });
      fs.writeFileSync(path.join(save, message.name), message.zip);
    }
  });
  const local = await serveWorker({ DISCORD_WEBHOOK: 'http://' + HOST + ':' + webhook.port + '/hook' }, Number(option('--port', '16710')));
  console.log('listening on http://' + HOST + ':' + local.port + '/report');
}

if (import.meta.url === pathToFileURL(process.argv[1] ?? '').href) {
  await main();
}
