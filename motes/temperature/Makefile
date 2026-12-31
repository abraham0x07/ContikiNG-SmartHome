CONTIKI_PROJECT = temperature
MAKE_ROUTING = MAKE_ROUTING_RPL_LITE
MODULES += os/net/app-layer/coap
CONTIKI_SOURCEFILES += coap_events.c event_queue.c
all: $(CONTIKI_PROJECT)
CONTIKI = ../../../..
CFLAGS += -I../common
include $(CONTIKI)/Makefile.include
