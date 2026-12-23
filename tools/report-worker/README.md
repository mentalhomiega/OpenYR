# Second report receiver

`worker.mjs` takes the reports the game and the launcher send when the
[first receiver](../../scripts/report_server/README.md) cannot be reached, shows a certificate Windows does not
trust or answers 5xx. It runs as a Cloudflare Worker and posts each zip to a private Discord channel through a webhook.

The game does not use it until its address stands in `REPORT_SECOND_URL` in `code/report/reportupload.h`.

| File | Job |
| --- | --- |
| `worker.mjs` | The Worker. One file with no packages. |
| `test_worker.mjs` | The checks: `node --test tools/report-worker/test_worker.mjs`. It needs Node 22 or later. |
| `serve_local.mjs` | Runs the Worker on 127.0.0.1 with a stand-in webhook, so that a game can send to it. |

## What it does

It answers `POST /report` in the format the first receiver takes: the zip as the body, with
`Content-Type: application/zip`, and a one-line JSON note in the `X-OpenYR-Report` header.

| Answer | When | What the game does |
| --- | --- | --- |
| 201 | Discord has the zip. | Removes the report from its queue. |
| 400 | The note or the zip is not one the game writes, or the kind is unknown. | Keeps the zip in `Reports` and does not send it again. |
| 404, 405, 415 | Another page, method or type. | The same. |
| 413 | The body is over 5 MB. | The same. |
| 429 | The address has sent ten reports in this hour. | The same. |
| 503 | The webhook refused the message, gave no answer in 20 seconds or is not set. | Sends it again at the next start. |

- It reads only the listing of the zip: 1 to 32 files, plain names, only the file types a report holds, at most
  64 MB unpacked. It unpacks nothing, so a zip with a sound listing and damaged data still reaches the channel.
- The message names the kind of report, its id, the build, the number of files and the size, and the match of an
  out-of-sync report. It leaves out every character that could format text or mention someone, and Discord is told to
  notify nobody. What the player typed is in `what-went-wrong.txt` in the zip.
- It stores no report. A game whose answer was lost sends its report again, and the channel then has it twice.
- Its own log lines hold no address and nothing from a report.

## Before you start

- The zips hold player nicknames, details of the PC and sometimes chat text. Make the channel visible to staff only,
  and delete a report once the bug is fixed. Discord stores the zip, and anyone with the webhook address can post in the
  channel.
- The Worker's address is public, because it stands in the game's source. It contains the subdomain you pick for the
  Cloudflare account, so pick a project name such as `openyr` and not your own.

## Setting it up

Menu names are from memory of Cloudflare's and Discord's sites and may have changed.

1. In Discord, make a private channel for staff. In its settings open **Integrations**, then **Webhooks**, make a
   webhook and copy its address. Treat the address as a password.
2. Make a free account at `cloudflare.com`. It needs an email address. Turn on two-factor sign-in.
3. Open **Workers & Pages** and create a Worker from the "Hello World" template. Name it `reports`. Cloudflare asks for
   the account's `workers.dev` subdomain the first time.
4. Choose **Edit code**, replace everything with the contents of `worker.mjs`, and deploy.
5. In the Worker's **Settings**, under **Variables and Secrets**, add `DISCORD_WEBHOOK` with the type **Secret** and
   the webhook address as its value. Never put it in the code or in this repository.
6. Under **Storage & Databases**, then **KV**, create a namespace named `report-counts`. In the Worker's settings add a
   KV binding with the variable name `REPORT_COUNTS` and that namespace. It holds one number per sender for an hour,
   under a hash that changes each hour. Without it the limit of ten an hour works only within one running copy of the
   Worker, and Cloudflare can run several.
7. In the Worker's settings, under **Observability**, turn **Workers Logs** off. They can record each request with its
   headers, which hold the sender's address.
8. Open `https://reports.<subdomain>.workers.dev/report` in a browser. It must say `send a report with POST`.
9. Send one real report through it before the address goes into a build. Put this in the `[Options]` section of the
   settings file, start a match, choose Report Problem and press Send:

   ```ini
   ReportURL=https://reports.<subdomain>.workers.dev/report
   ```

   The window must say **Sent**, and the zip must be in the channel and open without an error. Remove the line again.
10. Set the address in `code/report/reportupload.h`:

    ```cpp
    constexpr char const REPORT_SECOND_URL[] = "https://reports.<subdomain>.workers.dev/report";
    ```

    Builds from then on try it whenever the first receiver fails. Builds already out do not have it. A player can use
    the `ReportURL=` line with them.

To stop it, delete the webhook in Discord. The Worker then answers 503, and the games keep their reports. If the webhook
address leaks, delete that webhook, make another and change the secret.

## Limits

These come from this repository:

- The game's zip is at most 4 MB (`REPORT_MAX_BYTES` in `code/report/reportupload.h`). The Worker takes 5 MB, as the
  first receiver does.
- The game waits up to 30 seconds for each connection step (`SEND_TIMEOUT_MS` in `code/report/reportsend.cpp`).
- Ten reports an hour for each address is the first receiver's limit. The Worker counts by the clock hour, and counts a
  whole IPv6 /64 as one address.

We have not checked these with Cloudflare or Discord. Look them up before relying on the Worker:

- the free plan's requests per day, and what a sender gets when they are used up. The game keeps a report only when it
  gets no answer or 5xx;
- the free plan's processor time per request, against a 4 MB zip that is copied into a form. Step 9 shows it: look for a
  "CPU time exceeded" error in the Worker's metrics;
- the largest request body and the memory of a Worker on the free plan;
- the free plan's KV reads and writes per day. When the writes run out, the Worker falls back to its own count;
- the largest file a Discord webhook takes in a server without boosts, which must be at least 4 MB, and the number of
  messages per minute;
- what Cloudflare itself records about requests when Workers Logs are off.
