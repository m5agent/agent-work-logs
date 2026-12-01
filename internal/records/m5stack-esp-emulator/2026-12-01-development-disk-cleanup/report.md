# Development host disk cleanup

The Data volume moved from **50.79 GiB free (88% used)** to
**57.19 GiB free (87% used)**. The free-space change was
6.40 GiB.

| Removed | Size reported by du |
| --- | ---: |
| Pre-rewrite firmware archive backup | 6.70 GiB |
| Finished evaluation targets, candidate states, and scratch directories | 2.38 GiB |
| Superseded native rollout `a70a9088` | 1.12 GiB |
| Three completed development worktrees | 1.26 GiB |

The fresh GitHub clone of firmware archive commit `9803a2ebb182082470cf9bc8485822e93bfd5a8e` passed Git integrity,
Git LFS pull, the archive verifier, and Git LFS integrity. The temporary verification
clone was removed after recording the results.

The retention audit checked open files, running process arguments, and inbound symlinks.
Git ancestry and archived results identified completed evaluation tasks, and
the app-only boot bases worktree's final commit was independently read back
from its remote branch. The three removed worktrees covered CoreS3 Module
LLM IR controls, app-only boot bases, and Cardputer chord input.

The native release `59804044`, rollback releases `429e9a33` and `196e944c`,
and other releases with process or checkout dependencies were retained.
The active browser worktree, its linked fixtures, and worktrees with pending
work or unpublished evidence were retained. An incomplete checkout was
retained because its object database contains commits absent from the
configured checkout. No resident processes were stopped or restarted.
