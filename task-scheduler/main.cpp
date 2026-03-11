#include "scheduler.h"

int main() {

    Scheduler scheduler(4);

    scheduler.loadTasks("tasks.json");

    scheduler.run();

    return 0;
}