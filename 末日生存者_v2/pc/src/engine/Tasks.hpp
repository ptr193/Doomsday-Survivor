#pragma once
#include <functional>
#include <vector>

// 引擎层：任务系统（定时 / 周期事件）
class TaskSystem {
public:
    struct Job {
        int id = 0;
        bool every = false;
        double interval = 0.0;
        double remaining = 0.0;
        std::function<void()> fn;
    };

    int every(double interval, std::function<void()> fn, bool immediate = false) {
        Job j;
        j.id = nextId_++;
        j.every = true;
        j.interval = interval;
        j.remaining = immediate ? 0.0 : interval;
        j.fn = std::move(fn);
        jobs_.push_back(std::move(j));
        return jobs_.back().id;
    }

    int schedule(double delay, std::function<void()> fn) {
        Job j;
        j.id = nextId_++;
        j.every = false;
        j.remaining = delay;
        j.fn = std::move(fn);
        jobs_.push_back(std::move(j));
        return jobs_.back().id;
    }

    void cancel(int id) {
        for (size_t i = 0; i < jobs_.size();) {
            if (jobs_[i].id == id) jobs_.erase(jobs_.begin() + static_cast<long>(i));
            else ++i;
        }
    }

    void update(double dt) {
        std::vector<std::function<void()>> due;
        for (auto& job : jobs_) {
            job.remaining -= dt;
            if (job.remaining <= 0.0) {
                due.push_back(job.fn);
                if (job.every) job.remaining += job.interval;
                else job.remaining = 1e18;
            }
        }
        for (auto& fn : due) {
            if (fn) fn();
        }
        // 清理已执行的单次任务
        for (size_t i = 0; i < jobs_.size();) {
            if (!jobs_[i].every && jobs_[i].remaining > 1e17) jobs_.erase(jobs_.begin() + static_cast<long>(i));
            else ++i;
        }
    }

private:
    std::vector<Job> jobs_;
    int nextId_ = 1;
};
