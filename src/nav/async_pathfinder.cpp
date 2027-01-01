#include "async_pathfinder.h"
#ifdef NAVMESH_HOST_PROBE
#include <algorithm>
#include <cstdio>
#endif
#include "nav_file.h"
#include "../amxx/amxx_api.h"

extern NavMesh g_nav;
extern BSPFile g_bsp;

// Forward declaration of callback on main thread
void DispatchAsyncPathResult(const AsyncPathResult& result);

AsyncPathManager& AsyncPathManager::Get() {
    static AsyncPathManager s_instance;
    return s_instance;
}

AsyncPathManager::AsyncPathManager()
    : m_running(false), m_nextTaskId(1), m_generation(0) {
}

AsyncPathManager::~AsyncPathManager() {
    Shutdown();
}

void AsyncPathManager::Initialize() {
    if (m_running) return;

    m_running = true;
    m_workerThread = std::thread(&AsyncPathManager::WorkerLoop, this);
}

void AsyncPathManager::Shutdown() {
    if (!m_running) return;

    {
        // Synchronize the stop predicate with the transition into wait().
        std::lock_guard<std::mutex> lock(m_requestMutex);
        m_running = false;
    }
    m_cv.notify_all();

    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }

    ++m_generation;
    ClearQueue();
}

void AsyncPathManager::ClearQueue() {
    {
        std::lock_guard<std::mutex> lock(m_requestMutex);
        std::queue<AsyncPathRequest> empty;
        std::swap(m_requests, empty);
    }
    {
        std::lock_guard<std::mutex> lock(m_resultMutex);
        m_completed.clear();
    }
}

void AsyncPathManager::ClearAndDrain() {
    {
        std::lock_guard<std::mutex> lock(m_requestMutex);
        m_generation.fetch_add(1); // Retire the queue atomically with respect to dequeue.
        std::queue<AsyncPathRequest> empty;
        std::swap(m_requests, empty);
    }
    {
        std::lock_guard<std::mutex> lock(m_workerJobMutex);
    }
    {
        std::lock_guard<std::mutex> lock(m_resultMutex);
        m_completed.clear();
    }
}

int AsyncPathManager::EnqueueRequest(const Vector3& start, const Vector3& goal, int flags) {
    if (!m_running || !g_nav.IsLoaded()) return 0;

    int taskId = m_nextTaskId++;
    AsyncPathRequest req;
    req.generation = m_generation.load();
    req.taskId = taskId;
    req.start = start;
    req.goal = goal;
    req.flags = flags;

    {
        std::lock_guard<std::mutex> lock(m_requestMutex);
#ifdef NAVMESH_HOST_PROBE
        req.sample.queued = AsyncSample::Clock::now();
        req.sample.depth = m_requests.size() + 1;
#endif
        m_requests.push(req);
    }
    m_cv.notify_one();

    return taskId;
}

void AsyncPathManager::WorkerLoop() {
    while (m_running) {
        AsyncPathRequest req;
        uint32_t reqGen = 0;
        {
            std::unique_lock<std::mutex> lock(m_requestMutex);
            m_cv.wait(lock, [this] {
                return !m_running || !m_requests.empty();
            });

            if (!m_running) break;

            req = m_requests.front();
            m_requests.pop();
            reqGen = req.generation;
        }

        AsyncPathResult res;
#ifdef NAVMESH_HOST_PROBE
        res.sample = req.sample;
        res.sample.started = AsyncSample::Clock::now();
#endif
        res.taskId = req.taskId;
        res.pathId = 0;
        res.length = 0.0f;
        res.success = false;

        {
            std::lock_guard<std::mutex> jobLock(m_workerJobMutex);

            if (m_generation.load() == reqGen && g_nav.IsLoaded()) {
                NavPath path;
                bool ok = NavPathFinder::BuildPath(
                    g_nav.GetGrid(), req.start, req.goal, path, req.flags,
                    CombinedBsp()
                );

                if (ok && path.IsValid() && m_generation.load() == reqGen) {
                    res.success = true;
                    res.length = path.GetLength();

                    int pathId = g_nextPathId++;
                    res.pathId = pathId;

                    extern std::mutex g_activePathsMutex;
                    {
                        std::lock_guard<std::mutex> lock(g_activePathsMutex);
                        g_activePaths[pathId] = std::move(path);
                    }
                }
            }
        }

        {
            std::lock_guard<std::mutex> lock(m_resultMutex);
#ifdef NAVMESH_HOST_PROBE
            res.sample.finished = AsyncSample::Clock::now();
#endif
            if (m_generation.load() == reqGen) m_completed.push_back(res);
        }
    }
}

#ifdef NAVMESH_HOST_PROBE
namespace {
// Only delivered results contribute. The server thread owns the aggregate.
struct Timing {
    size_t delivered = 0, depth = 0;
    double queue = 0, worker = 0, delivery = 0, total = 0;

    void record(const AsyncSample& s) {
        using Millis = std::chrono::duration<double, std::milli>;
        const auto now = AsyncSample::Clock::now();
        ++delivered;
        depth = (std::max)(depth, s.depth);
        queue = (std::max)(queue, Millis(s.started - s.queued).count());
        worker = (std::max)(worker, Millis(s.finished - s.started).count());
        delivery = (std::max)(delivery, Millis(now - s.finished).count());
        total = (std::max)(total, Millis(now - s.queued).count());
    }
} timing;
}

void AsyncPathManager::ReportTiming() {
    std::fprintf(stderr, "[trial] async delivered=%zu depth=%zu max_ms queue=%.3f worker=%.3f delivery=%.3f total=%.3f\n",
                 timing.delivered, timing.depth, timing.queue, timing.worker, timing.delivery, timing.total);
    timing = {};
}
#endif

void AsyncPathManager::ProcessCompleted() {
    // Only the server thread dispatches. A Pawn listener may reload or poll again.
    static bool delivering = false;
    if (delivering) return;
    const auto generation = m_generation.load();
    std::vector<AsyncPathResult> toProcess;
    {
        std::lock_guard<std::mutex> lock(m_resultMutex);
        if (m_completed.empty()) return;
        toProcess.swap(m_completed);
    }

    delivering = true;
    for (const auto& res : toProcess) {
        if (generation != m_generation.load()) break;
#ifdef NAVMESH_HOST_PROBE
        timing.record(res.sample);
#endif
        DispatchAsyncPathResult(res);
    }
    delivering = false;
}
