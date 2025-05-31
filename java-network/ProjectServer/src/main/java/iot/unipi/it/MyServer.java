
package iot.unipi.it; 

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



 
