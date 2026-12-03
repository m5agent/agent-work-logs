# Bounded virtual-device validation

The automated runner converts board inventory entries and parseable matrix
values to guest cases and captures individual invocation markers. The Tough
and PaperS3 pilots each completed 72 attempts, including deliberate invalid
inputs. Each evidence ZIP passed an integrity check. Both sessions stopped
after export. The public summary retains firmware and runtime hashes plus a
sample guest return. It omits raw serial, guest identifiers and service
connections.

Reproduce using the checked-in sweep entry point and a matching official
image and campaign inventory. Supply an isolated Device Service with
program delivery enabled. Run with `--limit 72` and review the serial
markers and candidate output. The inventory is a campaign input.

Full API coverage, functional peripheral oracles, hardware-only behavior
and triage of all generated candidates are outside this bounded pilot.
