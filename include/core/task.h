#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <memory>
#include "proto/task.pb.h"

namespace taskscheduler {

class Task {
public:
    using Ptr = std::shared_ptr<Task>;
    
    Task(const std::string& name, const std::string& payload, Priority priority = Priority::NORMAL);
    
    // Conversion to/from protobuf
    static Ptr fromProto(const taskscheduler::Task& proto);
    taskscheduler::Task toProto() const;
    
    // Getters
    const std::string& getTaskId() const { return task_id_; }
    const std::string& getName() const { return name_; }
    const std::string& getPayload() const { return payload_; }
    Priority getPriority() const { return priority_; }
    TaskStatus getStatus() const { return status_; }
    int32_t getRetryCount() const { return retry_count_; }
    int32_t getMaxRetries() const { return max_retries_; }
    int64_t getTimeoutSeconds() const { return timeout_seconds_; }
    const std::string& getWorkerId() const { return worker_id_; }
    const std::string& getErrorMessage() const { return error_message_; }
    const std::vector<std::string>& getDependencies() const { return dependencies_; }
    
    // Setters
    void setStatus(TaskStatus status) { status_ = status; }
    void setWorkerId(const std::string& worker_id) { worker_id_ = worker_id; }
    void setErrorMessage(const std::string& error) { error_message_ = error; }
    void setStartedAt(int64_t timestamp) { started_at_ = timestamp; }
    void setCompletedAt(int64_t timestamp) { completed_at_ = timestamp; }
    void incrementRetryCount() { retry_count_++; }
    
    // Task operations
    bool canRetry() const { return retry_count_ < max_retries_; }
    bool hasDependencies() const { return !dependencies_.empty(); }
    void addDependency(const std::string& task_id);
    void setMetadata(const std::string& key, const std::string& value);
    std::string getMetadata(const std::string& key) const;
    
    // Timing
    int64_t getCreatedAt() const { return created_at_; }
    int64_t getScheduledAt() const { return scheduled_at_; }
    int64_t getStartedAt() const { return started_at_; }
    int64_t getCompletedAt() const { return completed_at_; }
    int64_t getExecutionTimeMs() const;
    
    // Comparison for priority queue
    bool operator<(const Task& other) const {
        if (priority_ != other.priority_) {
            return priority_ < other.priority_;  // Higher priority first
        }
        return created_at_ > other.created_at_;  // FIFO for same priority
    }

private:
    std::string task_id_;
    std::string name_;
    std::string payload_;
    Priority priority_;
    TaskStatus status_;
    int32_t max_retries_;
    int32_t retry_count_;
    int64_t timeout_seconds_;
    int64_t created_at_;
    int64_t scheduled_at_;
    int64_t started_at_;
    int64_t completed_at_;
    std::string worker_id_;
    std::string error_message_;
    std::map<std::string, std::string> metadata_;
    std::vector<std::string> dependencies_;
    
    static std::string generateTaskId();
    static int64_t getCurrentTimestamp();
};

} // namespace taskscheduler
