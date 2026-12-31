#include "event_queue.h"
#include "sys/clock.h"
#include <stdio.h>
#include <string.h>

#define EVENT_QUEUE_SIZE 8
typedef struct {
  char type[24];
  char message[80];
  unsigned long timestamp;
} event_t;

static event_t event_queue[EVENT_QUEUE_SIZE];
static unsigned int event_count;

void event_add(const char *type, const char *message) {
  unsigned int i;
  if(event_count == EVENT_QUEUE_SIZE) {
    for(i = 1; i < EVENT_QUEUE_SIZE; i++) event_queue[i - 1] = event_queue[i];
    event_count--;
  }
  strncpy(event_queue[event_count].type, type, sizeof(event_queue[0].type) - 1);
  event_queue[event_count].type[sizeof(event_queue[0].type) - 1] = '\0';
  strncpy(event_queue[event_count].message, message, sizeof(event_queue[0].message) - 1);
  event_queue[event_count].message[sizeof(event_queue[0].message) - 1] = '\0';
  event_queue[event_count].timestamp = (unsigned long)clock_seconds();
  event_count++;
}

/* Return one queued event per response to stay within constrained CoAP payloads. */
int event_format(char *buf, size_t size) {
  int n;
  if(size == 0) return -1;
  if(event_count == 0) return snprintf(buf, size, "{\"events\":[]}");
  n = snprintf(buf, size,
    "{\"events\":[{\"type\":\"%s\",\"message\":\"%s\",\"timestamp\":%lu}]}",
    event_queue[0].type, event_queue[0].message, event_queue[0].timestamp);
  if(n < 0 || (size_t)n >= size) return -1;
  if(event_count > 1) memmove(&event_queue[0], &event_queue[1], (event_count - 1) * sizeof(event_queue[0]));
  event_count--;
  return n;
}
