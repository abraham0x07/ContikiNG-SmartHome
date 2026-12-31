#include "contiki.h"
#include "coap-engine.h"
#include "coap_events.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "lib/random.h"
static void get_temp(coap_message_t *req, coap_message_t *res, uint8_t *buf,uint16_t size,int32_t *off) {
  static char out[64]; float t=24.0f + (float)(random_rand()%60)/10.0f;
  snprintf(out,sizeof(out),"{\"temperature\":%.1f,\"unit\":\"C\"}",t);
  coap_set_header_content_format(res,APPLICATION_JSON); coap_set_payload(res, (uint8_t *)out, strlen((const char *)out));
  (void)req;(void)buf;(void)size;(void)off;
}
RESOURCE(res_temperature,"title=\"Temperature\";rt=\"temperature\"",get_temp,NULL,NULL,NULL);
PROCESS(temperature_process,"Temperature CoAP server");
AUTOSTART_PROCESSES(&temperature_process);
PROCESS_THREAD(temperature_process,ev,data) {
 PROCESS_BEGIN();
 PROCESS_PAUSE();
 coap_activate_resource(&res_temperature,"temperature");
 coap_activate_resource(&res_events,"events");
 PROCESS_END();
}
