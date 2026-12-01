# CoreMatrix resident rollout

The two Device Service roles and the gateway now use 196e944c1cee43e74e8b607eb3add3dd9491b003-corematrix-device-service-20261201.
CoreMatrix appeared in the 37-device ordinary catalog with esp32sim as its
default. The gateway returned the matching catalog and browser assets. The
actual GitHub watcher catalog function saw CoreMatrix, and a stock session
without a runtime override passed the guest oracle and cleanup.

The review worker and control plane reported ready. The live Tab5 smoke
reached SIM_VERIFIED with submission disabled. The reviewer configuration
matched its baseline and the control plane and managed worker kept their
processes. Historical sessions remained readable, and the review database
passed its integrity check. CoreMatrix review requires model admission
support and qualification.

## Rollback

The release directory contains rollback-command.txt and
review-rollback-command.txt. Run ./rollback-all.sh from that directory after
draining both roles. It restores the previous review worker first, then the
primary and gateway. The directory also has single-role wrappers. Both
roles retain their previous two rollback targets.
