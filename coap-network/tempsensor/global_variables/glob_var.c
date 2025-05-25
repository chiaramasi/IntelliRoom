#include "glob_var.h"

float temp_samples[4]={0,0,0,0}; // buffer circolare per i campioni di temperatura (inizializzati a 0 per evitare  eventiuali errori)
float temp_ext=15;
float humid_ext=70;
int count=0; // contatore per buffer circolare

