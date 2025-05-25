package iot.unipi.it.remote;

import java.io.IOException;
import java.util.List;
import java.util.Scanner;

import org.eclipse.californium.core.coap.CoAP.ResponseCode;
import org.eclipse.californium.core.CoapClient;
import org.eclipse.californium.core.CoapResponse;
import org.eclipse.californium.core.coap.MediaTypeRegistry;
import org.json.simple.JSONObject;
import org.json.simple.parser.JSONParser;

public class RemoteApp {

    //static databaseHelper db = new databaseHelper();

/*--------------------------*/
/*         MAIN MENU        */
/*--------------------------*/
    public static void main(String[] args) throws IOException {
        Scanner scanner = new Scanner(System.in);

        while (true) {
            System.out.println("\n==== Remote Control Menu ====");
            System.out.println("1. Change actuator threshold");
            System.out.println("2. Show all registered nodes (local mock)");
            System.out.println("3. Monitor sensor data in real time");
            System.out.println("4. Exit");
            System.out.print("Select an option: ");

            try {
                int choice = scanner.nextInt();
                scanner.nextLine(); // flush

                switch (choice) {
                    case 1:
                        setThreshold(scanner);
                        break;
                    case 2:
                        showRegisteredNodes();
                        break;
                    case 3:
                        monitorAllSensors(); // osservazione in tempo reale (pseudocodice)
                        break;
                    case 4:
                        System.out.println("Exiting...");
                        System.exit(0);
                        break;
                    default:
                        System.out.println("Invalid choice.");
                }
            } catch (Exception e) {
                System.out.println("Invalid input. Please try again.");
                scanner.nextLine(); // flush after error
            }
        }
    }

/*--------------------------*/
/*  SET ACTUATOR THRESHOLD  */
/*--------------------------*/
    private static void setThreshold(Scanner scanner) {
        System.out.println("Choose actuator type:");
        System.out.println("1. ClimateActuator");
        System.out.println("2. PowerActuator");
        System.out.print("Selection: ");

        String type = null;
        int choice = scanner.nextInt();
        scanner.nextLine(); // flush

        switch (choice) {
            case 1:
                type = "climate";
                break;
            case 2:
                type = "power";
                break;
            default:
                System.out.println("Invalid selection.");
                return;
        }

        System.out.print("Enter new threshold value: ");
        int threshold = scanner.nextInt();
        scanner.nextLine(); // flush

        String serverIp = "fd00::1";
        String uri = "coap://[" + serverIp + "]:5683/registration-actuator?type=" + type;

        CoapClient queryClient = new CoapClient(uri);
        CoapResponse response = queryClient.get();

        if (response == null) {
            System.out.println("No response from server.");
            return;
        }

        if (response.getCode() == ResponseCode.SERVICE_UNAVAILABLE) {
            System.out.println("Server says: Waiting for all actuators to register.");
            return;
        }

        String ip = null;
        try {
            JSONParser parser = new JSONParser();
            JSONObject json = (JSONObject) parser.parse(response.getResponseText());
            ip = (String) json.get("ip");
        } catch (Exception e) {
            System.out.println("Invalid JSON response.");
            return;
        }

        if (ip == null) {
            System.out.println("No actuator found for type: " + type);
            return;
        }

        String actuatorUri = "coap://[" + ip + "]:5683/res-threshold";
        CoapClient actuatorClient = new CoapClient(actuatorUri);
        CoapResponse actuatorResponse = actuatorClient.post(String.valueOf(threshold), MediaTypeRegistry.TEXT_PLAIN);

        if (actuatorResponse != null) {
            System.out.println("Actuator response: " + actuatorResponse.getResponseText());
        } else {
            System.out.println("No response from actuator.");
        }
    }

/*--------------------------*/
/*   SHOW REGISTERED NODES  */
/*--------------------------*/

//MODIFICARE AGGIUNGENDO LA CHIAMATA AL DATABASE
    private static void showRegisteredNodes() {
        List<PairNameIp> actuators = db.getIPs("actuator");
        List<PairNameIp> sensors = db.getIPs("sensor");

        System.out.println("\nRegistered actuators:");
        for (PairNameIp p : actuators) {
            System.out.println(" - " + p.name + " @ " + p.ip);
        }

        System.out.println("\nRegistered sensors:");
        for (PairNameIp p : sensors) {
            System.out.println(" - " + p.name + " @ " + p.ip);
        }
    }

/*--------------------------*/
/*  MONITOR SENSOR DATA     */
/*--------------------------*/
    private static void monitorAllSensors() {
        // PSEUDOCODICE PER AVVIARE OSSERVAZIONE

        // Step 1: tipi di sensori da contattare
        String[] types = { "temperature", "light", "consumption" };

        for (String type : types) {
            try {
                // Step 2: costruisci URI per richiedere l'IP del sensore al server
                String uri = "coap://[fd00::1]:5683/registration-actuator?type=" + type;
                CoapClient queryClient = new CoapClient(uri);
                CoapResponse response = queryClient.get();

                if (response == null) {
                    System.out.println("No response from server for type: " + type);
                    continue;
                }

                // Step 3: parse del JSON
                JSONParser parser = new JSONParser();
                JSONObject json = (JSONObject) parser.parse(response.getResponseText());
                String sensorIp = (String) json.get("ip");

                if (sensorIp == null) {
                    System.out.println("No IP found for sensor: " + type);
                    continue;
                }

                // Step 4: avvia osservazione sulla risorsa /monitoring del sensore
                String monitoringUri = "coap://[" + sensorIp + "]:5683/monitoring";
                CoapClient observeClient = new CoapClient(monitoringUri);

                observeClient.observe(new org.eclipse.californium.core.CoapHandler() {
                    public void onLoad(CoapResponse resp) {
                        System.out.println("🔄 Update from " + type + " sensor [" + sensorIp + "]: " + resp.getResponseText());
                    }

                    public void onError() {
                        System.out.println("❌ Observation error on " + type + " sensor.");
                    }
                });

                System.out.println("🟢 Observing " + type + " sensor at " + sensorIp);

            } catch (Exception e) {
                System.out.println("❌ Error while observing " + type + ": " + e.getMessage());
            }
        }

        System.out.println("✅ Observation started. Press ENTER to stop.");
        try {
            System.in.read(); // attende un invio dell'utente per interrompere
        } catch (IOException e) {
            System.out.println("Observation interrupted.");
        }
    }
}
