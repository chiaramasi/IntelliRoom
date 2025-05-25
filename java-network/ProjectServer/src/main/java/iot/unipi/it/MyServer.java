//package iot.unipi.it; //package originale

package iot.unipi.it; //package copiato

/* 
import org.eclipse.californium.core.CoapServer;

public class MyServer extends CoapServer {

    public MyServer() {
        add(new SquareResource("square"));
    }

    public static void main(String[] args) {
        MyServer server = new MyServer();
        server.start();
        System.out.println("CoAP Server started on /square");
    }
}
*/
/* 
import org.eclipse.californium.core.CoapServer;
import org.eclipse.californium.core.CoapClient;
import org.eclipse.californium.core.CoapObserveRelation;
import org.eclipse.californium.core.CoapHandler;
import org.eclipse.californium.core.CoapResponse;

public class MyServer extends CoapServer {

    public MyServer() {
        // Nessuna risorsa esposta lato Java per ora
    }

    public static void main(String[] args) {
        MyServer server = new MyServer();
        server.start();
        System.out.println("Java Gateway Server avviato...");

        // IP fisso del nodo Cooja 
        String uri = "coap://[fd00::202:2:2:2]/predict-temp";

        CoapClient client = new CoapClient(uri);

        // Attiva osservazione della risorsa
        CoapObserveRelation relation = client.observe(new CoapHandler() {
            @Override
            public void onLoad(CoapResponse response) {
                System.out.println("Notifica ricevuta: " + response.getResponseText());
            }

            @Override
            public void onError() {
                System.err.println("Errore nella osservazione della risorsa");
            }
        });

        // Mantieni attivo il programma
        try {
            Thread.sleep(60000); // osserva per 60 secondi
        } catch (InterruptedException e) {
            e.printStackTrace();
        }

        relation.proactiveCancel();
        System.out.println("Osservazione terminata.");
    }
}
*/
/*
// sostituore il blocco try sopra con questo per rendere osservazione permanente
//System.out.println("Osservazione attiva. Premi Ctrl+C per terminare.");. 
while (true) {
    try {
        Thread.sleep(1000);
    } catch (InterruptedException e) {
        break;
    }
}
 */


 import org.eclipse.californium.core.CoapServer;
 
 public class MyServer extends CoapServer {
     public MyServer() {
         add(new RegistrationSensorResource("registrationSensor"));
         add(new RegistrationActuatorResource("registrationActuator"));
     }
  
     public static void main(String[] args) {
        //per il database
        DatabaseManager.initializeDatabase();

         MyServer server = new MyServer();
         server.start();
         System.out.println("Smart Room CoAP Server started on port 5683");
     }
 }



 
