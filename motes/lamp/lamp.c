#include "contiki.h"
#include "coap-engine.h"
#include "../common/device_leds.h"
#include "coap_events.h"
#include <stdio.h>
#include <string.h>
static int is_on;
static void reply(coap_message_t *res) {
  static char out[32];
  snprintf(out, sizeof(out), "{\"state\":\"%s\"}", is_on ? "ON" : "OFF");
  coap_set_header_content_format(res, APPLICATION_JSON);
  coap_set_payload(res, (uint8_t *)out, strlen(out));
}
static void get_lamp(coap_message_t *q, coap_message_t *r, uint8_t *b, uint16_t s, int32_t *o) { reply(r); (void)q;(void)b;(void)s;(void)o; }
static void put_lamp(coap_message_t *q, coap_message_t *r, uint8_t *b, uint16_t s, int32_t *o) {
  const uint8_t *p; uint16_t n = coap_get_payload(q, &p); char input[40];
  if(n == 0 || n >= sizeof(input)) { coap_set_status_code(r, BAD_REQUEST_4_00); return; }
  memcpy(input, p, n); input[n] = '\0';
  if(strstr(input, "\"ON\"")) { is_on = 1; lamp_leds(1); }
  else if(strstr(input, "\"OFF\"")) { is_on = 0; lamp_leds(0); }
  else { coap_set_status_code(r, BAD_REQUEST_4_00); return; }
  coap_set_status_code(r, CHANGED_2_04); reply(r); (void)b;(void)s;(void)o;
}
RESOURCE(res_lamp, "title=\"Smart lamp\";rt=\"json\"", get_lamp, NULL, put_lamp, NULL);
PROCESS(lamp_process, "Lamp CoAP server"); AUTOSTART_PROCESSES(&lamp_process);
PROCESS_THREAD(lamp_process, ev, data) { PROCESS_BEGIN(); PROCESS_PAUSE(); lamp_leds(0); coap_activate_resource(&res_lamp, "lamp"); coap_activate_resource(&res_events, "events"); PROCESS_END(); }
