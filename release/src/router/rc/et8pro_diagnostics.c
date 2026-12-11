/* Generic memory diagnostics reconstructed from the current public donor's
 * memleakdbg: five read-only commands, streamed into the system log.
 * Keep this separate from the tri-band board/radio implementation.
 */
#include <stdio.h>
#include <shared.h>

void memleakdbg(void)
{
    static const char *const commands[] = {
        "ps -l", "cat /proc/buddyinfo", "cat /proc/meminfo", "free",
        "cat /proc/slabinfo | grep kmalloc", NULL
    };
    const char *const *command;
    char line[1024];

    logmessage("dbg", "=====================\n");
    for (command = commands; *command; ++command) {
        FILE *stream;
        logmessage("dbg", "command: %s\n", *command);
        stream = popen(*command, "r");
        if (!stream)
            continue;
        while (fgets(line, sizeof(line), stream))
            logmessage("dbg", "%s", line);
        pclose(stream);
    }
    logmessage("dbg", "==================\n");
}
