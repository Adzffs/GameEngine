"""Bound Linux review subprocesses and preserve their direct output."""
import os
import signal
import subprocess


def run_logged(command, cwd, stream, timeout):
    """Return (exit code, outcome); distinguish real exits from runner failures."""
    if timeout <= 0:
        raise ValueError('Command timeout must be positive')
    try:
        with subprocess.Popen(command, cwd=cwd, stdin=subprocess.DEVNULL,
                              stdout=stream, stderr=subprocess.STDOUT,
                              start_new_session=True) as child:
            try:
                return child.wait(timeout=timeout), 'exited'
            except subprocess.TimeoutExpired:
                # CMake can launch compiler children. Kill the private group,
                # not just the direct process, then reap the direct child.
                try:
                    os.killpg(child.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
                child.wait()
                return 124, 'timeout'
    except OSError as exc:
        stream.write(str(exc).encode('utf-8', errors='replace'))
        return 127, 'launch_error'
