CONTIKI_PROJECT = coap-example-client observing power-server

all: $(CONTIKI_PROJECT)


# Include CoAP resources
MODULES_REL += ./resources
MODULES_REL+=./resources/machine-learning
MODULES_REL+=./global_variables
LDFLAGS += -lm
#MODULES_REL+=../cJSON-master


# Do not try to build on Sky because of code size limitation
PLATFORMS_EXCLUDE = sky z1

MODULES_REL+=/home/iot_ubuntu_intel/.local/lib/python3.10/site-packages/emlearn
TARGET_LIBFILES+=-lm
INC+=/home/iot_ubuntu_intel/.local/lib/python3.10/site-packages/emlearn

CONTIKI=../../..

# Include the CoAP implementation
include $(CONTIKI)/Makefile.dir-variables
MODULES += $(CONTIKI_NG_APP_LAYER_DIR)/coap
#MODULES += $(CONTIKI_NG_NET_DIR)/app-layer/coap/observe-client

include $(CONTIKI)/Makefile.include
