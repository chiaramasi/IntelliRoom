#include "power-prediction.h"
#include "contiki.h"
#include "random.h"
#include "powerCons_model.h"  // emlearn generated model
#include "eml_trees.h" // Correct header for tree-based models
#include <stdio.h>



float predict_consumption(float consumption[], float hour, float weekday){
    //prepara array per funzione di previsione
    printf("printf nella funz di predict per no errori: %p\n", (void *)eml_error_str);


    int16_t input[6];
    input[0] = (int16_t)consumption[0];
    input[1] = (int16_t)consumption[1];
    input[2] = (int16_t)consumption[2];
    input[3] = (int16_t)consumption[3];
    input[4] = (int16_t)hour;
    input[5] = (int16_t)weekday;

    float prediction = eml_trees_regress1(&powerCons_model, input, 6);

    return prediction;

}
