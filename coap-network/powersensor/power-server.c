#include "contiki.h"
#include "coap-engine.h"
#include "sys/log.h"
#include <stdlib.h>
#include <stdio.h>
#include "random.h"
#include "contiki-net.h"
#include <string.h>
#include "sys/etimer.h"
#include "global_variables/glob_var.h"      // Variabili condivise

/*-------------------------------da aggiungere registrazione---------------------------------*/

#define LOG_MODULE "PowerServer"
#define LOG_LEVEL LOG_LEVEL_INFO

//risorse esterne
extern coap_resource_t res_predict_power; //osservabile
extern coap_resource_t res_monitoring_power;


PROCESS(power_server_process, "Power Sensor Server");
AUTOSTART_PROCESSES(&power_server_process);





PROCESS_THREAD(power_server_process, ev, data)
{
  static struct etimer sample_timer;
  static struct etimer inference_timer; //per predizione

  PROCESS_BEGIN();

  LOG_INFO("Avvio Power Sensor CoAP server\n");

  //coap_engine_init();
  //attivo le risorse
  coap_activate_resource(&res_predict_power, "predict-power");
  // manca monitoring

  etimer_set(&sample_timer, CLOCK_SECOND * 10);      // Generazione campione ogni 10s
  etimer_set(&inference_timer, CLOCK_SECOND * 50);   // Inferenza ML ogni 40s

  while(1) {
    PROCESS_WAIT_EVENT();

    // Generazione valori ogni 10 secondi
    if(etimer_expired(&sample_timer)) {
      //generazione campione casuale
      power_samples[count] = (float)(rand() % 3001) / 100.0   +1 ; // 0–30 Wh
      
      //genero valori che avranno significato solo dopp 40 secondi
      hour = (float)(rand() % 24); // ora
      weekday = (float)(rand() % 7);  // giorno
      LOG_INFO("Valori generati: %.2f Wh  [H: %.0f, D: %.0f]\n", power_samples[count],hour, weekday);
      count = (count + 1) % 4; // buffer circolare
      etimer_reset(&sample_timer);
    }

    // Trigger risorsa ogni 40 secondi
    if(etimer_expired(&inference_timer)) {
      LOG_INFO("Invio predizione...\n");
      res_predict_power.trigger();
      etimer_reset(&inference_timer);
    }
  }

  PROCESS_END();
}
