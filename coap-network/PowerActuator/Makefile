CONTIKI_PROJECT = PowerActuator
all: $(CONTIKI_PROJECT)

PLATFORMS_EXCLUDE = sky z1

# Percorso relativo alla cartella con le risorse CoAP
MODULES_REL += ./resources
MODULES_REL+=./global_variables
LDFLAGS += -lm

# Path alla root di Contiki
CONTIKI = ../../..

# Includi i moduli CoAP
include $(CONTIKI)/Makefile.dir-variables
MODULES += $(CONTIKI_NG_APP_LAYER_DIR)/coap
MODULES += $(CONTIKI_NG_PLATFORM_DIR)/cooja

# Includi Makefile principale
include $(CONTIKI)/Makefile.include
