#include "contiki.h"
#include "coap-engine.h"
#include "coap_events.h"
#include <stdio.h>
#include <string.h>
#if PLATFORM_HAS_BUTTON
#if PLATFORM_SUPPORTS_BUTTON_HAL
#include "dev/button-hal.h"
#else
#include "dev/button-sensor.h"
#endif
#endif
static int motion;
void pir_gpio_rising_edge(void) { if(!motion) event_add("motion", "PIR motion detected"); motion = 1; }
static void get_pir(coap_message_t*q,coap_message_t*r,uint8_t*b,uint16_t s,int32_t*o){static char out[24];snprintf(out,sizeof(out),"{\"motion\":%s}",motion?"true":"false");coap_set_header_content_format(r,APPLICATION_JSON);coap_set_payload(r,(uint8_t*)out,strlen(out));(void)q;(void)b;(void)s;(void)o;}
static void put_pir_trigger(coap_message_t*q,coap_message_t*r,uint8_t*b,uint16_t s,int32_t*o){const uint8_t*p;uint16_t n=coap_get_payload(q,&p);char in[32];int next;if(n==0||n>=sizeof(in)){coap_set_status_code(r,BAD_REQUEST_4_00);return;}memcpy(in,p,n);in[n]='\0';if(strstr(in,"true"))next=1;else if(strstr(in,"false"))next=0;else{coap_set_status_code(r,BAD_REQUEST_4_00);return;}if(next && !motion)event_add("motion","PIR motion detected");motion=next;coap_set_status_code(r,CHANGED_2_04);get_pir(q,r,b,s,o);}
RESOURCE(res_pir,"title=\"PIR motion\";rt=\"json\"",get_pir,NULL,NULL,NULL);
RESOURCE(res_pir_trigger,"title=\"Simulated PIR input\";rt=\"json\"",NULL,NULL,put_pir_trigger,NULL);
PROCESS(pir_process,"PIR CoAP server");AUTOSTART_PROCESSES(&pir_process);
PROCESS_THREAD(pir_process,ev,data){
 PROCESS_BEGIN();PROCESS_PAUSE();
#if PLATFORM_HAS_BUTTON
#if !PLATFORM_SUPPORTS_BUTTON_HAL
 SENSORS_ACTIVATE(button_sensor);
#endif
#endif
 coap_activate_resource(&res_pir,"pir");coap_activate_resource(&res_pir_trigger,"pir/trigger");coap_activate_resource(&res_events,"events");
 while(1){PROCESS_WAIT_EVENT();
#if PLATFORM_HAS_BUTTON
#if PLATFORM_SUPPORTS_BUTTON_HAL
  if(ev==button_hal_release_event) event_add("physical_button","Physical security button pressed");
#else
  if(ev==sensors_event && data==&button_sensor) event_add("physical_button","Physical security button pressed");
#endif
#endif
 }
 PROCESS_END();
}
