#ifndef EVENT_QUEUE_H_
#define EVENT_QUEUE_H_
#include <stddef.h>
void event_add(const char *type, const char *message);
int event_format(char *buf, size_t size);
#endif
