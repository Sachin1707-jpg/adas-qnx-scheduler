
ARTIFACT = adas_qnx_scheduler

PLATFORM ?= x86_64
BUILD_PROFILE ?= debug

CONFIG_NAME = $(PLATFORM)-$(BUILD_PROFILE)
OUTPUT_DIR = build/$(CONFIG_NAME)

SCHEDULER_TARGET = $(OUTPUT_DIR)/adas_qnx_scheduler
SERVER_TARGET = $(OUTPUT_DIR)/adas_ipc_server
CLIENT_TARGET = $(OUTPUT_DIR)/adas_ipc_client
CPU_TEST_TARGET = $(OUTPUT_DIR)/adas_cpu_load_test
TIMER_TEST_TARGET = $(OUTPUT_DIR)/adas_timer_stability_test
PRIORITY_TEST_TARGET = $(OUTPUT_DIR)/adas_timer_priority_test

CXX = q++ -Vgcc_nto$(PLATFORM)_cxx

INCLUDES = -Iinclude

CCFLAGS_debug = -g -O0 -fno-builtin
CCFLAGS_release = -O2
CCFLAGS_coverage = -g -O0 -ftest-coverage -fprofile-arcs
CCFLAGS_profile = -g -O0 -finstrument-functions

CCFLAGS_all = -Wall -fmessage-length=0 $(CCFLAGS_$(BUILD_PROFILE))

LDFLAGS_all = $(LDFLAGS)
LIBS_all = $(LIBS)

COMMON_SRCS = \
    src/depth_scheduler.cpp \
    src/fuzzy_scheduler.cpp

SCHEDULER_SRCS = \
    src/scheduler_test.cpp \
    $(COMMON_SRCS)

SERVER_SRCS = \
    src/ipc_server.cpp \
    $(COMMON_SRCS)

CLIENT_SRCS = \
    src/ipc_client.cpp

CPU_TEST_SRCS = \
    src/cpu_load_test.cpp \
    $(COMMON_SRCS)

TIMER_TEST_SRCS = \
    src/timer_stability_test.cpp

PRIORITY_TEST_SRCS = \
    src/timer_priority_test.cpp

.PHONY: all scheduler server client cpu_test timer_test priority_test clean rebuild

all: scheduler server client cpu_test timer_test priority_test

scheduler: $(SCHEDULER_TARGET)

server: $(SERVER_TARGET)

client: $(CLIENT_TARGET)

cpu_test: $(CPU_TEST_TARGET)

timer_test: $(TIMER_TEST_TARGET)

priority_test: $(PRIORITY_TEST_TARGET)

$(SCHEDULER_TARGET): $(SCHEDULER_SRCS)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(INCLUDES) $(CCFLAGS_all) -o $@ $(SCHEDULER_SRCS) $(LDFLAGS_all) $(LIBS_all)

$(SERVER_TARGET): $(SERVER_SRCS)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(INCLUDES) $(CCFLAGS_all) -o $@ $(SERVER_SRCS) $(LDFLAGS_all) $(LIBS_all)

$(CLIENT_TARGET): $(CLIENT_SRCS)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(INCLUDES) $(CCFLAGS_all) -o $@ $(CLIENT_SRCS) $(LDFLAGS_all) $(LIBS_all)

$(CPU_TEST_TARGET): $(CPU_TEST_SRCS)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(INCLUDES) $(CCFLAGS_all) -o $@ $(CPU_TEST_SRCS) $(LDFLAGS_all) $(LIBS_all)

$(TIMER_TEST_TARGET): $(TIMER_TEST_SRCS)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(INCLUDES) $(CCFLAGS_all) -o $@ $(TIMER_TEST_SRCS) $(LDFLAGS_all) $(LIBS_all)

$(PRIORITY_TEST_TARGET): $(PRIORITY_TEST_SRCS)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(INCLUDES) $(CCFLAGS_all) -o $@ $(PRIORITY_TEST_SRCS) $(LDFLAGS_all) $(LIBS_all)

clean:
	rm -rf $(OUTPUT_DIR)

rebuild: clean all
