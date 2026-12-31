#include "contiki.h"
#include "coap-engine.h"
#include "../common/device_leds.h"
#include "coap_events.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int rpm;
static void reply(coap_message_t*r){static char out[24];snprintf(out,sizeof(out),"{\"rpm\":%d}",rpm);coap_set_header_content_format(r,APPLICATION_JSON);coap_set_payload(r,(uint8_t*)out,strlen(out));}
static void get_fan(coap_message_t*q,coap_message_t*r,uint8_t*b,uint16_t s,int32_t*o){reply(r);(void)q;(void)b;(void)s;(void)o;}
static void put_fan(coap_message_t*q,coap_message_t*r,uint8_t*b,uint16_t s,int32_t*o){const uint8_t*p;uint16_t n=coap_get_payload(q,&p);char input[32],tail;int value;if(n==0||n>=sizeof(input)){coap_set_status_code(r,BAD_REQUEST_4_00);return;}memcpy(input,p,n);input[n]='\0';if(sscanf(input," { \"rpm\" : %d } %c",&value,&tail)!=1||value<0||value>100){coap_set_status_code(r,BAD_REQUEST_4_00);return;}rpm=value;fan_leds(rpm);coap_set_status_code(r,CHANGED_2_04);reply(r);(void)b;(void)s;(void)o;}
RESOURCE(res_fan,"title=\"Smart fan\";rt=\"json\"",get_fan,NULL,put_fan,NULL);
PROCESS(fan_process,"Fan CoAP server");AUTOSTART_PROCESSES(&fan_process);
PROCESS_THREAD(fan_process,ev,data){PROCESS_BEGIN();PROCESS_PAUSE();rpm=0;fan_leds(0);coap_activate_resource(&res_fan,"fan");coap_activate_resource(&res_events,"events");PROCESS_END();}
