#ifndef COAP_EVENTS_H_
#define COAP_EVENTS_H_
#include "coap-engine.h"
#include "../common/event_queue.h"
extern coap_resource_t res_events;
void events_handler_get(coap_message_t *request, coap_message_t *response,
                        uint8_t *buffer, uint16_t preferred_size, int32_t *offset);
#endif
