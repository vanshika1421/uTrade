#include <vector>
#include <string>

struct Task {
    int id;
    std::string name;
    int priority;
    std::vector<int> depends_on;
    int duration_ms;

    bool completed = false;
};