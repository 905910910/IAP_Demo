#ifndef BASIC_LOG_H
#define BASIC_LOG_H

// 修复点1：函数形参改为const char*，兼容字符串常量
void basic_log(const char *format, ...);
void basic_log_fliter(const char *format, ...);

#define BASIC_LOG_USE 1

#define BASIC_LOG_LEVEL_ERROR 0
#define BASIC_LOG_LEVEL_DEBUG 1
#define BASIC_LOG_LEVEL_INFORM 2

#define BASIC_LOG_LEVEL BASIC_LOG_LEVEL_INFORM

// 修复点2：改用#if-#elif-#endif，避免多分支重复执行
#if (BASIC_LOG_LEVEL == BASIC_LOG_LEVEL_ERROR)
#define basic_loge basic_log
#define basic_logd basic_log_fliter
#define basic_logi basic_log_fliter
#elif (BASIC_LOG_LEVEL == BASIC_LOG_LEVEL_DEBUG)
#define basic_loge basic_log
#define basic_logd basic_log
#define basic_logi basic_log_fliter
#elif (BASIC_LOG_LEVEL == BASIC_LOG_LEVEL_INFORM)
#define basic_loge basic_log
#define basic_logd basic_log
#define basic_logi basic_log
#else
// 兜底：避免未定义
#define basic_loge basic_log_fliter
#define basic_logd basic_log_fliter
#define basic_logi basic_log_fliter
#endif

#define BASIC_LOG_MAX_SIZE 50

#endif
