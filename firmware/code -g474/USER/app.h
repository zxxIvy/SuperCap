#ifndef USER_APP_H_
#define USER_APP_H_

#include <stdbool.h>

bool app_init(void);
void app_run_once(void);
void app_on_referee_uart_idle(void);

#endif  // USER_APP_H_
