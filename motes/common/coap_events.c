#include "coap_events.h"
#include <stdio.h>
#include <string.h>
static uint8_t payload[512];
void events_handler_get(coap_message_t *request, coap_message_t *response,
                        uint8_t *buffer, uint16_t preferred_size, int32_t *offset) {
  int n = event_format((char *)payload, sizeof(payload));
  if(n < 0 || n >= (int)sizeof(payload)) n = 0;
  coap_set_header_content_format(response, APPLICATION_JSON);
  coap_set_payload(response, payload, (size_t)n);
  (void)request; (void)buffer; (void)preferred_size; (void)offset;
}
RESOURCE(res_events, "title=\"Queued security events\";rt=\"json\"", events_handler_get, NULL, NULL, NULL);
