# Waveshare Spooly Direct v0.24.1-ha.11 — connection diagnostics

The ha.10 user log showed ESP_ERR_HTTP_CONNECT with ESP-TLS error 32774
(0x8006: timeout establishing a connection), no HTTP request sent, and no
certificate error. Wi-Fi DHCP and DNS had succeeded. This does not establish
whether the TCP connection or TLS setup timed out, and is not a report of
invalid credentials. A read-only or invalid key would first require a
successful HTTPS connection to return an HTTP error.

## Changes from ha.10

- Removed the periodic background RGB DMA restart. Keep targeted recovery
  after large redraws at a quiet display boundary, only after a successful
  first Spooly snapshot and when no polling/assignment worker is busy.
  This isolates the new frequent recovery operation as a possible source of
  interference, without changing the 14 MHz timing.
- After an ESP-TLS connection timeout with no HTTP request transmitted, run
  a short plain TCP connection diagnostic to the resolved Spooly address on
  port 443. Send no request body, headers, API key or other credentials.
  Close that diagnostic socket immediately and log CONNECTED or FAILED,
  elapsed time, Wi-Fi RSSI and gateway. Run at most once per two minutes.
- Pace automatic polls for at least 15 seconds after an unsuccessful
  connection, instead of immediately starting another automatic poll.
- Keep the existing verified TLS CA bundle, hostname checks, native HTTP
  session and request logic, and ha.10's inventory assignment UI.
  No printer commands, write retries or TLS security downgrades were added.

## Testing

Upload the application binary through the Waveshare OTA page; retain the
existing Wi-Fi and API key. If the panel still times out, send the line
beginning "Spooly diagnostic TCP" and the lines around it. The short raw TCP
connection test helps distinguish network reachability from TLS/HTTPS
establishment; a successful raw TCP connection does not prove that a TLS
handshake will work.

Compare ha.9 on the same network and key if needed. If both versions fail,
also test curl without credentials from a computer on the same SSID:
curl -sS -o /dev/null --connect-timeout 10 --max-time 20 -w 'HTTP %{http_code}\n' https://spooly.eu/api/v1/me
An HTTP 401/403 is expected without credentials and confirms that computer
can reach the HTTPS endpoint. HTTP 000 indicates no HTTP response. This is
a separate client test, not proof of the panel's network connectivity.

Compiled for waveshare-s3-lcd7. The physical panel and live user network
were not accessible from the build environment; the mitigation and
diagnostic still need a real-device test. See ASSIGNMENT-RELEASE.md for
the ha.10 assignment features and safety behavior; its periodic display
restart description is superseded by this note.
