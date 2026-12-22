#pragma once
#include <sys/time.h>
inline void sntp_set_time_sync_notification_cb(void (*cb)(struct timeval *)) { cb(nullptr); }
