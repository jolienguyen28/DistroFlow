#include "core/task.h"
#include <spdlog/spdlog.h>
#include <random>
#include <sstream>
#include <iomanip>

namespace taskscheduler {

Task::Task(const std::string& name, const std::string& payload, Priority priority)
    : task_id_(generateTaskId()),
      name_(name),
      payload_(payload),
      priority_(priority),
      status_(TaskStatus::PENDING),
      max_retries_(3),
      retry_count_(0),
      timeout_seconds_(300),  // 5 minutes default
      created_at_(getCurrentTimestamp()),
      scheduled_at_(0),
      started_at_(0),
      completed_at_(0) {
}

Task::Ptr Task::fromProto(const taskscheduler::Task& proto) {
    auto task = std::make_shared<Task>(proto.name(), proto.payload(), proto.priority());
    task->task_id_ = proto.task_id();
    task->status_ = proto.status();
    task->max_retries_ = proto.max_retries();
    task->retry_count_ = proto.retry_count();
    task->timeout_seconds_ = proto.timeout_seconds();
    task->created_at_ = proto.created_at();
    task->scheduled_at_ = proto.scheduled_at();
    task->started_at_ = proto.started_at();
    task->completed_at_ = proto.completed_at();
    task->worker_id_ = proto.worker_id();
    task->error_message_ = proto.error_message();
    
    // Copy metadata
    for (const auto& [key, value] : proto.metadata()) {
        task->metadata_[key] = value;
    }
    
    // Copy dependencies
    for (const auto& dep : proto.dependencies()) {
        task->dependencies_.push_back(dep);
    }
    
    return task;
}

taskscheduler::Task Task::toProto() const {
    taskscheduler::Task proto;
    proto.set_task_id(task_id_);
    proto.set_name(name_);
    proto.set_payload(payload_);
    proto.set_priority(priority_);
    proto.set_max_retries(max_retries_);
    proto.set_retry_count(retry_count_);
    proto.set_timeout_seconds(timeout_seconds_);
    proto.set_created_at(created_at_);
    proto.set_scheduled_at(scheduled_at_);
    proto.set_started_at(started_at_);
    proto.set_completed_at(completed_at_);
    proto.set_status(status_);
    proto.set_worker_id(worker_id_);
    proto.set_error_message(error_message_);
    
    // Copy metadata
    for (const auto& [key, value] : metadata_) {
        (*proto.mutable_metadata())[key] = value;
    }
    
    // Copy dependencies
    for (const auto& dep : dependencies_) {
        proto.add_dependencies(dep);
    }
    
    return proto;
}

void Task::addDependency(const std::string& task_id) {
    dependencies_.push_back(task_id);
}

void Task::setMetadata(const std::string& key, const std::string& value) {
    metadata_[key] = value;
}

std::string Task::getMetadata(const std::string& key) const {
    auto it = metadata_.find(key);
    return (it != metadata_.end()) ? it->second : "";
}

int64_t Task::getExecutionTimeMs() const {
    if (started_at_ == 0 || completed_at_ == 0) return 0;
    return completed_at_ - started_at_;
}

std::string Task::generateTaskId() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dis;
    
    std::stringstream ss;
    ss << "TASK_" << std::setfill('0') << std::setw(16) << std::hex << dis(gen);
    return ss.str();
}

int64_t Task::getCurrentTimestamp() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

} // namespace taskscheduler
