#include "scheduler.h"
#include <iostream>
#include <queue>
#include <thread>
#include <chrono>
#include <vector>
#include <algorithm>
#include <fstream>

using namespace std;

Scheduler::Scheduler(int workers)
{
    worker_count = workers;
}


/* -----------------------------
   Load Tasks (Sample Data)
--------------------------------*/

void Scheduler::loadTasks(const string& file)
{
    Task t1;
    t1.id = 1;
    t1.name = "Compile A";
    t1.priority = 2;
    t1.duration_ms = 2000;

    Task t2;
    t2.id = 2;
    t2.name = "Compile B";
    t2.priority = 1;
    t2.duration_ms = 1000;

    Task t3;
    t3.id = 3;
    t3.name = "Link";
    t3.priority = 1;
    t3.duration_ms = 1500;
    t3.depends_on = {1,2};

    tasks[1] = t1;
    tasks[2] = t2;
    tasks[3] = t3;

    indegree[1] = 0;
    indegree[2] = 0;
    indegree[3] = 2;

    graph[1].push_back(3);
    graph[2].push_back(3);

    ready.push(&tasks[1]);
    ready.push(&tasks[2]);
}


/* -----------------------------
   Cycle Detection
--------------------------------*/

bool Scheduler::detectCycle()
{
    queue<int> q;
    auto indeg = indegree;

    for(auto &p : indeg)
        if(p.second == 0)
            q.push(p.first);

    int visited = 0;

    while(!q.empty())
    {
        int node = q.front();
        q.pop();
        visited++;

        for(int nxt : graph[node])
        {
            indeg[nxt]--;

            if(indeg[nxt] == 0)
                q.push(nxt);
        }
    }

    return visited != tasks.size();
}


/* -----------------------------
   Worker Thread
--------------------------------*/

void Scheduler::workerThread()
{
    while(true)
    {
        Task* task;

        {
            unique_lock<mutex> lock(mtx);

            if(ready.empty())
                return;

            task = ready.top();
            ready.pop();
        }

        auto start = chrono::system_clock::now();
        time_t time = chrono::system_clock::to_time_t(start);

        cout << "START Task "
             << task->name
             << " at "
             << ctime(&time);

        this_thread::sleep_for(
            chrono::milliseconds(task->duration_ms));

        auto end = chrono::system_clock::now();
        time = chrono::system_clock::to_time_t(end);

        cout << "END Task "
             << task->name
             << " at "
             << ctime(&time);

        {
            lock_guard<mutex> lock(mtx);

            task->completed = true;

            for(int nxt : graph[task->id])
            {
                indegree[nxt]--;

                if(indegree[nxt] == 0)
                    ready.push(&tasks[nxt]);
            }
        }

        cv.notify_all();
    }
}


/* -----------------------------
   Run Scheduler
--------------------------------*/

void Scheduler::run()
{
    if(detectCycle())
    {
        cout << "Cycle detected in dependencies\n";
        return;
    }

    vector<thread> workers;

    for(int i = 0; i < worker_count; i++)
        workers.emplace_back(&Scheduler::workerThread,this);

    for(auto &t : workers)
        t.join();

    computeCriticalPath();
}


/* -----------------------------
   Critical Path Calculation
--------------------------------*/

void Scheduler::computeCriticalPath()
{
    unordered_map<int,int> dist;

    for(auto &p : tasks)
        dist[p.first] = p.second.duration_ms;

    queue<int> q;
    auto indeg = indegree;

    for(auto &p : indeg)
        if(p.second == 0)
            q.push(p.first);

    while(!q.empty())
    {
        int node = q.front();
        q.pop();

        for(int nxt : graph[node])
        {
            dist[nxt] = max(
                dist[nxt],
                dist[node] + tasks[nxt].duration_ms
            );

            indeg[nxt]--;

            if(indeg[nxt] == 0)
                q.push(nxt);
        }
    }

    int critical = 0;

    for(auto &p : dist)
        critical = max(critical,p.second);

    cout << "\nCritical Path Length : "
         << critical << " ms\n";
}