#include <iostream>
#include <signal.h>
#include "signals.h"
#include "Commands.h"

using namespace std;

void ctrlCHandler(int sig_num) {
    // TODO: Add your implementation
    std::cout << "smash: got ctrl-C" << std::endl;

    SmallShell &smash = SmallShell::getInstance();
    pid_t foreground_pid = smash.getForegroundPid();

    if (foreground_pid > 0) {
        if (kill(-foreground_pid, SIGKILL) == -1) {
            perror("smash error: kill failed");
        }
        else {
            std::cout << "smash: process " << foreground_pid << " was killed" << std::endl;
        }
    }
}
