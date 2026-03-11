#include "task.h"
#include <unordered_map>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <string>

struct CompareTask {
    bool operator()(Task* a, Task* b) {
        return a->priority > b->priority;
    }
};

class Scheduler {

public:
    Scheduler(int workers);
    void loadTasks(const std::string& file);
    void run();

private:
    int worker_count;

    std::unordered_map<int, Task> tasks;
    std::unordered_map<int, int> indegree;
    std::unordered_map<int, std::vector<int>> graph;

    std::priority_queue<Task*, std::vector<Task*>, CompareTask> ready;

    std::mutex mtx;
    std::condition_variable cv;

    void workerThread();
    bool detectCycle();
    void computeCriticalPath();   // ← missing earlier
};