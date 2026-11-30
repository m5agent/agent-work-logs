# History rewrite report

One commit repeated a host-specific address in its author, committer and sign-off fields. One historical tree still held an obsolete Atom Echo audio companion. The rewrite replaced the address in those three fields with the repository's predominant GitHub noreply address and removed the historical file. Manifest and index references were preserved, including the upstream source reference in the published manifest.

Before the write, a full Git mirror and all 1,079 LFS objects were verified locally. A fresh mirror was filtered with git-filter-repo 2.47.0. The 44-commit audit compared exact Git blob IDs and modes at every path, allowing only the targeted file removal. It also checked parent relationships, author and committer names and timestamps, and message bytes apart from the approved sign-off substitution. The published tree ID stayed `59d1823219318f6ef4bf2630ab9b8b24152e52fb`. All historical LFS pointers and object IDs matched. A read-only GitHub LFS batch check confirmed download actions for every object.

The main ref was updated with an explicit old-tip lease. No tags required updating. A fresh GitHub clone downloaded the complete LFS inventory before running the archive verifier, Git and LFS integrity checks, and the reachable history audit. GitHub listed no forks or open pull requests. The full mirror is retained for recovery.

GitHub still returned the former commits by direct SHA lookup after the rewrite. GitHub cache purging was not requested or run. Hardware and virtual-device firmware execution were not run for this history-only change. The manifest and segment checks verify the published firmware bytes and layout.
