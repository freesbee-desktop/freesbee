#!/usr/sbin/dtrace -qZs
/*
 * Frame times per window, every freesbee process, until Ctrl-C:
 *
 *     dtrace -qZs tools/perf/dtrace/frames.d
 *
 * A frame over 25 ms (one and a half 60 Hz frames) counts as dropped. Qt only
 * draws when something changes, so a long interval at the end of an idle spell
 * is the idle time, not a slow frame: read the histogram during an animation.
 */
freesbee*:::frame
/arg2 > 0/
{
	this->key = strjoin(copyinstr(arg0), strjoin(" / ", copyinstr(arg1)));
	@ms[this->key] = quantize(arg2 / 1000000);
	@frames[this->key] = count();
}

freesbee*:::frame
/arg2 > 25000000/
{
	@dropped[strjoin(copyinstr(arg0), strjoin(" / ", copyinstr(arg1)))] = count();
}

END
{
	printf("Frame time (ms) per app / window:\n");
	printa(@ms);
	printf("\nFrames:\n");
	printa("  %-50s %@8d\n", @frames);
	printf("\nOver 25 ms:\n");
	printa("  %-50s %@8d\n", @dropped);
}
