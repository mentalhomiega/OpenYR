# Second report receiver

`worker.mjs` takes the reports the game and the launcher send when the
[first receiver](../../scripts/report_server/README.md) cannot be reached, shows a certificate Windows does not
trust or answers 5xx. It runs as a Cloudflare Worker and posts each zip to a private Discord channel through a webhook.

Ours runs at `https://reports.openyr-game.workers.dev/report`. It has no KV namespace, so its
limit of ten reports an hour is loose (see step 7). The game takes the address from `REPORT_SECOND_URL` in
`code/report/reportupload.h`. No test may send to it: a game that runs a test script has no receiver unless its settings
name one.

| File | Job |
| --- | --- |
| `worker.mjs` | The Worker. One file with no packages. |
| `test_worker.mjs` | The checks: `node --test tools/report-worker/test_worker.mjs`. It needs Node 22 or later. |
| `send_large.py` | Sends one made-up report of the largest size to an address. |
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
| 429 | The address has sent ten reports in this hour. The text starts with `too many reports`. | The same. |
| 503 | The webhook refused the message, gave no answer in 20 seconds or is not set. | Sends it again at the next start. |

- A 429 without that text comes from Cloudflare itself. The game then tries again at the next start.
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
  Cloudflare account, so pick a project name such as `openyr` and not your own. To change it, open **Workers & Pages** and
  press the pencil beside **Subdomain** under **Account details**.

## Setting it up

We followed the steps for Cloudflare on 23 December 2026. Discord's are from memory.

1. In Discord, make a private channel for staff. In its settings open **Integrations**, then **Webhooks**, make a
   webhook and copy its address. Treat the address as a password.
2. Make a free account at `cloudflare.com`. It needs an email address. Turn on two-factor sign-in.
3. Open **Workers & Pages**, choose **Create application**, then **Get started** beside **Start with Hello World!**.
   Name it `reports` and choose **Deploy**. Cloudflare asks for the account's `workers.dev` subdomain the first time.
   The name can be changed later in **Settings**, **General**, **Name**.
4. **Turn Workers Logs off.** Cloudflare turns them on for every new Worker. They record each request with its headers,
   and those can hold the sender's address and the note of the report. Open **Settings**, **Observability**, **Logs**,
   switch them off and choose **Deploy**. Reload the page to check that they stayed off.
5. Choose **Edit Code**, replace everything with the contents of `worker.mjs`, and choose **Deploy**.
6. In the Worker's **Settings**, under **Variables and Secrets**, choose **Add**. A new entry starts as the type
   **Variable**, which anyone with access to the account can read: change it to **Secret** first. Name it
   `DISCORD_WEBHOOK`, give the webhook address as its value and choose **Deploy**. Never put the address in the code or
   in this repository.
7. On the **KV** page choose **Create instance** and name it `report-counts`. In the Worker's **Bindings** tab choose
   **Add binding**, then **KV namespace**, with the variable name `REPORT_COUNTS` and that namespace. It holds one
   number per sender for an hour, under a hash that changes each hour. Without it the limit of ten an hour works only
   within one running copy of the Worker, and Cloudflare can run several.
8. Open `https://reports.<subdomain>.workers.dev/report` in a browser. It must say `send a report with POST`.
9. Send one real report through it before the address goes into a build. Put this in the `[Options]` section of the
   settings file, start a match, choose Report Problem and press Send:

   ```ini
   ReportURL=https://reports.<subdomain>.workers.dev/report
   ```

   The window must say **Sent**, and the zip must be in the channel and open without an error. Remove the line again.
   Then run `python -I tools/report-worker/send_large.py <address>` a few times. It sends a made-up report of nearly
   4 MB, which tests Cloudflare's processor time and Discord's upload limit. It must print `201`.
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

Cloudflare's documentation gives these for the free plan (read on 23 December 2026):

| Limit | Free plan | What follows |
| --- | --- | --- |
| Requests | 100,000 a day, from midnight UTC | The sender then gets Cloudflare's Error 1027. The pages we read do not name its HTTP status. |
| Processor time | 10 ms a request; waiting for Discord does not count | Error 1102 with status 503, so the game tries again. Going over it now and then is allowed. |
| Memory | 128 MB | A request holds the zip about three times, at most 15 MB. |
| Request body | 100 MB | Far over our 5 MB. |
| KV | 100,000 reads and 1,000 writes a day | One of each per report. When the writes run out, the Worker falls back to its own count. |

A 4 MB zip took the Worker 5 to 10 ms a request in Node 24 on our PC, and 11 to 21 ms for the first request. Nearly all
of it is copying the zip; checking its listing takes under 0.1 ms. Building the form by hand was not faster. On
23 December 2026 the live Worker took one zip of 4,161,867 bytes in 2.8 seconds and one report from the game, and both
reached the channel at their full size. That was one try of each. If Cloudflare's metrics show "Exceeded CPU Time
Limits" for most large reports, the free plan is not enough for them.

We have not confirmed:

- Discord's stated upload limit for a webhook, and how many messages a minute it takes. It took the 4 MB zip above;
- what Cloudflare itself records about requests when Workers Logs are off.
