#include "contiki.h"
#include "coap-engine.h"
#include "../common/device_leds.h"
#include "coap_events.h"
#include <stdio.h>
#include <string.h>
static int is_open;
static void reply(coap_message_t *r) { static char out[32]; snprintf(out,sizeof(out),"{\"state\":\"%s\"}",is_open?"OPEN":"CLOSED"); coap_set_header_content_format(r,APPLICATION_JSON); coap_set_payload(r,(uint8_t *)out,strlen(out)); }
static void get_door(coap_message_t*q,coap_message_t*r,uint8_t*b,uint16_t s,int32_t*o){reply(r);(void)q;(void)b;(void)s;(void)o;}
static void put_door(coap_message_t*q,coap_message_t*r,uint8_t*b,uint16_t s,int32_t*o){const uint8_t*p;uint16_t n=coap_get_payload(q,&p);char input[40];if(n==0||n>=sizeof(input)){coap_set_status_code(r,BAD_REQUEST_4_00);return;}memcpy(input,p,n);input[n]='\0';if(strstr(input,"\"OPEN\"")){is_open=1;door_led(1);}else if(strstr(input,"\"CLOSED\"")){is_open=0;door_led(0);}else{coap_set_status_code(r,BAD_REQUEST_4_00);return;}coap_set_status_code(r,CHANGED_2_04);reply(r);(void)b;(void)s;(void)o;}
RESOURCE(res_door,"title=\"Smart door\";rt=\"json\"",get_door,NULL,put_door,NULL);
PROCESS(door_process,"Door CoAP server");AUTOSTART_PROCESSES(&door_process);
PROCESS_THREAD(door_process,ev,data){PROCESS_BEGIN();PROCESS_PAUSE();door_led(0);coap_activate_resource(&res_door,"door");coap_activate_resource(&res_events,"events");PROCESS_END();}
