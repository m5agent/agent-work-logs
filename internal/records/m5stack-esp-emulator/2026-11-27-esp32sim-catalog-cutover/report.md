# Resident rollout and rollback

The PR merge and the staged service's source tree matched. On the isolated
qualification endpoint the same package started and stopped four stock guests.
The live cutover drained the old worker after checking for active leases.
It preserved the state directory, inherited the existing arguments apart
from their source and site bindings, and kept the prior launch configuration.

The Device Service served the expected manifest and reported 35 ready
esp32sim board runtimes. The LAN gateway served the expected site configuration
and session page bytes, and its API health check passed. These live HTTP checks
supplement the isolated guest validation.

The rollout directory holds the concrete rollback command, the previous
launch state and the gateway plist backup. The same rollback can be invoked
with the active rollout directory supplied by the operator.

```sh
python3 "$ROLLOUT_DIR/cutover.py" rollback "$ROLLOUT_DIR"
```
