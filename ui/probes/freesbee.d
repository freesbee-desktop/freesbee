/*
 * Freesbee's DTrace provider. Every probe starts with the application name
 * (freesbee-shell, freesbee-calculator, ...), so one script can follow the
 * whole desktop. Scripts that use them: tools/perf/dtrace/.
 */
provider freesbee {
	/* A startup phase: "engine", "window" (QML created a window), "first-frame". */
	probe startup(char *app, char *phase);

	/* A frame presented by a window; interval since its previous frame, in ns. */
	probe frame(char *app, char *window, uint64_t interval_ns);

	/* A named event from the shell or an app, such as "app-grid-opened". */
	probe event(char *app, char *name);
};
