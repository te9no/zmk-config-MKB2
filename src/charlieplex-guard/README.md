# Charlieplex guard

Enabled by the scan-guard snippet on the regular ZeroShift pair. Run `python3 -B src/charlieplex-guard/test_guard.py` for host tests. Hardware wake and power consumption remain unverified.

The reviewed ZMK revisions e5c9b691 and 7687cece use identical activity and
Charlieplex sources. CMake substitutes generated copies after checking both
hashes. Only one scanner and zero composite offsets are supported. Both halves
use the union of the enabled transforms after local offset translation.

The [CLine46 report](https://github.com/takamaru-fpv/zmk_config_CLine46/issues/15)
motivated these checks. RC(5,4) is mapped on all eight halves. The exclusion
mask defaults to zero. Only set a bit in CONFIG_CHARLIEPLEX_WAKE_EXCLUDE after
confirming that drive line electrically. Its keys then lose wake capability.
After normal device suspension, the guard drives the selected lines and arms
nRF SENSE with the interrupt polarity and opposing pull. An active signal or
configuration error resumes devices and defers sleep. Explicit soft-off is separate.

An unchanged set of unmapped active cells lasting two seconds emits a warning
once per episode. Decode the hex bitmap with bit = row * width + column.
Scan every 5 ms after 2 seconds and every 10 ms after 30 seconds. A mapped input restores
normal debounce scheduling at the next scan. That first detection can take up
to one slow interval. Set CONFIG_CHARLIEPLEX_UNUSED_POLL_MS=0 for diagnosis only.

After failed suspend or wake setup, resume devices and return to idle. Retry
after 5, 15, 60 and then 300 seconds using the existing activity worker.
Real activity resets the backoff. Sleep timeouts and wake masks are unchanged.

The regular pair keeps 1200-baud boot entry without USB logging. To investigate
the warning, replace cdc-touch with zmk-usb-logging in a diagnostic build
(or add zmk-usb-logging when the trigger shares the Studio port).
Disconnect USB from both halves and confirm the actual timeout in saved settings.
Measure idle and sleep current, wake each side with keys on different rows,
check first and subsequent inputs, split reconnect and pointer operation.
Repeat with a key held across the timeout and check for spurious wakes.
A quiet log alone cannot establish successful sleep or energy savings.
