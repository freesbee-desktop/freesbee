#!/usr/sbin/dtrace -qZs
/*
 * Startup phases of every freesbee process, in ms since the script started.
 * Start the program under it so the clock starts with it:
 *
 *     dtrace -qZs tools/perf/dtrace/startup.d -c freesbee-calculator
 *
 * -Z: the provider only exists once the program has loaded libFreesbeeUI.
 */
BEGIN
{
	start = timestamp;
}

freesbee*:::startup
{
	printf("%8d.%03d ms  %-22s %s\n", (timestamp - start) / 1000000,
	    ((timestamp - start) / 1000) % 1000, copyinstr(arg0), copyinstr(arg1));
}
