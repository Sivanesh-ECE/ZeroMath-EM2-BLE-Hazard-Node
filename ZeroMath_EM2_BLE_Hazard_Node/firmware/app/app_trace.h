#pragma once
#include "app_config.h"
#if APP_LOG_ENABLE
#include "app_log.h"
#define TRACE_I(...) app_log_info(__VA_ARGS__)
#define TRACE_W(...) app_log_warning(__VA_ARGS__)
#else
#define TRACE_I(...) ((void)0)
#define TRACE_W(...) ((void)0)
#endif
