#!/usr/sbin/dtrace -qZs
/*
 * Events from the shell and the apps (Probes.event() in QML), with the time
 * until the next frame of that process: how long an action took to reach the
 * screen. Until Ctrl-C:
 *
 *     dtrace -qZs tools/perf/dtrace/events.d
 */
freesbee*:::event
{
	printf("%-22s %s\n", copyinstr(arg0), copyinstr(arg1));
	pending[pid] = timestamp;
	name[pid] = copyinstr(arg1);
}

freesbee*:::frame
/pending[pid]/
{
	@latency[name[pid]] = quantize((timestamp - pending[pid]) / 1000);
	pending[pid] = 0;
}

END
{
	printf("\nFrom event to the next frame (us):\n");
	printa(@latency);
}
