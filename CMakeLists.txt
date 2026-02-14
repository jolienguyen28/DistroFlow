cmake_minimum_required(VERSION 3.15)
project(TaskScheduler VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3")

# Find packages
find_package(Threads REQUIRED)
find_package(Protobuf REQUIRED)
find_package(gRPC REQUIRED)

include(FetchContent)

# spdlog
FetchContent_Declare(
  spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG v1.12.0
)
FetchContent_MakeAvailable(spdlog)

# nlohmann_json
FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.2
)
FetchContent_MakeAvailable(json)

# etcd-cpp-apiv3 (for coordination)
FetchContent_Declare(
  etcd-cpp-api
  GIT_REPOSITORY https://github.com/etcd-cpp-apiv3/etcd-cpp-apiv3.git
  GIT_TAG v0.15.4
)
FetchContent_MakeAvailable(etcd-cpp-api)

# Include directories
include_directories(
  ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_SOURCE_DIR}/proto
  ${Protobuf_INCLUDE_DIRS}
  ${gRPC_INCLUDE_DIRS}
)

# Proto generation
set(PROTO_FILES
  proto/task.proto
  proto/scheduler.proto
  proto/worker.proto
)

# Generate gRPC code
foreach(PROTO_FILE ${PROTO_FILES})
  get_filename_component(PROTO_NAME ${PROTO_FILE} NAME_WE)
  set(PROTO_SRC "${CMAKE_CURRENT_BINARY_DIR}/${PROTO_NAME}.pb.cc")
  set(PROTO_HDR "${CMAKE_CURRENT_BINARY_DIR}/${PROTO_NAME}.pb.h")
  set(GRPC_SRC "${CMAKE_CURRENT_BINARY_DIR}/${PROTO_NAME}.grpc.pb.cc")
  set(GRPC_HDR "${CMAKE_CURRENT_BINARY_DIR}/${PROTO_NAME}.grpc.pb.h")
  
  list(APPEND PROTO_SRCS ${PROTO_SRC} ${GRPC_SRC})
  list(APPEND PROTO_HDRS ${PROTO_HDR} ${GRPC_HDR})
  
  add_custom_command(
    OUTPUT ${PROTO_SRC} ${PROTO_HDR} ${GRPC_SRC} ${GRPC_HDR}
    COMMAND ${Protobuf_PROTOC_EXECUTABLE}
    ARGS --grpc_out ${CMAKE_CURRENT_BINARY_DIR}
         --cpp_out ${CMAKE_CURRENT_BINARY_DIR}
         --plugin=protoc-gen-grpc=${gRPC_CPP_PLUGIN_EXECUTABLE}
         -I ${CMAKE_SOURCE_DIR}
         ${CMAKE_SOURCE_DIR}/${PROTO_FILE}
    DEPENDS ${PROTO_FILE}
  )
endforeach()

# Source files
set(CORE_SOURCES
  src/core/task.cpp
  src/core/job_queue.cpp
  src/core/task_executor.cpp
)

set(SCHEDULER_SOURCES
  src/scheduler/scheduler.cpp
  src/scheduler/priority_scheduler.cpp
)

set(WORKER_SOURCES
  src/worker/worker_node.cpp
  src/worker/worker_pool.cpp
)

set(RPC_SOURCES
  src/rpc/grpc_server.cpp
  src/rpc/grpc_client.cpp
)

set(COORDINATION_SOURCES
  src/coordination/leader_election.cpp
  src/coordination/service_discovery.cpp
)

set(UTILS_SOURCES
  src/utils/logger.cpp
  src/utils/config.cpp
  src/utils/metrics.cpp
)

# Main library
add_library(task_scheduler_lib STATIC
  ${CORE_SOURCES}
  ${SCHEDULER_SOURCES}
  ${WORKER_SOURCES}
  ${RPC_SOURCES}
  ${COORDINATION_SOURCES}
  ${UTILS_SOURCES}
  ${PROTO_SRCS}
)

target_link_libraries(task_scheduler_lib
  Threads::Threads
  protobuf::libprotobuf
  gRPC::grpc++
  spdlog::spdlog
  nlohmann_json::nlohmann_json
  etcd-cpp-api
)

# Executables
add_executable(scheduler src/main_scheduler.cpp)
target_link_libraries(scheduler task_scheduler_lib)

add_executable(worker src/main_worker.cpp)
target_link_libraries(worker task_scheduler_lib)

add_executable(task_cli cli/main.cpp)
target_link_libraries(task_cli task_scheduler_lib)

# Tests
enable_testing()
add_subdirectory(tests)

# Install
install(TARGETS scheduler worker task_cli DESTINATION bin)
