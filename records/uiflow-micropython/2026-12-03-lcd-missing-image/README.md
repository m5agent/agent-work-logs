# UIFlow2 LCD missing image path

Existing virtual-device serial records show all four image methods returned None on AtomS3 and AtomS3R with a missing path. The source review identified the firmware bindings responsible for publishing the return value.

- [Report and reproduction](report.md)
- [Execution record](run.json)

Physical hardware, a fresh virtual-device run, and a firmware fix were outside this evidence.
