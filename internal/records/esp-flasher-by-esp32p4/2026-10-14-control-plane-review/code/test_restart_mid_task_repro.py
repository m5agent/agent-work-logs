"""Isolated check: a node restart must reconcile task-owned commands.

History: written on 2026-10-14 to reproduce F1 (the task stayed non-terminal and the
node stayed busy). After fix 8bd4d4a the same scenario must end with the task
failed and the node allocatable again, which is what this file now asserts.

Run from the center_server checkout (repo @ 35a2efd):

    .venv/bin/python -m pytest <this file> -s -q

The test reuses the repository's own unittest fixture, so it runs entirely against
a temporary data directory and never touches the live control plane.
"""

from __future__ import annotations

import sys
from pathlib import Path

# Point CENTER_REPO at the center_server checkout before running, e.g.
#   CENTER_REPO=/path/to/center_server .venv/bin/python -m pytest this_file.py -s -q
import os

REPO = Path(os.environ.get("CENTER_REPO", Path.cwd())).resolve()
if not (REPO / "tests" / "test_control_plane.py").is_file():
    raise SystemExit("set CENTER_REPO to the center_server checkout root")
sys.path.insert(0, str(REPO))

from tests.test_control_plane import ControlPlaneTest  # noqa: E402
from center_server import main as api  # noqa: E402


class RestartMidTaskRepro(ControlPlaneTest):
    def test_task_owned_command_survives_node_restart(self) -> None:
        node = "repro-restart-task"
        self.register_version(node, "0.2.10", "boot-A")
        task = self.create_flash_task(node)
        commands = api.store.list_commands_for_task(task.task_id)
        assert [c["state"] for c in commands] == ["pending"]
        assert api.store.get_node(node)["node_state"] == "busy"

        # The P4 reboots in the middle of the task: same node_id, new boot_id.
        self.register_version(node, "0.2.10", "boot-B")

        reloaded = api.store.get_task(task.task_id)
        node_after = api.store.get_node(node)
        commands_after = api.store.list_commands_for_task(task.task_id)
        availability = api.store.node_availability(node)

        # Fixed behaviour (8bd4d4a): restart reconciliation fails the task-owned
        # command, fails the task and frees the node again.
        assert reloaded["state"] == "failed"
        assert reloaded["error_code"] == "node_restarted"
        assert reloaded["finished_at"] is not None
        assert commands_after[0]["state"] == "failed"
        assert commands_after[0]["error"]["code"] == "node_restarted"
        assert node_after["current_task_id"] is None
        assert availability["allocatable"] is True

    def test_taskless_command_is_reconciled_by_same_restart(self) -> None:
        node = "repro-restart-taskless"
        self.register_version(node, "0.2.10", "boot-C")
        command = api.store.create_command(
            node, "repl_exec", {"code": "print('x')", "timeout_ms": 5000}
        )
        api.store.next_command_for_node(node)
        api.store.update_command_ack(node, command["cmd_id"], True, None)

        self.register_version(node, "0.2.10", "boot-D")

        reconciled = api.store.get_command(command["cmd_id"])
        # Control group: taskless commands ARE failed on a boot_id change.
        assert reconciled["state"] == "failed"
